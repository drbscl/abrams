/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT 0.9.4) DRUM-X draws its own creature on EDIT's SOUND and HOME's BEING. Its kit
 * fills EDIT > KIT and SOUND 1..4, the colony staying on KIT 2, KIT 3 and X-MOD.
 * The line art is antialiased (ui_organic.c og_line), in the beings' thermal colours (bg_col: heat_col; GREY and
 * MONO their greys). It uses small point tables (int8) and synthesis state the UI already reads; nothing in the
 * audio path. Each creature's time runs with its level, so it rests in silence.
 *   DRUM-X  the kit as a colony of small beings with eyes and a mouth, standing as a drum kit does: the kick large in
 *           the middle (its core hot), the snare flat on its stand, the toms on little legs, the hi-hat two shells (CH
 *           together, OH the top one lifted, its mouth open), the crash on a long stem and the cowbell a small head (BELL),
 *           the clap two little ones clapping together, the rim (RS) a spark on the snare's edge. A hit squashes its
 *           being (springing back), shuts its eyes and opens its mouth in a shout, as hard as the hit (the lane's own
 *           envelope: its velocity, its accent; it recovers with the sound's DECAY): a GHOST a small squash, a FLAM two
 *           (its hit to come a shadow), a ratchet repeated squashes. On EDIT > KIT (EDIT 1) the sound last struck named
 *           over it; on SOUND 1..4 the sound edited lit and named; HOME's BEING for a DRUM track. KIT 2, KIT 3 and
 *           X-MOD keep the colony of 0.5 (ui_being.c graph_colony: a being per sound, in two rows).
 * (JIANT 0.9.6) Six more, ported from the approved mock-up (the family's): line art in the same thermal colours (the JIANT
 * palette: DRUM-X's ramp, the mock-up's; the others as the beings), each moving only with its sound, the bichos' face
 * (vx_face) and outline (vx_blob) shared with DRUM-X's beings:
 *   ANALOG  CÉLULA: a cell whose membrane (three isotherms) is two cycles of the oscillators (WAVE, MORPH, DETUNE, MIX,
 *           NOISE, INT) through the filter (CUT on the note, RES) and DRIVE, in polar form; spikes where DRIVE clips it, a
 *           ring at CUT glowing and spreading with RES, cilia with NOISE, the two oscillators orbiting at DETUNE's beat
 *   FM6     COLONIA: the six operators as bichos wired as the algorithm (FM6_CELL, fm6_routes: carriers on the output's
 *           floor, modulators above), each as large and hot as its LEVEL times its envelope now (the sounding notes'),
 *           its spikes its RATIO, pulses down the wires, FB a curled tail; on EDIT, on OPERATOR / OPERATOR 2 (the
 *           operator picked in the accent, DETUNE a shimmer) and HOME. OP ENV: the envelope, its bicho riding it
 *   WHEEL   TUBÍCOLAS: nine tube worms, one a drawbar, as tall as its level (the digits under them), their crowns as
 *           many tentacles as the harmonic; the rotor a current bending them (its real phase and speed), PERC the
 *           worm it strikes, CLICK bubbles, DUST motes
 *   NOISE   ENJAMBRE: a swarm of protozoa round a queen with a face: COLOR their walk (white jitter .. brown drift), FREQ
 *           their swirl and the ring they keep, PEAK how tight; DUST's impulses flare them; LFSR / META the register
 *           marching in columns, one a bit
 *   PHASE   CARACOL: a snail whose shell's chambers sit at the bent phase (WAVE / WAVE2 at DCW, crowding where it
 *           rushes), the foot's sole the wave, FB frays the spiral, SUB its outer whorl, the eyestalks pulling in on a
 *           note; the second line a little one following (RING a thread)
 *   LOFI    ORGANISMO DE CIRCUITO: a caterpillar whose two skins are the last 256 samples out (the scope's: nothing more
 *           from the audio), 8 segments the byte's bits (BYTE: the highest next to the head; the legs lift with their bit,
 *           the antennae the two lowest), lit by the wave's level elsewhere (FLOAT, PLS TRI SAW NOIS WRAM). (0.9.10, V1
 *           "DIP") CHIP sets how far it has turned into a chip, gliding there (~0.6 s): 8BIT / FULL the organism, 4BIT and
 *           STEP half way, 4B/2 nearly, 1BIT a DIP seen from above (back and belly the long edges, the back legs the top
 *           row of pins and the front ones the bottom row, each jutting with its bit, the rings the die's pads, the head
 *           folded into the notch with pin 1's dot, the wave two traces on the die), its skins stair-stepped to the bits.
 *           The other knobs: DUTY the rings' width, ALGO the formula's bits on the back (on the chip a ROM), WAV# the
 *           table as spines, CRUSH / GRIT a stutter (the drawing held 1..6 frames) and flat steps on the skin, VAR the
 *           segments scrambled, DECAY (STEP) the rings dimming as the 4-bit volume falls, MOTION the crawl's speed, VIB a
 *           wave and a shiver, FEEDBK two echoes of older samples, BEND the segments crowding to the head, MASK the
 *           picture torn in bands, LOOP the segments repeating and the tail curling; the FILTER: LP as it was, HP the
 *           insides gone and cilia growing with CUT, BP only the body's middle, COMB a double skin, a closed CUT blurring
 *           and swelling it, RES ringing contours and the peak's ring; DIST the skin clipped with spikes, MORPH the head's
 *           species
 * Each takes a rectangle (vx_draw: EDIT's left panel, HOME's middle, or a whole panel) and scales to it.
 * State: vxs (in the pool: no global of the RAM region moves). MENU > ANIM OFF: they rest. */
#define VX_POOL __attribute__((section(".pool")))
#define VX_CODE __attribute__((noinline))                 /* (each creature its own function: its size on its own) */
enum { VX_DRUM, VX_ANALOG, VX_FM6, VX_WHEEL, VX_NOISE, VX_PHASE, VX_LOFI, VX_NE };
#define VX_NSW 56                                        /* NOISE's swarm (the mock-up's 84: its cost) */
typedef struct { int32_t cx, cy, s; } vxf_t;            /* a unit (Q4: 16) -> Q4 px: c + u * s / 256 */
static struct {
    uint32_t fr[VX_NE];                                  /* the frame each creature ran */
    int32_t en[VX_NE];                                   /* its level now (0..256) */
    uint32_t mt[VX_NE], ms[VX_NE];                       /* (0.9.6) the mock-up's time (Q8 frames, 30 a second: with the sound), ms */
    uint32_t nage[VX_NE], nms[VX_NE];                    /* .. the newest note seen (voice_t.age), when it came (fm1_ms) */
    int16_t wv[256];                                     /* ANALOG's / PHASE's two cycles; LOFI's last 256 samples out (Q12) */
    int16_t sw[VX_NSW][5];                               /* NOISE: the swarm (x y vx vy Q8 units, its flare Q8) */
    uint32_t rs, swt;                                    /* .. its random state, the mock-up frames it has run */
    uint32_t rph[2], bub[9], fhold;                      /* WHEEL: the rotors as last seen sounding, CLICK's bubbles; OP ENV's hold */
    int16_t bd[8];                                       /* LOFI: the byte's bits, slewed (0..256) */
    uint32_t crawl, cmt;                                 /* .. its crawl (16-bit turns), the time it was taken at */
    int16_t lm;                                          /* .. (0.9.10) the morph to the chip (Q8, gliding to CHIP's; -1 unset) */
    uint8_t lst;                                         /* .. the mock-up frame its samples were last taken (the stutter) */
    int16_t dal, frel;                                   /* lines drawn this much fainter (256 - alpha); OP ENV: the release from */
    uint8_t age[8], last;                                /* DRUM-X: each lane's age seen; the lane struck last */
    uint32_t hitm[8], tl[8], kms;                        /* .. its last hit (fm1_ms), its being's time; the ms drawn */
    uint8_t kc;                                          /* .. drawing it (its colours: vx_col) */
} vxs VX_POOL;

/* DRUM-X's beings in the thermal ramp of the mock-up the kit was chosen from (cyan blue violet red orange yellow white:
 * the 0.6's, the JIANT palette); every other palette as the beings (bg_col) */
static const uint8_t VK_HP[8] = {0, 26, 51, 82, 118, 154, 200, 255};
static const uint16_t VK_HC[8] = {0x13D4u, 0x2DFCu, 0x4B5Fu, 0x8B7Fu, 0xFA49u, 0xFC43u, 0xFE87u, 0xFFFFu};
/* DX7-inspired panel colours, neutralized for GREY and MONO. */
static uint16_t vx_fm_ink(uint16_t c)
{
    return ux.mono || settings.palette == UI_BW_INDEX ? ux_gray(ux_luma(c) >> 3) : c;
}

static uint16_t vx_col(int32_t h)
{
    uint32_t k = 0;
    if (vxs.kc == 2u)
        return h < -1 ? vx_fm_ink(0xAFE9u) :
               ux_mix(vx_fm_ink(0x2145u), vx_fm_ink(0x9FCAu), 22 + clamp(h, 0, 255) * 78 / 255);
    if (h < -1)                                          /* (0.9.6: -2 the theme's: the operator picked, the mock-up's) */
        return T_THEME;
    if (h < 0)                                           /* (a muted sound: dim, as the colony's) */
        return ux.mono || settings.palette == UI_BW_INDEX ? ux_gray(ux_luma(T_DIM) >> 3) : T_DIM;
    h = clamp(h, 0, 255);
    if (!vxs.kc || settings.palette != UI_JIANT_INDEX)
        return bg_col(h);
    while (k < 6u && h > VK_HP[k + 1u]) k++;
    return ux_mix(VK_HC[k], VK_HC[k + 1u], (h - VK_HP[k]) * 100 / (VK_HP[k + 1u] - VK_HP[k]));
}
static void vx_line(const vxf_t *f, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t h)
{
    int32_t X0 = f->cx + ((x0 * f->s) >> 8), Y0 = f->cy + ((y0 * f->s) >> 8);
    int32_t X1 = f->cx + ((x1 * f->s) >> 8), Y1 = f->cy + ((y1 * f->s) >> 8);
    og_line_a(X0, Y0, X1, Y1, vx_col(h), 256 - vxs.dal);
}
/* a smooth curve through n points (Q4 units, x y pairs): quadratic arcs from midpoint to midpoint, each point their
 * control; closed or open (from the first point to the last). vx_bez: its 1 + 3 e points into o (e: its arcs, returned) */
static uint32_t vx_bez(const int32_t *p, uint32_t n, int closed, int32_t *o)
{
    uint32_t i, k, e = closed ? n : n - 1u;
    for (i = 0; i < e; i++, o += 6) {
        const int32_t *a = &p[2u * (i ? i - 1u : (closed ? n - 1u : 0u))], *b = &p[2u * i], *c = &p[2u * ((i + 1u) % n)];
        int32_t x0 = (a[0] + b[0]) / 2, y0 = (a[1] + b[1]) / 2, x1 = (b[0] + c[0]) / 2, y1 = (b[1] + c[1]) / 2;
        if (!closed && i == 0u) { x0 = b[0]; y0 = b[1]; }
        if (!closed && i + 1u == e) { x1 = c[0]; y1 = c[1]; }
        if (i == 0u) { o[0] = x0; o[1] = y0; }
        for (k = 1; k <= 3u; k++) {
            int32_t t = (int32_t)k * 85, u = 256 - t;   /* (t / 256: thirds) */
            o[2u * k] = k == 3u ? x1 : (u * u * x0 + 2 * u * t * b[0] + t * t * x1) >> 16;
            o[2u * k + 1u] = k == 3u ? y1 : (u * u * y0 + 2 * u * t * b[1] + t * t * y1) >> 16;
        }
    }
    return e;
}
static void vx_curve(const vxf_t *f, const int32_t *p, uint32_t n, int closed, int32_t h)
{
    int32_t o[2 * 49];                                   /* (16 points closed at most) */
    uint32_t i, e = 3u * vx_bez(p, n, closed, o);
    for (i = 0; i < e; i++)
        vx_line(f, o[2u * i], o[2u * i + 1u], o[2u * i + 2u], o[2u * i + 3u], h);
}
/* an ellipse (Q4 units), n sides, its top at angle a0 .. a1 (16-bit turns) */
static void vx_arc(const vxf_t *f, int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t a0, uint32_t a1, uint32_t n,
                   int32_t h)
{
    uint32_t i;
    int32_t px = 0, py = 0;
    for (i = 0; i <= n; i++) {
        uint32_t a = a0 + (uint32_t)(((uint64_t)(a1 - a0) * i) / n);
        int32_t x = cx + ((rx * og_cos(a)) >> 15), y = cy + ((ry * og_sin(a)) >> 15);
        if (i) vx_line(f, px, py, x, y, h);
        px = x;
        py = y;
    }
}
static uint32_t vx_rnd(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return *r; }
/* the level of track t now (0..256: its part's peak, slewed: a hit at once, a quick fall), k: which drawing; its time
 * runs with it (once a frame) */
static int32_t vx_level(const track_t *t, uint32_t k, int32_t en_home)
{
    uint32_t dm = fm1_ms - vxs.ms[k];
    int32_t v;
    if (ui.frame == vxs.fr[k])
        return vxs.en[k];
    vxs.fr[k] = ui.frame;
    vxs.ms[k] = fm1_ms;
    if (dm > 100u) dm = 100u;                            /* (a pause: no jump) */
    if (vxs.en[k])                                       /* (0.9.6) the mock-up's time: 30 frames a second while it sounds */
        vxs.mt[k] += dm * 7680u / 1000u;
    if (ui_prefs & PREF_ANIM_OFF)
        return vxs.en[k] = 0;                            /* (ANIM OFF: at rest) */
    if (en_home >= 0)
        v = en_home;                                     /* (HOME: its own, eco_step's) */
    else {
        v = ((track_t *)t)->peak * 256 / 7000;
        ((track_t *)t)->peak = 0;
        v = v > 256 ? 256 : v;
        v = v > vxs.en[k] ? v : vxs.en[k] + (v - vxs.en[k] - 2) / 3;
    }
    v = v > 4 ? v : 0;                                   /* (HOME's level rests a little above 0: silence) */
    vxs.en[k] = v;
    return v;
}

/* ------------------------------------------------------------------------------------------------ DRUM-X --- */
/* the kit as a colony of small beings (units ~124 x 90: x right, y down, the floor at 40), each drum one with eyes and
 * a mouth: the kick large in the middle, the snare flat on its stand, the toms on little legs, the hi-hat two shells,
 * the crash on a long stem, the cowbell a small head over the kick, the clap two little ones clapping */
enum { VK_KICK, VK_SNARE, VK_CLAP, VK_HATC, VK_HATO, VK_TOM, VK_RIM, VK_BELL };
/* 256 * 2^(-ms / half), Q8 (the squash's fall) */
static int32_t vx_fall(uint32_t ms, uint32_t half)
{
    uint32_t n = ms / half;
    int32_t v;
    if (n > 8u) return 0;
    v = 256 >> n;
    return v - (int32_t)((uint32_t)v * (ms % half) / (2u * half));
}
/* a being's outline (ui_being.c bg_outline's, its lobes 3, the spikes' sharpness 4), squashed: at (x, y), radius r
 * (Q4 units), x stretched by ax / 256, then scaled sx sy / 256 about x and its foot (by: y's place after the squash) */
typedef struct { int32_t x, y, by, ax, sx, sy, sp, len, wob, rip, lob, shp; } vxb_t;   /* (0.9.6: lob lobes, shp 4 or 1) */
static void vx_blob(const vxf_t *f, const vxb_t *b, int32_t r, int outer, uint32_t t, uint32_t nv, int32_t h)
{
    uint32_t i, lb = (uint32_t)b->lob;
    int32_t px = 0, py = 0;
    for (i = 0; i <= nv; i++) {
        uint32_t th = (i % nv) * 65536u / nv;
        int32_t rr = r + ((((r * b->wob) >> 8) * ((9175 * og_sin(lb * th + t) + 3932 * og_sin((lb + 2u) * th - 2u * t)) >> 15)) >> 15), x, y;
        if (outer) {
            int32_t c2 = og_sin(((uint32_t)b->sp * th >> 1) + 0x4000u), p = c2 > 0 ? c2 : 0;
            if (b->shp > 1) {
                p = (p * p) >> 15;
                p = (p * p) >> 15;                       /* (c2^4) */
            }
            rr += (((((r * b->len) >> 8) * p) >> 15) * 26) >> 4;
            rr += ((((r * b->rip) >> 8) * og_sin(th * 18u + 3u * t)) >> 15) / 14;
        }
        x = b->x + (((((rr * og_cos(th)) >> 15) * b->ax) >> 8) * b->sx >> 8);
        y = b->by + ((((rr * og_sin(th)) >> 15) * b->sy) >> 8);
        if (i) vx_line(f, px, py, x, y, h);
        px = x;
        py = y;
    }
}
/* a small dot at (x, y) (Q4 units), radius r (Q4 px: under 1.5 px a 2 x 2 dot) */
static void vx_dot(const vxf_t *f, int32_t x, int32_t y, int32_t r, int32_t h)
{
    uint16_t c = vx_col(h);
    int32_t X = f->cx + ((x * f->s) >> 8), Y = f->cy + ((y * f->s) >> 8);
    if (r >= 32) {
        og_node(X, Y, r >> 4, c);
        return;
    }
    X = (X - 8) >> 4;
    Y = (Y - 8) >> 4;
    for (r = 0; r < 4; r++)
        og_plot(X + (r & 1), Y + (r >> 1), c, 256);
}
/* the bichos' face (DRUM-X's beings, the 0.9.6 creatures): two eyes ex either side of x at ey (shut: short lines,
 * else dots of er Q4 px), the mouth at my: a line mw either side, or open (mo) an ellipse mx wide; their heats */
static void vx_face(const vxf_t *f, int32_t x, int32_t ey, int32_t ex, int32_t er, int shut, int32_t my, int32_t mw,
                    int32_t mo, int32_t mx, int32_t he, int32_t hm, int32_t hl)
{
    int32_t k;
    for (k = -1; k <= 1; k += 2) {
        if (shut)
            vx_line(f, x + k * ex - 22, ey, x + k * ex + 22, ey, he);
        else
            vx_dot(f, x + k * ex, ey, er, he);
    }
    if (mo)
        vx_arc(f, x, my + mo / 2, mx, mo, 0, 65536u, 12, hm);
    else
        vx_line(f, x - mw, my, x + mw, my, hl);
}
/* .. as the mock-up's bface: at (x, y) for a body of radius r (Q4 units), m its shout (0..256), shut its eyes; hot
 * warms the mouth (0..256) */
static void vx_bface(const vxf_t *f, int32_t x, int32_t y, int32_t r, int32_t m, int shut, int32_t hot)
{
    int32_t ey = y - r / 10, mo = clamp(m, 0, 256) * r * 42 / 25600, er = ((r * f->s) >> 8) / 10;
    vx_face(f, x, ey, r * 36 / 100, er, shut, mo > 8 ? ey + r * 36 / 100 : ey + r * 34 / 100, r * 14 / 100,
            mo > 8 ? mo : 0, r * 16 / 100 + mo * 22 / 100, 243, 205 + hot / 5, 154);
}
/* a drum's being at (x, y), rx x ry (Q4 units): e its hit now (0..256: the lane's envelope), age since it (ms), t its
 * time (it runs with the sound), sp its spikes, len their length, legs (Q4 units, 0: none); lit 1 the sound edited, -1
 * muted. Struck it squashes (springing back with the hit's age), shuts its eyes and shouts (the mouth open) */
static void vx_bug(const vxf_t *f, int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t e, uint32_t age, uint32_t t,
                   int32_t sp, int32_t len, int32_t legs, int32_t lit)
{
    vxb_t b;
    int32_t sq = e ? (((e * og_cos(age * 229u)) >> 15) * vx_fall(age, 115u)) >> 8 : 0;   /* (22 rad/s, e^-6t) */
    int32_t k, ey, ex, mo, hb = lit > 0 ? 50 : 0, ho = lit < 0 ? -1 : 41 + e * 77 / 256 + hb;
    int32_t hi = lit < 0 ? -1 : 92 + e * 90 / 256 + hb, he = lit < 0 ? -1 : 243;
    uint32_t nv = (uint32_t)clamp(((rx + ry) * f->s >> 12) * 2, 20, 64);
    if (nv < (uint32_t)sp * 3u) nv = (uint32_t)sp * 3u;
    if (sys_load) nv = nv * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);   /* (LITE, ECO) */
    b.x = x;
    b.y = y;
    b.sx = 256 + sq * 90 / 256;
    b.sy = 256 - sq * 102 / 256;
    b.by = y + ry * (256 - b.sy) / 256;
    b.ax = rx * 256 / ry;
    b.sp = sp;
    b.len = len + e * 60 / 256;
    b.wob = 40 + e * 120 / 256;
    b.rip = e * 100 / 256;
    b.lob = 3;
    b.shp = 4;
    if (legs)
        for (k = -1; k <= 1; k += 2) {
            int32_t x1 = x + k * rx * 7 / 10, y1 = y + ry + legs * 6 / 10;
            vx_line(f, x + k * rx / 2, y + ry * 7 / 10, x1, y1, lit < 0 ? -1 : 56 + hb);
            vx_line(f, x1, y1, x + k * rx * 6 / 10, y + ry + legs, lit < 0 ? -1 : 56 + hb);
        }
    vx_blob(f, &b, ry, 1, t, nv, ho);                    /* the membrane (cold), the core */
    vx_blob(f, &b, ry * 66 / 100, 0, t, nv * 2u / 3u, hi);
    ey = b.by - ry * 15 * b.sy / 25600;
    ex = rx * 32 * b.sx / 25600;
    mo = e * ry * 4 / 2560;                              /* the eyes shut on a hard hit; the mouth a shout as loud as it */
    vx_face(f, x, ey, ex, ((ry * 12 / 100 * f->s) >> 12) << 4, e > 90, mo > 6 ? ey + ry * 32 * b.sy / 25600 : ey + ry * 3 / 10,
            ry * 15 / 100, mo > 6 ? mo : 0, ry * 18 / 100 + mo / 5, he, 205, lit < 0 ? -1 : 154);
}
/* the kit at (cx, cy) Q4 px, s: a unit's px (Q8); sel: the sound edited (lit), -1 none */
static void vx_kit(const track_t *t, int32_t cx, int32_t cy, int32_t s, int32_t en_home, int32_t sel)
{
    vxf_t f = {cx, cy, s};
    drum_lane_t *K = drum_kit_of(t);
    int32_t e[8], lt[8], en = vx_level(t, VX_DRUM, en_home), i, k;
    uint32_t ag[8], now = fm1_ms, dt = now - vxs.kms;
    if (dt > 100u) dt = 100u;                            /* (a pause: no jump) */
    vxs.kms = now;
    vxs.kc = 1;
    for (i = 0; i < 8; i++) {                            /* each lane's hit now: its envelope (velocity, accent, decay) */
        int32_t a = K ? K[i].age : 255;
        lt[i] = dx_lane_muted((uint32_t)i) ? -1 : i == sel;
        e[i] = K && K[i].x.live && lt[i] >= 0 && !(ui_prefs & PREF_ANIM_OFF) ? clamp(K[i].x.ea >> 22, 0, 256) : 0;
        if (K && K[i].dm == 2u) e[i] = e[i] * 2 / 3;   /* (GHOST: a small squash) */
        if (K && a < vxs.age[i] && e[i]) {               /* a new hit (a FLAM's two, a ratchet's each) */
            vxs.hitm[i] = now;
            vxs.last = (uint8_t)i;
        }
        vxs.age[i] = (uint8_t)a;
        ag[i] = now - vxs.hitm[i] < 4000u ? now - vxs.hitm[i] : 4000u;
        if (en || e[i])                                  /* (its time runs with the sound: in silence it rests) */
            vxs.tl[i] += dt * (uint32_t)(60 * 256 + e[i] * 300) * 30u / 256000u;
    }
    vx_line(&f, -60 * 16, 40 * 16, 60 * 16, 40 * 16, 26);   /* the floor */
    /* the crash (BELL) on its stem */
    vx_line(&f, 46 * 16, -24 * 16, 48 * 16, 40 * 16, 41);
    vx_bug(&f, 44 * 16, -30 * 16, 16 * 16, 4 * 16, e[VK_BELL], ag[VK_BELL], vxs.tl[VK_BELL] + 3000u, 9, 40, 0, lt[VK_BELL]);
    /* the hi-hat: two shells on their stand, the top one lifting (OH: its mouth open), together on CH */
    {
        int32_t op = e[VK_HATO] > 5 ? 48 + e[VK_HATO] * 80 / 256 : e[VK_HATC] > 5 ? 0 : 24;
        vx_line(&f, -52 * 16, -2 * 16, -52 * 16, 40 * 16, 41);
        vx_bug(&f, -52 * 16, 0, 12 * 16, 54, e[VK_HATC] * 3 / 5, ag[VK_HATC], vxs.tl[VK_HATC], 12, 10, 0, lt[VK_HATC]);
        vx_bug(&f, -52 * 16, -5 * 16 - op, 12 * 16, 54, e[VK_HATC] > e[VK_HATO] ? e[VK_HATC] : e[VK_HATO],
               ag[VK_HATC] < ag[VK_HATO] ? ag[VK_HATC] : ag[VK_HATO], vxs.tl[VK_HATO] + 900u, 12, 10, 0,
               lt[VK_HATO] < 0 && lt[VK_HATC] < 0 ? -1 : lt[VK_HATO] > 0 || lt[VK_HATC] > 0);
    }
    /* the toms (TOM): two on little legs over the kick, the floor tom on longer ones */
    vx_bug(&f, -15 * 16, -14 * 16, 9 * 16, 7 * 16, e[VK_TOM], ag[VK_TOM], vxs.tl[VK_TOM] + 200u, 5, 20, 6 * 16, lt[VK_TOM]);
    vx_bug(&f, 15 * 16, -14 * 16, 9 * 16, 7 * 16, e[VK_TOM] * 3 / 4, ag[VK_TOM] + 30u, vxs.tl[VK_TOM] + 400u, 5, 20, 6 * 16, lt[VK_TOM]);
    vx_bug(&f, 40 * 16, 18 * 16, 11 * 16, 10 * 16, e[VK_TOM] / 2, ag[VK_TOM] + 60u, vxs.tl[VK_TOM] + 600u, 5, 20, 12 * 16, lt[VK_TOM]);
    /* the kick, large in the middle; the snare flat on its stand */
    vx_bug(&f, 0, 16 * 16, 22 * 16, 20 * 16, e[VK_KICK], ag[VK_KICK], vxs.tl[VK_KICK] + 1000u, 4, 14, 4 * 16, lt[VK_KICK]);
    vx_bug(&f, -34 * 16, 10 * 16, 13 * 16, 6 * 16, e[VK_SNARE], ag[VK_SNARE], vxs.tl[VK_SNARE] + 1400u, 14, 12, 22 * 16, lt[VK_SNARE]);
    /* the rim (RS): a spark on the snare's edge, its rays turning as it rings */
    if (e[VK_RIM] > 5 || lt[VK_RIM] > 0)
        for (k = 0; k < 6; k++) {
            uint32_t a = (uint32_t)k * 10923u + ag[VK_RIM] * 63u;
            int32_t r1 = 3 * 16 + e[VK_RIM] * 4 * 16 / 256;
            vx_line(&f, -47 * 16 + ((32 * og_cos(a)) >> 15), 8 * 16 + ((32 * og_sin(a)) >> 15), -47 * 16 + ((r1 * og_cos(a)) >> 15),
                    8 * 16 + ((r1 * og_sin(a)) >> 15), 154 + e[VK_RIM] * 102 / 256);
        }
    og_node(cx + ((-47 * 16 * s) >> 8), cy + ((8 * 16 * s) >> 8), 1, vx_col(lt[VK_RIM] < 0 ? -1 : 102 + e[VK_RIM] * 154 / 256));
    /* the cowbell (BELL): a small head over the kick */
    vx_bug(&f, 0, -30 * 16, 6 * 16, 5 * 16, e[VK_BELL], ag[VK_BELL], vxs.tl[VK_BELL] + 1800u, 3, 30, 0, lt[VK_BELL]);
    /* the clap: two little ones, apart, clapping together */
    {
        int32_t g = 8 * 16 - e[VK_CLAP] * 6 * 16 / 256;
        vx_bug(&f, -27 * 16 - g, -33 * 16, 4 * 16, 4 * 16, e[VK_CLAP], ag[VK_CLAP], vxs.tl[VK_CLAP] + 2200u, 5, 20, 0, lt[VK_CLAP]);
        vx_bug(&f, -27 * 16 + g, -33 * 16, 4 * 16, 4 * 16, e[VK_CLAP], ag[VK_CLAP], vxs.tl[VK_CLAP] + 2600u, 5, 20, 0, lt[VK_CLAP]);
    }
    /* a FLAM's hit to come: the being's shadow, doubled */
    for (i = 1; i < 8; i++)
        if (K && K[i].fl) {
            static const int8_t PX[8] = {0, -34, -27, -52, -52, -15, -47, 44}, PY[8] = {16, 10, -33, 0, -8, -14, 8, -30};
            vx_arc(&f, PX[i] * 16 + 2 * 16, PY[i] * 16 + 16, 6 * 16, 3 * 16, 0, 65536u, 12, 64);
        }
    vxs.kc = 0;
}

