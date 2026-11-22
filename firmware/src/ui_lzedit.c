/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (0.8.5) EDIT's lens panels (ui_lens.c), as the approved mock-up's; included by ui_graph.c. The canvas is the
 * lens's panel (240 x 140, x 4..236).
 *   SOUND   (EDIT 1 / EDIT 2 of a synth) the engine's being on the left (graph_being's, alive with the sound), the
 *           engine's page name over it and the sound's name under it; on the right the scope in a well and the eight
 *           E parameters as chips, the page's four lit. Abrams instruments have their own panels.
 *   FILTER  the response of TYPE at CUT with RES (LP HP BP COMB), CUT a line, DRIVE a row of cells
 *   VOICE   the track's voices one a row, each as full as its envelope now; VOICE and PRIO (VOICE 2: ALLOC); GLIDE's
 *           curve
 *   FOCUS   the parameter as a gauge, its value large, the MOD slot that moves it ("M1 -> +63%"); E1..E8 as tabs
 * The others (MORPH, RETRIG, ROTOR, the kit's, the operators') keep their panels. */
#define ED_CH 17                                        /* a chip's height (two lines of AF_X) */
/* a chip: the stripe, the label, the value (on: the page's) */
static void ed_chip(int32_t x, int32_t y, int32_t w, const param_desc_t *d, int16_t v, int on)
{
    char b[24];
    const char *u = "";
    uint16_t bg = on ? T_TINT : T_RAISE;
    cv_rect(x, y, w, ED_CH - 1, bg);
    cv_rect(x, y, 2, ED_CH - 1, on ? T_THEME : T_LINE);
    if (!d || !d->label || d->label[0] == '-')
        return;
    param_format(d, v, b, &u);
    str_cpy(b + str_len(b), u, 24 - str_len(b));
    cv_clip_text(x + 5, y - AF_X_CAP_Y + 1, &AF_X, d->label, on ? T_MID : T_DIM, bg, w - 6);
    cv_clip_text(x + 5, y - AF_X_CAP_Y + 9, &AF_X, b, on ? T_TEXT : T_DIM, bg, w - 6);
}
static void ed_cap(int32_t x, int32_t y, const char *s, uint16_t c)   /* a caption, its capitals from y */
{
    cv_text(x, y - AF_X_CAP_Y, &AF_X, s, c);
}
/* Original panel graphics. The hardware references are visual only; no
 * artwork is embedded. Colours stay neutral in GREY and MONO. */
#define ED_RGB(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | ((b) >> 3)))
static uint16_t panel_ink(uint16_t c)
{
    return ux.mono || settings.palette == UI_BW_INDEX ? ux_gray(ux_luma(c) >> 3) : c;
}

static void panel_dial(int32_t x, int32_t y, int32_t value, uint16_t mark, uint16_t cap, uint16_t well)
{
    uint32_t a = 0x6000u + (uint32_t)value * 0xC000u / 1000u;
    cv_rrect(x - 7, y - 7, 15, 15, 6, cap, well);
    cv_line_t(x, y, x + (og_cos(a) * 5 >> 15), y + (og_sin(a) * 5 >> 15), mark, 1);
}

