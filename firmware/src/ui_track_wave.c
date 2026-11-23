/* SPDX-License-Identifier: GPL-3.0-only */
/* The UI requests windows of dry audio from fx.c. The mixer fills the bank
 * not on display; silent tracks leave their pre-cleared samples untouched. */
static struct {
    uint32_t ms, sig;
    uint8_t display, pending, mask;
} wave_ui;

static uint32_t read_track_wave(uint32_t mask)
{
    uint32_t now = fm1_ms, age = now - wave_ui.ms;
    if (mask != wave_ui.mask || age > 96u)
        wave_ui.display = 0;
    if (!mask || (ui_prefs & PREF_ANIM_OFF)) {
        wave_ui.display = 0;
        wave_ui.mask = 0;
        return 0;
    }
    if (!track_wave_request && (age >= 32u || mask != wave_ui.mask)) {
        uint32_t bank = wave_ui.pending;
        if (bank && mask == wave_ui.mask && age <= 96u) {
            uint32_t hash = 2166136261u;
            for (uint32_t c = 0; c < NTRK; c++)
                if ((mask >> c) & 1u)
                    for (uint32_t i = 0; i < TRACK_WAVE_N; i++)
                        hash = (hash ^ (uint16_t)track_wave[bank - 1u][c][i]) * 16777619u;
            wave_ui.display = (uint8_t)bank;
            wave_ui.sig = hash;
        }
        bank = bank == 1u ? 2u : 1u;
        for (uint32_t c = 0; c < NTRK; c++)
            if ((mask >> c) & 1u)
                memset(track_wave[bank - 1u][c], 0, sizeof track_wave[0][0]);
        wave_ui.ms = now;
        wave_ui.pending = (uint8_t)bank;
        wave_ui.mask = (uint8_t)mask;
        __asm__ volatile("" ::: "memory");              /* finish clearing the bank before the audio ISR may use it */
        track_wave_request = (uint8_t)(mask << 2 | bank);
    }
    return wave_ui.display ? wave_ui.sig : 0;
}

static void draw_track_wave(uint32_t c, int32_t x, int32_t width, int32_t cy, int32_t amp,
                            uint16_t ink, uint16_t axis)
{
    int32_t peak = 128;
    uint32_t start = 0;
    const uint32_t span = 48;
    if (!wave_ui.display) {
        cv_rect(x, cy, width, 1, axis);
        return;
    }
    const int16_t *s = track_wave[wave_ui.display - 1u][c];
    for (uint32_t i = 0; i < TRACK_WAVE_N; i++) {
        int32_t a = s[i] < 0 ? -s[i] : s[i];
        if (a > peak) peak = a;
    }
    if (peak == 128) {
        cv_rect(x, cy, width, 1, axis);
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
