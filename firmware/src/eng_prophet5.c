/* SPDX-License-Identifier: GPL-3.0-only */
/* Original Abrams Prophet-5 model; Melodee is a behavioural reference.
 * Filter envelope and oscillator B feed the Poly-Mod bus before the VCF. */
static const char *const P5_WAVE[] = {"SAW", "PULSE", "TRI", "SAW+PLS"};
static const char *const P5_MOD[] = {"A PITCH", "A PW", "FILTER"};
enum { PR5_GARAGE = 3, PR5_WAREHOUSE, PR5_REESE, PR5_DUB, PR5_EURO, PR5_CIRCUIT, PR5_ORBIT, PR5_GLASS };
static const preset_t P5_PRESETS[] = {
    {"DUAL BRASS", {0, 1,  0, 56, 63, 27, 24, 2}, {19, 77, 91, 62}, 31, TAG(PAD), PAT(5)},
    {"POLY BRASS", {3, 2, -5, 45, 79, 33, 46, 1}, {4, 67, 78, 46}, 19, TAG(KEYS), PAT(6)},
    {"HARD LEAD",  {0, 0,  7, 45, 84, 42, 68, 0}, {0, 72, 96, 35}, 10, 1 | TAG(LEAD), PAT(4)},
    [PR5_GARAGE]    = {"PIANO STAB",   {2, 0, 12, 23,  83, 20, 24, 2}, { 0, 63, 10, 46}, 36, TAG(KEYS),  FX(0, 10, 10, 25), PAT(6)},
    [PR5_WAREHOUSE] = {"WAREHS STAB",  {0, 3,  7, 63,  66, 57, 38, 2}, { 0, 58,  6, 40}, 45, TAG(KEYS),  FX(9,  0, 18, 24), PAT(6)},
    [PR5_REESE]     = {"REESE BASS",   {0, 0,  0, 62,  65, 31, 12, 1}, { 1, 68,104, 45}, 16, 1|TAG(BASS),FX(17, 0,  0,  0), PAT(2)},
    [PR5_DUB]       = {"DUB POLY",     {1, 2,-12, 25,  42, 53, 34, 2}, { 3, 65, 14, 57}, 34, TAG(KEYS),  FX(0, 14, 67, 49), PAT(6)},
    [PR5_EURO]      = {"EURO LEAD",    {3, 0, 12, 36, 104, 19, 16, 1}, { 0, 71,110, 58}, 22, TAG(LEAD),  FX(6, 20, 26, 30), PAT(4)},
    [PR5_CIRCUIT]   = {"CIRCUIT ARP",  {1, 2, 12, 19,  86, 49, 35, 1}, { 0, 54, 14, 43}, 27, TAG(PLUCK), FX(0,  0, 31, 18), PAT(4)},
    [PR5_ORBIT]     = {"ORBIT PAD",    {2, 0,  7, 29,  58, 39, 24, 2}, {53, 90, 97, 91}, 20, TAG(PAD),   FX(0, 29, 19, 50), PAT(5)},
    [PR5_GLASS]     = {"GLASS PLUCK",  {2, 2, 19, 18,  97, 12, 71, 0}, { 0, 65,  4, 57},  8, TAG(PLUCK), FX(0, 12, 24, 39), PAT(4)},
};

static void p5_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[1] = v->ph[0] + 0x55555555u;
}

static inline int32_t p5_osc(uint32_t wave, uint32_t phase, uint32_t inc, uint32_t pw)
{
    if (wave == 2u) return osc_tri(phase);
    if (wave == 1u) return osc_pulse(phase, inc, pw);
    if (wave == 3u) return (osc_saw(phase, inc) + osc_pulse(phase, inc, pw)) >> 1;
    return osc_saw(phase, inc);
}

static void p5_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t i, aa = v->ph[0], bb = v->ph[1], ia = m->inc;
    int32_t var = (int32_t)(v->age % 7u) - 3;
    uint32_t ib = cents_inc(m->pitch16 + p[P_E2] * 16, 7 + var, m->fine);
    uint32_t wa = (uint32_t)p[P_E0], wb = (uint32_t)p[P_E1];
    int32_t s0 = v->s[0], s1 = v->s[1], s2 = v->s[2], s3 = v->s[3];
    int32_t mod = p[P_E6], dest = p[P_E7], mix = p[P_E3] * 258;
    int32_t basecut = (p[P_E4] << 8) + m->cutoff + ((m->pitch16 - 960) * 5);
    int32_t cut = basecut + (dest == 2 ? ((osc_tri(bb) + (m->envq15 >> 1)) * mod) >> 8 : 0);
    tsvf_t f1, f2;
    tsvf_coef_k(&f1, cut, 5600);
    tsvf_coef_k(&f2, cut, 6400 - p[P_E5] * 45);
    for (i = 0; i < n; i++) {
        int32_t b = p5_osc(wb, bb, ib, 0x80000000u);
        int32_t bus = ((b + (m->envq15 >> 1)) * mod) >> 8;
        uint32_t step = ia;
        uint32_t pw = 0x80000000u;
        int32_t a, x;
        if (dest == 0) step += (uint32_t)((int32_t)(ia >> 15) * bus);
        if (dest == 1) pw += (uint32_t)(bus * 49152);
        a = p5_osc(wa, aa, step, pw);
        x = mulq15(a, 32767 - mix) + mulq15(b, mix);
        x = tsvf_lp(&f1, x * 3 >> 2, &s0, &s1);
        x = soft_knee(tsvf_lp(&f2, x, &s2, &s3), 14336);
        out[i] += voice_amp(x, m, i);
        aa += step; bb += ib;
    }
    v->ph[0] = aa; v->ph[1] = bb;
    v->s[0] = s0; v->s[1] = s1; v->s[2] = s2; v->s[3] = s3;
}

static const engine_t ENG_PROPHET5 = {
    .name = "PR5", .page_title = {"OSC", "POLY MOD"},
    .edit = {{"OSC A", F_ENUM, 0, 3, 0, P5_WAVE, 0}, {"OSC B", F_ENUM, 0, 3, 1, P5_WAVE, 0},
             {"B TUNE", F_SEMI, -24, 24, 0, 0, 0}, {"MIX", F_PCT, 0, 127, 56, 0, 0},
             {"CUT", F_CUTOFF, 0, 127, 63, 0, 0}, {"RES", F_PCT, 0, 127, 27, 0, 0},
             {"PM AMT", F_PCT, 0, 127, 24, 0, 0}, {"PM DEST", F_ENUM, 0, 2, 2, P5_MOD, 0}},
    .knob = {P_E4, P_E5, P_E3, P_E6}, .presets = P5_PRESETS, .npresets = NELEM(P5_PRESETS),
    .poly = 5, .keep = 0x0f, .note_on = p5_note_on, .render = p5_render,
};