static void graph_abrams_panel(const track_t *t, const page_t *pg)
{
    const engine_t *e = trk_engp(t);
    const int acid = e == &ENG_TB303, juno = e == &ENG_JUNO106, p5 = e == &ENG_PROPHET5;
    const int light = acid || e == &ENG_TR909;
    const uint32_t active = pg->id[0] != P_E0;
    const uint16_t dark = ED_RGB(22, 24, 27), white = ED_RGB(245, 241, 227);
    const uint16_t bezel = panel_ink(light ? ED_RGB(119, 123, 128) : p5 ? ED_RGB(114, 69, 42) : ED_RGB(68, 72, 78));
    const uint16_t face = panel_ink(light ? ED_RGB(209, 213, 214) : dark);
    const uint16_t well = panel_ink(light ? ED_RGB(231, 232, 226) : ED_RGB(40, 43, 47));
    const uint16_t ink = panel_ink(light ? dark : white);
    const uint16_t rule = panel_ink(light ? ED_RGB(125, 128, 127) : ED_RGB(104, 108, 112));
    const uint16_t orange = panel_ink(ED_RGB(242, 158, 80));
    const uint16_t blue = panel_ink(ED_RGB(109, 183, 224));
    const uint16_t red = panel_ink(ED_RGB(225, 112, 113));
    const uint16_t live = acid ? red : orange;
    const uint16_t knob = panel_ink(ED_RGB(65, 68, 73));
    const uint16_t lit = panel_ink(white);
    int32_t bottom = panel_bottom(), status = acid || e->oneshot;
    int32_t row_h = (bottom - 12 - (status ? 19 : 0)) / 2;
    cv_oy = 0;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, bezel);
    cv_rect(p5 ? 14 : 10, PANEL_INSET + 2, p5 ? 212 : 220, bottom - PANEL_INSET - 4, face);
    for (uint32_t row = 0; row < 2u; row++) {
        int32_t y = 12 + (int32_t)row * row_h;
        int selected = row == active;
        uint16_t strip = selected ? (juno ? (row ? blue : red) : p5 ? lit : orange) : well;
        cv_rect(16, y, 208, 11, strip);
        cv_text_on(20, y + 2 - AF_X_CAP_Y, &AF_X, e->page_title[row], selected ? panel_ink(dark) : ink, strip);
        if (selected)
            cv_text_r(221, y + 2 - AF_X_CAP_Y, &AF_X, "1-4", panel_ink(dark), strip);
        for (uint32_t col = 0; col < 4u; col++) {
            uint32_t id = P_E0 + row * 4u + col;
            const param_desc_t *d = track_desc(t, id);
            int32_t x = 16 + (int32_t)col * 52;
            int32_t ratio = RATIO(d, t->p[id]);
            char value[24];
            const char *unit;
            if (d->fmt == F_ENUM) {
                str_cpy(value, enum_value_name(d, t->p[id]), sizeof value);
                unit = d->unit ? d->unit : "";
            } else {
                param_format(d, t->p[id], value, &unit);
            }
            str_cpy(value + str_len(value), unit, sizeof value - str_len(value));
            cv_rect(x, y + 12, 51, row_h - 15, well);
            cv_clip_text(x + 3, y + 13 - AF_X_CAP_Y, &AF_X, d->label, ink, well, 46);
            if (juno) {
                int32_t travel = row_h - 30;
                cv_rect(x + 24, y + 21, 2, travel + 3, rule);
                cv_rect(x + 20, y + 21 + (1000 - ratio) * travel / 1000, 10, 3, row ? blue : red);
            } else {
                panel_dial(x + 25, y + (row_h + 7) / 2, ratio, lit, knob, well);
            }
            cv_clip_text(x + 3, y + row_h - 10 - AF_X_CAP_Y, &AF_X, value, ink, well, 46);
        }
        if (p5) {                                      /* cream outlines around the paired control groups */
            for (int32_t x = 16; x <= 120; x += 104) {
                cv_rect(x, y + 12, 103, 1, rule);
                cv_rect(x, y + row_h - 3, 103, 1, rule);
                cv_rect(x, y + 12, 1, row_h - 15, rule);
                cv_rect(x + 102, y + 12, 1, row_h - 15, rule);
            }
        }
    }
    if (acid) {
        const voice_t *v = &t->v[0];
        int slide = v->gate && v->pitch_cur != v->pitch16;
        int accent = v->gate && v->mvel >= 112;
        cv_rect(16, bottom - 16, 208, 12, well);
        cv_rect(21, bottom - 12, 4, 4, slide ? live : rule);
        cv_text_on(29, bottom - 13 - AF_X_CAP_Y, &AF_X, "SLIDE", ink, well);
        cv_rect(153, bottom - 12, 4, 4, accent ? live : rule);
        cv_text_on(161, bottom - 13 - AF_X_CAP_Y, &AF_X, "ACCENT", ink, well);
    } else if (e->oneshot) {
        static const char *const labels[] = {"BD", "SD", "CP", "CH", "OH", "TM", "RM", "CY"};
        static const uint16_t keys[] = {ED_RGB(221, 104, 80), ED_RGB(242, 158, 80), ED_RGB(232, 208, 104), ED_RGB(245, 241, 227)};
        uint32_t playing = 0;
        for (uint32_t i = 0; i < NVOICE; i++)
            if (t->v[i].active) {
                uint32_t lane = ab_drum_lane(t->v[i].note);
                playing |= 1u << (lane > AB_BELL ? AB_BELL : lane);
            }
        for (uint32_t i = 0; i < NELEM(labels); i++) {
            int32_t x = 16 + (int32_t)i * 26;
            int32_t level = t->p[P_LN0 + i] * 18 / 127;
            uint16_t cap = panel_ink(light ? white : keys[i / 2u]);
            cv_rect(x, bottom - 17, 24, 13, cap);
            cv_text_in(x, bottom - 15 - AF_X_CAP_Y, 24, &AF_X, labels[i], panel_ink(dark), cap);
            cv_rect(x + 3, bottom - 6, 18, 2, knob);
            if (level) cv_rect(x + 3, bottom - 6, level, 2, playing & (1u << i) ? live : rule);
            if (playing & (1u << i)) cv_rect(x + 19, bottom - 16, 3, 3, red);
        }
    }
}

/* Live editor panels: the skins refer to hardware; the readouts refer to our DSP. */
static void ed_plate(int32_t x, int32_t y, const char *s, uint16_t fg, uint16_t bg)
{
    cv_text_on(x, y - AF_X_CAP_Y, &AF_X, s, fg, bg);
}

static void ed_meter(int32_t x, int32_t y, int32_t w, int32_t v, int32_t max, uint16_t fg, uint16_t bg)
{
    int32_t fill = clamp(v, 0, max) * w / max;
    cv_rect(x, y, w, 4, bg);
    if (fill) cv_rect(x, y, fill, 4, fg);
}

static void ed_analog(const track_t *t)
{
    static const char *const FILTER[] = {"LP", "HP", "BP", "COMB"};
    static const char *const DIAL[] = {"CUT", "RES", "DRIVE"};
    uint16_t wood = panel_ink(ED_RGB(118, 71, 45)), face = panel_ink(ED_RGB(28, 27, 26));
    uint16_t rule = panel_ink(ED_RGB(77, 77, 73)), ink = panel_ink(ED_RGB(249, 234, 202));
    uint16_t lamp = panel_ink(ED_RGB(233, 151, 65));
    const int16_t *p = t->p;
    int32_t bottom = panel_bottom(), cy = (33 + bottom - 31) / 2;
    int32_t en = vx_level(t, VX_ANALOG, -1), last = cy, note;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, wood);
    cv_rect(15, PANEL_INSET, 210, bottom - PANEL_INSET, face);
    ed_plate(21, 14, "ANALOG", ink, face);
    ed_plate(159, 14, "SIGNAL PATH", ink, face);
    cv_rect(20, 26, 200, 1, rule);
    cv_rect(135, 33, 1, bottom - 41, rule);
    ed_plate(22, 33, "VOICE PREVIEW", ink, face);
    ed_plate(104, 33, N_ANALOG_WAVE[p[P_E0] & 7], lamp, face);
    vx_age(t, VX_ANALOG, &note);
    vx_an_wave(t, en, vxs.mt[VX_ANALOG], note);
    cv_rect(22, cy, 105, 1, rule);
    for (int32_t i = 0; i < 105; i++) {
        int32_t y = cy - clamp(vxs.wv[i], -4096, 4096) * (cy - 47) / 4096;
        if (i) cv_line_t(21 + i, last, 22 + i, y, ink, 1);
        last = y;
    }
    ed_plate(22, bottom - 27, "OSC 2 MIX", ink, face);
    ed_plate(83, bottom - 27, "NOISE", ink, face);
    ed_meter(22, bottom - 16, 50, p[P_E2], 127, ink, rule);
    ed_meter(83, bottom - 16, 44, p[P_E3], 127, ink, rule);
    ed_plate(143, 33, "FILTER", ink, face);
    ed_plate(196, 33, FILTER[p[P_FTYPE] & 3], lamp, face);
    for (int32_t i = 0; i < 3; i++) {
        int32_t x = 153 + 27 * i;
        panel_dial(x, cy - 4, p[P_E4 + i] * 1000 / 127, ink, rule, face);
        cv_text_in(x - 13, cy + 11 - AF_X_CAP_Y, 26, &AF_X, DIAL[i], ink, face);
    }
    ed_plate(143, bottom - 27, "OUTPUT", ink, face);
    ed_meter(143, bottom - 16, 73, en, 256, lamp, rule);
}