/* ============================================================================ (0.9.6) the mock-up's family === */
/* the mock-up's frame (uFrame): its unit space 124 x 94 fitted in the rectangle A (x y w h px), k / 100 larger, lifted
 * dy (Q4 units) */
static vxf_t vx_uf(const int32_t *A, int32_t k, int32_t dy)
{
    vxf_t f;
    int32_t a = A[2] * 256 / 124, b = A[3] * 256 / 94;
    f.s = (a < b ? a : b) * k / 100;
    f.cx = (A[0] * 2 + A[2]) * 8;
    f.cy = (A[1] * 2 + A[3]) * 8 - ((dy * f.s) >> 8);
    return f;
}
/* the angle (16-bit turns) of t * r radians, t the mock-up's frames (mt, Q8), r = r1000 / 1000 */
static uint32_t vx_ang(uint32_t mt, int32_t r1000)
{
    return mt * (uint32_t)r1000 * 2670u >> 16;          /* (mod 2^32: an angle's 16 bits exact) */
}
static int32_t vx_hash(uint32_t n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 668265261u; return (int32_t)((n ^ (n >> 15)) & 255u); }
/* the squash of a hit (Q8): e (0..256) at age ms (22 rad/s, e^-6t) */
static int32_t vx_sq(int32_t e, uint32_t age)
{
    return (((e * og_cos(age * 229u)) >> 15) * vx_fall(age, 115u)) >> 8;
}
/* ms since track t's newest note (k: which creature saw it; 4000 at most); *note: that note */
static uint32_t vx_age(const track_t *t, uint32_t k, int32_t *note)
{
    uint32_t i, a = 0, n = 60;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].age > a) { a = t->v[i].age; n = t->v[i].note; }
    if (a > vxs.nage[k])
        vxs.nms[k] = fm1_ms;
    vxs.nage[k] = a;
    if (note) *note = (int32_t)n;
    return fm1_ms - vxs.nms[k] < 4000u ? fm1_ms - vxs.nms[k] : 4000u;
}
/* a polyline of n points (Q4 units: x y pairs), closed or not */
static void vx_poly(const vxf_t *f, const int32_t *p, uint32_t n, int closed, int32_t h)
{
    uint32_t i;
    for (i = 1; i < n; i++)
        vx_line(f, p[2u * i - 2u], p[2u * i - 1u], p[2u * i], p[2u * i + 1u], h);
    if (closed)
        vx_line(f, p[2u * n - 2u], p[2u * n - 1u], p[0], p[1], h);
}
/* a line between two points in polar form about c (cx cy, x y scales / 256): angles (16-bit turns), radii (Q4 units) */
static void vx_pl(const vxf_t *f, const int32_t *c, uint32_t a0, int32_t r0, uint32_t a1, int32_t r1, int32_t h)
{
    vx_line(f, c[0] + (((og_cos(a0) * r0) >> 15) * c[2] >> 8), c[1] + (((og_sin(a0) * r0) >> 15) * c[3] >> 8),
            c[0] + (((og_cos(a1) * r1) >> 15) * c[2] >> 8), c[1] + (((og_sin(a1) * r1) >> 15) * c[3] >> 8), h);
}
/* a ring (Q4 units), its sides as many as its size asks */
static void vx_ring(const vxf_t *f, int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t h)
{
    uint32_t n = (uint32_t)clamp(((rx + ry) * f->s) >> 12, 8, 28);
    vx_arc(f, x, y, rx, ry, 0, 65536u, n, h);
}
/* a bicho's body (isoU): its outer outline (the spikes) of radius r, its inner one ri (0: none); g its features (spikes,
 * their length, wobble, ripple, lobes, sharpness, x stretch) and its place (x, by, squashed sx sy about it) */
