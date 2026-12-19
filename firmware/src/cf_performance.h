/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: controller-independent harmony selection for Performance Mode.
 * Pure, caller-owned state; no input queue, synth, clock or hardware dependencies. */
#ifndef CF_PERFORMANCE_H
#define CF_PERFORMANCE_H
#include <stdint.h>
#include "cf_theory.h"

enum {
    CFP_CMD_NONE = 0, CFP_CMD_DEGREE, CFP_CMD_HOLD, CFP_CMD_QUALITY,
    CFP_CMD_INVERT, CFP_CMD_TENSION
};
enum {
    CFP_QUALITY_DIATONIC = 0, CFP_QUALITY_SUS2, CFP_QUALITY_SUS4,
    CFP_QUALITY_MINOR7, CFP_QUALITY_MAJOR7, CFP_QUALITY_DOM7,
    CFP_QUALITY_ADD9, CFP_QUALITY_DIM, CFP_QUALITY_COUNT
};
typedef struct {
    uint8_t type;
    uint8_t value;
    uint8_t velocity;
} cf_perf_cmd_t;

typedef struct {
    uint8_t tonic;                /* 0..11 */
    uint8_t scale;                /* CF_SC_* */
    uint8_t degree;               /* 0..6 */
    uint8_t selected;             /* no chord selected at startup */
    uint8_t hold;                 /* toggle; reserved for later audible/latch behavior */
    uint8_t quality;              /* CFP_QUALITY_* */
    uint8_t inversion;            /* 0..3 */
    uint8_t tension;              /* 0..2: triad, seventh, ninth (diatonic only) */
    uint8_t velocity;             /* last degree pad velocity */
    uint32_t serial;              /* increments when an effective setting changes */
} cf_perf_t;

/* Return 1 only for an owned and recognized message. Status contains the full
 * MIDI channel nibble. Mapping: ch2 notes 36..43 = seven degrees and HOLD;
 * ch3 notes 44..51 = seven qualities and INVERT. ch2 CC20 = tension 0..2;
 * ch2 CC21 value 0 resets quality to diatonic.
 * Note-on velocity zero is note-off; note-offs never activate an action.
 * Channel 1 keyboard notes are deliberately left untouched. */
int cf_perf_decode(uint8_t status, uint8_t data1, uint8_t data2, cf_perf_cmd_t *out);
void cf_perf_init(cf_perf_t *s, uint8_t tonic, uint8_t scale);
int cf_perf_apply(cf_perf_t *s, cf_perf_cmd_t cmd);
/* Produces sorted MIDI pitches using CoralFlower's theory functions.
 * Returns 0 if nothing selected; at most 12 notes, output capacity 12. */
int cf_perf_notes(const cf_perf_t *s, uint8_t notes[12]);
#endif