static void ed_phase(const track_t *t)
{
    uint16_t face = panel_ink(ED_RGB(44, 50, 58)), trim = panel_ink(ED_RGB(81, 145, 173));
    uint16_t paper = panel_ink(ED_RGB(221, 233, 234)), lcd = panel_ink(ED_RGB(185, 196, 154));
    uint16_t ink = panel_ink(ED_RGB(40, 54, 35)), grid = panel_ink(ED_RGB(132, 146, 108));
    const int16_t *p = t->p;
    int32_t env = 0;
    for (uint32_t i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].env > env) env = t->v[i].env;
    if (ui_prefs & PREF_ANIM_OFF) env = 0;
    uint32_t wave = (uint32_t)p[P_E0] & 7u, alt = (uint32_t)clamp(p[P_E1], 0, 8);
    uint32_t pos = wave * 256u + (uint32_t)clamp(t->mo_cur, 0, 127 << 8) * 3u / 127u;
    uint32_t dcw = (uint32_t)clamp(p[P_E2] * 256 + (env >> 16) * p[P_E3], 0, 127 << 8) * 56000u / (127u << 8);
    pd_t a, b, c;
    pd_setup(&a, (pos >> 8) & 7u, dcw);
    pd_setup(&b, ((pos >> 8) + 1u) & 7u, dcw);
    if (alt) pd_setup(&c, alt - 1u, dcw);
    int32_t bottom = panel_bottom(), cy = (bottom + 46) / 2;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, face);
    cv_rect(8, 25, 224, 2, trim);
    ed_plate(15, 14, "PHASE", paper, face);
    ed_plate(130, 14, "PHASE DISTORTION", paper, face);
    cv_rect(15, 34, 154, bottom - 40, lcd);
    ed_plate(21, 40, N_PD_WAVE[wave], ink, lcd);
    ed_plate(98, 40, alt ? N_PD_WAVE2[alt] : N_PD_WAVE[wave], ink, lcd);
    cv_rect(21, cy, 141, 1, grid);
    cv_rect(91, 52, 1, bottom - 62, grid);
    int32_t prev = cy;
    for (uint32_t i = 0; i <= 140u; i++) {
        uint32_t ph = (i % 70u) * 65536u / 70u;
        int32_t s = i >= 70u && alt ? pd_wave(&c, ph) :
            (pd_wave(&a, ph) * (int32_t)(256u - (pos & 255u)) +
             pd_wave(&b, ph) * (int32_t)(pos & 255u)) >> 8;
        int32_t y = cy - s * (cy - 56) / 32768;
        if (i) cv_line_t(20 + (int32_t)i, prev, 21 + (int32_t)i, y, ink, 1);
        prev = y;
    }
    ed_plate(177, 37, "DCW", paper, face);
    ed_meter(177, 47, 47, (int32_t)dcw, 56000, trim, ink);
    ed_plate(177, cy - 14, p[P_E5] ? "LINE RING" : p[P_E4] ? "2 LINES" : "1 LINE", paper, face);
    ed_plate(177, bottom - 43, "SUB", paper, face);
    ed_meter(177, bottom - 33, 47, p[P_E6], 127, trim, ink);
    ed_plate(177, bottom - 24, "FEEDBACK", paper, face);
    ed_meter(177, bottom - 14, 47, p[P_E7], 127, trim, ink);
}

static void ed_wheel(const track_t *t)
{
    static const char *const FOOT[] = {"16", "5", "8", "4", "2", "2", "1", "1", "1"};
    static const char *const FRAC[] = {0, "1/3", 0, 0, "2/3", 0, "3/5", "1/3", 0};
    static const uint16_t CAPS[] = {ED_RGB(170, 108, 70), ED_RGB(244, 222, 173), ED_RGB(111, 112, 110)};
    static const uint8_t TYPE[] = {0, 0, 1, 1, 2, 1, 2, 2, 1};
    const int16_t *p = t->p;
    const drw_trk_t *r = &drw_t[drw_part(t)];
    uint16_t wood = panel_ink(ED_RGB(111, 62, 37)), face = panel_ink(ED_RGB(55, 36, 25));
    uint16_t ink = panel_ink(ED_RGB(249, 231, 194)), slot = panel_ink(ED_RGB(26, 22, 19));
    int on = 0;
    for (uint32_t i = 0; i < NVOICE; i++) on |= t->v[i].active;
    int32_t bottom = panel_bottom(), travel = bottom - 66, cy = (bottom + 6) / 2;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, wood);
    cv_rect(13, 13, 214, bottom - 18, face);
    ed_plate(17, 18, "WHEEL / DRAWBARS", ink, face);
    ed_plate(167, 18, "ROTARY", ink, face);
    for (uint32_t i = 0; i < DRW_NP; i++) {
        int32_t x = 16 + (int32_t)i * 16, level = drw_level(p, i);
        uint16_t cap = panel_ink(CAPS[TYPE[i]]);
        if (p[P_E4] && i == DRW_NP - 1u) { level = 0; cap = slot; }
        cv_rect(x + 4, 36, 7, travel + 7, slot);
        for (int32_t j = 0; j <= 8; j++) cv_rect(x + 9, 38 + j * travel / 8, 4, 1, wood);
        cv_rect(x + 1, 36 + level * travel / 8, 13, 7, cap);
        cv_text_in(x - 1, bottom - 24 - AF_X_CAP_Y, 17, &AF_X, FOOT[i], ink, face);
        if (FRAC[i])
            cv_text_in(x - 1, bottom - 14 - AF_X_CAP_Y, 17, &AF_X, FRAC[i], ink, face);
    }
    for (uint32_t k = 0; k < 2u; k++) {
        int32_t x = 178 + 32 * (int32_t)k;
        uint32_t ph = !on || (ui_prefs & PREF_ANIM_OFF) ? 0 : r->rph[k];
        cv_rrect(x - 12, cy - 12, 25, 25, 12, wood, face);
        cv_line_t(x, cy, x + (sine_i(ph + 0x40000000u) * 8 >> 15), cy + (sine_i(ph) * 8 >> 15), ink, 2);
        cv_text_in(x - 13, cy + 16 - AF_X_CAP_Y, 26, &AF_X, k ? "DRUM" : "HORN", ink, face);
    }
    cv_text_in(164, bottom - 28 - AF_X_CAP_Y, 60, &AF_X, N_DRW_ROTR[(uint32_t)p[P_E7] % 3u], ink, face);
    ed_plate(162, bottom - 14, "PERC", ink, face);
    ed_plate(190, bottom - 14, N_DRW_PERC[(uint32_t)p[P_E4] % 7u], ink, face);
}