static void vx_body(const vxf_t *f, const vxb_t *g, int32_t r, int32_t ri, uint32_t t, int32_t ho, int32_t hi, uint32_t no, uint32_t ni)
{
    if (sys_load) {                                      /* (LITE, ECO) */
        no = no * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
        ni = ni * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
    }
    vx_blob(f, g, r, 1, t, no, ho);
    if (ri) vx_blob(f, g, ri, 0, t, ni, hi);
}
/* text s centred on (x, its capitals' top y) Q4 px */
static void vx_text(int32_t x, int32_t y, const char *s, uint16_t c)
{
    cv_text((x >> 4) - text_w(&AF_X, s) / 2, (y >> 4) - AF_X_CAP_Y, &AF_X, s, c);
}

/* ------------------------------------------------------------------------------------------- ANALOG --- */
/* 2^(l / 256), Q12 */
static int32_t vx_x2(int32_t l)
{
    int32_t i = l >> 8, f = l & 255, m = 4096 + ((f * (2690 + ((f * 1407) >> 8))) >> 8);
    return i >= 0 ? m << i : i > -31 ? m >> -i : 0;
}
/* a wave of ANALOG's at phase q (16 bit): SAW SQR TRI SIN */
static int32_t vx_anb(uint32_t w, uint32_t q)
{
    q &= 65535u;
    w &= 3u;
    return w == 0u ? 32767 - (int32_t)q : w == 1u ? (q < 32768u ? 32767 : -32767) :
           w == 2u ? (q < 32768u ? (int32_t)q * 2 - 32768 : 98303 - (int32_t)q * 2) : og_sin(q);
}
/* two cycles (64 samples each) of ANALOG's oscillators, noise, the filter (CUT on the note, the envelope opening it a
 * little, RES) and DRIVE (tanh), as the mock-up's anTick: into vxs.wv, normalised (Q12) */
static VX_CODE void vx_an_wave(const track_t *t, int32_t en, uint32_t mt, int32_t note)
{
    const int16_t *p = t->p;
    uint32_t w = (uint32_t)p[P_E0] & 7u, i, rep, r = 4096, rs = (mt >> 8) * 2654435761u + 1u;
    int32_t det = p[P_E1], mix = (p[P_E2] * 516 >> 8), nz = (p[P_E3] * 361 >> 8), mo = clamp(t->mo_cur / 127, 0, 256), k;
    int32_t pos = (int32_t)w * 256 + mo * 3, fr = pos & 255, i0 = pos >> 8, g, a1, a2, a3, ic1 = 0, ic2 = 0, mx = 1, dg;
    int32_t r5 = 256 + det * 2022 / 127 * (256 - mo / 2) / 256 + mo * 3, d3 = det * 218 * (256 + 4 * mo) >> 8;
    uint32_t dr = mt * (uint32_t)det * 2642u >> 16, inc2, wd;
    for (k = p[P_E7]; k > 0; k--) r = (r * 4340u) >> 12;   /* INT: osc 2 semitones away, DETUNE cents */
    for (k = p[P_E7]; k < 0; k++) r = (r * 3866u) >> 12;
    r += r * (uint32_t)det / 1200u;
    inc2 = 1024u * r >> 12;
    wd = (uint32_t)(32768 - (mo * 27525 >> 8) - ((og_sin(vx_ang(mt, 50)) * 3932) >> 15));   /* PWM's width */
    g = vx_x2(-992 - 1536 + ((p[P_E4] * 4851) >> 8) - (note - 69) * 256 / 12 + (en * 82 >> 8));   /* CUT / the note / 64 */
    g = clamp(g, 4, 1843);
    g = (g * 12868) >> 12;                               /* (tan (pi fc)) */
    g = clamp(g + (((((g * g) >> 12) * g) >> 12) / 3), 1, 12288);
    k = 8192 - (p[P_E5] * 16017 >> 8);
    a1 = (4096 * 4096) / (4096 + ((g * (g + k)) >> 12));
    a2 = (g * a1) >> 12;
    a3 = (g * a2) >> 12;
    dg = 256 + (p[P_E6] * 3612 >> 8);
    for (rep = 0; rep < 2u; rep++)                       /* (a cycle for the filter to settle, then the two) */
        for (i = rep ? 0u : 64u; i < 128u; i++) {
            uint32_t P = i * 1024u, q = P & 65535u, q2 = (i * inc2 + dr) & 65535u;
            int32_t s, v1, v2, v3, u;
            if (w < 4u) {
                int32_t x1 = (vx_anb((uint32_t)i0, q) * (256 - fr) + vx_anb((uint32_t)i0 + 1u, q) * fr) >> 8;
                int32_t x2 = (vx_anb((uint32_t)i0, q2) * (256 - fr) + vx_anb((uint32_t)i0 + 1u, q2) * fr) >> 8;
                s = (x1 * (256 - mix / 2) + x2 * (mix / 2)) >> 8;
            } else if (w == 4u)
                s = ((q < wd ? 32767 : -32767) * (256 - mix / 2) + (q2 < wd ? 32767 : -32767) * (mix / 2)) >> 8;
            else if (w == 5u)
                s = (vx_anb(0, q) * (256 - mix) + vx_anb(0, (q * (uint32_t)r5) >> 8) * mix) >> 8;
            else if (w == 6u)
                s = (vx_anb(0, q) * (256 - mix) + ((vx_anb(0, q) * og_sin((P * (uint32_t)r5) >> 8)) >> 15) * mix) >> 8;
            else
                s = (vx_anb(0, P) + vx_anb(0, P + (((P >> 4) * (uint32_t)d3) >> 12) + dr) +
                     vx_anb(0, P - (((P >> 4) * (uint32_t)d3) >> 12) - dr * 13u / 10u)) / 3;
            rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
            s = (s + ((((int32_t)(rs >> 16) - 32768) * nz) >> 7)) >> 3;   /* (NOISE) Q12 */
            v3 = s - ic2;
            v1 = (a1 * ic1 + a2 * v3) >> 12;
            v2 = ic2 + ((a2 * ic1 + a3 * v3) >> 12);
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            if (!rep) continue;
            u = clamp(((v2 * dg) >> 8) >> 4, -768, 768);   /* DRIVE: tanh, Q8 */
            u = u * (1769472 + u * u) / (1769472 + 9 * u * u);
            vxs.wv[i] = (int16_t)(u << 4);
            mx = u << 4 > mx ? u << 4 : -(u << 4) > mx ? -(u << 4) : mx;
        }
    if (mx > 205)
        for (i = 0; i < 128u; i++) vxs.wv[i] = (int16_t)(vxs.wv[i] * 4096 / mx);
}
/* CÉLULA */
static VX_CODE void vx_analog(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    int32_t en = vx_level(t, VX_ANALOG, en_home), note, j, i, cy = 32;
    uint32_t mt = vxs.mt[VX_ANALOG], age = vx_age(t, VX_ANALOG, &note), a0 = vx_ang(mt, 4), a1 = vx_ang(mt, 100);
    vxf_t f = vx_uf(A, 112, 32);
    int32_t dr = (p[P_E6] * 516 >> 8), cut = (p[P_E4] * 516 >> 8), res = (p[P_E5] * 516 >> 8), hb = (dr * 56 >> 8), nz = (p[P_E3] * 516 >> 8);
    int32_t sq = vx_sq(102 + (en * 154 >> 8), age), R = 432 + (en * 52 >> 8), am = 72 + (en * 64 >> 8);
    int32_t sx = 256 + (sq * 56 >> 8), sy = 256 - (sq * 56 >> 8), rc, beat, det = p[P_E1], c[4] = {0, cy, sx, sy};
    vxs.kc = 1;
    vx_an_wave(t, en, mt, note);
    for (j = 0; j < 3; j++) {                            /* the membrane: three isotherms, the outer cold */
        static const int16_t SC[3] = {256, 184, 118};
        uint32_t pa = 0, n = 96u - (uint32_t)j * 24u;     /* (the inner ones in fewer lines) */
        int32_t pr = 0;
        for (i = 0; i <= (int32_t)n; i++) {
            uint32_t th = (uint32_t)i % n * 65536u / n + a0;
            int32_t r = (R * SC[j] >> 8) + ((vxs.wv[(uint32_t)i % n * 256u / n & 127u] * am) >> 12) * SC[j] / 256 * (j ? 205 : 256) / 256 +
                        ((og_sin(3u * th + a1) * 10) >> 15);
            if (i) vx_pl(&f, c, pa, pr, th, r, 36 + j * 54 + (en * 61 >> 8) + hb);
            pa = th; pr = r;
        }
    }
    for (i = 0; dr > 26 && i < 96; i += 2) {             /* DRIVE: spikes where the wave clips */
        int32_t s = vxs.wv[i * 8 / 3 & 127], r = R + ((s * am) >> 12);
        if (s > 3686 || s < -3686)
            vx_pl(&f, c, (uint32_t)i * 65536u / 96u + a0, r, (uint32_t)i * 65536u / 96u + a0, r + 32 + dr / 4, 179 + (dr * 77 >> 8));
    }
    rc = R * (56 + (cut * 141 >> 8)) / 256;               /* RES: a ring at CUT, glowing and spreading */
    if (res > 10) {
        vx_ring(&f, 0, cy, rc * sx >> 8, rc * sy >> 8, 102 + (res * 154 >> 8));
        if (res > 154) vx_ring(&f, 0, cy, (rc + 6) * sx >> 8, (rc + 6) * sy >> 8, 102 + (res * 154 >> 8));
        for (i = 0; i < 2; i++) {
            int32_t ph = (int32_t)((mt * (uint32_t)(256 + res) / 12800u + (uint32_t)i * 128u) & 255u);
            vxs.dal = (int16_t)(256 - (256 - ph) * res / 256);
            vx_ring(&f, 0, cy, (rc + ph / 2) * sx >> 8, (rc + ph / 2) * sy >> 8, 154 + (res * 102 >> 8));
        }
        vxs.dal = 0;
    }
    for (i = 0; nz > 8 && i < 48; i++)                   /* NOISE: cilia */
        vx_pl(&f, c, (uint32_t)i * 65536u / 48u, R + am + 16, (uint32_t)i * 65536u / 48u + 1043u,
              R + am + 32 + nz * vx_hash((uint32_t)i + (mt >> 8)) / 1024, 64 + (nz * 77 >> 8));
    beat = (int32_t)vx_ang(mt, 10 + (det * 202 >> 8));    /* the two oscillators, orbiting at the beat */
    for (i = 0; i < 2; i++) {
        uint32_t a = i ? 32768u - (uint32_t)beat : (uint32_t)beat;
        int32_t sep = 32 + (det * 258 >> 8), r = i ? 24 + (p[P_E2] * 71 >> 8) : 42;
        vx_ring(&f, (og_cos(a) * sep) >> 15, cy + 144 + ((og_sin(a) * sep * 2 / 5) >> 15), r, r, 200 + en / 5);
    }
    vx_bface(&f, 0, cy - 80, 240, (en * 294 >> 8), age < 90u, dr);
    vxs.kc = 0;
}

