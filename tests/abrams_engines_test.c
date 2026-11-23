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

static int kit_onset(uint32_t engine)
{
    int ok = 1;
    const uint8_t notes[] = {36, 42, 46, 49, 51};
    for (uint32_t k = 0; k < NELEM(notes); k++) {
        int32_t out[CTL], before;
        ui_power_on();
        track_t *t = use_engine(0, engine);
        apply_preset_to(t, 0);
        trk_note_on(t, notes[k], 127);
        track_render(t, out, CTL);
        ok &= out[0] == 0;
        for (uint32_t i = 0; i < 6u; i++) track_render(t, out, CTL);
        before = out[CTL - 1u];
        trk_note_on(t, notes[k], 127);
        track_render(t, out, CTL);
        ok &= out[0] == before;
        ok &= energy(t, 8) > 10000;                /* the repeated hit still sounds */
    }
    return check(engine == ENGI_TR808 ? "DR-808 starts and retriggers without a sample jump" :
                                       "DR-909 starts and retriggers without a sample jump", ok);
}

static uint32_t drum_sound(track_t *t, uint32_t note)
{
    int32_t out[CTL];
    uint32_t hash = 2166136261u;
    memset(t->v, 0, sizeof t->v);
    t->rr = 0;
    vage = 0;
    trk_note_on(t, note, 100);
    for (uint32_t i = 0; i < 32u; i++) {
        track_render(t, out, CTL);
        for (uint32_t j = 0; j < CTL; j++)
            hash = (hash ^ (uint32_t)out[j]) * 16777619u;
    }
    return hash;
}

static int drum_lane_edit(uint32_t engine)
{
    static project_store_t image;
    ui_power_on();
    track_t *t = use_engine(0, engine);
    uint32_t kick = drum_sound(t, 36), snare = drum_sound(t, 38);
    for (uint32_t i = 0; i < 4u; i++)
        open_family(FAM_EDIT);
    turn(EN_SELECT, 1);
    turn(EN_K1, 10);
    turn(EN_K2, -15);
    turn(EN_K3, 6);
    int bad = check("EDIT > DRUM: SELECT chooses snare and the trims affect its sound, not the kick",
                    cur_page()->graph == GR_ABDRUM && drum_sound(t, 36) == kick && drum_sound(t, 38) != snare);
    turn(EN_K4, -60);
    int16_t level = t->p[P_LN0 + DV_SNARE];
    ab_kit_t kit = t->ab_kit;
    int rc = up_store(0, "EDITED KIT");
    project_capture(&proj_scratch);
    int packed = proj_pack(&image, &proj_scratch);
    apply_preset_to(t, 0);
    bad += check("factory preset restores default drum trims and level",
                 !t->ab_kit.delta[DV_SNARE][AB_TUNE] && t->p[P_LN0 + DV_SNARE] == 127);
    bad += check("saved user kit restores trims and level",
                 (rc == 0 || rc == 3) && !up_load(0) && !memcmp(&t->ab_kit, &kit, sizeof kit) &&
                 t->p[P_LN0 + DV_SNARE] == level && level < 127);
    apply_preset_to(t, 0);
    bad += check("saved project restores trims and level",
                 packed && proj_import(&proj_scratch, &image, sizeof image) && !project_restore_runtime(&proj_scratch) &&
                 !memcmp(&t->ab_kit, &kit, sizeof kit) && t->p[P_LN0 + DV_SNARE] == level);
    return bad;
}

