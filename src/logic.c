#include "logic.h"
#include <math.h>

int normalize_command(int input) {
    switch (input) {
        case 'S': return 's';
        case 'L': return 'l';
        case 'R': return 'r';
        default: return input;
    }
}

float note_hz(unsigned note) {
    return note <= 127 ? 440.0f * exp2f(((float)note - 69.0f) / 12.0f) : NAN;
}
float cents_error(float measured, float target) {
    if (!isfinite(measured) || !isfinite(target) || measured <= 0 || target <= 0) return NAN;
    return 1200.0f * log2f(measured / target);
}
Pitch estimate_pitch(const uint16_t *samples, size_t count, float rate) {
    Pitch result = {0};
    if (!samples || count < 1024 || count > 4096 || !isfinite(rate) || rate < 2000 || rate > 48000) return result;
    float mean = 0, energy = 0;
    for (size_t index = 0; index < count; ++index) {
        if (samples[index] < 8 || samples[index] > 4087) return result;
        mean += samples[index];
    }
    mean /= (float)count;
    for (size_t index = 0; index < count; ++index) {
        float value = samples[index] - mean;
        energy += value * value;
    }
    // TODO: Validate amplitude/confidence thresholds with conditioned piezo recordings.
    if (energy / count < 100.0f) return result;
    unsigned first = (unsigned)(rate / 400.0f), last = (unsigned)(rate / 65.0f);
    if (last + 2 >= count / 2) return result;
    float correlations[740] = {0};
    if (last + 1 >= 740) return result;
    for (unsigned lag = first - 1; lag <= last + 1; ++lag) {
        float cross = 0, left = 0, right = 0;
        for (size_t index = 0; index + lag < count; ++index) {
            float before = samples[index] - mean, after = samples[index + lag] - mean;
            cross += before * after;
            left += before * before;
            right += after * after;
        }
        correlations[lag] = cross / sqrtf(left * right + 1.0f);
    }
    // A dominant harmonic can create an early peak before the true period.
    // Compare interpolated peak heights so integer-lag rounding does not decide
    // between a period and its multiples. Prefer the earliest near-best peak
    // to keep a pure tone from being reported at a lower octave.
    float best_peak = 0;
    for (unsigned lag = first; lag <= last; ++lag) {
        float peak = correlations[lag];
        if (peak < 0.85f || peak <= correlations[lag - 1] || peak < correlations[lag + 1]) continue;
        float denominator = correlations[lag - 1] - 2 * peak + correlations[lag + 1];
        float offset = denominator != 0 ? 0.5f * (correlations[lag - 1] - correlations[lag + 1]) / denominator : 0;
        float height = peak - 0.25f * (correlations[lag - 1] - correlations[lag + 1]) * offset;
        if (height > best_peak) best_peak = height;
    }
    for (unsigned lag = first; lag <= last; ++lag) {
        float peak = correlations[lag];
        if (peak < 0.85f || peak <= correlations[lag - 1] || peak < correlations[lag + 1]) continue;
        float denominator = correlations[lag - 1] - 2 * peak + correlations[lag + 1];
        float offset = denominator != 0 ? 0.5f * (correlations[lag - 1] - correlations[lag + 1]) / denominator : 0;
        float height = peak - 0.25f * (correlations[lag - 1] - correlations[lag + 1]) * offset;
        // TODO: Validate this peak-height margin against real piezo recordings.
        if (height < best_peak - 0.005f) continue;
        result = (Pitch){rate / (lag + offset), peak, true};
        return result;
    }
    return result;
}
Movement controller_step(Controller *state, Pitch pitch, float target, bool armed, bool abort) {
    float error = cents_error(pitch.hz, target);
    if (abort) state->fault = true;
    if (!armed || state->fault) return STOP;
    if (!pitch.valid || !isfinite(pitch.confidence) || pitch.confidence < 0.85f || !isfinite(error) || fabsf(error) > 200) {
        state->fault = true;
        return STOP;
    }
    if (fabsf(error) <= 5) return STOP;
    if (state->steps >= 20) { state->fault = true; return STOP; }
    ++state->steps;
    return error < 0 ? TIGHTEN : LOOSEN;
}