/* ---------------------------------------------------------------------------------------------- FM6 --- */
#ifndef VX_FM6_HOOK
#define VX_FM6_HOOK(k, x, y, r) ((void)0)               /* ui_render.c (host tests): each bicho as drawn (its lint) */
#endif
static const uint8_t FM6_CELL[32][6];                    /* (ui_graph.c) */
static void fm6_routes(uint32_t a, uint8_t *m);
static uint32_t fm6_fb_op(uint32_t a);
static uint32_t fm6_car_ops(uint32_t a);
static uint32_t fm6_alg_of(const track_t *t);
static void fop_freq(const uint8_t *op, char *s);
typedef struct {
    const uint8_t *p;
    int32_t env[6], amp[6], x[6], y[6];
    uint32_t alg, car, fbo, st[6];                       /* the algorithm, its carriers, the feedback operator; each stage */
    uint8_t m[6];
} vxfm_t;
/* the operators of track t now: the sounding notes' envelopes (the loudest), each one's level, ratio, size, place */
static void vx_fm_ops(const track_t *t, vxfm_t *o)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, v, hi = 0, top = 0;
    o->p = fm6_eff[tr].ok ? fm6_eff[tr].p : fm6_patch[tr];
    o->alg = fm6_alg_of(t);
    o->car = fm6_car_ops(o->alg);
    o->fbo = fm6_fb_op(o->alg);
    fm6_routes(o->alg, o->m);
    for (k = 0; k < 6u; k++) {
        const uint8_t *op = o->p + (5u - k) * FP_OP;
        int32_t e = 0, ol = op[FP_OL] % 100u, a = ol * 256 / 99;
        o->st[k] = 4;
        for (v = 0; v < FM6_POLY; v++) {                 /* (msfa's level: scaleout units 0..127, the stage's L 0..99) */
            const fm6_env_t *n = &fm6_note[tr][v].env[5u - k];
            int32_t s = (((n->level >> 16) - n->outlevel + 4256) / 32 - 28) * 256 / 99;
            if (!fm6_note[tr][v].live || !t->v[v].active) continue;
            if (s > e || o->st[k] == 4u) { o->st[k] = n->ix | (n->down ? 0u : 8u); }
            e = s > e ? s : e;
        }
        o->env[k] = clamp(e, 0, 256);
        o->amp[k] = ol ? (a * ((a * 154 >> 8) + 102) / 256) * o->env[k] / 256 : 0;   /* ((ol / 99) ^ 1.6) x env */
        hi = (FM6_CELL[o->alg][k] & 7u) > hi ? FM6_CELL[o->alg][k] & 7u : hi;
        top = (uint32_t)(FM6_CELL[o->alg][k] >> 4) > top ? (uint32_t)FM6_CELL[o->alg][k] >> 4 : top;
    }
    for (k = 0; k < 6u; k++) {                           /* (fmPos: columns 26 apart, the carriers on the floor 38) */
        o->x[k] = ((int32_t)(FM6_CELL[o->alg][k] & 7u) * 2 - (int32_t)hi) * 13 * 16;
        o->y[k] = 28 * 16 - (int32_t)(FM6_CELL[o->alg][k] >> 4) * (top >= 3u ? 324 : 352);
    }
}
/* Operator module: a fixed box with its output level shown as a meter, not motion. */
static void vx_fm_box(const vxf_t *f, const vxfm_t *o, uint32_t k, int sel)
{
    int32_t x = (f->cx + ((o->x[k] * f->s) >> 8)) >> 4;
    int32_t y = (f->cy + ((o->y[k] * f->s) >> 8)) >> 4;
    int32_t half = clamp((f->s * 9) >> 8, 4, 12), h = clamp(half * 2 - 1, 9, 18);
    int32_t fill = (2 * half - 2) * o->amp[k] / 256;
    char n[2] = {(char)('1' + k), 0};
    int panel = vxs.kc == 2u;
    uint16_t bg = panel ? vx_fm_ink(0x2945u) : T_RAISE;
    uint16_t edge = panel ? vx_fm_ink(sel ? 0xCFF0u : (o->car >> k & 1u) ? 0x9FCAu : 0x6D89u) :
                    sel ? T_ACCENT : (o->car >> k & 1u) ? T_THEME : T_MID;
    cv_rect(x - half, y - h / 2, 2 * half + 1, h, bg);
    cv_frame(x - half, y - h / 2, 2 * half + 1, h, edge);
    cv_text_in(x - half, y - h / 2 + CAP_IN(X, h - 1), 2 * half + 1, &AF_X, n,
               panel ? vx_fm_ink(0xEFFFu) : T_TEXT, bg);
    if (fill)
        cv_rect(x - half + 1, y - h / 2 + h - 2, fill, 1, edge);
    VX_FM6_HOOK(k, x * 16, y * 16, half * 16);
}
/* Fixed algorithm wiring: carriers connect to the output bus. Signal level
 * affects the level bars and wire colour, not the geometry. */
static VX_CODE void vx_fm6(const track_t *t, const int32_t *A, int32_t en_home, uint32_t sel, int panel)
{
    vxfm_t o;
    vxf_t f = vx_uf(A, 100, 0);
    int32_t en = vx_level(t, VX_FM6, en_home), x0 = 9999, x1 = -9999, y0 = 9999, s, l = 9999, r = -9999, k, j, fb;
    const int32_t half = 9 * 16;
    vxs.kc = panel ? 2u : 1u;
    vx_fm_ops(t, &o);
    for (k = 0; k < 6; k++) {
        x0 = o.x[k] < x0 ? o.x[k] : x0; x1 = o.x[k] > x1 ? o.x[k] : x1; y0 = o.y[k] < y0 ? o.y[k] : y0;
        if (o.car >> k & 1u) { l = o.x[k] < l ? o.x[k] : l; r = o.x[k] > r ? o.x[k] : r; }
    }
    x0 -= 16 * 16; x1 += 18 * 16; y0 -= 13 * 16;
    s = f.s * 124 * 16 / (x1 - x0);
    j = f.s * 94 * 16 / (47 * 16 - y0);
    s = s < j ? s : j;
    s = s < f.s * 7 / 4 ? s : f.s * 7 / 4;
    f.cx -= ((x0 + x1) / 2 * s) >> 8;
    f.cy -= ((y0 + 47 * 16) / 2 * s) >> 8;
    f.s = s;
    l = (l < -160 ? l : -160) - 128;
    r = (r > 160 ? r : 160) + 192;
    vx_line(&f, l, 38 * 16, r, 38 * 16, 36 + en / 2);
    vx_line(&f, r - 48, 36 * 16, r, 38 * 16, 77 + en / 2);
    vx_line(&f, r - 48, 40 * 16, r, 38 * 16, 77 + en / 2);
    for (k = 0; k < 6; k++) {
        if (o.car >> k & 1u)
            vx_line(&f, o.x[k], o.y[k], o.x[k], 38 * 16, 80 + (o.amp[k] >> 1));
        for (j = 0; j < 6; j++)
            if (o.m[k] >> j & 1u) {
                int32_t ya = o.y[j], yb = o.y[k], my = (ya + yb) / 2;
                int32_t ink = 66 + (o.amp[j] >> 1);
                vx_line(&f, o.x[j], ya, o.x[j], my, ink);
                vx_line(&f, o.x[j], my, o.x[k], my, ink);
                vx_line(&f, o.x[k], my, o.x[k], yb, ink);
            }
    }
    fb = clamp(o.p[FP_FB] + t->p[P_E1], 0, 7);
    {
        int32_t x = o.x[o.fbo], y = o.y[o.fbo] - half;
        int32_t ink = fb ? 72 + fb * 21 : 30;
        vx_line(&f, x, y, x + half + 48, y, ink);
        vx_line(&f, x + half + 48, y, x + half + 48, y - 48, ink);
        vx_line(&f, x + half + 48, y - 48, x, y - 48, ink);
        vx_line(&f, x, y - 48, x, y + half, ink);
    }
    for (k = 0; k < 6; k++)
        vx_fm_box(&f, &o, (uint32_t)k, (uint32_t)k == sel);
    vxs.kc = 0;
}
static void vx_fm_chassis(void)
{
    uint16_t brown = vx_fm_ink(0x4146u), edge = vx_fm_ink(0x6ACBu);
    cv_oy = 0;
    cv_rect(6, 3, 228, 130, edge);
    cv_rect(8, 5, 224, 126, brown);
    cv_rect(13, 10, 214, 106, vx_fm_ink(0x2145u));
    cv_rect(13, 10, 214, 16, vx_fm_ink(0x3DCAu));
    for (int32_t i = 0; i < 8; i++)
        cv_rect(14 + i * 27, 121, 23, 5, vx_fm_ink(i < 6 ? 0x35D1u : 0x7B77u));
}

/* OPERATOR and OPERATOR 2 share the algorithm view and frequency readout. */
static VX_CODE void vx_fm6_page(const track_t *t, uint32_t sel)
{
    static const int32_t A[4] = {17, 28, 206, 86};
    const uint8_t *pt = fm6_patch[(t - trk) % NTRK];
    uint32_t alg = fm6_alg_of(t);
    uint32_t hot = ui.hot_t ? (uint32_t)cur_page()->id[ui.hot_col & 3u] : 0u;
    char b[16] = {'A', 'L', 'G', ' ', (char)('0' + (alg + 1u) / 10u), (char)('0' + (alg + 1u) % 10u), 0};
    char fq[16] = {'O', 'P', (char)('1' + sel), ' ', 0};
    vx_fm_chassis();
    vx_fm6(t, A, -1, sel, 1);
    if (!t->p[P_E0])
        str_cpy(b + 6, " PAT", 5);
    cv_text_on(18, 13, &AF_X, b, vx_fm_ink(hot == P_E0 || hot == P_E7 ? 0xFFFFu : 0xEFFFu), vx_fm_ink(0x3DCAu));
    if (sel < 6u)
        fop_freq(pt + (5u - sel) * FP_OP, fq + 4);
    cv_text_r(222, 13, &AF_X, sel < 6u ? fq : "FM6", vx_fm_ink(0xEFFFu), vx_fm_ink(0x3DCAu));
}
/* OP ENV: the picked operator's envelope as the patch has it (from L4 to L1 at R1, L2 at R2, L3 at R3, held while the key
 * is down: a dashed line where it is let go, back to L4 at R4; a stage as wide as its rate is slow), the stage KNOB 3 / 4
 * edit in the accent, with a cursor showing the sounding operator's envelope. */
static VX_CODE void vx_fm6env(const track_t *t)
{
    static const char *const STG[4] = {"ATK", "DEC", "SUS", "REL"};
    static const int32_t A[4] = {14, 22, 212, 102};
    const uint8_t *op = fop_bytes((uint32_t)(t - trk));
    vxfm_t o;
    vxf_t f = vx_uf(A, 100, 0);
    int32_t x[6], y[6], k, i, px, py, e, u, sg = fop_stg & 3u;
    uint32_t ko = fop_op % 6u, st;
    char b[24] = {'O', 'P', (char)('1' + ko), 0};
    (void)vx_level(t, VX_FM6, -1);
    vx_fm_chassis();
    vxs.kc = 2;
    vx_fm_ops(t, &o);
#define VFY(l) (22 * 16 - (int32_t)(l) * 42 * 16 / 99)
#define VFW(r) ((4 + (99 - (int32_t)(r)) * (99 - (int32_t)(r)) * 44 / 9801) * 112 * 16 / 216)
    x[0] = -56 * 16;
    y[0] = VFY(op[FP_L1 + 3]);
    for (k = 0; k < 3; k++) {
        x[k + 1] = x[k] + VFW(op[FP_R1 + k]);
        y[k + 1] = VFY(op[FP_L1 + k]);
    }
    x[5] = 56 * 16;
    x[4] = x[5] - VFW(op[FP_R1 + 3]);
    y[4] = y[3];
    y[5] = y[0];
    vx_line(&f, -60 * 16, 26 * 16, 60 * 16, 26 * 16, 26);
    for (i = -20 * 16; i < 22 * 16; i += 48)             /* the key let go */
        vx_line(&f, x[4], i, x[4], i + 22, 31);
    for (k = 0; k < 5; k++)                              /* (3: the hold, no stage of its own) */
        for (i = 0; i < 10; i++) {
            int32_t on = k != 3 && (k < 3 ? k : 3) == sg, dx = x[k + 1] - x[k], dy = y[k + 1] - y[k];
            int32_t ya = y[k] + dy * i / 10, d;
            for (d = 0; d <= on * 12; d += 12)
                vx_line(&f, x[k] + dx * i / 10, ya + d, x[k] + dx * (i + 1) / 10, y[k] + dy * (i + 1) / 10 + d,
                        on ? -2 : 38 + ((22 * 16 - ya) * 154 / (42 * 16)));
        }
    k = sg < 3 ? sg + 1 : 5;
    vx_ring(&f, x[k], y[k], 32, 32, -2);
    vx_ring(&f, x[k], y[k], 40, 40, -2);
    e = o.env[ko];                                       /* where the operator is now: on its stage, as far as its level */
    st = o.st[ko];                                       /* came (held: along the hold, 1.5 s across) */
    py = VFY(e * 99 / 256);
    k = (st & 7u) >= 4u ? 5 : st == 3u ? 3 : st < 3u ? (int32_t)st : 4;
    if (k == 3) {
        if (!vxs.fhold) vxs.fhold = fm1_ms | 1u;
        u = clamp((int32_t)(fm1_ms - vxs.fhold) * 256 / 1500, 0, 256);
    } else {
        int32_t l0 = k == 4 ? vxs.frel * 99 / 256 : op[FP_L1 + ((k + 3) & 3)], l1 = op[FP_L1 + (k < 4 ? k : 3)];
        vxs.fhold = 0;
        u = l1 != l0 ? clamp((e * 99 / 256 - l0) * 256 / (l1 - l0), 0, 256) : 256;
    }
    if (k == 5) { k = 4; u = 256; }
    if (k != 4) vxs.frel = (int16_t)e;                   /* (the level its release sets out from) */
    px = x[k] + (x[k + 1] - x[k]) * u / 256;
    if (o.amp[ko]) {
        int32_t cx = (f.cx + ((px * f.s) >> 8)) >> 4;
        int32_t cy = (f.cy + ((py * f.s) >> 8)) >> 4;
        cv_rect(cx - 2, cy - 2, 5, 5, vx_fm_ink(0x2145u));
        cv_rect(cx - 1, cy - 1, 3, 3, vx_fm_ink(0xEFFFu));
    }
    cv_rect(210, 45, 4, 57, vx_fm_ink(0x3DCAu));
    int32_t meter = o.amp[ko] * 57 / 256;
    if (meter)
        cv_rect(210, 102 - meter, 4, meter, vx_fm_ink(0xAFE9u));
    k = sg < 3 ? (x[sg] + x[sg + 1]) / 2 : (x[4] + x[5]) / 2;
    k = clamp(k, -49 * 16, 49 * 16);                     /* (the stage's name under it, inside the curve's ends) */
    vx_text(f.cx + ((k * f.s) >> 8),
            f.cy + ((31 * 16 * f.s) >> 8) - 112, STG[sg], vx_fm_ink(0xAFE9u));
#undef VFY
#undef VFW
    vxs.kc = 0;
    cv_text_on(18, 13, &AF_X, b, vx_fm_ink(0xEFFFu), vx_fm_ink(0x3DCAu));
    str_cpy(b, STG[sg], sizeof b);
    str_cpy(b + str_len(b), "  R ", 5);
    fmt_int(b + str_len(b), op[FP_R1 + sg]);
    str_cpy(b + str_len(b), "  L ", 5);
    fmt_int(b + str_len(b), op[FP_L1 + sg]);
    cv_text_r(222, 13, &AF_X, b, vx_fm_ink(0xEFFFu), vx_fm_ink(0x3DCAu));
}

