/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* HOME's fixed overview and detail panels, included by ui_graph.c. */
enum { HM_SEGMENTS = 8, HM_SAMPLE_MS = 32, HM_CLIP_TICKS = 15 };
static struct {
    uint32_t ms;
    uint8_t level[NTRK], clip[NTRK];
} home_meter __attribute__((section(".pool")));

static int home_track_off(uint32_t c) { return c >= trk_live || trk[c].p[P_MUTE]; }

#define HM_OFF_RED 0xF160u
static int home_off_flash(uint32_t c)
{
    if (c < trk_live) return 0;
    uint32_t at = off_note_ms[c];
    return at && (fm1_ms | 1u) - at < 180u;
}

/* Swap only completed windows. A silent audio block leaves its pre-cleared
 * slots untouched; hashing the samples keeps idle tiles from redrawing. */
static struct {
    uint32_t ms, sig;
    uint8_t display, pending;
} home_wave;

static uint32_t home_read_wave(void)
{
    uint32_t now = fm1_ms;
    if ((ui_prefs & PREF_ANIM_OFF) || graph_h() < 100u) {
        home_wave.display = 0;
        return 0;
    }
    if (now - home_wave.ms > 96u)
        home_wave.display = 0;
    if (now - home_wave.ms >= HM_SAMPLE_MS && !track_wave_request) {
        uint32_t bank = home_wave.pending;
        if (bank && now - home_wave.ms <= 96u) {
            uint32_t hash = 2166136261u;
            for (uint32_t c = 0; c < NTRK; c++)
                if (!home_track_off(c))
                    for (uint32_t i = 0; i < TRACK_WAVE_N; i++)
                        hash = (hash ^ (uint16_t)track_wave[bank - 1u][c][i]) * 16777619u;
            home_wave.display = (uint8_t)bank;
            home_wave.sig = hash;
        }
        bank = bank == 1u ? 2u : 1u;
        memset(track_wave[bank - 1u], 0, sizeof track_wave[0]);
        home_wave.ms = now;
        home_wave.pending = (uint8_t)bank;
        track_wave_request = (uint8_t)bank;
    }
    return home_wave.display ? home_wave.sig : 0;
}

/* Track peaks accumulate in the mixer. Consume them at a fixed cadence and let
 * the meter fall in whole segments, independent of the UI redraw rate. */
static void home_read_meters(void)
{
    static const int32_t threshold[HM_SEGMENTS] = {64, 256, 1024, 2048, 4096, 8192, 16384, 32768};
    uint32_t elapsed = (fm1_ms - home_meter.ms) / HM_SAMPLE_MS, c;
    if (!elapsed)
        return;
    home_meter.ms += elapsed * HM_SAMPLE_MS;
    for (c = 0; c < NTRK; c++) {
        int32_t peak = trk[c].peak;
        uint32_t level = home_meter.level[c], clip = home_meter.clip[c], n = 0;
        trk[c].peak = 0;
        if (home_track_off(c)) {
            home_meter.level[c] = home_meter.clip[c] = 0;
            continue;
        }
        while (n < HM_SEGMENTS && peak >= threshold[n])
            n++;
        level = level > elapsed ? level - elapsed : 0u;
        home_meter.level[c] = (uint8_t)(n > level ? n : level);
        home_meter.clip[c] = n == HM_SEGMENTS ? HM_CLIP_TICKS : clip > elapsed ? (uint8_t)(clip - elapsed) : 0u;
    }
}

static int home_macro_route(const int16_t *p)
{
    return p[0] >= MS_M1 && p[0] < MS_M1 + 4 && p[1] && p[2];
}

static uint32_t routes_count(void)
{
    uint32_t c, k, n = 0;
    for (c = 0; c < NTRK; c++)
        for (k = 0; k < 4u; k++)
            n += home_macro_route(&trk[c].p[P_M1SRC + 3u * k]);
    return n;
}

static const char *home_sound_name(char b[16])
{
    sound_name(TSEL, b);
    return b[0] ? b : trk_engp(TSEL)->name;
}

static uint32_t home_graph_sig(uint32_t h)
{
    uint32_t c, k, detail = home_level(), set = home_set();
    home_read_meters();
    h = (h ^ (detail * 2u + set)) * 16777619u;
    if (!detail) {
        for (c = 0; c < NTRK; c++) {
            uint32_t state = c >= trk_live ? 2u : trk[c].p[P_MUTE] ? 1u : 0u;
            if (!state)
                state |= (uint32_t)home_meter.level[c] << 2 | (uint32_t)(home_meter.clip[c] != 0) << 6;
            state |= (uint32_t)(c == song.sel) << 7 | (uint32_t)(mut_flash[c] != 0) << 8;
            state |= trk_eng(&trk[c]) << 9;
            if (!set && home_off_flash(c)) state |= 1u << 16;
            h = (h ^ state) * 16777619u;
        }
        return set ? (h ^ routes_count() ^ (uint32_t)mac_latch << 8) * 16777619u : h ^ home_read_wave();
    }

    h = (h ^ (ui.hot_t ? ui.hot_col + 1u : 0u)) * 16777619u;
    if (set) {
        for (k = 0; k < 4u; k++)
            h = (h ^ macro_v[k]) * 16777619u;
        for (c = 0; c < NTRK; c++)
            for (k = 0; k < 4u; k++) {
                const int16_t *p = &trk[c].p[P_M1SRC + 3u * k];
                if (home_macro_route(p)) {
                    h = (h ^ (c << 24 | (uint32_t)p[0] << 16 | (uint16_t)p[2])) * 16777619u;
                    h = str_hash(h, mod_dst_name(&trk[c], p[1]));
                }
            }
    } else {
        char b[16];
        h = str_hash((h ^ song.sel) * 16777619u, home_sound_name(b));
        for (k = 0; k < 4u; k++) {
            int16_t *v;
            const param_desc_t *d = home_param(k, &v);
            h = str_hash((h ^ (uint16_t)*v) * 16777619u, d->label);
        }
        h = (h ^ TSEL->eng_req) * 16777619u;
    }
    return h;
}

