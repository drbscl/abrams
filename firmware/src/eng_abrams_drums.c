/* SPDX-License-Identifier: GPL-3.0-only */
/* Original fixed-point drum models. X0X/8W8/9W9 are behavioural references. */
#include "abrams_cymbals.h"

enum { AB_KICK, AB_SNARE, AB_CLAP, AB_CH, AB_OH, AB_TOM, AB_RIM, AB_BELL, AB_CRASH, AB_RIDE };

static uint32_t ab_drum_lane(uint32_t note)
{
    if (note == 49u || note == 57u) return AB_CRASH;
    if (note == 51u || note == 59u) return AB_RIDE;
    return drum_lane(note);
}

/* Nominal pitches at the centre settings; tom notes follow the GM tom sequence. */
static void ab_drum_on(track_t *t, voice_t *v)
{
    static const uint8_t NOTE[][10] = {{30, 53, 49, 92, 92, 42, 69, 72, 94, 94},
                                       {32, 56, 49, 92, 92, 44, 73, 74, 94, 94}};
    uint32_t lane = ab_drum_lane(v->note), i, is909 = t->engine == ENGI_TR909;
    int32_t tone = NOTE[is909][lane];
    if (lane == AB_TOM) tone += (int32_t)v->note - 45;
    v->ph[0] = v->ph[1] = v->ph[2] = 0;
    v->s[0] = 32767 * 256;                           /* amplitude, Q23 */
    v->s[1] = 32767 * 256;                           /* pitch and transient, Q23 */
    v->s[2] = (int32_t)(0x4cf2b141u ^ v->age);
    v->s[3] = v->s[4] = v->s[5] = 0;
    v->s[6] = (tone + t->dpit) * 16 + t->pfx_rpit;
    v->s[7] = 0;
    v->env_out = 32767;
    if (lane == AB_KICK) duck_hit = 1;
    if (lane == AB_CH || lane == AB_OH)
        for (i = 0; i < NVOICE; i++) {
            voice_t *hat = &t->v[i];
            if (hat != v && hat->active && (ab_drum_lane(hat->note) == AB_OH || ab_drum_lane(hat->note) == AB_CH))
                hat->s[7] = 1;                       /* fade over ~2 ms, regardless of decay setting */
        }
}

static int ab_drum_done(track_t *t, voice_t *v)
{
    (void)t;
    return v->s[0] < 512;
}