static void ed_drumx(const track_t *t, const page_t *pg)
{
    static const char *const OSC[] = {"SINE", "FM", "METAL", "BELL"};
    static const char *const FILT[] = {"LP", "BP", "HP", "-"};
    const drum_lane_t *kit = drum_kit_of(t);
    uint32_t lane = dx_ui_lane & 7u;
    int sound = pg->graph == GR_DXSND && pg->title[0] == 'S';
    const dx_lane_t *l = &dx_kit[lane];
    const uint8_t *q = dx_ui_side ? l->b : l->a;
    int32_t morph = clamp(t->p[P_E0] + dx_mot_v, 0, 127);
    uint16_t metal = panel_ink(ED_RGB(182, 176, 169)), key = panel_ink(ED_RGB(57, 55, 54));
    uint16_t lcd = panel_ink(ED_RGB(83, 25, 29)), led = panel_ink(ED_RGB(255, 123, 100));
    uint16_t ink = panel_ink(ED_RGB(249, 239, 223)), grid = panel_ink(ED_RGB(119, 65, 64));
    int32_t bottom = panel_bottom(), pads = bottom - 34, my = (pads + 35) / 2;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, metal);
    ed_plate(14, 14, "DRUM-X", key, metal);
    ed_plate(135, 14, sound ? "VOICE SYNTHESIS" : "PERCUSSION SYNTH", key, metal);
    cv_rect(14, 26, 212, pads - 33, key);
    cv_rect(18, 30, 204, pads - 41, lcd);
    if (sound) {
        ed_plate(23, 35, drum_lane_abbr(t, lane), ink, lcd);
        ed_plate(42, 35, dx_ui_side ? "SIDE B" : "SIDE A", led, lcd);
        ed_plate(107, 35, OSC[l->mode & 3u], ink, lcd);
        ed_plate(160, 35, "NOISE", ink, lcd);
        ed_plate(194, 35, FILT[(l->mode >> 2) & 3u], ink, lcd);
        ed_meter(107, 46, 43, 127 - q[DXP_NOISE], 127, led, grid);
        ed_meter(160, 46, 55, q[DXP_NOISE], 127, led, grid);
        ed_plate(23, 46, "DECAY", ink, lcd);
        ed_meter(56, 46, 42, q[DXP_DECAY], 127, led, grid);
    } else {
        ed_plate(23, 35, "OSC + FILTERED NOISE", ink, lcd);
        ed_plate(169, 35, "8 VOICES", led, lcd);
    }
    ed_plate(23, my, "A", ink, lcd);
    ed_plate(39, my, "MORPH", ink, lcd);
    ed_plate(207, my, "B", ink, lcd);
    cv_rect(80, my + 3, 119, 1, grid);
    cv_rect(80 + morph * 116 / 127, my - 1, 3, 9, led);
    for (uint32_t i = 0; i < DV_NLANE; i++) {
        int32_t x = 15 + (int32_t)i * 27;
        int muted = dx_lane_muted(i), picked = sound && i == lane;
        int32_t hit = kit && !muted && kit[i].x.live && !(ui_prefs & PREF_ANIM_OFF) ? kit[i].x.ea >> 22 : 0;
        uint16_t bg = picked ? lcd : key;
        cv_rect(x, pads, 22, 26, bg);
        if (picked) cv_frame(x, pads, 22, 26, led);
        cv_text_in(x, pads + 6 - AF_X_CAP_Y, 22, &AF_X, drum_lane_abbr(t, i), muted ? metal : ink, bg);
        ed_meter(x + 2, pads + 18, 18, hit, 256, led, grid);
        if (muted) cv_rect(x + 8, pads + 29, 6, 1, key);
    }
}