enum { HM_X = PANEL_INSET, HM_W = 110, HM_DX = 114, HM_GAP = 4 };

static void home_draw_wave(uint32_t c, int32_t x, int32_t cy, int32_t amp, uint16_t ink)
{
    int32_t peak = 128;
    uint32_t start = 0;
    const int32_t width = HM_W - 12;
    const uint32_t span = 48;
    if (!home_wave.display) {
        cv_rect(x, cy, width, 1, T_LINE);
        return;
    }
    const int16_t *s = track_wave[home_wave.display - 1u][c];
    for (uint32_t i = 0; i < TRACK_WAVE_N; i++) {
        int32_t a = s[i] < 0 ? -s[i] : s[i];
        if (a > peak) peak = a;
    }
    if (peak == 128) {
        cv_rect(x, cy, width, 1, T_LINE);
        return;
    }
    for (uint32_t i = 1; i < TRACK_WAVE_N - span; i++)
        if (s[i - 1u] <= 0 && s[i] > peak / 8) {
            start = i;
            break;
        }
    int32_t py = cy - s[start] * amp / peak;
    for (uint32_t i = 1; i < span; i++) {
        int32_t yy = cy - s[start + i] * amp / peak;
        cv_line_t(x + (int32_t)(i - 1u) * (width - 1) / (int32_t)(span - 1u), py,
                  x + (int32_t)i * (width - 1) / (int32_t)(span - 1u), yy, ink, 1);
        py = yy;
    }
}

/* Choose row pitch and split any rounding remainder between the edges. */
static int32_t home_rows(int32_t *top, int32_t rows)
{
    int32_t room = panel_bottom() - *top + HM_GAP;
    int32_t pitch = room / rows;
    *top += (room - pitch * rows) / 2;
    return pitch;
}

static void graph_eco(void)
{
    uint32_t c, k, macros = home_set();
    int32_t y0 = PANEL_INSET + (macros ? 16 : 0), h = home_rows(&y0, 3);
    if (macros) {
        char b[16];
        fmt_int(b, (int32_t)routes_count());
        str_cpy(b + str_len(b), " ROUTES", 8);
        cv_text(HM_X, PANEL_INSET + CAP_IN(X, 12), &AF_X, b, T_MID);
        cv_text_r(232, PANEL_INSET + CAP_IN(X, 12), &AF_X, mac_latch ? "LATCH" : "HOLD LFO", mac_latch ? T_ACCENT : T_MID, cv_bg);
    }
    for (c = 0; c < NTRK; c++) {
        int32_t x = HM_X + (int32_t)(c % 2u) * HM_DX, y = y0 + (int32_t)(c / 2u) * h;
        int32_t wave = !macros && h >= 30 && !(ui_prefs & PREF_ANIM_OFF);
        int32_t label_y = y + (wave ? 4 : (h - HM_GAP - 12) / 2) - AF_X_CAP_Y;
        int32_t meter_y = wave ? y + h - HM_GAP - 5 : label_y + AF_X_CAP_Y + 9;
        int off = home_track_off(c), sel = c == song.sel, clip = !off && home_meter.clip[c];
        uint32_t engine = trk_eng(&trk[c]);
        char name[20] = {(char)('1' + c), '.', ' ', '\0'};
        const char *status = c >= trk_live ? "OFF" : off ? "MUTE" : clip ? "CLIP" : mut_flash[c] ? "MUT" : "";
        int32_t label_w = HM_W - 12;
        uint16_t color = sel ? T_THEME : off ? T_DIM : T_TEXT;
        str_cpy(name + 3, engine == ENGI_DRUM ? "DRUM-X" : ENGINES[engine]->name, sizeof name - 3);
        if (status[0])
            label_w -= text_w(&AF_X, status) + 4;
        cv_rect(x, y, HM_W, h - HM_GAP, T_RAISE);
        if (sel)
            cv_rect(x, y, 2, h - HM_GAP, T_THEME);
        cv_clip_text(x + 6, label_y, &AF_X, name, color, T_RAISE, label_w);
        if (!macros && home_off_flash(c)) {
            int32_t right = x + HM_W - 6, width = text_w(&AF_X, "OFF");
            cv_rect(right - width - 2, label_y + AF_X_CAP_Y - 1, width + 4, 9, HM_OFF_RED);
            cv_text_r(right, label_y, &AF_X, "OFF", 0xFFFFu, HM_OFF_RED);
        } else if (status[0]) {
            cv_text_r(x + HM_W - 6, label_y, &AF_X, status,
                      clip ? T_REC : mut_flash[c] && !off ? T_ACCENT : T_DIM, T_RAISE);
        }
        if (wave && !off) {
            int32_t top = y + 14, bottom = meter_y - 3;
            home_draw_wave(c, x + 6, (top + bottom) / 2, (bottom - top) / 2, sel ? T_THEME : T_TEXT);
        }
        for (k = 0; k < HM_SEGMENTS; k++)
            cv_rect(x + 6 + (int32_t)k * 12, meter_y, 11, 2,
                    !off && k < home_meter.level[c] ? (k == HM_SEGMENTS - 1 && clip ? T_REC : T_THEME) : T_LINE);
    }
}

