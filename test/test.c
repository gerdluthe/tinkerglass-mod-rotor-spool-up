/* Runs the real hook on the PC with a stand-in for DJI's buzzer and the loader. Without arguments: the checks.
 * With "notes": prints the melody as hz duty ms. SPDX-License-Identifier: AGPL-3.0-or-later */
#define _GNU_SOURCE
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include "../src/hook.c"

static atomic_int heard, last_duty, frames_, early; static char run[] = "/tmp/rotor-XXXXXX", on_[8] = "1", vol_[8] = "100";
__attribute__((visibility("default"))) void *_ZN13BuzzerManager11getInstanceEv(void) { if (atomic_load(&frames_) <= 3) atomic_store(&early, 1); return run; }
__attribute__((visibility("default"))) int _ZN13BuzzerManager8playBackEiii(void *m, int hz, int duty, int ms) {
    assert(m == run && hz >= 1500 && hz <= 5000 && duty >= 1 && duty <= 50 && ms >= 8); atomic_fetch_add(&heard, 1); atomic_store(&last_duty, duty); usleep(1000); return 0;
}
static void log_(char l, const char *c, const char *f, ...) { va_list a; va_start(a, f); printf("%c %s: ", l, c); vprintf(f, a); puts(""); va_end(a); }
static int cfg(const char *m, const char *k, char *o, int n) { (void)m; return snprintf(o, n, "%s", strcmp(k, "on") ? vol_ : on_); }
static int path(int k, const char *m, char *o, int n) { (void)k; (void)m; return snprintf(o, n, "%s/rotor_start", run); }
static unsigned long frames(void) { return (unsigned long)atomic_load(&frames_); }
static const tg_display_api D = { .frames = frames };
static const void *get(const char *n, int v) { (void)v; return strcmp(n, "display") ? NULL : &D; }

int main(int argc, char **argv) {
    note n[ROTOR_MAX]; int c = rotor_notes(n), ms = 0, tones = 0; assert(c <= ROTOR_MAX);
    if (argc > 1 && !strcmp(argv[1], "notes")) { for (int i = 0; i < c; i++) printf("%d %d %d\n", n[i].hz, n[i].duty, n[i].ms); return 0; }
    for (int i = 0; i < c; i++) { ms += n[i].ms; tones += n[i].duty > 0; }
    assert(ms > 2000 && ms < 4500);
    assert(rotor_duty(8, 100) == 8 && rotor_duty(8, 50) == 4 && rotor_duty(12, 200) <= 50 && rotor_duty(0, 100) == 0);
    setvbuf(stdout, NULL, _IONBF, 0); assert(mkdtemp(run));
    const tg_host h = { .sdk = "1", .mod_id = "rotor_start", .log = log_, .cfg_get = cfg, .path = path, .service_get = get };
    assert(tg_mod_init(&h) == 0);
    usleep(500000); assert(!heard);                                     /* not before the UI draws */
    atomic_store(&frames_, 10); sleep(6); assert(heard == tones && !early);
    printf("%d tones, %.1f s\n", tones, ms / 1000.);
    strcpy(vol_, "50"); tg_mod_changed(TG_CHANGED_CONFIG); sleep(5); assert(heard == 2 * tones && last_duty == 5);   /* preview */
    tg_mod_changed(TG_CHANGED_CONFIG); sleep(1); assert(heard == 2 * tones);                                        /* nothing new */
    strcpy(vol_, "60"); tg_mod_changed(TG_CHANGED_CONFIG); usleep(600000); strcpy(on_, "0"); tg_mod_changed(TG_CHANGED_CONFIG);
    usleep(400000); int at = heard; assert(at < 3 * tones); sleep(1); assert(heard == at);                          /* off stops it */
    char now[128]; this_start(now, sizeof now); assert(strlen(now) > 30);
    assert(!first_time(now));                                           /* a UI reload stays silent */
    assert(first_time("another-power-on 812") && !first_time("another-power-on 812"));      /* the file survives; the next power-on plays */
    assert(first_time("another-power-on 2044"));                        /* mods stopped and started again */
    assert(buzzer_play(1, "TurnOn.wav", false, 0) == 0);
    char cmd[64]; snprintf(cmd, sizeof cmd, "rm -r %s", run); assert(!system(cmd)); puts("test passed"); return 0;
}
