/* SPDX-License-Identifier: GPL-3.0-only */
/* Abrams BL-303 model. Original fixed-point implementation using Jiant DSP primitives.
 * Behavioural reference: Robin Schmidt's Open303, via X0X bass303.c. */

static const char *const TB303_WAVES[] = {"SAW", "SQR"};
enum { TB303_SQUELCH = 3 };
static const preset_t TB303_PRESETS[] = {
    {"ACID SAW",    {0, 53, 96, 100, 58, 96, 38, 0}, {0, 70, 114, 22}, 0, 1 | TAG(BASS), PAT(1)},
    {"HOLLOW ACID", {1, 43, 80,  84, 66, 79, 29, 0}, {0, 78, 111, 26}, 0, 1 | TAG(BASS), PAT(1)},
    {"LOW RUBBER",  {0, 30, 56,  88, 90, 52, 18, 8}, {0, 92, 120, 27}, 0, 1 | TAG(BASS), PAT(8)},
    [TB303_SQUELCH] = {"SQUELCH", {0, 44, 123, 86, 48, 127, 20, 0}, {0, 70, 114, 18}, 0, 1 | TAG(BASS), PAT(1)},
};

static void tb303_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->s[4] = 32767;                                    /* capacitor charged on a new gate, not on slide */
    v->s[7] = 32767;                                    /* leaky VCA: a slide keeps its current charge */
}

static inline int32_t tb303_pole(int32_t in, int32_t g, int32_t *s)
{
    int32_t dv = mulq15(in - *s, g), y = *s + dv;
    *s = y + dv;
    return y;
}

static void tb303_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t phase = v->ph[0], i;
    int32_t s0 = v->s[0], s1 = v->s[1], s2 = v->s[2], s3 = v->s[3];
    int32_t env = v->s[4], acc = v->s[5], dc = v->s[6], vca = v->s[7];
    int32_t accented = v->mvel >= 112, target = accented ? mulq15(env, p[P_E5] * 258) : 0;
    int32_t decay = p[P_E4], length = 12 + (decay * decay >> 4);
    int32_t cut, idx, tan, g, g2, g4, fb, norm;
    int32_t drive = 16384 + p[P_E6] * 125;
    uint32_t pw = 0x75000000u + (uint32_t)clamp(m->pitch16 * 32768, 0, 0x06000000);
    acc += (target - acc) / (target > acc ? 6 : 110);
    if (accented) length = (length >> 2) + 10;
    env -= (env + length - 1) / length;
    /* About 1.23 s to 1/e, independent of the gate and the filter decay knob.
     * Accent boosts the transient, not the steady-state drive into the mixer. */
    vca -= (vca + 1694) / 1695;
    int32_t gain = vca + (acc >> 2);
    cut = (p[P_E1] << 8) + m->cutoff + ((p[P_E3] * env) >> 7) + (acc >> 2) +
          (((v->note - 48) * p[P_E7]) >> 1);
    cut = clamp(cut, 0, 115 << 8);
    idx = cut >> 8;
    tan = SVF_G[idx] + (((SVF_G[idx + 1] - SVF_G[idx]) * (cut & 255)) >> 8);
    g = (tan << 15) / (4096 + tan);
    g2 = mulq15(g, g);
    g4 = mulq15(g2, g2);
    fb = p[P_E2] * 990;                                /* up to 3.84x feedback, Q15 */
    norm = (1 << 29) / (16384 + ((fb * g4) >> 16));
    for (i = 0; i < n; i++) {
        int32_t raw = p[P_E0] ? osc_pulse(phase, m->inc, pw) : osc_saw(phase, m->inc);
        int32_t sum = s3 + mulq15(g, s2 + mulq15(g, s1 + mulq15(g, s0)));
        int32_t y = mulq15(raw, drive) - ((fb * (mulq15(32768 - g, sum) >> 3)) >> 12);
        y = softclip((norm * (y >> 3)) >> 12);
        y = tb303_pole(y, g, &s0);
        y = tb303_pole(y, g, &s1);
        y = tb303_pole(y, g, &s2);
        y = tb303_pole(y, g, &s3);
        dc += ((y * 256) - dc) >> 9;
        y -= dc >> 8;
        out[i] += voice_amp(soft_knee(mulq15(y, gain) * 2, 16384), m, i);
        phase += m->inc;
    }
    v->ph[0] = phase;
    v->s[0] = s0; v->s[1] = s1; v->s[2] = s2; v->s[3] = s3;
    v->s[4] = env; v->s[5] = acc; v->s[6] = dc; v->s[7] = vca;
}

static const engine_t ENG_TB303 = {
    .name = "BL-303",
    .page_title = {"ACID", "SHAPE"},
    .edit = {
        {"WAVE", F_ENUM, 0, 1, 0, TB303_WAVES, 0},
        {"CUT", F_CUTOFF, 0, 127, 53, 0, 0},
        {"RES", F_PCT, 0, 127, 96, 0, 0},
        {"ENV MOD", F_PCT, 0, 127, 100, 0, 0},
        {"DECAY", F_PCT, 0, 127, 58, 0, 0},
        {"ACCENT", F_PCT, 0, 127, 96, 0, 0},
        {"DRIVE", F_PCT, 0, 127, 38, 0, 0},
        {"KEY TRK", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = TB303_PRESETS,
    .npresets = NELEM(TB303_PRESETS),
    .knob = {P_E1, P_E2, P_E3, P_E5},
    .poly = 1,
    .keep = 0x6f,
    .note_on = tb303_note_on,
    .render = tb303_render,
};