static void graph_home_params(void)
{
    char sound[16];
    uint32_t k;
    int32_t top = PANEL_INSET + 18, h = home_rows(&top, 2);
    cv_text_in(HM_X, PANEL_INSET + CAP_IN(S, 16), 2 * HM_W + 4, &AF_S, home_sound_name(sound), T_TEXT, cv_bg);
    for (k = 0; k < 4u; k++) {
        int16_t *v;
        const param_desc_t *d = home_param(k, &v);
        const char *unit;
        char b[24];
        int32_t x = HM_X + (int32_t)(k % 2u) * HM_DX, y = top + (int32_t)(k / 2u) * h, w = HM_W - 12;
        int32_t f = clamp(RATIO(d, enum_rank(d, *v)), 0, 1000), ty = y + (h - HM_GAP - 12) / 2 - AF_X_CAP_Y;
        uint16_t col = ui.hot_t && ui.hot_col == k ? T_ACCENT : T_THEME;
        param_format(d, *v, b, &unit);
        if (unit)
            str_cpy(b + str_len(b), unit, sizeof b - str_len(b));
        cv_rect(x, y, HM_W, h - HM_GAP, T_RAISE);
        cv_clip_text(x + 6, ty, &AF_X, d->label, T_MID, T_RAISE, w - text_w(&AF_X, b) - 4);
        cv_text_r(x + HM_W - 6, ty, &AF_X, b, col, T_RAISE);
        cv_rect(x + 6, ty + AF_X_CAP_Y + 10, w, 2, T_LINE);
        if (f)
            cv_rect(x + 6, ty + AF_X_CAP_Y + 10, (w * f + 999) / 1000, 2, col);
    }
}

static void graph_home_routes(void)
{
    uint32_t m, c, k;
    int32_t top = PANEL_INSET, h = home_rows(&top, 2);
    int32_t line = (h - HM_GAP) / 4;
    for (m = 0; m < 4u; m++) {
        int32_t x = HM_X + (int32_t)(m % 2u) * HM_DX, y = top + (int32_t)(m / 2u) * h;
        int32_t ty = y + CAP_IN(X, line);
        uint32_t n = 0;
        uint16_t col = ui.hot_t && ui.hot_col == m ? T_ACCENT : T_THEME;
        char name[] = "M1", val[12];
        name[1] += (char)m;
        fmt_int(val, macro_v[m] * 100 / 127);
        str_cpy(val + str_len(val), "%", 2);
        cv_rect(x, y, HM_W, h - HM_GAP, T_RAISE);
        cv_text_on(x + 6, ty, &AF_X, name, col, T_RAISE);
        cv_text_r(x + HM_W - 6, ty, &AF_X, val, col, T_RAISE);
        for (c = 0; c < NTRK; c++)
            for (k = 0; k < 4u; k++) {
                const int16_t *p = &trk[c].p[P_M1SRC + 3u * k];
                if (p[0] == (int16_t)(MS_M1 + m) && p[1] && p[2] && ++n <= 3u) {
                    char b[32] = {'T', (char)('1' + c), ' ', 0};
                    str_cpy(b + 3, mod_dst_name(&trk[c], p[1]), 20);
                    str_cpy(b + str_len(b), p[2] > 0 ? " +" : " ", 3);
                    fmt_int(b + str_len(b), p[2] * 100 / 64);
                    cv_clip_text(x + 6, ty + (int32_t)n * line, &AF_X, b, T_TEXT, T_RAISE, HM_W - 12);
                }
            }
        if (!n)
            cv_text_on(x + 6, ty + line, &AF_X, "NO ROUTE", T_DIM, T_RAISE);
        else if (n > 3u) {
            char more[8] = "+";
            fmt_int(more + 1, (int32_t)n - 3);
            cv_text_on(x + 28, ty, &AF_X, more, T_MID, T_RAISE);
        }
    }
}

static void graph_home_lz(void)
{
    if (!home_level())
        graph_eco();
    else if (home_set())
        graph_home_routes();
    else
        graph_home_params();
}
