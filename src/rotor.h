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