/* -------------------------------------------------------------------------------------------- WHEEL --- */
static const uint8_t VW_RAT[9] = {8, 24, 16, 32, 48, 64, 80, 96, 128};   /* the bars' harmonics, x16 */
/* TUBÍCOLAS */
static VX_CODE void vx_wheel(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    const drw_trk_t *T = &drw_t[drw_part(t)];
    vxf_t f = vx_uf(A, 100, 0);
    uint32_t n0 = vxs.nms[VX_WHEEL], mt = vxs.mt[VX_WHEEL], i, j;
    int32_t en = vx_level(t, VX_WHEEL, en_home), dr = (p[P_E6] * 516 >> 8), hb = (dr * 56 >> 8), perc = 0, pk, dep, click = (p[P_E5] * 516 >> 8);
    uint32_t age = vx_age(t, VX_WHEEL, 0), pc = (uint32_t)p[P_E4] % 7u;
    vxs.kc = 1;
    if (en) { vxs.rph[0] = T->rph[0]; vxs.rph[1] = T->rph[1]; }   /* (the rotors as they turn while it sounds) */
    dep = (clamp(p[P_WRDEP], 0, 127) + 1) * (T->rwet >> 7) >> 7;  /* (0..256: DEPTH, the rotor on) */
    pk = pc ? 3 + (int32_t)((pc - 1u) & 1u) : -1;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && drw_v[drw_part(t)][i].perc > perc) perc = drw_v[drw_part(t)][i].perc;
    perc >>= 7;                                          /* (PERC's envelope, 0..256) */
    if (vxs.nms[VX_WHEEL] != n0)                         /* a note: CLICK's bubbles out of the worms' mouths */
        for (i = 0; i < 9u; i++)
            if (drw_level(p, i) && vx_hash(i + vxs.nage[VX_WHEEL] * 9u) < click) vxs.bub[i] = fm1_ms | 1u;
    vx_line(&f, -62 * 16, 30 * 16, 62 * 16, 30 * 16, 31 + (en * 77 >> 8));
    for (i = 0; i < 9u; i++) {
        int32_t l = drw_level(p, i), X = (-48 + (int32_t)i * 12) * 16, pp = (int32_t)i == pk ? perc : 0;
        int32_t h = 48 + l * 102 + (pp * 160 >> 8) + (en * l * 10 >> 8), th = 64 + l * 35, c0 = (en * 51 >> 8) + hb + (pp * 102 >> 8);
        int32_t bend = ((og_sin((vxs.rph[1] >> 16) - i * 5734u) * dep) >> 15) * h / 60 * 6 / 256;
        int32_t am = 128 + ((og_sin((vxs.rph[0] >> 16) - i * 8344u) * dep) >> 16), hx = 0, hy = 0, k, m;
        char d[2] = {(char)('0' + l), 0};
        th = th < h ? th : h;
        for (k = -1; k <= 1; k += 2)                     /* the tube, its mouth */
            vx_line(&f, X + k * 42, 30 * 16, X + k * 38, 30 * 16 - th, 46 + c0);
        vx_ring(&f, X, 30 * 16 - th, 42, 14, 64 + c0);
        vx_text(f.cx + ((X * f.s) >> 8), f.cy + ((30 * 16 * f.s) >> 8) + 64, d, l ? T_MID : T_DIM);
        if (!l) continue;
        for (k = 0; k <= 10; k++) {                      /* the worm out of it, waving at its harmonic */
            int32_t yy = 30 * 16 - th - k * (h - th) / 10, xx = X + bend * k * k / 100 +
                         ((((og_sin((uint32_t)(k * VW_RAT[i] * 65536 / 320) - vx_ang(mt, 200 + (int32_t)i * 16)) * 10) >> 15) * (77 + en)) >> 8);
            for (m = -26; k && m <= 26; m += 52)
                vx_line(&f, hx + m, hy, xx + m, yy, 51 + l * 77 / 8 * am / 256 + c0);
            hx = xx; hy = yy;
        }
        hx = X + bend;
        hy = 30 * 16 - h - 42;
        m = (int32_t)(VW_RAT[i] + 4) / 8;                /* its crown: as many tentacles as its harmonic */
        m = clamp(m, 2, 8);
        for (j = 0; j < (uint32_t)m; j++) {
            uint32_t a = 65536u - (uint32_t)(4915 + 22938 * (int32_t)j / (m - 1));
            int32_t wl = 38 + ((og_sin(vx_ang(mt, 200) + (j + i) * 10430u) * 13 >> 15) * en >> 8);
            vx_line(&f, hx + ((og_cos(a) * 45) >> 15), hy + ((og_sin(a) * 45) >> 15), hx + ((og_cos(a) * (45 + wl)) >> 15),
                    hy + ((og_sin(a) * (45 + wl)) >> 15), 77 + l * 102 / 8 + c0);
        }
        vx_ring(&f, hx, hy, 51, 48, 82 + l * 102 / 8 + c0);
        m = en * l / 8 * ((int32_t)i == pk ? 256 + perc : 256) / 256;   /* its face: shouting with its bar */
        vx_face(&f, hx, hy - 6, 18, 16, age < 90u && l > 3, m > 64 ? hy + 21 - (m * 7 >> 8) : hy + 19, 10, m > 64 ? (m * 14 >> 8) : 0,
                10 + (m * 8 >> 8), 243, 218, 154);
    }
    for (i = 0; i < 9u; i++)                             /* CLICK's bubbles, rising */
        if (vxs.bub[i] && fm1_ms - vxs.bub[i] < 1200u) {
            int32_t a = (int32_t)(fm1_ms - vxs.bub[i]) * 256 / 1000, l = drw_level(p, i);
            vxs.dal = (int16_t)clamp(a, 0, 256);
            vx_ring(&f, (-48 + (int32_t)i * 12) * 16 + ((og_sin((uint32_t)a * 367u) * 24) >> 15),
                    30 * 16 - (3 + l * 7) * 16 - 96 - (a * 30 * 16 >> 8), 16 + a / 16, 16 + a / 16, 128);
            vxs.dal = 0;
        }
    if (T->dust)                                         /* DUST: motes drifting */
        for (i = 0; i < (uint32_t)((T->dust * 40 >> 8)); i++)
            vx_dot(&f, (vx_hash(i * 9u + 1u) * 124 / 256 - 62) * 16,
                   (int32_t)(((uint32_t)vx_hash(i * 3u + 2u) * 6u + (mt >> 4) * (uint32_t)(77 + vx_hash(i) / 2) / 256u) % 1504u) - 752, 16, 90);
    vxs.kc = 0;
}

/* -------------------------------------------------------------------------------------------- NOISE --- */
/* the swarm's step (the mock-up's, a frame of 30 a second): COLOR their walk, FREQ their swirl and its ring, PEAK
 * how tight, DUST's impulses flare them (DENSE) */
static VX_CODE void vx_nz_step(const track_t *t, int32_t en)
{
    const int16_t *p = t->p;
    int32_t col = (p[P_E1] * 516 >> 8), peak = (p[P_E3] * 516 >> 8), rp = (12 * 256 + p[P_E2] * 26 * 256 / 127), dens = (p[P_E5] * 516 >> 8);
    int32_t sp = (4 + (p[P_E2] * 60 >> 8)) * (256 + en) / 256, jit = (256 - col) * 358 / 256 * (77 + en) / 256 + (col * 90 >> 8);
    int32_t pull = 3 + (peak * 15 >> 8), damp = 230 + (col * 20 >> 8), i;
    uint32_t r = vxs.rs ? vxs.rs : 2463534242u;
    for (i = 0; i < VX_NSW; i++) {
        int16_t *q = vxs.sw[i];
        int32_t x = q[0], y = q[1], ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, rr = (ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8) + 1;
        int32_t vx = q[2], vy = q[3], k = (rr - rp) * pull / 256;
        vx = (vx * damp >> 8) + ((int32_t)(vx_rnd(&r) & 255u) - 128) * jit / 256 - y * sp / 1000 - x * k / rr;
        vy = (vy * damp >> 8) + (((int32_t)(vx_rnd(&r) & 255u) - 128) * jit / 256) * 4 / 5 + x * sp / 1000 - y * k / rr;
        if ((p[P_E0] & 3) == NZ_DUST && (int32_t)(vx_rnd(&r) & 65535u) < dens * dens / 50 * (51 + en) / 256) {
            q[4] = 256;                                  /* (an impulse: it flares, it jumps) */
            vx += ((int32_t)(vx_rnd(&r) & 255u) - 128) * 6;
            vy += ((int32_t)(vx_rnd(&r) & 255u) - 128) * 6;
        }
        vx -= x / 250;
        vy -= y / 166;
        q[4] = (int16_t)((q[4] * 217 >> 8));
        x += vx / 2;
        y += vy / 2;
        if (x > 62 * 256 || x < -62 * 256 || y > 46 * 256 || y < -46 * 256) { x = (x * 77 >> 8); y = (y * 77 >> 8); vx = vy = 0; }
        q[0] = (int16_t)clamp(x, -32000, 32000); q[1] = (int16_t)clamp(y, -32000, 32000);
        q[2] = (int16_t)clamp(vx, -32000, 32000); q[3] = (int16_t)clamp(vy, -32000, 32000);
    }
    vxs.rs = r;
}
/* ENJAMBRE */
static VX_CODE void vx_noise(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    vxf_t f = vx_uf(A, 100, 0);
    int32_t en = vx_level(t, VX_NOISE, en_home), md = p[P_E0] & 3, peak = (p[P_E3] * 516 >> 8), i, j, n;
    uint32_t mt = vxs.mt[VX_NOISE], age = vx_age(t, VX_NOISE, 0), reg = 0;
    int32_t sq = vx_sq(77 + (en * 154 >> 8), age), sx = 256 + (sq * 77 >> 8), sy = 256 - (sq * 77 >> 8);
    vxs.kc = 1;
    if (!vxs.sw[0][0] && !vxs.sw[0][1])                  /* (scattered, the first time) */
        for (i = 0; i < VX_NSW; i++) {
            vxs.sw[i][0] = (int16_t)((vx_hash((uint32_t)i * 13u + 1u) - 128) * 80);
            vxs.sw[i][1] = (int16_t)((vx_hash((uint32_t)i * 29u + 7u) - 128) * 60);
        }
    for (n = 0; vxs.swt < mt >> 8 && n < 6; n++, vxs.swt++)   /* (its frames as its time ran: still in silence) */
        vx_nz_step(t, en);
    vxs.swt = mt >> 8;
    if (md >= NZ_LFSR) {                                 /* LFSR / META: the register marching in columns, a column a bit */
        for (i = 0; i < NVOICE; i++)
            if (t->v[i].active) { reg = t->v[i].ph[1]; break; }
        for (i = 0; i < 16; i++) {
            int32_t on = md == NZ_LFSR ? (int32_t)(reg >> i & 1u) : vx_hash(((uint32_t)i + (mt >> 9)) % 16u * 7u + (uint32_t)(p[P_E5] >> 4)) > 128;
            int32_t X = -56 * 16 + i * 118;
            for (j = 0; j < 5; j++) {
                int32_t Y = (-36 + j * 6 + (on ? 0 : 36)) * 16;
                if (on) vx_line(&f, X - 16, Y, X + 22, Y, 128 + (en * 102 >> 8));
                else vx_dot(&f, X, Y, 16, 46);
            }
        }
    }
    for (i = md >= NZ_LFSR ? VX_NSW / 2 : 0; i < VX_NSW; i++) {   /* the protozoa: a stroke along their way, a dot */
        const int16_t *q = vxs.sw[i];
        int32_t vx = q[2], vy = q[3], av = vx < 0 ? -vx : vx, bv = vy < 0 ? -vy : vy, v = (av > bv ? av + bv * 3 / 8 : bv + av * 3 / 8) + 1;
        int32_t s = v < 3 * 256 ? v : 3 * 256, L = 16 + (s * 230 >> 12), x = q[0] / 16, y = q[1] / 16;
        int32_t c = q[4] > 51 ? 218 + (q[4] * 38 >> 8) : clamp(31 + (s * 31 >> 8) + (en * 46 >> 8), 0, 179);
        vx_line(&f, x - vx * L / v, y - vy * L / v, x + vx * L * 2 / 5 / v, y + vy * L * 2 / 5 / v, c);
        if (i % 3 == 0) vx_dot(&f, x, y, 16, c);
    }
    if (peak > 51) {                                     /* PEAK: the ring they keep */
        int32_t rp = (12 * 16 + p[P_E2] * 26 * 16 / 127);
        vxs.dal = (int16_t)(256 - peak / 2);
        vx_ring(&f, 0, 0, rp, rp, 77 + (peak * 102 >> 8));
        vxs.dal = 0;
    }
    og_node(f.cx, f.cy, (9 * f.s) >> 8, T_SURF);         /* the queen */
    {
        vxb_t g = {0, 0, 0, 256, sx, sy, 6, 14 + (en * 50 >> 8), 50 + (en * 100 >> 8), (en * 80 >> 8), 3, 4};
        vx_body(&f, &g, 144, 96, mt * 90u >> 8, 51 + (en * 90 >> 8), 108 + (en * 90 >> 8), 56, 32);
    }
    vx_bface(&f, 0, 0, 144, (en * 307 >> 8), age < 90u, 0);
    vxs.kc = 0;
}

/* -------------------------------------------------------------------------------------------- PHASE --- */
/* the bent phase of PHASE's wave w at dcw (0..65535), as eng_phase.c's pd_wave bends it (the mock-up's pdPhase) */
static uint32_t vx_pd(uint32_t w, uint32_t dcw, uint32_t ph)
{
    uint32_t x, pk;
    switch (w) {
    case 0: x = 32768u + ((dcw * 32767u) >> 16); return ph < x ? ph * 32768u / x : 32768u + (ph - x) * 32767u / (65535u - x);
    case 1:
        x = 32768u - ((dcw * 31120u) >> 16);
        return ph < x ? ph * 32768u / x : ph < 32768u ? 32768u : ph < 32768u + x ? 32768u + (ph - 32768u) * 32767u / x : 65535u;
    case 2: x = 65535u - ((dcw * 63487u) >> 16); return ph < x ? ph * 65535u / x : 65535u;
    case 3: x = 65535u - ((dcw * 49151u) >> 16); return ph < x ? ph * 65535u / x : (ph - x) * 65535u / (65535u - x);
    case 4:
        x = 65535u - ((dcw * 32767u) >> 16);
        pk = (x * (32768u + ((dcw * 29491u) >> 16))) >> 16;
        pk = pk ? pk : 1u;
        return ph >= x ? 65535u : ph < pk ? ph * 32768u / pk : 32768u + (ph - pk) * 32767u / (x - pk);
    default: return (ph + ((ph * ((dcw * 44000u) >> 16)) >> 16) * 7u) & 65535u;
    }
}
/* .. its sample (Q15): -cos of the bent phase; RSAW RTRI RTRP windowed */
static int32_t vx_pdw(uint32_t w, uint32_t dcw, uint32_t ph)
{
    int32_t c = -og_cos(vx_pd(w, dcw, ph)), win;
    if (w < 5u) return c;
    win = w == 5u ? 65535 - (int32_t)ph : w == 6u ? (ph < 32768u ? (int32_t)ph * 2 : (65535 - (int32_t)ph) * 2) :
          (ph < 16384u ? (int32_t)ph * 4 : ph > 49152u ? (65535 - (int32_t)ph) * 4 : 65535);
    return (c * (win > 65535 ? 65535 : win)) >> 16;
}
/* the shell's spiral: its radius at u (Q16 turns from the centre), Q4 units: 2.5 e^(0.19 th) */
static int32_t vx_rs(int32_t u) { return 40 * vx_x2(u * 441 >> 16) >> 12; }
/* the spiral from u0 to u1 (n lines) about c, its radius k / 100 of the shell's, plus dr, frayed by fr; its heat h0 rising
 * by h1 along it */