static int drum_grid(uint32_t engine)
{
    ui_power_on();
    track_t *t = use_engine(0, engine);
    open_family(FAM_SEQ);
    frame();
    turn(EN_PRESET, 20);
    turn(EN_PRESET, -20);
    turn(EN_PRESET, DV_SNARE);
    int bad = check("PRESETS selects the drum lane without loading another sound",
                    ui.lane == DV_SNARE && t->eng_req == engine);
    fm1_in.notes |= 1u << key_at(1, GK_ACC);
    frame();
    tap_key(key_at(0, 4));
    fm1_in.notes = 0;
    frame();
    step_t *s = &t->step[4];
    bad += check("the selected lane gets an accented snare on step five",
                    s->time == ST_NOTE && s->hit == (1u << DV_SNARE) && s->acc == s->hit && s->n == 0);
    energy(t, 800);
    seq_step(t, s, div_samples((uint32_t)t->p[P_SDIV]), 0);
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].note == 38u) break;
    bad += check("sequenced snare is audible", i < NVOICE && energy(t, 8) > 10000);
    tap_key(key_at(0, 4));
    bad += check("toggling the step removes its snare and accent", !s->hit && !s->acc);
    turn(EN_SELECT, 1);
    turn(EN_PRESET, DV_HATO - DV_SNARE);
    tap_key(key_at(0, 4));
    bad += check("SELECT still opens NOTE, where PRESETS can pick an open hat",
                 cur_page()->id[0] == 4u && s->hit == (1u << DV_HATO) && t->eng_req == engine);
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
        if (i < 2u) t->step[0].hit = t->step[0].acc = 1u << DV_SNARE;
    }
    project_capture(&proj_scratch);
    int ok = proj_pack(&image, &proj_scratch) && proj_import(&decoded, &image, sizeof image);
    ui_power_on();
    if (ok) ok = !project_restore_runtime(&decoded);
    for (i = 0; ok && i < NPART; i++)
        ok = trk[i].eng_req == ENGINES_USED[i] && trk[i].p[P_REV] == 33 + (int32_t)i &&
             trk[i].p[P_LEVEL] == 80 + (int32_t)i && trk[i].step[0].note[0] == 48u + i &&
             (i >= 2u || (trk[i].step[0].hit == (1u << DV_SNARE) && trk[i].step[0].acc == trk[i].step[0].hit));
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

static void render_303_after_808(int32_t *out, int kick)
{
    ui_power_on();
    track_t *t = &trk[0];
    set_engine_of(t, ENGI_TR808);
    events_block(CTL);
    if (kick)
        trk_note_on(t, 36, 105);
    energy(t, 8);
    set_engine_of(t, ENGI_TB303);
    for (uint32_t i = 0; i < XF_ENG + 1u; i++) {
        events_block(CTL);
        energy(t, 1);
    }
    trk_note_on(t, 48, 100);
    for (uint32_t i = 0; i < 32u; i++) {
        events_block(CTL);
        track_render(t, out + i * CTL, CTL);
    }
}

static int engine_switch_audio(void)
{
    int32_t idle[32 * CTL], playing[32 * CTL];
    render_303_after_808(idle, 0);
    render_303_after_808(playing, 1);
    unsigned long long sum = 0;
    for (uint32_t i = 0; i < NELEM(idle); i++)
        sum += (uint32_t)abs(idle[i]);
    return check("BL-303 sounds the same switching from a ringing DR-808 kick or a silent kit",
                 sum > 10000 && !memcmp(idle, playing, sizeof idle));
}

static void render_juno_exit(int32_t *out, int intermediate)
{
    ui_power_on();
    track_t *t = &trk[0];
    set_engine_of(t, ENGI_JUNO106);
    t->p[P_E7] = 0;
    events_block(CTL);
    trk_note_on(t, 60, 100);
    energy(t, 12);
    if (intermediate)
        set_engine_of(t, ENGI_TR808);
    set_engine_of(t, ENGI_TR909);
    events_block(CTL);
    track_render(t, out, CTL);
}

static int rapid_engine_switch(void)
{
    int32_t direct[CTL], skipped[CTL];
    render_juno_exit(direct, 0);
    render_juno_exit(skipped, 1);
    return check("skipping over DR-808 still fades Juno with its own sound", !memcmp(direct, skipped, sizeof direct));
}

