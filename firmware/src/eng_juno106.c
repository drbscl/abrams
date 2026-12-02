/* SPDX-License-Identifier: GPL-3.0-only */
/* Original Abrams DCO voice. FM-106 and Ultramaster KR-106 are behavioural references. */
static const char *const JUNO_DCO[] = {"SAW", "PULSE", "BOTH"};
static const char *const JUNO_HPF[] = {"BASS", "FLAT", "LOW", "HIGH"};
static const char *const JUNO_CHOR[] = {"OFF", "I", "II", "I+II"};
enum { J106_GARAGE = 3, J106_SUB, J106_RAVE, J106_DETROIT, J106_EURO, J106_DUB, J106_HOOVER, J106_SHIMMER, J106_GLASS, J106_RUBBER };
static const preset_t JUNO_PRESETS[] = {
    {"DCO STRINGS", {2, 47, 33, 1, 70, 23, 37, 1}, {48, 91, 110, 84}, 17, TAG(PAD), PAT(5)},
    {"PWM KEYS",    {1, 63,  8, 2, 89, 19, 29, 2}, {3, 83, 60, 59}, 22, TAG(KEYS), PAT(6)},
    {"SUB BRASS",   {0,  0, 64, 0, 54, 37, 12, 0}, {15, 75, 82, 36}, 36, TAG(BASS), PAT(2)},
    [J106_GARAGE]  = {"GARAGE STAB", {2,  74,  8, 2,  81, 26, 12, 2}, { 0, 62, 12, 48}, 28, TAG(KEYS),  FX(0, 0,  9, 24), PAT(6)},
    [J106_SUB]     = {"UKG SUB",     {1,  14, 95, 0,  48,  6,  0, 0}, { 1, 65, 91, 38}, 12, 1|TAG(BASS),FX(0, 0,  0,  0), PAT(2)},
    [J106_RAVE]    = {"RAVE ORGAN",  {1,  12, 42, 1, 112,  8,  0, 1}, { 0, 52,120, 25},  0, TAG(KEYS),  FX(0, 0,  0, 13), PAT(6)},
    [J106_DETROIT] = {"MOTOR STR",   {2,  70, 24, 2,  64, 31, 25, 2}, {45, 88,100, 84}, 21, TAG(PAD),   FX(0, 0, 13, 46), PAT(5)},
    [J106_EURO]    = {"EURO SAW",    {0,   0, 36, 1, 103, 16,  6, 2}, { 1, 69,106, 57}, 18, TAG(LEAD),  FX(2, 0, 21, 29), PAT(4)},
    [J106_DUB]     = {"DUB CHORD",   {2,  36, 16, 2,  49, 52, 13, 1}, { 1, 62, 10, 52}, 42, TAG(KEYS),  FX(0, 0, 64, 46), PAT(6)},
    [J106_HOOVER]  = {"RAVE HOOVER", {2, 112, 74, 1,  96, 33, 44, 3}, { 4, 70,117, 56}, 23, 1|TAG(LEAD),FX(18,0, 13, 24), PAT(4)},
    [J106_SHIMMER] = {"CHORUS PAD",  {1,  95,  0, 3, 101, 14, 18, 2}, {61, 98,108, 94}, 11, TAG(PAD),   FX(0, 0, 21, 52), PAT(5)},
    [J106_GLASS]   = {"GLASS LEAD",  {2,  48, 10, 1,  79, 19,  7, 0}, { 5, 77,108, 60}, 13, TAG(LEAD),  FX(0, 67,11, 19), PAT(6)},
    [J106_RUBBER]  = {"RUBBER BASS", {1,  38, 38, 0,  34, 38,  0, 0}, { 0, 62,  0, 31}, 34, 1|TAG(BASS),FX(0, 0,  0,  0), PAT(2),
                       .juno_flags = J106_GATE | J106_MANUAL_PWM},
};

static void juno_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[1] = v->ph[0] >> 1;
}

