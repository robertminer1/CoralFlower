/* SPDX-License-Identifier: GPL-3.0-only */
#include "cf_performance.h"

int cf_perf_decode(uint8_t status, uint8_t d1, uint8_t d2, cf_perf_cmd_t *out)
{
    uint8_t ch = status & 15u, op = status & 0xf0u;
    if (!out) return 0;
    out->type = CFP_CMD_NONE;
    out->value = out->velocity = 0;
    if (op == 0x90u && d2 && ch == 1u && d1 >= 36u && d1 <= 43u) {
        out->type = d1 == 43u ? CFP_CMD_HOLD : CFP_CMD_DEGREE;
        out->value = d1 - 36u;
        out->velocity = d2;
    } else if (op == 0x90u && d2 && ch == 2u && d1 >= 44u && d1 <= 51u) {
        out->type = d1 == 51u ? CFP_CMD_INVERT : CFP_CMD_QUALITY;
        out->value = d1 == 51u ? 0u : d1 - 43u;
        out->velocity = d2;
    } else if (op == 0xb0u && ch == 1u && d1 == 21u && d2 == 0u) {
        out->type = CFP_CMD_QUALITY;
        out->value = CFP_QUALITY_DIATONIC;
    } else if (op == 0xb0u && ch == 1u && d1 == 20u) {
        out->type = CFP_CMD_TENSION;
        out->value = (uint8_t)(d2 / 43u); /* 0..2, 127 remains 2 */
        if (out->value > 2u) out->value = 2u;
    }
    return out->type != CFP_CMD_NONE;
}

void cf_perf_init(cf_perf_t *s, uint8_t tonic, uint8_t scale)
{
    if (!s) return;
    s->tonic = tonic % 12u;
    s->scale = scale < CF_NSCALES ? scale : CF_SC_MAJOR;
    s->degree = 0;
    s->selected = 0;
    s->hold = 0;
    s->quality = CFP_QUALITY_DIATONIC;
    s->inversion = 0;
    s->tension = 0;
    s->velocity = 100;
    s->serial = 0;
}

int cf_perf_apply(cf_perf_t *s, cf_perf_cmd_t c)
{
    int change = 0;
    if (!s) return 0;
    switch (c.type) {
    case CFP_CMD_DEGREE:
        if (c.value >= 7u) return 0;
        change = !s->selected || s->degree != c.value || s->velocity != c.velocity;
        s->selected = 1;
        s->degree = c.value;
        s->velocity = c.velocity ? c.velocity : 100;
        break;
    case CFP_CMD_HOLD:
        s->hold = (uint8_t)!s->hold;
        change = 1;
        break;
    case CFP_CMD_QUALITY:
        if (c.value >= CFP_QUALITY_COUNT) return 0;
        change = s->quality != c.value;
        s->quality = c.value;
        break;
    case CFP_CMD_INVERT:
        s->inversion = (uint8_t)((s->inversion + 1u) & 3u);
        change = 1;
        break;
    case CFP_CMD_TENSION:
        if (c.value > 2u) return 0;
        change = s->tension != c.value;
        s->tension = c.value;
        break;
    default: return 0;
    }
    if (change) s->serial++;
    return change;
}

int cf_perf_notes(const cf_perf_t *s, uint8_t notes[12])
{
    int nscale, degree, root, root_pc, inversion;
    uint32_t mask;
    cf_form_t form = {CF_T_NONE, 0, 0, 0};
    if (!s || !notes || !s->selected || s->scale >= CF_NSCALES) return 0;
    nscale = cf_scale_size(s->scale);
    if (nscale <= 0) return 0;
    degree = s->degree % nscale;
    root = 48 + (int)s->tonic + cf_scale_step(s->scale, degree);
    root_pc = root % 12;
    if (s->quality == CFP_QUALITY_DIATONIC) {
        mask = cf_diatonic_mask(s->scale, s->tonic, root_pc, s->tension == 0u ? 3 : s->tension == 1u ? 4 : 5);
    } else {
        switch (s->quality) {
        case CFP_QUALITY_SUS2: form.type = CF_T_SUS2; break;
        case CFP_QUALITY_SUS4: form.type = CF_T_SUS4; break;
        case CFP_QUALITY_MINOR7: form.type = CF_T_MIN; form.add = CF_A_b7; break;
        case CFP_QUALITY_MAJOR7: form.type = CF_T_MAJ; form.add = CF_A_7; break;
        case CFP_QUALITY_DOM7: form.type = CF_T_MAJ; form.add = CF_A_b7; break;
        case CFP_QUALITY_ADD9: form.type = CF_T_MAJ; form.add = CF_A_9; break;
        case CFP_QUALITY_DIM: form.type = CF_T_DIM; break;
        default: return 0;
        }
        mask = cf_form_mask(&form);
    }
    inversion = s->inversion;
    return cf_voice(root, mask, inversion, notes);
}