static void vx_whorl(const vxf_t *f, const int32_t *c, int32_t u0, int32_t u1, int32_t n, uint32_t da, int32_t k, int32_t dr,
                     int32_t fr, uint32_t seed, int32_t h0, int32_t h1)
{
    int32_t i, pr = 0;
    uint32_t pa = 0;
    for (i = 0; i <= n; i++) {
        int32_t u = u0 + (u1 - u0) / n * i, r = vx_rs(u) * k / 100 + dr + (vx_hash((uint32_t)i + seed) - 128) * fr / 256 * 26 / 256 * i / n;
        uint32_t a = (uint32_t)u + 16384u + da;
        if (i) vx_pl(f, c, pa, pr, a, r, h0 + h1 * i / n);
        pa = a; pr = r;
    }
}
/* CARACOL */
static VX_CODE void vx_phase(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    vxf_t f = vx_uf(A, 110, 48);
    int32_t en = vx_level(t, VX_PHASE, en_home), i, k, mx = 1, prev = 0, px = 0, py = 0, q[2 * 13];
    uint32_t mt = vxs.mt[VX_PHASE], age = vx_age(t, VX_PHASE, 0), w1 = (uint32_t)p[P_E0] & 7u, w2 = p[P_E1] ? (uint32_t)(p[P_E1] - 1) & 7u : w1;
    int32_t fb = (p[P_E7] * 516 >> 8), sub = (p[P_E6] * 516 >> 8), det = p[P_E4], ring = p[P_E5], line2 = det || ring;
    int32_t dcw = clamp((p[P_E2] * 516 >> 8) + en * p[P_E3] * 179 / 127 / 256 - (p[P_E3] * 77 >> 8), 0, 255) * 256;
    int32_t sq = vx_sq(102 + (en * 154 >> 8), age), cy = -96 - sq / 4, alt = p[P_E1] && (mt >> 8) / 20u % 2u, sh = age < 100u;
    int32_t c[4] = {0, cy, 256, 235};
    uint32_t dr = mt * (uint32_t)det * 6606u >> 16;
    vxs.kc = 1;
    for (i = 0; i < 128; i++) {                          /* two cycles out: WAVE then WAVE2, FB, the second line, SUB */
        uint32_t w = i >= 64 ? w2 : w1, ph = ((uint32_t)(i & 63) * 1024u + (uint32_t)((prev * fb >> 9)) + 65536u) & 65535u;
        int32_t s = vx_pdw(w, (uint32_t)dcw, ph);
        prev = s;
        if (line2) {
            int32_t s2 = vx_pdw(w, (uint32_t)dcw, ((uint32_t)i * 1024u * (3000u + (uint32_t)det) / 3000u + dr) & 65535u);
            s = ring ? (s * s2) >> 15 : (s + s2) / 2;
        }
        s += (((og_sin((uint32_t)i * 512u) * sub) >> 8) * 154) >> 8;
        vxs.wv[i] = (int16_t)clamp(s >> 3, -32000, 32000);
        mx = s >> 3 > mx ? s >> 3 : -(s >> 3) > mx ? -(s >> 3) : mx;
    }
    if (mx > 205)
        for (i = 0; i < 128; i++) vxs.wv[i] = (int16_t)(vxs.wv[i] * 4096 / mx);
    /* the foot: its back a smooth line, its sole the wave */
    q[0] = -42 * 16; q[1] = 14 * 16; q[2] = -30 * 16; q[3] = 18 * 16; q[4] = -10 * 16; q[5] = 21 * 16; q[6] = 16 * 16; q[7] = 21 * 16;
    q[8] = 38 * 16; q[9] = 30 * 16;
    vx_curve(&f, q, 5, 0, 61 + en / 4);
    for (i = 0; i <= 84; i++) {
        int32_t s = vxs.wv[i * 127 / 84], x = (-44 + i) * 16, y = 31 * 16 + ((s * (26 + (en * 38 >> 8))) >> 12);
        if (i) vx_line(&f, px, py, x, y, 64 + (s < 0 ? -s : s) * 102 / 4096 + en / 4);
        px = x; py = y;
    }
    vx_line(&f, -60 * 16, 36 * 16, 60 * 16, 36 * 16, 26);
    {   /* the head: the eyestalks (they pull in on a note), the tentacles, the mouth shouting with the level */
        int32_t hx = -44 * 16, hy = 18 * 16, st = 144 * (sh ? 115 : 256) / 256 * (256 + en / 5) / 256, mo = (en * 42 >> 8);
        for (k = 0; k < 2; k++) {
            uint32_t a = 65536u - 20316u - (uint32_t)k * 4588u + (uint32_t)((og_sin(vx_ang(mt, 50) + (uint32_t)k * 10430u) * 834) >> 15);
            int32_t ex = hx + 48 + ((og_cos(a) * st) >> 15), ey = hy - 48 + ((og_sin(a) * st) >> 15);
            q[0] = hx + 32 + k * 32; q[1] = hy - 48; q[2] = hx + 48 + ((og_cos(a) * st) >> 16); q[3] = hy - 48 + ((og_sin(a) * st) >> 16);
            q[4] = ex; q[5] = ey;
            vx_curve(&f, q, 3, 0, 77 + en / 4);
            vx_ring(&f, ex, ey, 26, 26, 154);
            if (sh) vx_line(&f, ex - 14, ey, ex + 14, ey, 243);
            else vx_dot(&f, ex, ey, 16, 243);
        }
        for (k = -1; k <= 1; k += 2)
            vx_line(&f, hx - 16, hy + 64, hx - 64, hy + 96 + k * 16, 77);
        q[0] = hx + 96; q[1] = hy - 64; q[2] = hx; q[3] = hy - 64; q[4] = hx - 48; q[5] = hy + 32; q[6] = hx; q[7] = hy + 128;
        q[8] = hx + 96; q[9] = hy + 160;
        vx_curve(&f, q, 5, 0, 77 + (en * 77 >> 8));
        if (mo > 10) vx_arc(&f, hx + 16, hy + 80, 13 + (mo * 77 >> 8), (mo * 141 >> 8), 0, 65536u, 10, 218);
        else vx_line(&f, hx, hy + 80, hx + 32, hy + 80, 154);
    }
    vx_whorl(&f, c, 0, 140902, 120, 0, 100, 0, fb, mt >> 8, 64 + en / 4 + fb / 5, 77);   /* the shell: the spiral (FB frays it) */
    for (i = 0; i < 24; i++) {                           /* .. its chambers at the bent phase */
        uint32_t b = vx_pd(alt ? w2 : w1, (uint32_t)dcw, (uint32_t)i * 2731u), u = 65536u + ((b * 75366u) >> 16);
        int32_t s = vxs.wv[i * 63 / 24 + (alt ? 64 : 0)];
        if (b <= 62915u)
            vx_pl(&f, c, u + 16384u, vx_rs((int32_t)u - 65536), u + 16384u, vx_rs((int32_t)u), 51 + (s < 0 ? -s : s) * 128 / 4096 + en / 4);
    }
    if (sub > 13) {                                      /* SUB: the outer whorl breathing slowly */
        vxs.dal = (int16_t)(256 - sub * (128 + (og_sin(vx_ang(mt, 60)) >> 8)) / 256);
        vx_whorl(&f, c, 140902 - 39322, 140902, 39, 0, 100, 38, 0, 0, 141, 0);
        vxs.dal = 0;
    }
    if (line2) {                                         /* the second line: a little one following; RING a thread */
        static const int32_t C2[4] = {50 * 16, 22 * 16, 256, 256};
        q[0] = 41 * 16; q[1] = 30 * 16; q[2] = 46 * 16; q[3] = 27 * 16; q[4] = 54 * 16; q[5] = 27 * 16; q[6] = 59 * 16; q[7] = 30 * 16;
        vx_curve(&f, q, 4, 0, 64 + en / 5);
        vx_whorl(&f, C2, 0, 140902, 49, vx_ang(mt, (det * 202 >> 8)), 38, 0, 0, 0, 77 + (en * 77 >> 8), 0);
        if (ring) {
            for (i = 0; i <= 12; i++) {
                q[2 * i] = 18 * 16 + (28 * 16) * i / 12;
                q[2 * i + 1] = cy + 96 + (20 * 16 - cy - 96) * i / 12 + ((og_sin((uint32_t)i * 7823u + vx_ang(mt, 400)) * en * 32 / 256) >> 15);
            }
            vx_poly(&f, q, 13, 0, 128 + (en * 102 >> 8));
        }
    }
    vxs.kc = 0;
}

/* --------------------------------------------------------------------------------------------- LOFI --- */
/* (0.9.10) V1 "DIP": what each knob does to the drawing (lofi_desc's slots, as WAVE / CHIP make them: the knobs 0..127,
 * -1 where the slot is another's), its frame and the bits now */
typedef struct {
    vxf_t f;
    int32_t B, F, vb, half, duty, algo, wav, cg, varv, decay, vib, bend, tr, sd, loop, lp, ft, cut, res, dist, morph, fbk;
    int32_t en, vol, fx, bc[8];
} vxlf_t;
#define VX_LERP(a, b, e) ((a) + ((((b) - (a)) * (e)) >> 8))   /* a .. b at e (Q8) */
#define VX_CX0 (-46 * 16)                                /* the package: its ends, its long edges, its middle (Q4 units) */
#define VX_CX1 (46 * 16)
#define VX_CT (-6 * 16)
#define VX_CB (18 * 16)
#define VX_CYM (6 * 16)
/* smoothstep((m - a) / w), Q8 */
static int32_t vx_ss(int32_t m, int32_t a, int32_t w)
{
    int32_t t = clamp((m - a) * 256 / w, 0, 256);
    return t * t * (768 - 2 * t) >> 16;
}
/* MASK: the shift (Q4 px) of the 5 px band at y (Q4 units): the picture torn in horizontal bands */
static int32_t vx_lf_dx(const vxlf_t *L, int32_t y)
{
    int32_t b;
    if (L->tr < 3) return 0;
    b = (L->f.cy + ((y * L->f.s) >> 8)) / 80;
    if (vx_hash((uint32_t)(b * 131 + L->sd)) > L->tr * 150 / 127) return 0;
    return (vx_hash((uint32_t)(b * 7 + L->sd * 3)) - 128) * L->tr * 3 / 254;
}
static vxf_t vx_lf_at(const vxlf_t *L, int32_t y)        /* (the frame, torn where y is) */
{
    vxf_t g = L->f;
    g.cx += vx_lf_dx(L, y);
    return g;
}
static void vx_lf_line(const vxlf_t *L, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t h)
{
    vxf_t g = vx_lf_at(L, (y0 + y1) / 2);
    vx_line(&g, x0, y0, x1, y1, h);
}
static void vx_lf_poly(const vxlf_t *L, const int32_t *p, uint32_t n, int closed, int32_t h)
{
    uint32_t i;
    for (i = 1; i < n; i++)
        vx_lf_line(L, p[2u * i - 2u], p[2u * i - 1u], p[2u * i], p[2u * i + 1u], h);
    if (closed)
        vx_lf_line(L, p[2u * n - 2u], p[2u * n - 1u], p[0], p[1], h);
}
/* a skin's sample j of n (Q12) from half (0 the belly's, 1 the back's) of the 256: held (CRUSH / GRIT: the rate),
 * blurred as CUT closes (LP BP COMB), quantised to CHIP's bits (the outline stair-stepped), clipped by DIST */
static int32_t vx_lf_s(const vxlf_t *L, int32_t j, int32_t n, int32_t half)
{
    const int16_t *H = vxs.wv + half * 128;
    int32_t k = 1 + L->cg * 10 / 127, idx = j * 127 / n / k * k, wn = L->ft == 1 ? 0 : ((127 - L->cut) * 14 + 63) / 127, s, q;
    if (wn) {
        for (s = 0, q = -wn; q <= wn; q++)
            s += H[clamp(idx + q, 0, 127)];
        s = (s / (2 * wn + 1)) * (256 + (127 - L->cut) * 384 / 127) >> 8;
    } else
        s = H[idx];
    if (L->vb == 1)
        s = s >= 0 ? 4096 : -4096;
    else if (L->vb == 4) {
        q = L->half ? 2 : 3;
        s = ((s * q + 2048) >> 12) * 4096 / q;
    }
    if (L->dist) {
        q = 4096 - L->dist * 2867 / 127;
        s = clamp((s * (256 + L->dist * 384 / 127)) >> 8, -q, q) * 4096 / q;
    }
    return s;
}
/* segment i's light (Q8): its bit (BYTE: the highest next to the head) or the wave's level there; LOOP repeats them;
 * STEP's DECAY lights them as a staircase, with the 4-bit volume */
static int32_t vx_lf_light(const vxlf_t *L, int32_t i)
{
    int32_t k = 1 + (i - 1) % L->lp, v = vxs.wv[k * 30 + 6];
    v = L->B ? L->bc[8 - k] : clamp((v < 0 ? -v : v) * 115 / 100, 0, 4096) * 218 / 4096 + 13;
    if (L->decay >= 0)
        v = 9 - i <= (L->vol * 8 + 7) / 15 ? (v > 192 ? v : 192) : v / 4;
    return v;
}
/* a skin drawn point by point: its last point, its sample, COMB's second skin, RES's contours */
typedef struct { int32_t x, y, s, cx, cy, rx[3], ry[3]; } vxsk_t;
/* point j of n at (x, y) (Q4 units), its outward normal (nx, ny: Q8), its sample s (Q12): the skin (BP only its middle,
 * hotter with the sample, DIST, colder as CUT closes), COMB a second one, RES 1..3 ringing contours outside, HP's cilia
 * growing as CUT opens, DIST spikes where it clips; fx fades the marks (the chip) */
