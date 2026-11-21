/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static track_t *use_engine(uint32_t track, uint32_t engine)
{
    track_t *t = &trk[track];
    set_engine_of(t, engine);
    t->engine = t->eng_req;
    t->xf_on = 0;
    return t;
}

static unsigned long long energy(track_t *t, uint32_t blocks)
{
    unsigned long long sum = 0;
    int32_t buf[CTL];
    for (uint32_t b = 0; b < blocks; b++) {
        track_render(t, buf, CTL);
        for (uint32_t i = 0; i < CTL; i++) sum += (uint32_t)abs(buf[i]);
    }
    return sum;
}

static int drum_choke(uint32_t engine)
{
    uint32_t i;
    ui_power_on();
    track_t *t = use_engine(0, engine);
    trk_note_on(t, 46, 112);
    trk_note_off(t, 46);
    unsigned long long open = energy(t, 30);
    int bad = check("drum open hat survives note-off and produces audio", open > 10000);
    trk_note_on(t, 42, 110);
    energy(t, 32);
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].note == 46) break;
    bad += check("closed hat chokes an open hat", i == NVOICE);
    energy(t, 800);
    t->p[P_LN0 + AB_BELL] = 0;
    trk_note_on(t, 49, 116);
    bad += check("a muted cymbal lane contributes no audio after the other hits finish", energy(t, 120) == 0);
    return bad;
}

static unsigned long long poly_sound(uint32_t engine, int16_t setting, int16_t dest, uint32_t *poly)
{
    ui_power_on();
    memset(juno_chor, 0, sizeof juno_chor);
    track_t *t = use_engine(0, engine);
    t->p[P_E7] = dest;
    if (engine == ENGI_PROPHET5) t->p[P_E6] = setting;
    for (uint32_t i = 0; i < 6u; i++) trk_note_on(t, 48u + 3u * i, 100);
    *poly = 0;
    for (uint32_t i = 0; i < NVOICE; i++) *poly += t->v[i].active;
    return energy(t, 256);
}

static int mixed_project(void)
{
    static const uint8_t ENGINES_USED[NPART] = {ENGI_TR808, ENGI_TR909, ENGI_TB303, ENGI_JUNO106, ENGI_PROPHET5, ENGI_FM6};
    static project_store_t image;
    static project_t decoded;
    uint32_t i;
    ui_power_on();
    for (i = 0; i < NPART; i++) {
        track_t *t = use_engine(i, ENGINES_USED[i]);
        t->p[P_REV] = (int16_t)(33u + i);
        t->p[P_LEVEL] = (int16_t)(80u + i);
        t->step[0] = (step_t){{(uint8_t)(48u + i)}, 1, ST_NOTE, (uint8_t)(i & SF_ACCENT), 96};
    }
    project_capture(&proj_scratch);
    int ok = proj_pack(&image, &proj_scratch) && proj_import(&decoded, &image, sizeof image);
    ui_power_on();
    if (ok) ok = !project_restore_runtime(&decoded);
    for (i = 0; ok && i < NPART; i++)
        ok = trk[i].eng_req == ENGINES_USED[i] && trk[i].p[P_REV] == 33 + (int32_t)i &&
             trk[i].p[P_LEVEL] == 80 + (int32_t)i && trk[i].step[0].note[0] == 48u + i;
    return check("all six instruments, mixer levels, sends and sequence survive save/load", ok);
}

static int kit_decay_punch(void)
{
    ui_power_on();
    track_t *kit = use_engine(0, ENGI_TR909), *synth = use_engine(1, ENGI_JUNO106);
    int16_t decay = kit->p[P_E1], attack = kit->p[P_E3], synth_decay = synth->p[P_DEC];
    pfx_tgt = 2;
    pfx_block(CTL, PF_BIT(PF_DSHT));
    int ok = kit->p[P_E1] < decay && kit->p[P_E3] == attack && synth->p[P_DEC] == synth_decay;
    pfx_end();
    return check("DRM-only decay punch shortens the kit without changing attack or the synth",
                 ok && kit->p[P_E1] == decay && kit->p[P_E3] == attack);
}

int main(void)
{
    uint32_t voices;
    int bad = drum_choke(ENGI_TR808) + drum_choke(ENGI_TR909);
    unsigned long long dry = poly_sound(ENGI_JUNO106, 0, 0, &voices);
    bad += check("Juno supports six sounding voices", voices == 6u && dry > 10000);
    unsigned long long wet = poly_sound(ENGI_JUNO106, 0, 2, &voices);
    bad += check("Juno's Chorus II changes rendered output", wet > 10000 && wet != dry);
    dry = poly_sound(ENGI_PROPHET5, 0, 0, &voices);
    bad += check("Prophet allocates up to five voices", voices == 5u && dry > 10000);
    wet = poly_sound(ENGI_PROPHET5, 110, 0, &voices);
    bad += check("Prophet Poly-Mod changes audio with A pitch as destination", wet > 10000 && wet != dry);
    bad += mixed_project();
    bad += kit_decay_punch();
    return bad ? 1 : 0;
}
