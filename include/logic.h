#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct { float hz; float confidence; bool valid; } Pitch;
typedef enum { STOP, TIGHTEN, LOOSEN } Movement;
typedef struct { unsigned steps; bool fault; } Controller;
float note_hz(unsigned note);
int normalize_command(int input);
float cents_error(float measured, float target);
Pitch estimate_pitch(const uint16_t *samples, size_t count, float rate);
// One decision per fresh, stationary capture. Caller must stop after each burst.
Movement controller_step(Controller *state, Pitch pitch, float target, bool armed, bool abort);
// Format 0, one PPQN track, exactly six note-on events in low-to-high string order.
bool midi_targets(const uint8_t *data, size_t length, uint8_t notes[6]);