/* Concrete rack: a source monitor before the colour and resonant filter stages. */
static void ed_noise(const track_t *t)
{
    static const char *const SOURCE[] = {"WHITE NOISE", "IMPULSE NOISE", "SHIFT REGISTER", "METAL SEQUENCE"};
    static const uint8_t BITS[] = {23, 20, 17, 15, 13, 11, 9, 7};
    const int16_t *p = t->p;
    uint32_t mode = (uint32_t)p[P_E0] & 3u, sel = (uint32_t)p[P_E5] >> 4 & 7u;
    uint16_t slab = panel_ink(ED_RGB(161, 157, 148)), wall = panel_ink(ED_RGB(83, 82, 78));
    uint16_t well = panel_ink(ED_RGB(36, 36, 34)), lit = panel_ink(ED_RGB(235, 183, 78));
    uint16_t ink = panel_ink(ED_RGB(244, 239, 225));
    const voice_t *v = 0;
    int32_t en = vx_level(t, VX_NOISE, -1);
    if (!(ui_prefs & PREF_ANIM_OFF))
        for (uint32_t i = 0; i < NVOICE; i++)
            if (t->v[i].active && (!v || t->v[i].age > v->age)) v = &t->v[i];
    int32_t bottom = panel_bottom(), cy = (bottom + 18) / 2;
    cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, slab);
    for (int32_t x = 8; x <= 226; x += 218) {
        cv_rect(x, PANEL_INSET, 6, bottom - PANEL_INSET, wall);
        cv_rect(x + 2, 14, 2, 2, ink);
        cv_rect(x + 2, bottom - 9, 2, 2, ink);
    }
    cv_rect(14, 26, 212, 2, wall);
    ed_plate(19, 14, "NOISE", well, slab);
    ed_plate(122, 14, "SIGNAL GENERATOR", well, slab);
    cv_rect(18, 34, 115, bottom - 44, well);
    ed_plate(24, 40, SOURCE[mode], ink, well);
    if (mode >= NZ_LFSR) {
        uint32_t n = mode == NZ_LFSR ? BITS[sel] : 23u;
        uint32_t j = v ? ((v->ph[0] >> 16) * NOISE_SEQ[sel].len) >> 16 : 0;
        uint32_t reg = v ? v->ph[1] : 0;
        for (uint32_t i = 0; i < n; i++) {
            int bit = mode == NZ_LFSR ? (int)(reg >> (n - 1u - i) & 1u) :
                      (int)(NOISE_SEQ[sel].w[j >> 5] >> (j & 31u) & 1u);
            cv_rect(24 + (int32_t)i * 4, bit ? cy - 12 : cy + 3, 3, 8, bit ? lit : wall);
            if (++j == NOISE_SEQ[sel].len) j = 0;
        }
        ed_plate(24, bottom - 26, mode == NZ_LFSR ? "LEN" : "CYCLE", ink, well);
        ed_plate(62, bottom - 26, mode == NZ_LFSR ? N_NOISE_LONG[sel] : N_NOISE_META[sel], lit, well);
    } else {
        int32_t rng = v ? v->s[2] : 0, prev = cy;
        int32_t density = p[P_E5] || mode == NZ_ANLG ? p[P_E5] : 48;
        cv_rect(24, cy, 101, 1, wall);
        for (int32_t x = 24; x <= 124 && v; x += 2) {
            uint32_t r = noise32(&rng);
            int32_t y = cy;
            if (mode == NZ_ANLG) y += (int32_t)(r >> 28) - 8;
            if (density && (r & 255u) < (uint32_t)density / 4u) y += r & 256u ? 14 : -14;
            if (x != 24) cv_line_t(x - 2, prev, x, y, lit, 1);
            prev = y;
        }
        ed_plate(24, bottom - 26, "DENSITY", ink, well);
        ed_meter(70, bottom - 25, 55, density, 127, lit, wall);
    }
    cv_rect(139, 34, 83, bottom - 44, wall);
    ed_plate(145, 40, "COLOR", ink, wall);
    ed_meter(184, 41, 32, p[P_E1], 127, lit, well);
    ed_plate(145, cy - 13, "FREQ", ink, wall);
    ed_meter(184, cy - 12, 32, p[P_E2], 127, lit, well);
    ed_plate(145, cy + 1, "RES", ink, wall);
    ed_meter(184, cy + 2, 32, p[P_E3], 127, lit, well);
    cv_rect(145, bottom - 37, 71, 1, well);
    ed_plate(145, bottom - 27, "OUT", ink, wall);
    ed_meter(174, bottom - 26, 42, en, 256, lit, well);
}

/* Handheld-style LCD: both knob banks flank the live output waveform. */
static void ed_lofi(const track_t *t, const page_t *pg)
{
    uint16_t shell = panel_ink(ED_RGB(181, 176, 164)), bezel = panel_ink(ED_RGB(62, 59, 65));
    uint16_t wine = panel_ink(ED_RGB(131, 36, 78)), blue = panel_ink(ED_RGB(62, 70, 123));
    uint16_t lcd = panel_ink(ED_RGB(190, 207, 124)), dark = panel_ink(ED_RGB(36, 56, 36));
    uint16_t line = panel_ink(ED_RGB(125, 152, 85)), dim = panel_ink(ED_RGB(66, 90, 55));
    uint32_t bank = pg->id[0] != P_E0;
    int32_t bottom = panel_bottom(), tone = bottom - 34, cy = (tone + 53) / 2;
    cv_rrect(8, PANEL_INSET, 224, bottom - PANEL_INSET, 10, shell, T_SURF);
    cv_rrect(13, 12, 214, bottom - 25, 8, bezel, shell);
    cv_rect(18, 17, 204, 2, wine);
    cv_rect(18, 21, 204, 1, blue);
    cv_rect(20, 26, 200, bottom - 43, lcd);
    for (uint32_t row = 0; row < 2u; row++) {
        int32_t y = row ? tone : 27;
        for (uint32_t i = 0; i < 4u; i++) {
            uint32_t id = P_E0 + 4u * row + i;
            const param_desc_t *d = track_desc(t, id);
            int32_t x = 21 + 50 * (int32_t)i;
            uint16_t bg = row == bank ? line : lcd, fg = row == bank ? dark : dim;
            char value[16];
            const char *unit;
            cv_rect(x, y, 48, 16, bg);
            if (!d->label || d->label[0] == '-') {
                ed_plate(x + 3, y + 5, "-", dim, bg);
                continue;
            }
            param_format(d, t->p[id], value, &unit);
            str_cpy(value + str_len(value), unit, sizeof value - str_len(value));
            cv_clip_text(x + 3, y - AF_X_CAP_Y, &AF_X, d->label, fg, bg, 44);
            cv_clip_text(x + 3, y + 8 - AF_X_CAP_Y, &AF_X, value, dark, bg, 44);
        }
    }
    ed_plate(24, 46, "MIX WAVE", dim, lcd);
    cv_rect(21, 43, 198, 1, line);
    cv_rect(21, tone - 1, 198, 1, line);
    for (int32_t x = 23; x < 218; x += 24) cv_rect(x, 54, 1, tone - 56, line);
    scope_trace(23, 194, cy, cy - 55, dark, line, 0);
    ed_plate(22, bottom - 10, "LOFI / CHIP SYNTH", blue, shell);
    for (int32_t x = 184; x <= 214; x += 6) cv_rect(x, bottom - 10, 2, 6, bezel);
}

