/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "cf_performance.h"

static void dispatch(cf_perf_t *s, unsigned st, unsigned a, unsigned b)
{
    cf_perf_cmd_t cmd;
    assert(cf_perf_decode(st, a, b, &cmd));
    (void)cf_perf_apply(s, cmd);
}

int main(void)
{
    cf_perf_t s;
    cf_perf_cmd_t c;
    uint8_t notes[12];
    int n;
    cf_perf_init(&s, 0, CF_SC_MAJOR);
    assert(!cf_perf_notes(&s, notes));
    assert(!cf_perf_decode(0x90, 36, 100, &c)); /* regular keyboard unaffected */
    assert(!cf_perf_decode(0x91, 36, 0, &c));   /* note-on 0 treated as note-off */
    assert(!cf_perf_decode(0x81, 36, 45, &c));
    assert(!cf_perf_decode(0x92, 52, 100, &c));
    dispatch(&s, 0x91, 36, 93);
    assert(s.velocity == 93 && s.degree == 0 && s.selected);
    n = cf_perf_notes(&s, notes);
    assert(n == 3 && notes[0] == 48 && notes[1] == 52 && notes[2] == 55); /* C major */
    dispatch(&s, 0x91, 41, 100); /* vi -> A minor */
    n = cf_perf_notes(&s, notes);
    assert(n == 3 && notes[0] == 57 && notes[1] == 60 && notes[2] == 64);
    dispatch(&s, 0x92, 47, 100); /* major7 override */
    n = cf_perf_notes(&s, notes);
    assert(n == 4 && notes[0] == 57 && notes[1] == 61 && notes[2] == 64 && notes[3] == 68);
    dispatch(&s, 0x92, 51, 100); /* invert */
    n = cf_perf_notes(&s, notes);
    assert(n == 4 && notes[0] == 61 && notes[3] == 69);
    dispatch(&s, 0x91, 43, 100);
    assert(s.hold == 1);
    dispatch(&s, 0xb1, 20, 127);
    assert(s.tension == 2);
    dispatch(&s, 0xb1, 21, 0);
    assert(s.quality == CFP_QUALITY_DIATONIC);
    cf_perf_init(&s, 11, CF_SC_MAJ_PENT);
    dispatch(&s, 0x91, 42, 100); /* degree 7 on five-note scale wraps safely */
    n = cf_perf_notes(&s, notes);
    assert(n > 0);
    puts("cf_performance_test: OK");
    return 0;
}
