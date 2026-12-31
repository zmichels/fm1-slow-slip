#pragma once
#include <stdint.h>

/* Single-owner, allocation-free synth. All calls after init run on the audio side.
 * 44.1 kHz, interleaved signed 24-bit samples in int32_t. */
void synth_init(void);
void synth_reset(void);  /* clear voices and effects, retaining controls */
enum { SLIP, KNOCK, BLOOM, GRIND, GLASS, CHIP, SOUND_COUNT };
void synth_sound(int sound);
void synth_step(unsigned sixteenth, float comp);
void synth_hat(float strength, float air);
void synth_params(int grain, int domain, int whole, int warmth, int decay,
                  int echo, int space, int bpm); /* percentages, 40..180 BPM */
void synth_strike(int layer, int midi, float energy, float pan); /* layer 0/1, 0..1, -1..1 */
void synth_pad(const int notes[4], const float amplitudes[4]); /* set aggregate targets */
void synth_render(int32_t *lr, unsigned n, unsigned master_q12);
