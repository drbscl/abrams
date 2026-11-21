/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Legacy per-track text for project LY blocks and the editor's LYRIC command. */
#define LYR_LEN 64u
static char lyr_txt[NTRK][LYR_LEN] __attribute__((section(".pool")));

static void lyr_set(uint32_t k, const char *s)
{
    char *dst = lyr_txt[k % NTRK];
    uint32_t i = 0;
    if (s)
        for (; i + 1u < LYR_LEN && s[i]; i++)
            dst[i] = s[i] >= 32 && s[i] <= 126 ? s[i] : ' ';
    for (; i < LYR_LEN; i++)
        dst[i] = 0;
}

static const char *lyr_get(uint32_t k) { return lyr_txt[k % NTRK]; }