static void vx_lf_pt(const vxlf_t *L, vxsk_t *k, int32_t x, int32_t y, int32_t nx, int32_t ny, int32_t s, int32_t j, int32_t n)
{
    int32_t as = s < 0 ? -s : s, cx = x + ((nx * 42) >> 8), cy = y + ((ny * 42) >> 8), q;
    if (j) {
        int32_t al = 256;
        if (L->ft == 2) al = clamp(((og_sin((uint32_t)j * 32768u / (uint32_t)n) * 410) >> 15) - 51, 38, 256);
        vxs.dal = (int16_t)(256 - al);
        vx_lf_line(L, k->x, k->y, x, y, 46 + as * 130 / 4096 + (L->en * 40 >> 8) + L->dist * 60 / 127 -
                   (L->ft == 1 ? 0 : (127 - L->cut) * 45 / 127));
        if (L->ft == 3) {
            vxs.dal = 56;
            vx_lf_line(L, k->cx, k->cy, cx, cy, 36 + as * 90 / 4096);
        }
        vxs.dal = (int16_t)(256 - L->fx);
        if (L->dist > 12 && L->fx > 5 && as > 4014 && (k->s < 0 ? -k->s : k->s) <= 4014)
            vx_lf_line(L, x, y, x + ((nx * 56 * L->dist / 127) >> 8), y + ((ny * 88 * L->dist / 127) >> 8), 240);
    }
    if (L->res > 5 && L->fx > 5 && j % 6 == 0)
        for (q = 0; q < (L->res * 3 + 126) / 127; q++) {
            int32_t o = (q + 1) * 34, rx = x + ((nx * o) >> 8), ry = y + ((ny * o) >> 8);
            vxs.dal = (int16_t)(256 - (L->fx * (256 - q * 80) >> 8));
            if (j) vx_lf_line(L, k->rx[q], k->ry[q], rx, ry, 70 + L->res * 150 / 127 - (q + 1) * 35);
            k->rx[q] = rx;
            k->ry[q] = ry;
        }
    if (L->ft == 1) {
        int32_t c8 = L->cut * 256 / 127, hl = ((((c8 * (205 + (c8 * 51 >> 8))) >> 8) * 112 * (115 + L->en)) >> 16) * L->fx >> 8;
        int32_t st = (n * 254 / (6 + L->cut * 18 / 127) + 1) / 2;
        st = st > 2 ? st : 2;
        if (hl > 6 && j % st == st >> 1) {
            int32_t w = og_sin((uint32_t)j * 17732u + (uint32_t)L->en * 367u) >> 1;
            vxs.dal = 46;
            vx_lf_line(L, x, y, x + (((nx + ((ny * w) >> 15)) * hl) >> 8), y + (((ny - ((nx * w) >> 15)) * hl) >> 8),
                       60 + L->cut * 90 / 127 + (L->en * 50 >> 8));
        }
    }
    vxs.dal = 0;
    k->x = x; k->y = y; k->s = s; k->cx = cx; k->cy = cy;
}
/* the head's outline (vx_blob's), folded in (fold Q8: its right half turned back: the notch) */
static void vx_lf_blob(const vxf_t *f, const vxb_t *b, int32_t r, int outer, uint32_t t, uint32_t nv, int32_t h, int32_t fold)
{
    uint32_t i, lb = (uint32_t)b->lob;
    int32_t px = 0, py = 0;
    for (i = 0; i <= nv; i++) {
        uint32_t th = (i % nv) * 65536u / nv;
        int32_t rr = r + ((((r * b->wob) >> 8) * ((9175 * og_sin(lb * th + t) + 3932 * og_sin((lb + 2u) * th - 2u * t)) >> 15)) >> 15), x, y;
        if (outer) {
            int32_t c2 = og_sin(((uint32_t)b->sp * th >> 1) + 0x4000u);
            rr += (((((r * b->len) >> 8) * (c2 > 0 ? c2 : 0)) >> 15) * 26) >> 4;
            rr += ((((r * b->rip) >> 8) * og_sin(th * 18u + 3u * t)) >> 15) / 14;
        }
        x = ((((rr * og_cos(th)) >> 15) * b->ax) >> 8) * b->sx >> 8;
        x = b->x + VX_LERP(x, x < 0 ? x : -x, fold);
        y = b->by + ((((rr * og_sin(th)) >> 15) * b->sy) >> 8);
        if (i) vx_line(f, px, py, x, y, h);
        px = x;
        py = y;
    }
}
/* the spine at u (Q8: 256 the first segment's head end .. 2048 the tail): o its x y r (Q4 units), its direction dx dy */
static void vx_lf_sp(const int32_t *X, const int32_t *Y, const int32_t *R, int32_t u, int32_t *o)
{
    int32_t i0 = u >> 8 < 7 ? u >> 8 : 7, fu = u - i0 * 256;
    o[0] = VX_LERP(X[i0], X[i0 + 1], fu);
    o[1] = VX_LERP(Y[i0], Y[i0 + 1], fu);
    o[2] = VX_LERP(R[i0], R[i0 + 1], fu);
    o[3] = X[i0 + 1] - X[i0];
    o[4] = Y[i0 + 1] - Y[i0];
}
/* ORGANISMO DE CIRCUITO: the caterpillar flattening, as CHIP has fewer bits, into a DIP seen from above */
static VX_CODE void vx_lofi(const track_t *t, const int32_t *A, int32_t en_home)
{
    static const uint8_t POW22[8] = {3, 12, 30, 56, 91, 136, 191, 255};   /* ((i / 8) ^ 2.2, Q8: LOOP's curl) */
    const int16_t *p = t->p;
    vxlf_t L;
    vxsk_t sk[2];
    int32_t a0 = A[2] * 256 / 124, b0 = (A[3] - 4) * 256 / 94, w = p[P_E1], chip = p[P_E0], BF, step, hold, fresh;
    uint32_t gap = ui.frame - vxs.fr[VX_LOFI], dm = fm1_ms - vxs.ms[VX_LOFI], new_fr = gap != 0u;
    int32_t en = vx_level(t, VX_LOFI, en_home), i, j, pk = 6000, jsc, X[9], Y[9], R[9], q[2 * 18], m, e1, e2, e3, e4, legf = 4096, mm = 4096;
    uint32_t mt, age = vx_age(t, VX_LOFI, 0), w0 = scope_w - 256u, byte = 0, cr, tt = 0, va;
    vxf_t g;
    L.f.s = (a0 < b0 ? a0 : b0) * 112 / 100;
    L.f.cx = (A[0] * 2 + A[2]) * 8 - ((32 * L.f.s) >> 8);
    L.f.cy = (A[1] * 2 + A[3]) * 8;
    vxs.kc = 1;
    L.B = w == RW_BYTE;                                  /* the knobs, as the slots mean them now */
    L.F = w == RW_FLOAT;
    BF = L.B || L.F;
    step = chip == CHIP_STEP && !L.F;
    L.vb = chip == CHIP_8BIT ? 8 : chip == CHIP_1BIT ? 1 : 4;
    L.half = chip == CHIP_4B2;
    L.duty = w == RW_PLS ? p[P_E2] : -1;
    L.algo = BF ? p[P_E2] >> 2 : -1;
    L.wav = w == RW_WRAM ? (p[P_E2] >> 3) & 15 : -1;
    L.cg = (!BF && !step ? p[P_E3] : 0) + (L.B ? p[P_E5] : 0);   /* (CRUSH, GRIT: the rate) */
    L.varv = BF ? p[P_E3] : 0;
    L.decay = step ? p[P_E3] >> 2 : -1;
    L.vib = BF ? 0 : p[P_E5];
    L.fbk = L.F ? p[P_E5] : 0;
    L.bend = p[P_E6];
    L.tr = BF ? 0 : p[P_E7];
    L.loop = BF ? p[P_E7] : 0;
    L.lp = L.loop > 2 ? 8 >> (L.loop * 4 / 127 < 3 ? L.loop * 4 / 127 : 3) : 8;
    L.ft = p[P_FTYPE] & 3;
    L.cut = p[P_FCUT];
    L.res = p[P_FRES];
    L.dist = p[P_DIST];
    L.morph = w < RW_BYTE ? p[P_MORPH] : 0;
    L.en = en;
    if (BF) {                                            /* MOTION: the crawl's speed (x^0.75), the legs' sway (x^0.3) */
        legf = clamp(vx_x2((p[P_E4] - 64) * 24 / 5), 1638, 9011);
        mm = vx_x2((p[P_E4] - 64) * 12);
    }
    /* CHIP -> the morph's target (8BIT / FULL the organism, 4BIT and STEP half way, 4B/2 more, 1BIT the chip): a glide */
    m = chip == CHIP_8BIT ? 0 : chip == CHIP_1BIT ? 256 : chip == CHIP_4B2 ? 179 : chip == CHIP_STEP ? 115 : 102;
    if (gap > 8u || vxs.lm < 0 || (ui_prefs & PREF_ANIM_OFF))
        vxs.lm = (int16_t)m;                             /* (just shown, unset, or at rest: there at once) */
    else if (new_fr) {
        j = (m - vxs.lm) * (int32_t)(dm < 100u ? dm : 100u) / 256;
        vxs.lm = (int16_t)(vxs.lm + (j ? j : (m > vxs.lm) - (m < vxs.lm)));
    }
    m = vxs.lm;
    e1 = vx_ss(m, 0, 218);                               /* the body flattening, the legs to pins, the head to the notch, the die */
    e2 = vx_ss(m, 26, 192);
    e3 = vx_ss(m, 77, 166);
    e4 = vx_ss(m, 141, 115);
    L.fx = 256 - (e1 * 205 >> 8);
    for (i = 0; i < 256; i++) {                          /* the last 256 samples out (the scope's): their peak */
        int32_t v = scope_buf[(w0 + (uint32_t)i) & (SCOPE_N - 1u)];
        v = v < 0 ? -v : v;
        pk = v > pk ? v : pk;
    }
    jsc = (4096 << 15) / pk;
    for (i = 0, j = -1; i < NVOICE; i++)                 /* the newest voice: the formula's time, STEP's volume */
        if ((int32_t)t->v[i].age > j) { j = (int32_t)t->v[i].age; tt = (uint32_t)t->v[i].s[2]; L.vol = t->v[i].s[6] & 15; }
    /* CRUSH / GRIT: the drawing's inputs held 1 .. 6 frames (the stutter); taken each frame otherwise, and in silence */
    hold = 1 + (L.cg * 5 + 63) / 127;
    fresh = new_fr && (hold == 1 || !en || gap > 8u || (uint8_t)((vxs.mt[VX_LOFI] >> 8) - vxs.lst) >= (uint32_t)hold);
#define VH(i) vxs.wv[i]
    if (fresh) {
        for (i = 0; i < 256; i++)
            vxs.wv[i] = (int16_t)((scope_buf[(w0 + (uint32_t)i) & (SCOPE_N - 1u)] * jsc) >> 15);
        byte = (uint32_t)(VH(255) / 32 + 128) & 255u;   /* the byte now: BYTE's held sample, else the output's level */
        for (i = 0, j = 0; i < NVOICE; i++)
            if (L.B && t->v[i].active && t->v[i].age >= (uint32_t)j) { j = (int32_t)t->v[i].age; byte = (uint32_t)((t->v[i].s[0] + 32640) >> 8) & 255u; }
        for (i = 0; i < 8; i++)                          /* (its bits slewed) */
            vxs.bd[i] = (int16_t)(vxs.bd[i] + (((byte >> i & 1u) ? en : 0) - vxs.bd[i]) * 141 / 256);
        vxs.crawl += (((vxs.mt[VX_LOFI] - vxs.cmt) * (uint32_t)(307 + 4 * en) >> 8) * 10430u / 7680u) * (uint32_t)mm >> 12;   /* the crawl */
        vxs.cmt = vxs.mt[VX_LOFI];
        vxs.lst = (uint8_t)(vxs.mt[VX_LOFI] >> 8);
    }
    mt = vxs.cmt;                                        /* (the time as taken: held by the stutter too) */
    cr = vxs.crawl;
    L.sd = (int32_t)((mt >> 8) / 3u);                    /* (MASK's bands: new every 3 frames, with the sound) */
    for (i = 0; i < 8; i++)
        L.bc[i] = clamp((vxs.bd[i] - 46) * 410 / 256, 0, 256);
    {   /* the spine: the head, then 8 segments back; BEND crowds them to the head, VIB waves and shivers it, VAR scrambles
         * them, LOOP curls the tail up, DIST and a closed CUT swell it; flattened to the package's middle by the morph */
        int32_t xb = 128 - L.bend * 108 / 127, way = L.varv >> 4, sh = ((og_sin(vx_ang(mt, 1529)) * (L.vib * 29 / 127)) >> 15) * e1 >> 8;
        va = way ? 90u + 166u * (uint32_t)(L.varv & 15) / 15u : 0u;
        for (i = 0; i <= 8; i++) {
            int32_t amp = (26 + (en * 54 >> 8) + L.vib * 112 / 127) * (77 + i * 179 / 8) / 256, x, y, r;
            if (!i)
                x = 38 * 16;
            else {
                int32_t tq = (i - 1) * 256 / 7, tb = tq < 128 ? tq * xb / 128 : xb + (tq - 128) * (256 - xb) / 128;
                x = 27 * 16 - tb * 1043 / 256;
            }
            y = 6 * 16 + ((og_sin(cr * 22u / 10u - (uint32_t)i * 8344u) * amp) >> 15) - (i ? 0 : 64) +
                ((og_sin(vx_ang(mt, 1299) + (uint32_t)i * 17732u) * (L.vib * 26 / 127)) >> 15);
            r = i ? 147 - i * 8 : 176;
            if (i && va) {
                y += ((vx_hash((uint32_t)(way * 31 + i)) - 128) * 112 * (int32_t)va) >> 15;
                x += ((vx_hash((uint32_t)(way * 57 + i * 3)) - 128) * 48 * (int32_t)va) >> 15;
                r += (r * (vx_hash((uint32_t)(way * 17 + i + 5)) - 128) * 115 * (int32_t)va) >> 23;
            }
            if (L.loop && i) {
                int32_t u = POW22[i - 1] * L.loop / 127;
                y -= u * 320 >> 8;
                x += u * 144 >> 8;
            }
            r = r * (256 + L.dist * 128 / 127) >> 8;
            if (L.ft != 1) r = r * (256 + (127 - L.cut) * 77 / 127) >> 8;
            X[i] = x;
            Y[i] = VX_LERP(y, VX_CYM + sh, e1);
            R[i] = VX_LERP(r, 112, e1);
        }
    }
    vx_lf_line(&L, -54 * 16, 33 * 16, 54 * 16, 33 * 16, 26);
    if (L.fbk > 2)                                       /* FEEDBK: two echoes of the skins (older samples), trailing behind */
        for (i = 2; i >= 1; i--) {
            int32_t px = 0, pd = 0, pu = 0;
            uint32_t o = w0 - 128u * (uint32_t)i;
            vxs.dal = (int16_t)(256 - L.fbk * 179 / 127 / i);
            for (j = 0; j <= 40; j++) {
                int32_t sp[5], x, y, r;
                vx_lf_sp(X, Y, R, 256 + j * 7 * 256 / 40, sp);
                x = sp[0] - i * 72; y = sp[1] - i * 24; r = sp[2] + 26;
                int32_t hd = (scope_buf[(o + (uint32_t)(j * 31 / 10)) & (SCOPE_N - 1u)] * jsc) >> 15;
                int32_t hu = (scope_buf[(o + 128u + (uint32_t)(j * 31 / 10)) & (SCOPE_N - 1u)] * jsc) >> 15;
                int32_t yd = y + r + (hd * 100 >> 12), yu = y - r - (hu * 100 >> 12);
                if (j) {
                    vx_lf_line(&L, px, pd, x, yd, 60);
                    vx_lf_line(&L, px, pu, x, yu, 60);
                }
                px = x; pd = yd; pu = yu;
            }
            vxs.dal = 0;
        }
    for (i = 1; i <= 8; i++) {                           /* legs -> the two rows of pins (the back ones up); each juts with its bit */
        int32_t k8 = 1 + (i - 1) % L.lp, b = L.B ? L.bc[8 - k8] : vx_lf_light(&L, i) * 179 >> 8, r = R[i], k;
        int32_t sw = (((og_sin(cr * 4u + (uint32_t)i * 13560u) * 22) >> 15) * legf) >> 12;
        for (k = -1; k <= 1; k += 2) {
            int32_t yb = k < 0 ? VX_CT : VX_CB, lp = k * (88 + (b * 48 >> 8)), c[8], n = e2 ? 4 : 3;
            q[0] = X[i] + k * 29; q[1] = Y[i] + (r * 179 >> 8);
            q[2] = X[i] + k * 45 + sw; q[3] = Y[i] + r + 38 - (b * 19 >> 8);
            q[4] = X[i] + k * 35 + (sw * 333 >> 8); q[5] = Y[i] + r + 96 - (b * 48 >> 8);
            q[5] = q[5] < 33 * 16 ? q[5] : 33 * 16;
            q[6] = q[4]; q[7] = q[5];
            c[0] = X[i] - 19; c[1] = yb; c[2] = X[i] - 19; c[3] = yb + lp; c[4] = X[i] + 19; c[5] = yb + lp; c[6] = X[i] + 19; c[7] = yb;
            for (j = 0; j < 8; j++)
                q[j] = VX_LERP(q[j], c[j], e2);
            vx_lf_poly(&L, q, (uint32_t)n, 0, VX_LERP(51 + (b * 51 >> 8), 70 + (b * 175 >> 8), e2));
        }
    }
    {   /* the skins: the samples along the body -> the package's long edges (WAV#: the table as spines on the back) */
        int32_t gs = (L.F ? 100 : 71) * (256 - e1) >> 8, kk = 0;
        memset(sk, 0, sizeof sk);
        for (j = 0; j <= 80; j++) {
            int32_t sp[5], x, y, dx, dy, adx, ady, Ln, nx, ny, j5 = j * 16 / 5, tp, r, s1 = vx_lf_s(&L, j, 80, 0), s2 = vx_lf_s(&L, j, 80, 1);
            vx_lf_sp(X, Y, R, 256 + j * 7 * 256 / 80, sp);
            x = sp[0]; y = sp[1]; dx = sp[3]; dy = sp[4];
            adx = dx < 0 ? -dx : dx;
            ady = dy < 0 ? -dy : dy;
            Ln = (adx > ady ? adx + ady * 3 / 8 : ady + adx * 3 / 8) + 1;
            nx = dy * 256 / Ln;
            ny = -dx * 256 / Ln;
            tp = (((((j5 * j5 >> 8) * (j5 * j5 >> 8)) >> 8) * j5 >> 8) * 141 >> 8) * (256 - e1) >> 8;   /* (thinner to the tail) */
            r = sp[2] * (256 - tp) / 256 + 26;
            int32_t xc = VX_CX1 - j * (VX_CX1 - VX_CX0) / 80, d1 = r + (s1 * gs >> 12), d2 = r + (s2 * gs >> 12);
            int32_t ux = VX_LERP(x - (nx * d2 >> 8), xc, e1), uy = VX_LERP(y - (ny * d2 >> 8), VX_CT, e1);
            vx_lf_pt(&L, &sk[0], VX_LERP(x + (nx * d1 >> 8), xc, e1), VX_LERP(y + (ny * d1 >> 8), VX_CB, e1), nx, ny, s1, j, 81);
            vx_lf_pt(&L, &sk[1], ux, uy, -nx, -ny, s2, j, 81);
            if (L.wav >= 0 && kk < 32 && (kk * 80 + 16) / 32 == j) {
                int32_t l = (int32_t)lofi_wram_nib((uint32_t)L.wav, (uint32_t)kk) * 96 * (256 - e1) / (15 * 256);
                if (l > 4 && e1 < 251) vx_lf_line(&L, ux, uy, ux - (nx * l >> 8), uy - (ny * l >> 8), 90 + l * 20 / 16);
                kk++;
            }
        }
        q[0] = sk[0].x; q[1] = sk[0].y; q[2] = VX_LERP(X[8] - 96, VX_CX0, e1); q[3] = VX_LERP(Y[8], VX_CYM, e1); q[4] = sk[1].x; q[5] = sk[1].y;
        g = vx_lf_at(&L, q[3]);
        vx_curve(&g, q, 3, 0, 60);
    }
    if (e3 > 0) {                                        /* the notch's sides */
        vx_lf_line(&L, VX_CX1, VX_CT, VX_CX1, VX_CT + (e3 * 134 >> 8), 80 + (en * 60 >> 8));
        vx_lf_line(&L, VX_CX1, VX_CB, VX_CX1, VX_CB - (e3 * 134 >> 8), 80 + (en * 60 >> 8));
    }
    for (i = 8; i >= 1; i--) {                           /* the segments -> the die's pads, lit by their bit; DUTY their width */
        int32_t v = vx_lf_light(&L, i), r = R[i] * 256 / (256 + L.dist * 128 / 127), rw = L.duty >= 0 ? 90 + L.duty * 333 / 127 : 256;
        int32_t k8 = 1 + (i - 1) % L.lp, mi;
        for (mi = 0; mi < 18; mi++) {
            uint32_t a = (uint32_t)mi * 65536u / 18u;
            int32_t c = og_cos(a), s = og_sin(a), ac = c < 0 ? -c : c, as = s < 0 ? -s : s, mx = ac > as ? ac : as;
            int32_t ww = 4096 + VH((k8 * 29 + mi * 9) & 255) * 9 / 100;
            q[2 * mi] = X[i] + VX_LERP(((((c * r) >> 15) * 169 >> 8) * rw >> 8) * ww >> 12, c * 27 / mx, e2);
            q[2 * mi + 1] = Y[i] + VX_LERP((((s * r) >> 15) * 205 >> 8) * ww >> 12, s * 27 / mx, e2);
        }
        if (L.ft == 1) vxs.dal = 146;                    /* (HP: the bodies' insides gone, only edges) */
        vx_lf_poly(&L, q, 18, 1, 44 + (v * 200 >> 8) - (L.ft == 1 ? 30 : 0));
        g = vx_lf_at(&L, Y[i]);
        vxs.dal = (int16_t)e2;
        if (e2 < 251) vx_ring(&g, X[i], Y[i], r * 77 >> 8, r * 97 >> 8, 28 + (v * 150 >> 8));
        vxs.dal = 0;
        if (v > 115) vx_dot(&g, X[i], Y[i], (v - 51) * L.f.s / 4267, 184 + (v * 72 >> 8));
        if (L.res > 38 && i == 1 + ((127 - L.cut) * 7 + 63) / 127) {   /* RES: the peak's segment (CUT places it) */
            int32_t kq = 256 + L.res * 102 / 127;
            vx_ring(&g, X[i], Y[i], (r * VX_LERP(230, 77, e2) >> 8) * kq >> 8, (r * VX_LERP(282, 77, e2) >> 8) * kq >> 8, 120 + L.res * 130 / 127);
        }
    }
    if (L.algo >= 0)                                     /* ALGO: the formula's bits on the back, 4 x 8 read at t; on the chip a ROM */
        for (i = 1; i <= 8; i++) {
            uint32_t tc = (tt >> 7) + (uint32_t)(i - 1) * 37u;
            int32_t o = L.F ? lofi_algo_at(1, (uint32_t)L.algo, tc, 0) >> 12 : lofi_algo_at(0, (uint32_t)L.algo, tc, 1u + (uint32_t)(L.varv >> 3)) >> 3, row;
            for (row = 0; row < 4; row++)
                if (o >> row & 1) {
                    int32_t y = VX_LERP(Y[i] - R[i] - 48 - row * 35, VX_CT + 22 + row * 20, e2);
                    g = vx_lf_at(&L, y);
                    vx_dot(&g, VX_LERP(X[i], X[i] + (row & 1) * 26 - 13, e2), y, 0, 200 + (en * 50 >> 8));
                }
        }
    if (e4 > 0) {                                        /* the die: its edges, the wave as two traces on it, the bond wires */
        int32_t hw = 480 * e4 >> 8, k, px = 0, py = 0;
        vxs.dal = (int16_t)(256 - e4);
        q[0] = -64 - hw; q[1] = 0; q[2] = -64 + hw; q[3] = 0; q[4] = -64 + hw; q[5] = 192; q[6] = -64 - hw; q[7] = 192;
        vx_lf_poly(&L, q, 4, 1, 70 + (en * 50 >> 8));
        for (j = 0; j < 2; j++)
            for (k = 0; k <= 40; k++) {
                int32_t x = -64 - hw + k * 2 * hw / 40, y = (j ? 157 : 35) + (vx_lf_s(&L, k, 40, j) * 22 >> 12);
                if (k) vx_lf_line(&L, px, py, x, y, 60 + (en * 150 >> 8));
                px = x; py = y;
            }
        vxs.dal = (int16_t)(256 - (220 * e4 >> 8));
        for (i = 1; i <= 8; i++) {
            int32_t v = vx_lf_light(&L, i);
            vx_lf_line(&L, X[i], 0, X[i], VX_CT, 40 + (v * 160 >> 8));
            vx_lf_line(&L, X[i], 192, X[i], VX_CB, 40 + (v * 160 >> 8));
        }
        vxs.dal = 0;
    }
    if (e2 < 251) {                                      /* the antennae: tipped by the two lowest bits; pulled in */
        int32_t k = 256 - e2, hx = VX_LERP(X[0], VX_CX1, e3), hy = Y[0];
        g = vx_lf_at(&L, hy);
        for (i = -1; i <= 1; i += 2) {
            int32_t b = L.bc[i < 0 ? 0 : 1], tx = hx + 48 + i * 96 + (b * 32 >> 8);
            int32_t ty = hy - ((320 + (b * 64 >> 8)) * k >> 8) + ((((og_sin(cr * 3u + (uint32_t)(i * 10430)) * 24) >> 15) * k) >> 8);
            q[0] = hx + (i * 48 * k >> 8); q[1] = hy - (144 * k >> 8); q[2] = hx + (i * 80 * k >> 8); q[3] = hy - (240 * k >> 8); q[4] = tx; q[5] = ty;
            vxs.dal = (int16_t)(256 - k);
            vx_curve(&g, q, 3, 0, 77 + b / 5);
            vxs.dal = 0;
            vx_dot(&g, tx, ty, ((((256 + (b * 307 >> 8)) * L.f.s * 6 / 10) >> 12) * k) >> 8, 128 + b / 2);
        }
    }
    {   /* the head: a bicho shouting with the level, squashed by the note, MORPH its species; folding into the notch, its
         * face going, pin 1's dot coming */
        uint32_t tm = mt * (uint32_t)(60 + (en * 260 >> 8)) >> 8, no = 72, ni = 40;
        int32_t sq = vx_sq(vx_fall(age, 154u), age), hx = VX_LERP(X[0], VX_CX1, e3), hy = VX_LERP(Y[0], VX_CYM, e3), r = VX_LERP(168, 58, e3);
        int32_t ke = 256 - e3, fa = clamp(256 - (e3 * 358 >> 8), 0, 256);
        vxb_t gb = {hx, 0, hy, VX_LERP(288, 256, e3), 256 + (sq * 77 >> 8), 256 - (sq * 77 >> 8), 4 + (L.morph * 8 + 63) / 127,
                    (8 + (en * 30 >> 8) + L.morph * 60 / 127) * ke >> 8, (40 + (en * 100 >> 8)) * ke >> 8, (en * 80 >> 8) * ke >> 8,
                    4 + (L.morph * 4 + 63) / 127, 1};
        g = vx_lf_at(&L, hy);
        if (sys_load) {                                  /* (LITE, ECO) */
            no = no * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
            ni = ni * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
        }
        if (e3 < 230)
            og_node(g.cx + ((hx * g.s) >> 8), g.cy + ((hy * g.s) >> 8), (((r * ke >> 8) * g.s * 95 / 100) >> 12), T_SURF);
        vx_lf_blob(&g, &gb, r, 1, tm, no, 51 + (en * 77 >> 8), e3);
        if (e3 < 243) {
            vxs.dal = (int16_t)e3;
            vx_lf_blob(&g, &gb, r * 171 >> 8, 0, tm, ni, 102 + (en * 77 >> 8), e3);
        }
        if (fa > 8) {
            vxs.dal = (int16_t)(256 - fa);
            vx_bface(&g, hx + 16, hy, 168, (en * 333 >> 8), age < 177u, 0);
        }
        vxs.dal = 0;
        if (e3 > 13)
            vx_dot(&g, VX_CX1 - 80, VX_CT + 54, e3 * 24 * g.s >> 16, 120 + (en * 135 >> 8));
    }
#undef VH
    vxs.kc = 0;
}