static int engine_switch_during_dip(void)
{
    ui_power_on();
    track_t *t = &trk[0];
    set_engine_of(t, ENGI_JUNO106);
    events_block(CTL);
    trk_note_on(t, 60, 100);
    energy(t, 12);
    t->p[P_E3] = 3;
    events_block(CTL);
    set_engine_of(t, ENGI_TR808);
    for (uint32_t i = 0; i < XF_DIP; i++) {
        events_block(CTL);
        energy(t, 1);
    }
    events_block(CTL);
    trk_note_on(t, 36, 100);
    return check("a switch during a control dip plays the new kit as soon as the fade ends",
                 t->engine == ENGI_TR808 && energy(t, 12) > 10000);
}

static int dance_bank(uint32_t engine, uint32_t first)
{
    uint32_t sig[16], n = 0;
    int ok = 1;
    for (uint32_t p = first; p < ENGINES[engine]->npresets; p++) {
        int32_t out[CTL], peak = 0;
        uint32_t hash = 2166136261u;
        ui_power_on();
        track_t *t = use_engine(0, engine);
        apply_preset_to(t, p);
        t->xf_on = 0;
        const preset_t *preset = &ENGINES[engine]->presets[p];
        uint32_t note = PR_TAG(preset) == PT_BASS ? 36 : 60;
        trk_note_on(t, note, 104);
        if (!PR_MONO(preset) && (PR_TAG(preset) == PT_KEYS || PR_TAG(preset) == PT_PAD)) {
            trk_note_on(t, note + 3, 96);
            trk_note_on(t, note + 7, 96);
        }
        for (uint32_t b = 0; b < 460u; b++) {
            track_render(t, out, CTL);
            for (uint32_t i = 0; i < CTL; i++) {
                int32_t a = abs(out[i]);
                if (a > peak) peak = a;
                hash = (hash ^ (uint32_t)out[i]) * 16777619u;
            }
        }
        printf("  %s %-12s dry peak %d\n", ENGINES[engine]->name, preset->name, peak);
        ok &= peak > 250;
        for (uint32_t i = 0; i < n; i++) ok &= hash != sig[i];
        sig[n++] = hash;
        ok &= favorite_set(engine, p, 1) && favorite_has(engine, p) && !favorite_has(engine, 0);
    }
    return check("new dance presets sound distinct and can all be favorited", ok);
}

int main(void)
{
    uint32_t voices;
    int bad = drum_choke(ENGI_TR808) + drum_choke(ENGI_TR909);
    bad += kit_onset(ENGI_TR808) + kit_onset(ENGI_TR909);
    bad += drum_grid(ENGI_TR808) + drum_grid(ENGI_TR909);
    bad += drum_lane_edit(ENGI_TR808) + drum_lane_edit(ENGI_TR909);
    unsigned long long dry = poly_sound(ENGI_JUNO106, 0, 0, &voices);
    bad += check("Juno supports six sounding voices", voices == 6u && dry > 10000);
    unsigned long long wet = poly_sound(ENGI_JUNO106, 0, 2, &voices);
    bad += check("Juno's Chorus II changes rendered output", wet > 10000 && wet != dry);
    dry = poly_sound(ENGI_PROPHET5, 0, 0, &voices);
    bad += check("Prophet allocates up to five voices", voices == 5u && dry > 10000);
    wet = poly_sound(ENGI_PROPHET5, 110, 0, &voices);
    bad += check("Prophet Poly-Mod changes audio with A pitch as destination", wet > 10000 && wet != dry);
    bad += dance_bank(ENGI_JUNO106, J106_GARAGE);
    bad += dance_bank(ENGI_PROPHET5, PR5_GARAGE);
    bad += mixed_project();
    bad += kit_decay_punch();
    bad += engine_switch_audio();
    bad += rapid_engine_switch();
    bad += engine_switch_during_dip();
    return bad ? 1 : 0;
}