static void ab_drum_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const uint8_t LENGTH[10] = {57, 30, 41, 9, 81, 54, 11, 36, 100, 105};
    const int16_t *p = t->p;
    uint32_t lane = ab_drum_lane(v->note), is909 = t->engine == ENGI_TR909, i;
    int32_t amp = v->s[0], pitch = v->s[1], rng = v->s[2], z1 = v->s[3], z2 = v->s[4], elapsed = v->s[5];
    int32_t last = v->drum_last;
    uint32_t pa = v->ph[0], pb = v->ph[1], pc = v->ph[2];
    const int8_t *delta = t->ab_kit.delta[lane < NLANE ? lane : NLANE - 1u];
    int32_t cents = (p[P_E0] - 64) * 13 + delta[AB_TUNE] * 50;
    uint32_t inc = cents_inc(v->s[6] + t->pfx_pit, cents, 0);
    int32_t length = clamp(p[P_E1] + delta[AB_DECAY] * 4, 0, 127) + 20;
    int32_t coeff = v->s[7] ? 430 : 1 + 28500 / (LENGTH[lane] * length);
    int32_t tone = clamp(p[P_E2] + delta[AB_TONE] * 4, 0, 127);
    int32_t bw = 2500 + tone * 102, drive = p[P_E7], click = p[P_E3] * 174;
    uint32_t clap_rate = 256;
    if (lane == AB_CLAP && delta[AB_TUNE])
        clap_rate = (cents_inc(49 * 16, delta[AB_TUNE] * 50, 0) >> 8) * 256u / (pitch_inc(49 * 16) >> 8);
    int32_t metal_noise = clamp(p[P_E6] + delta[AB_TONE] * 4, 0, 127) * 90;
    int32_t gain = (v->vel * 180 + (v->vel >= 112 ? p[P_E5] * 78 : 0)) * p[P_E4] / 127;
    uint32_t lev = lane > AB_BELL ? AB_BELL : lane;
    gain = gain * p[P_LN0 + lev] / 127;
    const int8_t *pcm = 0;
    uint32_t pcm_n = 0, step = 0;
    if (is909) {
        if (lane == AB_CH || lane == AB_OH) { pcm = AB_CYM_HAT; pcm_n = NELEM(AB_CYM_HAT); }
        if (lane == AB_CRASH) { pcm = AB_CYM_CRASH; pcm_n = NELEM(AB_CYM_CRASH); }
        if (lane == AB_RIDE) { pcm = AB_CYM_RIDE; pcm_n = NELEM(AB_CYM_RIDE); }
        if (pcm) step = (inc >> 13) * 16384u / (pitch_inc(94 * 16) >> 13);
    }
    for (i = 0; i < n; i++) {
        int32_t x, a = amp >> 8, f = pitch >> 8;
        if (pcm) {
            uint32_t k = pa >> 16;
            if (k + 1u >= pcm_n) { amp = 0; break; }
            x = pcm[k] * 256 + ((pcm[k + 1u] - pcm[k]) * (int32_t)(pa & 65535u) >> 8);
            z1 += mulq15(bw, x - z1);
            x = z1 + mulq15(x - z1, tone * 258);
            pa += step;
        } else {
            int32_t white = (int32_t)(noise32(&rng) >> 16) - 32768;
            z1 += mulq15(bw, white - z1);
            z2 += mulq15(3300, z1 - z2);
            int32_t noise = z1 - z2;
            switch (lane) {
            case AB_KICK:
            case AB_TOM: {
                uint32_t sweep = (inc >> 13) * (uint32_t)f;
                x = osc_sine(pa);
                if (is909) x = softclip(x + (x >> 1));
                x = (x * 7 >> 3) + mulq15(mulq15(noise, f), click);
                pa += inc + (is909 ? sweep : sweep >> 2);
                break;
            }
            case AB_SNARE:
                x = osc_sine(pa) / 4 + osc_sine(pb) / 7;
                x = mulq15(x, f) + mulq15(noise, 13000 + p[P_E6] * 146);
                pa += inc; pb += inc + (inc >> 1) + (inc >> 3);
                break;
            case AB_CLAP: {
                int32_t age = (int32_t)((uint32_t)elapsed * clap_rate >> 8);
                int32_t burst = age < 990 ? 32767 - (age % 330) * 70 : 10500;
                x = mulq15(noise * 2, burst);
                break;
            }
            case AB_RIM:
                x = osc_sine(pa) / 4 + osc_sine(pb) / 4 + mulq15(noise, f >> 2);
                pa += inc; pb += 2u * inc + (inc >> 2);
                break;
            default: {
                int32_t metal = ((pa >> 31) ? 6300 : -6300) + ((pb >> 31) ? 4100 : -4100) +
                                ((pc >> 31) ? 5200 : -5200);
                x = metal + mulq15(white - z2, metal_noise);
                pa += inc; pb += inc + (inc >> 2) + (inc >> 3); pc += inc + (inc >> 1) - (inc >> 5);
                break;
            }
            }
        }
        if (drive) x = softclip((x * (128 + drive)) >> 7);
        x = mulq15(mulq15(x, a), gain);
        if ((t->pfx & PFX_ATK) && elapsed < 1536)
            x = (x * elapsed) / 1536;
        last = voice_amp(x, m, i);
        if (elapsed < 32)                           /* sub-ms onset and continuity when a ringing lane retriggers */
            last = (last * elapsed + v->drum_from * (32 - elapsed)) >> 5;
        out[i] += last;
        amp -= mulq15(amp >> 5, coeff) * 32 + 16;
        pitch -= mulq15(pitch >> 5, (lane == AB_KICK ? 68 : 136) - (p[P_E3] >> 2)) * 32 + 16;
        if (pitch < 0) pitch = 0;
        if (amp < 512) break;
        elapsed++;
    }
    v->s[0] = amp; v->s[1] = pitch; v->s[2] = rng; v->s[3] = z1; v->s[4] = z2; v->s[5] = elapsed;
    v->drum_last = (int16_t)last;
    v->ph[0] = pa; v->ph[1] = pb; v->ph[2] = pc;
}

static const preset_t AB808_PRESETS[] = {
    {"WARM", {64, 78, 58, 37, 105, 70, 57, 0}, {0, 100, 127, 100}, 0, TAG(DRUM), PAT(12)},
    {"DEEP", {58, 98, 57, 29, 107, 80, 48, 8}, {0, 100, 127, 100}, 0, TAG(DRUM), PAT(12)},
};
static const preset_t AB909_PRESETS[] = {
    {"CLUB", {64, 64, 86, 59, 113, 86, 83, 7}, {0, 100, 127, 100}, 0, TAG(DRUM), PAT(12)},
    {"HARD", {66, 55, 93, 88, 114, 92, 95, 30}, {0, 100, 127, 100}, 0, TAG(DRUM), PAT(12)},
};
#define AB_KIT_ENGINE(label, stock) { .name = label, .page_title = {"KIT", "MIX"}, \
    .edit = {{"TUNE", F_PCT, 0, 127, 64, 0, 0}, {"DECAY", F_PCT, 0, 127, 70, 0, 0}, \
             {"TONE", F_PCT, 0, 127, 64, 0, 0}, {"ATTACK", F_PCT, 0, 127, 50, 0, 0}, \
             {"LEVEL", F_PCT, 0, 127, 107, 0, 0}, {"ACCENT", F_PCT, 0, 127, 70, 0, 0}, \
             {"NOISE", F_PCT, 0, 127, 64, 0, 0}, {"DRIVE", F_PCT, 0, 127, 0, 0, 0}}, \
    .knob = {P_E0, P_E1, P_E2, P_E3}, .presets = stock, .npresets = NELEM(stock), \
    .oneshot = 1, .ownenv = 1, .note_on = ab_drum_on, .render = ab_drum_render, \
    .done = ab_drum_done, .keys = drum_keys }
static const engine_t ENG_TR808 = AB_KIT_ENGINE("DR-808", AB808_PRESETS);
static const engine_t ENG_TR909 = AB_KIT_ENGINE("DR-909", AB909_PRESETS);
#undef AB_KIT_ENGINE