/* ------------------------------------------------------------------------------------------------ the glue --- */
/* the engine's own creature in the rectangle x y w h (px: EDIT's left panel 8 14 108 112, HOME's middle 146 x 112, or a
 * whole panel: each fits itself to it), en_home: HOME's level for the track (-1: its own); 0 when the engine has none
 * (its being then) */
static int32_t vx_fit(int32_t w, int32_t h, int32_t uw, int32_t uh)   /* a unit's px (Q8): uw x uh units in w x h px */
{
    return w * 256 / uw < h * 256 / uh ? w * 256 / uw : h * 256 / uh;
}
static int vx_draw(const track_t *t, int32_t x, int32_t y, int32_t w, int32_t h, int32_t en_home)
{
    const engine_t *e = trk_engp(t);
    int32_t A[4] = {x, y, w, h}, cx = x * 16 + w * 8, cy = y * 16 + h * 8, s;
    if (trk_eng(t) == ENGI_DRUM) {                       /* (the kit ~128 x 92) */
        s = vx_fit(w, h, 128, 92);
        vx_kit(t, cx - (s >> 4), cy + (48 * s >> 8), s, en_home, -1);
    } else if (e == &ENG_ANALOG)
        vx_analog(t, A, en_home);
    else if (trk_eng(t) == ENGI_FM6)
        vx_fm6(t, A, en_home, 6u, 0);
    else if (e == &ENG_WHEEL)
        vx_wheel(t, A, en_home);
    else if (e == &ENG_NOISE)
        vx_noise(t, A, en_home);
    else if (e == &ENG_PHASE)
        vx_phase(t, A, en_home);
    else if (e == &ENG_LOFI)
        vx_lofi(t, A, en_home);
    else
        return 0;
    return 1;
}
/* EDIT > KIT (lane -1) and SOUND 1..4 (a DRUM track): the kit large on the panel, KIT over it on the left; on the right
 * the sound last struck (KIT) or the sound edited, lit (SOUND: lane) */
static void vx_kit_page(const track_t *t, int32_t lane)
{
    char b[16];
    uint32_t l;
    vx_kit(t, 120 * 16, 73 * 16, 368, -1, lane);
    l = lane < 0 ? vxs.last & 7u : (uint32_t)lane & 7u;
    str_cpy(b, drum_lane_abbr(t, l), sizeof b);
    str_cpy(b + str_len(b), " \xB7 ", sizeof b - str_len(b));
    str_cpy(b + str_len(b), drum_lane_name(t, l), sizeof b - str_len(b));
    cv_text(8, 6 - AF_X_CAP_Y, &AF_X, "KIT", T_THEME);
    cv_text_r(232, 6 - AF_X_CAP_Y, &AF_X, b, lane < 0 ? T_TEXT : T_THEME, T_SURF);
}