static int graph_engine_console(const track_t *t, const page_t *pg)
{
    uint32_t e = trk_eng(t);
    if (e == ENGI_DRUM && (pg->scope == SC_ENGINE || pg->graph == GR_DXSND || DX_KIT3(pg)))
        ed_drumx(t, pg);
    else if (e == ENGI_WHEEL && pg->id[0] == P_WRDEP)
        ed_wheel(t);
    else if (!ui_scope && pg->scope == SC_ENGINE && e == ENGI_ANALOG)
        ed_analog(t);
    else if (!ui_scope && pg->scope == SC_ENGINE && e == ENGI_PHASE)
        ed_phase(t);
    else if (!ui_scope && pg->scope == SC_ENGINE && e == ENGI_WHEEL)
        ed_wheel(t);
    else if (!ui_scope && pg->scope == SC_ENGINE && e == ENGI_NOISE)
        ed_noise(t);
    else if (pg->scope == SC_ENGINE && e == ENGI_LOFI)
        ed_lofi(t, pg);
    else
        return 0;
    return 1;
}
#undef ED_RGB
static void graph_sound_lz(const track_t *t)
{
    const engine_t *e = trk_engp(t);
    uint32_t k, two = cur_page()->id[0] != P_E0, n = 0;
    int32_t x = 122, w = 106, ty = 2, bare = ux.skin != 0u;
    uint16_t tb = lz_tile_bg();
    char b[40];
    /* (0.8.9, the skins' mock-up) the being large on the left (its tendrils kept on its side), the page's name over it, the
     * sound's under it; on the right the scope in a tile (COLORS) or bare (BOTTOM, HUD), the page's four parameters as
     * chips in their knobs' colours (the knob turning: its label TEXT), the other page's names under them */
    if (!ui_scope && vx_draw(t, 4, 2, 232, (int32_t)cv_h - 4, -1)) {   /* (0.9.7) MENU > DISPLAY > SCOPE
                                                         * OFF (the default): the creature on the whole panel, centred, no
                                                         * SCOPE card and no chips (the knobs' cards say them); the page's name
                                                         * and the sound's small in its corners (BOTTOM, HUD, AIR: outlined) */
        cv_halo = (uint8_t)bare;
        ed_cap(10, 6, e->page_title[two] && e->page_title[two][0] != '-' ? e->page_title[two] : e->name, T_THEME);
        sound_name(t, b);
        cv_clip_text(10, (int32_t)cv_h - 12 - AF_X_CAP_Y, &AF_X, b[0] ? b : e->name, bare ? T_TEXT : T_MID, T_SURF, 104);
        cv_halo = 0;
        return;
    }
    if (trk_eng(t) >= ENGI_TB303 || e == &ENG_ANALOG || e == &ENG_PHASE || e == &ENG_WHEEL || e == &ENG_NOISE) {
        cv_rect(12, 27, 94, 72, T_SURF);
        cv_rect(12, 27, 94, 2, T_THEME);
        cv_text_in(14, 58 - AF_X_CAP_Y, 90, &AF_X, e->name, T_TEXT, T_SURF);
    } else if (!vx_draw(t, 8, 14, 108, 112, -1))
        graph_being_at(t, 60 * 16, 68 * 16, 22 * 16);
    cv_rect(0, 0, 4, (int32_t)cv_h, T_BG);
    cv_rect(116, 0, 60, (int32_t)cv_h, T_SURF);
    cv_halo = (uint8_t)bare;                            /* (0.9.0) BOTTOM, HUD: no panel, the being's spikes reach the words:
                                                         * outlined, as HUD's */
    ed_cap(10, 6, e->page_title[two] && e->page_title[two][0] != '-' ? e->page_title[two] : e->name, T_THEME);
    sound_name(t, b);
    cv_clip_text(10, 128 - AF_X_CAP_Y, &AF_X, b[0] ? b : e->name, bare ? T_TEXT : T_MID, T_SURF, 104);
    cv_halo = 0;
    lz_tile(x, ty, w, 58, 0, T_THEME);
    GFX_HOOK_ALIGN(0, ty + 4, 0, ty + 11, AL_V | AL_PASS, "EDIT scope title");
    cv_text_on(x + (bare ? 0 : 4), ty + 4 - AF_X_CAP_Y, &AF_X, "SCOPE", bare ? T_MID : T_TEXT, tb);
    scope_at(x + 4, w - 8, ty + 36, 18, T_THEME);
    for (k = 0; k < 4u; k++) {                          /* the page's four */
        const param_desc_t *d = track_desc(t, P_E0 + two * 4u + k);
        int32_t y = ty + 63 + (int32_t)k * 13, hot = ui.hot_t && ui.hot_col == k;
        const char *u = "";
        char v[16];
        int32_t r = d && d->label && d->label[0] != '-' ? RATIO(d, enum_rank(d, t->p[P_E0 + two * 4u + k])) : -1;
        uint16_t kc = knob_col(k, r, d && d->min < 0 && d->max > 0);   /* (0.9.5 JIANT: its value's heat) */
        if (!bare) {
            cv_rrect(x, y, w, 12, 3, T_RAISE, T_SURF);
            cv_rect(x, y + 2, 2, 8, kc);
        }
        if (!d || !d->label || d->label[0] == '-')
            continue;
        param_format(d, t->p[P_E0 + two * 4u + k], v, &u);
        str_cpy(v + str_len(v), u, sizeof v - str_len(v));
        GFX_HOOK_ALIGN(0, y, 0, y + 12, AL_V | AL_N(2), "EDIT chip on its row");
        cv_clip_text(x + (bare ? 2 : 6), y + 3 - AF_X_CAP_Y, &AF_X, d->label, hot ? T_TEXT : T_MID, tb, 58);
        cv_text_r(x + w - (bare ? 2 : 4), y + 3 - AF_X_CAP_Y, &AF_X, v, heat_on(r) ? ux_mix(kc, T_TEXT, 20) : kc, tb);
    }
    str_cpy(b, two ? "1/2" : "2/2", sizeof b);          /* the other page's names, as many as fit */
    for (k = 0; k < 4u; k++) {
        const param_desc_t *d = track_desc(t, P_E0 + (1u - two) * 4u + k);
        if (d && d->label && d->label[0] != '-' && text_w(&AF_X, b) + text_w(&AF_X, d->label) + 6 <= w - 2) {
            str_cpy(b + str_len(b), " ", 2);
            str_cpy(b + str_len(b), d->label, sizeof b - str_len(b));
            n++;
        }
    }
    if (n)
        cv_text(x + 2, ty + 63 + 52 + 3 - AF_X_CAP_Y, &AF_X, b, T_DIM);
}
/* FILTER: y of the response at x (px, 10..226), the cut at xc, res 0..1000; the unity line at y 62 */
static int32_t ed_resp(uint32_t ty, int32_t x, int32_t xc, int32_t res)
{
    int32_t d = x - xc, a = d < 0 ? -d : d, pk = res * 46 / 1000, y;
    int32_t bump = pk * 64 / (64 + d * d / 2);
    if (ty == 3u)                                       /* COMB: teeth CUT apart, as deep as RES */
        return 62 - (int32_t)((og_cos((uint32_t)x * (uint32_t)(4096 + xc * 160)) * (8 + pk / 2)) >> 15);
    y = ty == 0u ? (d > 0 ? 2 * d : 0) : ty == 1u ? (d < 0 ? 2 * a : 0) : 2 * a / 3;   /* LP HP BP */
    return clamp(62 + y - bump - (ty == 2u ? pk / 3 : 0), 8, 104);
}
static void graph_filter_lz(const track_t *t, const page_t *pg)
{
    static const char *const FX[3] = {"100", "1k", "10k"};
    int16_t *vp;
    const param_desc_t *d;
    int32_t r[4], x, py = 0, xc, k, nd;
    uint32_t ty = (uint32_t)clamp(t->p[P_FTYPE], 0, 3);
    char b[32];
    for (k = 0; k < 4; k++) {
        d = page_desc(pg, (uint32_t)k, &vp);
        r[k] = d ? clamp(RATIO(d, enum_rank(d, *vp)), 0, 1000) : 0;
    }
    xc = 10 + r[1] * 216 / 1000;
    for (k = 0; k < 3; k++)
        cv_rect(64 + k * 54, 6, 1, 99, T_RAISE);
    for (x = 10; x <= 226; x++) {
        int32_t y = ed_resp(ty, x, xc, r[2]);
        cv_rect(x, y, 1, 105 - y, ux_mix(T_SURF, settings.palette == UI_JIANT_INDEX ? heat_col(40 + x * 160 / 226) : T_THEME, 30));
        if (x > 10)
            cv_line_t(x - 1, py, x, y, T_THEME, 2);
        py = y;
    }
    for (k = 0; k < 3; k++)
        cv_text(67 + k * 54, 108 - AF_X_CAP_Y, &AF_X, FX[k], T_DIM);
    cv_rect(xc, 6, 1, 99, T_ACCENT);
    og_node(xc * 16, ed_resp(ty, xc, xc, r[2]) * 16, 4, T_ACCENT);
    str_cpy(b, N_FTYPE[ty], 32);
    str_cpy(b + str_len(b), trk_eng(t) == 0u ? " \xB7 PER VOICE" : " \xB7 ON THE PART", 32 - str_len(b));
    ed_cap(10, 6, b, T_TEXT);
    d = page_desc(pg, 3, &vp);
    if (d) {
        const char *u = "";
        str_cpy(b, d->label, 32);
        str_cpy(b + str_len(b), " ", 2);
        param_format(d, *vp, b + str_len(b), &u);
        str_cpy(b + str_len(b), u, 32 - str_len(b));
        ed_cap(10, 120, b, T_MID);
    }
    nd = r[3] * 20 / 1000;
    for (k = 0; k < 20; k++)
        cv_rect(110 + k * 6, 116, 4, 12, k < nd ? T_THEME : T_RAISE);
}
static void graph_voice_lz(const track_t *t, const page_t *pg)
{
    uint32_t i, nv = trk_nvoice(t) ? trk_nvoice(t) : NVOICE;
    int32_t glide = t->p[P_GLIDE], py = 0, x;
    const char *u = "";
    char b[40];
    fmt_int(b, (int32_t)nv);
    str_cpy(b + str_len(b), nv == 1u ? " VOICE" : " VOICES", 40 - str_len(b));
    ed_cap(10, 6, b, T_DIM);
    for (i = 0; i < NVOICE; i++) {
        int32_t y = 17 + (int32_t)i * 9, lv = 0;
        char n[2] = {(char)('1' + i), 0};
        if (t->v[i].stage && t->v[i].stage < 4u)
            lv = (int32_t)(((int64_t)t->v[i].env * 196) >> 24);
        ed_cap(14, y, n, i < nv ? T_MID : T_DIM);
        cv_rect(26, y, 202, 7, i < nv ? T_RAISE : T_LINE);
        if (lv > 0)
            cv_rect(26, y, lv, 7, settings.palette == UI_JIANT_INDEX ? heat_col(60 + lv) : T_ACCENT);
    }
    param_format(track_desc(t, P_VOICE), t->p[P_VOICE], b, &u);
    str_cpy(b + str_len(b), pg->id[0] == P_ALLOC ? " \xB7 ALLOC " : " \xB7 PRIO ", 40 - str_len(b));
    param_format(track_desc(t, pg->id[0] == P_ALLOC ? P_ALLOC : P_PRIO), t->p[pg->id[0] == P_ALLOC ? P_ALLOC : P_PRIO],
                 b + str_len(b), &u);
    ed_cap(10, 95, b, T_TEXT);
    str_cpy(b, "GLIDE ", 40);
    param_format(track_desc(t, P_GLIDE), t->p[P_GLIDE], b + 6, &u);
    str_cpy(b + str_len(b), u, 40 - str_len(b));
    ed_cap(10, 120, b, T_MID);
    for (x = 0; x <= 104; x++) {                        /* the glide: low note to high, as slow as GLIDE */
        int32_t tm = glide ? x * 127 * 6 / (glide * 4 + 1) : 1000, k = tm > 255 ? 255 : tm;
        int32_t y = x < 16 ? 130 : 130 - 22 * (k * (255 - (255 - k) * (255 - k) / 255)) / 65025;
        if (x)
            cv_line_t(122 + x - 1, py, 122 + x, y, T_THEME, 2);
        py = y;
    }
}
static void graph_focus_lz(const track_t *t)
{
    const engine_t *e = trk_engp(t);
    uint32_t k = focus_k(), i;
    int32_t j = focus_slot(k);
    const param_desc_t *d = track_desc(t, P_E0 + k);
    const char *u = "", *pt = e->page_title[k >> 2];
    char b[24];
    param_format(d, t->p[P_E0 + k], b, &u);
    str_cpy(b + str_len(b), u, 24 - str_len(b));
    lz_arc(120, 58, 44, 4, clamp(RATIO(d, enum_rank(d, t->p[P_E0 + k])), 0, 1000), T_RAISE, T_THEME);
    GFX_HOOK_ALIGN(80, 0, 160, 0, AL_H, "FOCUS value centred in its gauge");
    cv_text_in(80, 40 - AF_X_CAP_Y, 80, &AF_X, d->label, T_MID, T_SURF);
    cv_text_in(70, 52 - AF_M_CAP_Y, 100, &AF_M, b, T_TEXT, T_SURF);
    if (j >= 0) {
        const param_desc_t *da = track_desc(t, P_M1AMT + 3u * (uint32_t)j);
        char a[16];
        str_cpy(b, N_MSRC[clamp(t->p[P_M1SRC + 3u * (uint32_t)j], 0, MS_N - 1)], 24);
        str_cpy(b + str_len(b), " > ", 4);
        param_format(da, t->p[P_M1AMT + 3u * (uint32_t)j], a, &u);
        str_cpy(b + str_len(b), a, 24 - str_len(b));
        str_cpy(b + str_len(b), u, 24 - str_len(b));
    } else
        str_cpy(b, "NO MOD", 24);
    cv_text_in(70, 74 - AF_X_CAP_Y, 100, &AF_X, b, j >= 0 ? T_THEME : T_DIM, T_SURF);
    str_cpy(b, pt && pt[0] != '-' ? pt : e->name, 16);
    str_cpy(b + str_len(b), " ", 2);
    fmt_int(b + str_len(b), (int32_t)(k & 3u) + 1);
    str_cpy(b + str_len(b), "/4", 3);
    ed_cap(10, 6, b, T_DIM);
    for (i = 0; i < 8u; i++) {                          /* E1..E8 */
        const param_desc_t *di = track_desc(t, P_E0 + i);
        int32_t x = 8 + (int32_t)i * 28;
        uint16_t bg = i == k ? T_THEME : T_RAISE;
        cv_rect(x, 118, 26, 13, bg);
        if (di && di->label && di->label[0] != '-')
            cv_clip_text(x + 2, 121 - AF_X_CAP_Y, &AF_X, di->label, i == k ? T_INK : T_DIM, bg, 23);
    }
}
/* the lens's panel for EDIT's page pg (1), else 0 (its own) */
static int graph_edit_lz(const track_t *t, const page_t *pg)
{
    uint32_t e = trk_eng(t);
    if (pg->graph == GR_ABDRUM && ab_kit_engine(e)) {
        uint32_t lane = ui.edit_drum;
        int32_t bottom = panel_bottom(), pads = (PANEL_INSET + bottom) / 2 - 8;
        cv_oy = 0;
        cv_rect(8, PANEL_INSET, 224, bottom - PANEL_INSET, T_SURF);
        ed_cap(12, 15, "SELECT DRUM", T_MID);
        cv_text_in(12, 36 - AF_M_CAP_Y, 216, &AF_M, drum_lane_name(t, lane), T_TEXT, T_SURF);
        for (uint32_t i = 0; i < NLANE; i++) {
            int32_t x = 12 + (int32_t)i * 27;
            uint16_t bg = i == lane ? T_THEME : T_RAISE;
            cv_rect(x, pads, 25, 26, bg);
            cv_text_in(x, pads + CAP_IN(X, 26), 25, &AF_X, drum_lane_abbr(t, i),
                       i == lane ? T_INK : T_TEXT, bg);
        }
        cv_text_in(12, bottom - 16 - AF_X_CAP_Y, 216, &AF_X, "TUNE / DECAY / TONE TRIM", T_MID, T_SURF);
        return 1;
    }
    if (pg->scope == SC_ENGINE && e == ENGI_FM6 && !ui_scope) {
        vx_fm6_page(t, 6u);
        return 1;
    }
    if (pg->scope == SC_ENGINE && e >= ENGI_TB303 && !ui_scope) {
        graph_abrams_panel(t, pg);
        return 1;
    }
    if (pg->scope == SC_ENGINE && e != ENGI_DRUM && !(FELUCCA_FM4 && e == ENGI_DIGITAL))
        graph_sound_lz(t);
    else if (pg->id[0] == P_FTYPE)
        graph_filter_lz(t, pg);
    else if (pg->id[0] == P_VOICE || pg->id[0] == P_ALLOC)
        graph_voice_lz(t, pg);
    else if (pg->graph == GR_FOCUS)
        graph_focus_lz(t);
    else
        return 0;
    return 1;
}