static void juno_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    static const int32_t HPF[] = {38, 0, 1084, 3330};
    int32_t a = v->s[0], b = v->s[1], c = v->s[2], d = v->s[3], hp = v->s[4];
    uint32_t i, phase = v->ph[0], subphase = v->ph[1], inc = m->inc;
    int32_t wave = p[P_E0], base = p[P_E1], sub = p[P_E2] * 135;
    int32_t lfo = mulq15(t->lfo_val, t->lfo_fade), hpcoef = HPF[p[P_E3]];
    int32_t cut = (p[P_E4] << 8) + m->cutoff + (lfo * p[P_E6] >> 8) + (m->pitch16 - 960) * 3;
    int32_t pwm = (lfo * base) >> 17;
    if (p[P_J106_PWM] != 127)
        pwm = pwm * p[P_J106_PWM] / 127;
    int32_t pulse = clamp(50 + base / 4 + pwm, 19, 107);
    uint32_t pw = (uint32_t)pulse << 25;
    tsvf_t f1, f2;
    tsvf_coef_k(&f1, cut, 6100);
    tsvf_coef_k(&f2, cut, 6200 - p[P_E5] * 42);
    for (i = 0; i < n; i++) {
        int32_t x = mulq15(osc_pulse(subphase, inc >> 1, 0x80000000u), sub);
        if (wave != 1) x += (osc_saw(phase, inc) * 3) >> 3;
        if (wave != 0) x += osc_pulse(phase, inc, pw) >> 2;
        x = tsvf_lp(&f1, x, &a, &b);
        x = soft_knee(tsvf_lp(&f2, x, &c, &d), 12500);
        hp += mulq15(hpcoef, x - hp);
        x += p[P_E3] == 0 ? hp >> 2 : -hp;
        out[i] += voice_amp(x, m, i);
        phase += inc;
        subphase += inc >> 1;
    }
    v->ph[0] = phase;
    v->ph[1] = subphase;
    v->s[0] = a; v->s[1] = b; v->s[2] = c; v->s[3] = d; v->s[4] = hp;
}

#define JUNO_RING 256u
static struct { int16_t ring[JUNO_RING]; uint16_t pos, valid; uint32_t ph; } juno_chor[NPART];

/* Short modulated delay specific to a Juno track. Keep the mixer/track sends independent. */
static void juno_chorus(track_t *t, int32_t *out, uint32_t n, uint32_t active)
{
    uint32_t ti = (uint32_t)(t - trk), mode = (uint32_t)t->p[P_E7], i, pos, valid, phase;
    int16_t *ring = juno_chor[ti].ring;
    static const uint32_t RATE[] = {0, 49602, 84000, 949590};
    static const int32_t DEPTH[] = {0, 61 * 256, 54 * 256, 10 * 256};
    if (!mode || !active) {
        juno_chor[ti].valid = 0;
        return;
    }
    pos = juno_chor[ti].pos;
    valid = juno_chor[ti].valid;
    phase = juno_chor[ti].ph;
    for (i = 0; i < n; i++) {
        uint32_t delay = (uint32_t)(154 * 256 + mulq15(sine_i(phase), DEPTH[mode]));
        uint32_t r = pos - (delay >> 8);
        int32_t a = ring[r & (JUNO_RING - 1u)], b = ring[(r - 1u) & (JUNO_RING - 1u)];
        int32_t x = out[i];
        ring[pos++ & (JUNO_RING - 1u)] = (int16_t)clamp(x >> 2, -32768, 32767);
        if (valid > (delay >> 8) + 1u)
            out[i] = (x * 3 >> 2) + 2 * (a + (((b - a) * (int32_t)(delay & 255u)) >> 8));
        if (valid < JUNO_RING) valid++;
        phase += RATE[mode];
    }
    juno_chor[ti].pos = (uint16_t)pos;
    juno_chor[ti].valid = (uint16_t)valid;
    juno_chor[ti].ph = phase;
}

static const engine_t ENG_JUNO106 = {
    .name = "J106", .page_title = {"DCO", "VCF"},
    .edit = {{"DCO", F_ENUM, 0, 2, 0, JUNO_DCO, 0}, {"PWM", F_PCT, 0, 127, 47, 0, 0},
             {"SUB", F_PCT, 0, 127, 33, 0, 0}, {"HPF", F_ENUM, 0, 3, 1, JUNO_HPF, 0},
             {"CUT", F_CUTOFF, 0, 127, 70, 0, 0}, {"RES", F_PCT, 0, 127, 23, 0, 0},
             {"LFO VCF", F_PCT, 0, 127, 37, 0, 0}, {"CHORUS", F_ENUM, 0, 3, 1, JUNO_CHOR, 0}},
    .knob = {P_E4, P_E5, P_E1, P_E7}, .presets = JUNO_PRESETS, .npresets = NELEM(JUNO_PRESETS),
    .poly = 6, .keep = 0x1f, .note_on = juno_note_on, .render = juno_render,
};
