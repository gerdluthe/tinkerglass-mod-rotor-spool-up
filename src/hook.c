/*
 * rotor_start: plays a rotor spooling up on the buzzer once the goggles' UI is there.
 *
 * Runs inside dji_glasses. The notes go through DJI's own BuzzerManager::playBack, as in tinkerglass's Sounds mod: nothing
 * is opened or written that the stock UI does not use anyway, and DJI's mute and its lock still count.
 * Once per start of the mods: a UI reload stays silent.
 * buzzer_play is passed on unchanged; during the first half minute the names of DJI's own sounds go to the log, to
 * find out whether DJI's power-on tone comes from here at all.
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "tg.h"
#include "rotor.h"

TG_MOD("rotor_start");

typedef int (*buzzer_play_fn)(unsigned int, const char *, bool, unsigned int);
static const tg_host *H;
static void *(*g_instance)(void);
static int (*g_play_back)(void *, int, int, int);
static _Atomic(buzzer_play_fn) g_real;
static atomic_int g_ready, g_on, g_volume, g_logged;
static long long g_start;
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cv = PTHREAD_COND_INITIALIZER;
static atomic_int g_want;                            /* counts requests; a newer one starts the melody again */

static long long now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000LL + t.tv_nsec / 1000000; }

__attribute__((visibility("default")))
int buzzer_play(unsigned int id, const char *wav, bool sync, unsigned int count) {
    if (atomic_load(&g_ready) && now_ms() - g_start < 30000 && atomic_fetch_add(&g_logged, 1) < 8)
        TG_LOG(H, TG_INFO, "DJI plays %s, %lld ms after the UI's start", wav ? wav : "(null)", now_ms() - g_start);
    buzzer_play_fn real = atomic_load(&g_real);
    if (!real) { real = (buzzer_play_fn)dlsym(RTLD_NEXT, "buzzer_play"); atomic_store(&g_real, real); }
    return real ? real(id, wav, sync, count) : 0;
}

static int setting(const char *key, int fallback) {
    char v[16]; return H->cfg_get(NULL, key, v, sizeof v) > 0 ? atoi(v) : fallback;
}
static void request(void) {
    pthread_mutex_lock(&g_mu); atomic_fetch_add(&g_want, 1); pthread_cond_signal(&g_cv); pthread_mutex_unlock(&g_mu);
}

/* This start of the mods: the kernel's id of this power-on and the supervisor that started the UI. A UI reload keeps both. */
static void this_start(char *o, size_t n) {
    char b[64] = ""; int fd = open("/proc/sys/kernel/random/boot_id", O_RDONLY | O_CLOEXEC);
    if (fd >= 0) { ssize_t r = read(fd, b, sizeof b - 1); b[r > 0 ? r : 0] = 0; b[strcspn(b, "\n")] = 0; close(fd); }
    snprintf(o, n, "%s %d", b, (int)getppid());
    if (!b[0]) TG_LOG(H, TG_WARN, "no boot id; the melody may stay out after a power-on");
}
/* 1 for the first UI of this start. The run folder survives a power-off, so the file names the start it belongs to. */
static int first_time(const char *start) {
    char p[256], old[128] = ""; int n = H->path(TG_PATH_KIND_RUN, NULL, p, (int)sizeof p - 8);
    if (n <= 0 || n > (int)sizeof p - 8) return 1;
    mkdir(p, 0755); strcat(p, "/played");
    int fd = open(p, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0) { TG_LOG(H, TG_WARN, "cannot write %s: %s", p, strerror(errno)); return 1; }
    ssize_t r = read(fd, old, sizeof old - 1); old[r > 0 ? r : 0] = 0;
    int first = strcmp(old, start) != 0;
    if (first && (ftruncate(fd, 0) < 0 || pwrite(fd, start, strlen(start), 0) < 0)) TG_LOG(H, TG_WARN, "cannot write %s: %s", p, strerror(errno));
    close(fd); return first;
}

static void *worker(void *arg) {
    (void)arg;
    /* tg_mod_init runs before DJI's main(): touch its buzzer only when the UI draws */
    const tg_display_api *d = NULL;
    for (int i = 0; i < 300; i++) {
        if (!d) d = H->service_get(TG_SERVICE_DISPLAY, 1);
        if (d && d->frames() > 3) break;
        usleep(100000);
    }
    if (!d || d->frames() <= 3) { TG_LOG(H, TG_WARN, "the UI did not start; no melody"); return NULL; }
    usleep(700000);
    int done = atomic_load(&g_want);
    char start[128]; this_start(start, sizeof start);
    int first = first_time(start);
    TG_LOG(H, TG_INFO, "UI is there after %lld ms: %s", now_ms() - g_start, !atomic_load(&g_on) ? "melody is off" : first ? "playing" : "already played since this start");
    if (atomic_load(&g_on) && first) request();
    static note n[ROTOR_MAX]; const int count = rotor_notes(n);
    for (;;) {
        pthread_mutex_lock(&g_mu);
        while (atomic_load(&g_want) == done) pthread_cond_wait(&g_cv, &g_mu);
        done = atomic_load(&g_want);
        pthread_mutex_unlock(&g_mu);
        void *m = g_instance();
        if (!m) continue;
        TG_LOG(H, TG_INFO, "rotor spool-up, volume %d %%", atomic_load(&g_volume));
        for (int i = 0; i < count && atomic_load(&g_on) && atomic_load(&g_want) == done; i++) {
            if (n[i].duty) g_play_back(m, n[i].hz, rotor_duty(n[i].duty, atomic_load(&g_volume)), n[i].ms);
            else usleep((useconds_t)n[i].ms * 1000);
        }
    }
    return NULL;
}

/* A new setting plays at once as a preview. */
__attribute__((visibility("default"))) void tg_mod_changed(int what) {
    if (!(what & TG_CHANGED_CONFIG) || !atomic_load(&g_ready)) return;
    int on = setting("on", 1), volume = setting("volume", 100);
    int same = on == atomic_load(&g_on) && volume == atomic_load(&g_volume);
    atomic_store(&g_on, on); atomic_store(&g_volume, volume);
    if (on && !same) request();
}

__attribute__((visibility("default")))
int tg_mod_init(const tg_host *host) {
    H = host; g_start = now_ms();
    atomic_store(&g_on, setting("on", 1)); atomic_store(&g_volume, setting("volume", 100));
    g_instance = (void *(*)(void))dlsym(RTLD_DEFAULT, "_ZN13BuzzerManager11getInstanceEv");
    g_play_back = (int (*)(void *, int, int, int))dlsym(RTLD_DEFAULT, "_ZN13BuzzerManager8playBackEiii");
    if (!g_instance || !g_play_back) { TG_LOG(H, TG_WARN, "DJI's buzzer not found; no melody"); return 0; }
    pthread_t t;
    if (pthread_create(&t, NULL, worker, NULL)) { TG_LOG(H, TG_ERROR, "no thread; no melody"); return 0; }
    pthread_detach(t);
    atomic_store(&g_ready, 1);
    return 0;
}
