/* The melody: a rotor spooling up. Short blade beats that come faster and higher until they run together, then
 * "head speed reached". For the goggles' piezo: one tone at a time, loudest near 2.7 kHz, faint below 1.5 kHz.
 * Header-only so that the test on the PC can drive it. SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef ROTOR_H
#define ROTOR_H
#include <math.h>

typedef struct { int hz, duty, ms; } note;     /* duty in percent, 0 = rest */
#define ROTOR_BEATS 42
#define ROTOR_MAX (2 * ROTOR_BEATS + 4)
#define VOLUME_MIN 10
#define VOLUME_MAX 200

static inline int rotor_notes(note *n) {
    int c = 0;
    for (int i = 0; i < ROTOR_BEATS; i++) {
        double t = i / (ROTOR_BEATS - 1.0);
        int rest = (int)lround(150 * pow(1 - t, 2.2));
        n[c++] = (note){ (int)lround(1600 * pow(3300 / 1600., pow(t, 1.3))), (int)lround(7 + 5 * t), 20 };
        if (rest >= 8) n[c++] = (note){ 0, 0, rest };
    }
    n[c++] = (note){ 0, 0, 90 };
    n[c++] = (note){ 2637, 10, 70 };
    n[c++] = (note){ 3520, 10, 170 };
    return c;
}

/* The switch-off melodies. Short: DJI's own one lasts 0.45 s, and the power goes soon after it. */
#define OFF_MAX (2 * 16)
static inline int off_notes(int soft, note *n) {
    int c = 0;
    if (soft) { n[c++] = (note){ 2349, 7, 45 }; n[c++] = (note){ 0, 0, 40 }; n[c++] = (note){ 1760, 7, 70 }; return c; }
    for (int i = 0; i < 16; i++) {                  /* the rotor runs out: blade beats, lower and slower */
        double t = i / 15.0;
        int rest = (int)lround(90 * pow(t, 1.8));
        n[c++] = (note){ (int)lround(3100 * pow(1500 / 3100., t)), (int)lround(11 - 4 * t), 20 };
        if (rest >= 8 && i < 15) n[c++] = (note){ 0, 0, rest };
    }
    return c;
}

/* DJI's own two melodies (B_BOOT and B_SHUT_DOWN in /system/etc/audio/buzzer.json): 2637, 3136, 3951 Hz, 150 ms each,
 * and the same backwards. No other pattern of DJI's has a note of 150 ms, so the notes themselves give them away. */
enum { DJI_OTHER, DJI_BOOT, DJI_SHUTDOWN };
typedef struct { int kind, next; long long until; } dji_seq;
/* What a note of DJI's player belongs to; *first: its melody starts here. */
static inline int dji_note(dji_seq *s, int hz, int ms, long long now, int *first) {
    static const int boot[3] = { 2637, 3136, 3951 };
    *first = 0;
    if (ms != 150) { s->kind = DJI_OTHER; return DJI_OTHER; }
    if (s->kind && s->next < 3 && now < s->until && hz == boot[s->kind == DJI_BOOT ? s->next : 2 - s->next]) { s->next++; return s->kind; }
    s->kind = hz == boot[0] ? DJI_BOOT : hz == boot[2] ? DJI_SHUTDOWN : DJI_OTHER;
    s->next = 1; *first = s->kind != DJI_OTHER;
    return s->kind;
}

/* The duty that sounds `volume` % as loud: a piezo follows sin(pi * duty), loudest at 50 %.
 * From tinkerglass's Sounds mod (snd_duty). */
static inline int rotor_duty(int duty, int volume) {
    if (duty <= 0) return 0;
    volume = volume < VOLUME_MIN ? VOLUME_MIN : volume > VOLUME_MAX ? VOLUME_MAX : volume;
    double a = sin(M_PI * duty / 100) * volume / 100;
    int d = a >= 1 ? 50 : (int)lround(asin(a) / M_PI * 100);
    return d < 1 ? 1 : d > 50 ? 50 : d;
}
#endif
