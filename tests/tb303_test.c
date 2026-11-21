/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int test_phrase(uint32_t bpm)
{
    int32_t buf[CTL], peak = 0;
    uint32_t i, j, a, period;
    int32_t start, env;
    track_t *t;
    voice_t *v;
    ui_power_on();
    t = &trk[0];
    v = &t->v[0];
    set_engine_of(t, ENGI_TB303);
    t->engine = t->eng_req;
    t->xf_on = 0;
    track_defaults_steps(t);
    t->p[P_SLEN] = 4;
    t->step[0] = (step_t){{45}, 1, ST_NOTE, SF_SLIDE, 96};
    t->step[1] = (step_t){{57}, 1, ST_NOTE, SF_ACCENT, 96};
    t->step[2] = (step_t){{50}, 1, ST_NOTE, 0, 96};
    song.g[G_BPM] = (int16_t)bpm;
    period = div_samples((uint32_t)t->p[P_SDIV]);
    seq_step(t, &t->step[0], period, SEQ_ROLLED);
    for (i = 0; i < period / CTL; i++) {
        track_render(t, buf, CTL);
        for (j = 0; j < CTL; j++) {
            int32_t x = abs(buf[j]);
            if (x > peak) peak = x;
        }
    }
    a = v->age;
    start = v->pitch_cur;
    env = v->s[4];
    t->seq_idx = 1;
    seq_step(t, &t->step[1], period, SEQ_ROLLED);
    int bad = check("acid: the slide retains the sounding voice and applies destination accent",
                    v->gate && v->age == a && v->pitch_cur == start && v->pitch16 == start + 12 * 16 &&
                    v->s[4] == env && v->mvel == 127u);
    for (i = 0; i < 48; i++) track_render(t, buf, CTL);
    bad += check("acid: audible voice; midway through the slide with accent applied",
                 peak > 256 && v->pitch_cur > start && v->pitch_cur < v->pitch16 && v->s[5] > 10000);
    for (; i < 88; i++) track_render(t, buf, CTL);
    bad += check("acid: pitch reaches the destination at about 60 ms", v->pitch_cur == v->pitch16);
    t->seq_idx = 2;
    seq_step(t, &t->step[2], period, SEQ_ROLLED);
    bad += check("acid: an unslid note retriggers the envelope", v->gate && v->age != a && v->s[4] == 32767);
    return bad;
}

static int test_acid_project(void)
{
    static project_store_t img;
    static project_t restored;
    persist_t settings_img = {0};
    ui_power_on();
    track_t *t = &trk[5];
    set_engine_of(t, ENGI_TB303);
    apply_preset_to(t, 1);
    t->p[P_E1] = 81;
    t->step[0] = (step_t){{44}, 1, ST_NOTE, SF_ACCENT | SF_SLIDE, 96};
    project_capture(&proj_scratch);
    int ok = proj_pack(&img, &proj_scratch) && proj_import(&restored, &img, sizeof img);
    if (ok) ok = !project_restore_runtime(&restored);
    int bad = check("acid: track six restores engine, factory program, cutoff and step flags",
                    ok && t->eng_req == ENGI_TB303 && t->preset == 1 && t->p[P_E1] == 81 &&
                    (t->step[0].flags & (SF_ACCENT | SF_SLIDE)) == (SF_ACCENT | SF_SLIDE));
    favorites.factory[ENGI_PREFS][20] = 3;
    favorite_set(ENGI_TB303, 1, 1);
    settings_export(&settings_img);
    memset(&favorites, 0, sizeof favorites);
    ok = settings_import(&settings_img, sizeof settings_img);
    bad += check("acid: favorite survives reload without changing the saved UI skin",
                 ok && favorite_has(ENGI_TB303, 1) && favorites.factory[ENGI_PREFS][20] == 3);
    return bad;
}

int main(void)
{
    int bad = test_phrase(86);
    bad += test_phrase(154);
    bad += test_acid_project();
    return bad ? 1 : 0;
}
