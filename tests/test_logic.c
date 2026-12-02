#include "logic.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } } while (0)
static uint16_t samples[2048];
static void tone_amplitudes(float hz, float fundamental, float harmonic) {
    for (unsigned index = 0; index < 2048; ++index) {
        float angle = 6.283185307f * hz * index / 8000;
        samples[index] = (uint16_t)(2048 + fundamental * sinf(angle) + harmonic * sinf(2 * angle));
    }
}
static void tone(float hz, float harmonic) {
    tone_amplitudes(hz, 400, harmonic);
}
int main(void) {
    CHECK(normalize_command('S') == 's' && normalize_command('s') == 's');
    CHECK(normalize_command('L') == 'l' && normalize_command('l') == 'l');
    CHECK(normalize_command('R') == 'r' && normalize_command('r') == 'r');
    CHECK(normalize_command('!') == '!' && normalize_command('6') == '6');
    CHECK(normalize_command(-1) == -1 && normalize_command('x') == 'x');
    CHECK(fabsf(note_hz(69) - 440) < 0.001f);
    CHECK(isnan(note_hz(128)) && isnan(cents_error(0, 440)));
    CHECK(fabsf(cents_error(880, 440) - 1200) < 0.01f);
    const unsigned notes[] = {40,45,50,55,59,64};
    for (unsigned index = 0; index < 6; ++index) {
        float frequency = note_hz(notes[index]);
        tone(frequency, 500);
        Pitch pitch = estimate_pitch(samples, 2048, 8000);
        CHECK(pitch.valid && fabsf(cents_error(pitch.hz, frequency)) < 5);
        tone_amplitudes(frequency, 100, 1000);
        pitch = estimate_pitch(samples, 2048, 8000);
        CHECK(pitch.valid && fabsf(cents_error(pitch.hz, frequency)) < 5);
    }
    // Regression: 110 Hz must survive a ten-times-stronger 220 Hz harmonic.
    tone_amplitudes(110, 100, 1000);
    Pitch harmonic_pitch = estimate_pitch(samples, 2048, 8000);
    CHECK(harmonic_pitch.valid && fabsf(cents_error(harmonic_pitch.hz, 110)) < 5);
    tone(220, 0);
    Pitch pure_pitch = estimate_pitch(samples, 2048, 8000);
    CHECK(pure_pitch.valid && fabsf(cents_error(pure_pitch.hz, 220)) < 5);
    for (unsigned index = 0; index < 2048; ++index) samples[index] = 2048;
    CHECK(!estimate_pitch(samples, 2048, 8000).valid);
    tone(110, 0); samples[100] = 4095;
    CHECK(!estimate_pitch(samples, 2048, 8000).valid);
    CHECK(!estimate_pitch(NULL, 2048, 8000).valid);
    unsigned noise = 1;
    for (unsigned index = 0; index < 2048; ++index) { noise = noise * 1664525u + 1013904223u; samples[index] = 1500 + (noise >> 22); }
    CHECK(!estimate_pitch(samples, 2048, 8000).valid);
    Controller state = {0};
    Pitch flat = {108, 0.99f, true}, sharp = {112, 0.99f, true};
    CHECK(controller_step(&state, flat, 110, false, false) == STOP);
    CHECK(controller_step(&state, flat, 110, true, false) == TIGHTEN);
    CHECK(controller_step(&state, sharp, 110, true, false) == LOOSEN);
    CHECK(controller_step(&state, (Pitch){110,1,true},110,true,false) == STOP);
    for (unsigned index = 2; index < 20; ++index) CHECK(controller_step(&state, flat, 110, true, false) == TIGHTEN);
    CHECK(controller_step(&state, flat, 110, true, false) == STOP && state.fault);
    state = (Controller){0};
    CHECK(controller_step(&state, (Pitch){0}, 110, true, false) == STOP && state.fault);
    state = (Controller){0};
    CHECK(controller_step(&state, flat, 110, true, true) == STOP && state.fault);
    uint8_t midi[] = {'M','T','h','d',0,0,0,6,0,0,0,1,0,96,'M','T','r','k',0,0,0,23,
        0,0x90,40,64,0,45,64,0,50,64,0,55,64,0,59,64,0,64,64,0,255,47,0};
    uint8_t targets[6] = {0};
    CHECK(midi_targets(midi, sizeof midi, targets));
    for (unsigned index = 0; index < 6; ++index) CHECK(targets[index] == notes[index]);
    for (size_t length = 0; length < sizeof midi; ++length) CHECK(!midi_targets(midi, length, targets));
    midi[24] = 0x80;
    CHECK(!midi_targets(midi, sizeof midi, targets));
    midi[24] = 0x90; midi[9] = 1;
    CHECK(!midi_targets(midi, sizeof midi, targets));
    puts("All logic tests passed (no hardware exercised).");
    return 0;
}
