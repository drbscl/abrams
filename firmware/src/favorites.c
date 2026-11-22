/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
#define FELUCCA_FAVORITES 1
/* Stable engine/preset references; fixed capacity independent of optional engines. */
typedef struct {
    uint8_t factory[16][32]; /* engine 0..15, preset 0..255 */
    uint32_t user, filter;
} favorites_t;
static favorites_t favorites;
/* Appended engines use high bytes of retired rows, beyond any of their factory presets.
 * This keeps PER4 and the backup protocol unchanged. The last byte retains presets 0–7. */
static uint8_t *favorite_factory_byte(uint32_t engine, uint32_t preset)
{
    static const uint8_t retired_row[] = {ENGI_VOICE, ENGI_ANIMAL, ENGI_PHYS, ENGI_TRIO, ENGI_GRAIN};
    if (engine >= ENGI_TB303 && engine < NENGINES)
        return preset < 16u ? &favorites.factory[retired_row[engine - ENGI_TB303]][31 - preset / 8u] : 0;
    return engine < ENGI_PREFS && preset < 256u ? &favorites.factory[engine][preset / 8u] : 0;
}
static int favorite_has(uint32_t engine, uint32_t preset)
{
    if (engine == NENGINES)
        return preset < UP_SLOTS && ((favorites.user >> preset) & 1u);
    const uint8_t *b = favorite_factory_byte(engine, preset);
    return b && ((*b >> (preset % 8u)) & 1u);
}
static int favorite_set(uint32_t engine, uint32_t preset, int on)
{
    uint8_t *b = engine == NENGINES ? 0 : favorite_factory_byte(engine, preset);
    if (engine == NENGINES ? preset >= UP_SLOTS : !b)
        return 0;
    if (favorite_has(engine, preset) == !!on) return 0;
    if (engine == NENGINES) {
        if (on) favorites.user |= 1u << preset;
        else favorites.user &= ~(1u << preset);
    } else {
        if (on) *b |= (uint8_t)(1u << (preset % 8u));
        else *b &= (uint8_t)~(1u << (preset % 8u));
    }
    return 1;
}
