// track.c - Track data and sampling source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

Track g_trk;

/* ------------------------------------------------------------------ */
/* embedded map data                                                  */
/* ------------------------------------------------------------------ */

static const P2 pts_c1[] = {   /* oval speedway */
    { 0, -160 }, { 180, -160 }, { 260, -60 }, { 260, 60 }, { 180, 160 },
    { 0, 160 }, { -180, 160 }, { -260, 60 }, { -260, -60 }, { -180, -160 },
};
static const P2 pts_c2[] = {   /* kidney ring with an S section */
    { 0, -200 }, { 200, -180 }, { 340, -80 }, { 380, 80 }, { 300, 220 },
    { 140, 260 }, { 0, 180 }, { -140, 260 }, { -300, 220 }, { -380, 60 },
    { -320, -100 }, { -160, -200 },
};
static const P2 pts_c3[] = {   /* forest grand prix */
    { 0, 0 }, { 150, 40 }, { 260, 140 }, { 280, 280 }, { 180, 360 },
    { 40, 330 }, { -60, 420 }, { -40, 560 }, { -180, 620 }, { -320, 560 },
    { -360, 420 }, { -280, 300 }, { -320, 160 }, { -200, 40 },
};
static const P2 pts_c4[] = {   /* city loop */
    { 0, 0 }, { 240, 0 }, { 300, 60 }, { 300, 240 }, { 240, 300 },
    { 60, 300 }, { 0, 360 }, { 0, 520 }, { -80, 580 }, { -260, 580 },
    { -320, 520 }, { -320, 360 }, { -260, 300 }, { -320, 240 },
    { -320, 60 }, { -260, 0 },
};
static const P2 pts_c5[] = {   /* canyon circuit */
    { 0, 0 }, { 200, -60 }, { 360, 0 }, { 420, 160 }, { 340, 280 },
    { 420, 400 }, { 360, 540 }, { 180, 580 }, { 60, 480 }, { -80, 560 },
    { -260, 580 }, { -380, 460 }, { -340, 320 }, { -420, 180 },
    { -340, 40 }, { -160, -40 },
};

static const P2 pts_s1[] = {   /* coast run */
    { 0, 0 }, { 0, 200 }, { 80, 360 }, { 40, 520 }, { 120, 700 },
    { 60, 860 }, { 140, 1020 }, { 100, 1180 }, { 180, 1340 }, { 160, 1500 },
};
static const P2 pts_s2[] = {   /* mountain pass switchbacks */
    { 0, 0 }, { 0, 160 }, { 120, 240 }, { 240, 200 }, { 320, 280 },
    { 240, 380 }, { 100, 360 }, { 20, 460 }, { 120, 560 }, { 260, 540 },
    { 360, 620 }, { 300, 740 }, { 140, 760 }, { 60, 860 }, { 160, 960 },
};
static const P2 pts_s3[] = {   /* desert dash */
    { 0, 0 }, { 40, 240 }, { -40, 480 }, { 60, 760 }, { -20, 1040 },
    { 80, 1320 }, { 0, 1600 },
};
static const P2 pts_s4[] = {   /* riverside rush */
    { 0, 0 }, { 120, 140 }, { 100, 320 }, { 220, 420 }, { 200, 600 },
    { 320, 700 }, { 300, 880 }, { 420, 980 }, { 400, 1160 },
};
static const P2 pts_s5[] = {   /* night boulevard */
    { 0, 0 }, { 0, 260 }, { 60, 320 }, { 180, 320 }, { 240, 380 },
    { 240, 560 }, { 180, 620 }, { 60, 620 }, { 0, 680 }, { 0, 940 },
    { 60, 1000 }, { 180, 1000 }, { 240, 1060 }, { 240, 1240 },
};

/* drag strips: the advertised race distance (start lead-in and finish
 * run-off roads are added generically to every open track) */
static const P2 pts_d1[] = { { 0, 0 }, { 0, 150 }, { 0, 300 }, { 0, 450 } };
static const P2 pts_d2[] = { { 0, 0 }, { 0, 220 }, { 0, 440 }, { 0, 660 } };
static const P2 pts_d3[] = { { 0, 0 }, { 0, 290 }, { 0, 580 }, { 0, 870 } };
static const P2 pts_d4[] = { { 0, 0 }, { 0, 360 }, { 0, 720 }, { 0, 1080 } };
static const P2 pts_d5[] = { { 0, 0 }, { 0, 430 }, { 0, 860 }, { 0, 1290 } };

#define NPT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const TrackDef defs[RT_COUNT][TRACKS_PER_TYPE] = {
    {
        { "OVALPARK SPEEDWAY", pts_c1, NPT(pts_c1), 18.0f, 0, 1001u },
        { "GREENVALE RING",    pts_c2, NPT(pts_c2), 17.0f, 4, 1002u },
        { "PINECREST",         pts_c3, NPT(pts_c3), 17.0f, 2, 1003u },
        { "HARBOR CITY LOOP",  pts_c4, NPT(pts_c4), 17.0f, 3, 1004u },
        { "SIERRA CANYON",     pts_c5, NPT(pts_c5), 17.0f, 1, 1005u },
    },
    {
        { "COAST RUN",           pts_s1, NPT(pts_s1), 16.0f, 4, 2001u },
        { "MOUNTAIN PASS",       pts_s2, NPT(pts_s2), 15.0f, 2, 2002u },
        { "DESERT DASH",         pts_s3, NPT(pts_s3), 16.0f, 1, 2003u },
        { "RIVERSIDE RUSH",      pts_s4, NPT(pts_s4), 16.0f, 0, 2004u },
        { "NIGHTFALL BOULEVARD", pts_s5, NPT(pts_s5), 16.0f, 3, 2005u },
    },
    {
        { "DRAG STRIP 450",  pts_d1, NPT(pts_d1), 26.0f, 1, 3001u },
        { "DRAG STRIP 660",  pts_d2, NPT(pts_d2), 26.0f, 0, 3002u },
        { "DRAG STRIP 870",  pts_d3, NPT(pts_d3), 26.0f, 3, 3003u },
        { "DRAG STRIP 1080", pts_d4, NPT(pts_d4), 26.0f, 4, 3004u },
        { "DRAG STRIP 1290", pts_d5, NPT(pts_d5), 26.0f, 2, 3005u },
    },
};

const TrackDef *track_def(int type, int idx)
{
    type = vclampi(type, 0, RT_COUNT - 1);
    idx  = vclampi(idx, 0, TRACKS_PER_TYPE - 1);
    return &defs[type][idx];
}

/* ------------------------------------------------------------------ */
/* palette                                                            */
/* ------------------------------------------------------------------ */

typedef struct {
    float sky_top[3], sky_bot[3], fog[3], ground[3];
    float mount[3], sun_dir[3];
    float elev;                 /* terrain elevation amplitude */
} Palette;

static const Palette palettes[5] = {
    /* 0 meadow day */
    { { 0.30f, 0.50f, 0.82f }, { 0.78f, 0.84f, 0.90f }, { 0.76f, 0.82f, 0.88f },
      { 0.92f, 0.96f, 0.88f }, { 0.45f, 0.53f, 0.60f }, { 0.45f, 0.80f, 0.30f }, 2.0f },
    /* 1 desert */
    { { 0.36f, 0.54f, 0.80f }, { 0.87f, 0.83f, 0.72f }, { 0.86f, 0.82f, 0.72f },
      { 1.00f, 0.92f, 0.66f }, { 0.68f, 0.57f, 0.45f }, { 0.20f, 0.90f, 0.35f }, 2.5f },
    /* 2 alpine */
    { { 0.30f, 0.44f, 0.68f }, { 0.72f, 0.78f, 0.85f }, { 0.72f, 0.77f, 0.84f },
      { 0.82f, 0.92f, 0.86f }, { 0.50f, 0.54f, 0.61f }, { 0.55f, 0.70f, 0.40f }, 4.0f },
    /* 3 city dusk */
    { { 0.14f, 0.10f, 0.30f }, { 0.90f, 0.44f, 0.24f }, { 0.38f, 0.26f, 0.32f },
      { 0.30f, 0.30f, 0.34f }, { 0.12f, 0.10f, 0.16f }, { -0.70f, 0.25f, 0.60f }, 0.5f },
    /* 4 coast */
    { { 0.24f, 0.46f, 0.80f }, { 0.80f, 0.88f, 0.92f }, { 0.78f, 0.86f, 0.91f },
      { 0.90f, 0.98f, 0.88f }, { 0.44f, 0.52f, 0.60f }, { 0.60f, 0.65f, 0.45f }, 1.5f },
};

/* light color/ambient for the current track (used by game.c) */
void track_light(float *r, float *g, float *b, float *amb)
{
    if (g_trk.palette == 3) {
        *r = 1.0f; *g = 0.62f; *b = 0.45f; *amb = 0.30f;
    } else {
        *r = 1.0f; *g = 0.98f; *b = 0.92f; *amb = 0.38f;
    }
}

/* ------------------------------------------------------------------ */
/* geometry build                                                     */
/* ------------------------------------------------------------------ */

static float terrain_amp;
static unsigned scn_seed;

static float terrain_h(float x, float z)
{
    if (terrain_amp <= 0.0f)
        return 0.0f;
    /* kept non-negative: the road must never dip below the flat
     * terrain sheet at y = -0.42, or it would be buried under it */
    return terrain_amp *
           (0.5f * (sinf(x * 0.0061f + 1.3f) + cosf(z * 0.0072f + 0.5f)) +
            1.0f);
}

static P2 ctrl_pt(const TrackDef *d, int i, int closed)
{
    if (closed) {
        i = (i % d->npts + d->npts) % d->npts;
    } else {
        i = vclampi(i, 0, d->npts - 1);
    }
    return d->pts[i];
}

static void add_samp(float x, float z)
{
    if (g_trk.n < MAX_SAMP) {
        g_trk.s[g_trk.n].x = x;
        g_trk.s[g_trk.n].z = z;
        g_trk.n++;
    }
}

static void spline_build(const TrackDef *d, int closed)
{
    int nseg = closed ? d->npts : d->npts - 1;
    int s, j;

    g_trk.n = 0;
    for (s = 0; s < nseg; s++) {
        P2 p0 = ctrl_pt(d, s - 1, closed);
        P2 p1 = ctrl_pt(d, s,     closed);
        P2 p2 = ctrl_pt(d, s + 1, closed);
        P2 p3 = ctrl_pt(d, s + 2, closed);
        float dx = p2.x - p1.x, dz = p2.z - p1.z;
        float seglen = sqrtf(dx * dx + dz * dz);
        int steps = (int)(seglen / 4.0f) + 1;
        for (j = 0; j < steps; j++) {
            float t = (float)j / (float)steps;
            float t2 = t * t, t3 = t2 * t;
            float x = 0.5f * (2.0f * p1.x + (-p0.x + p2.x) * t +
                (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
                (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
            float z = 0.5f * (2.0f * p1.z + (-p0.z + p2.z) * t +
                (2.0f * p0.z - 5.0f * p1.z + 4.0f * p2.z - p3.z) * t2 +
                (-p0.z + 3.0f * p1.z - 3.0f * p2.z + p3.z) * t3);
            add_samp(x, z);
        }
    }
    if (!closed)
        add_samp(d->pts[d->npts - 1].x, d->pts[d->npts - 1].z);
}

static int wrap_idx(int i)
{
    int n = g_trk.n;
    if (g_trk.closed)
        return (i % n + n) % n;
    return vclampi(i, 0, n - 1);
}

static void compute_frames(void)
{
    int i, n = g_trk.n;
    float d = 0.0f;

    for (i = 0; i < n; i++) {
        Samp *sp = &g_trk.s[i];
        Samp *sn = &g_trk.s[wrap_idx(i + 1)];
        Samp *sm = &g_trk.s[wrap_idx(i - 1)];
        float fx = sn->x - sm->x, fz = sn->z - sm->z;
        float l = sqrtf(fx * fx + fz * fz);
        if (l < 1e-5f) { fx = 0.0f; fz = 1.0f; l = 1.0f; }
        sp->fx = fx / l;
        sp->fz = fz / l;
        sp->rx = sp->fz;
        sp->rz = -sp->fx;
        sp->y = terrain_h(sp->x, sp->z);
    }
    for (i = 0; i < n; i++) {
        Samp *sp = &g_trk.s[i];
        if (i > 0) {
            Samp *sm = &g_trk.s[i - 1];
            float dx = sp->x - sm->x, dz = sp->z - sm->z;
            d += sqrtf(dx * dx + dz * dz);
        }
        sp->d = d;
    }
    if (g_trk.closed) {
        Samp *a = &g_trk.s[n - 1], *b = &g_trk.s[0];
        float dx = b->x - a->x, dz = b->z - a->z;
        g_trk.len = a->d + sqrtf(dx * dx + dz * dz);
    } else {
        g_trk.len = g_trk.s[n - 1].d;
    }
    /* curvature: signed heading change per meter, smoothed */
    for (i = 0; i < n; i++) {
        Samp *sp = &g_trk.s[i];
        Samp *sn = &g_trk.s[wrap_idx(i + 1)];
        float cross = sp->fx * sn->fz - sp->fz * sn->fx;
        float dot = vclampf(sp->fx * sn->fx + sp->fz * sn->fz, -1.0f, 1.0f);
        float ang = atan2f(cross, dot);
        float ds = 4.0f;
        sp->k = ang / ds;
    }
    /* box smooth curvature */
    {
        static float tmp[MAX_SAMP];
        for (i = 0; i < n; i++) {
            float sum = 0.0f;
            int j;
            for (j = -3; j <= 3; j++)
                sum += g_trk.s[wrap_idx(i + j)].k;
            tmp[i] = sum / 7.0f;
        }
        for (i = 0; i < n; i++)
            g_trk.s[i].k = tmp[i];
    }
}

static void compute_ai_speeds(void)
{
    int i, n = g_trk.n;
    int passes = g_trk.closed ? 2 : 1;
    int p;

    for (i = 0; i < n; i++) {
        float kk = fabsf(g_trk.s[i].k);
        float v = (kk < 1e-4f) ? 80.0f : sqrtf(10.5f / kk);
        g_trk.s[i].aiv = vclampf(v, 9.0f, 80.0f);
    }
    /* limit approach speed so even the weakest brakes stop in time */
    for (p = 0; p < passes; p++) {
        for (i = n - 1; i >= 0; i--) {
            Samp *sp = &g_trk.s[i];
            Samp *sn = &g_trk.s[wrap_idx(i + 1)];
            float ds = 4.0f;
            float vmax = sqrtf(sn->aiv * sn->aiv + 2.0f * 8.2f * ds);
            if (sp->aiv > vmax)
                sp->aiv = vmax;
        }
    }
}

/* distance from a point to the road centerline (coarse) */
static float dist_to_road(float x, float z)
{
    float best = 1e9f;
    int i;
    for (i = 0; i < g_trk.n; i += 2) {
        float dx = g_trk.s[i].x - x, dz = g_trk.s[i].z - z;
        float dd = dx * dx + dz * dz;
        if (dd < best)
            best = dd;
    }
    return sqrtf(best);
}

/* height of the visible ground surface at a point: road level on the
 * shoulder, the skirt blend beside it, the flat plain beyond.  Scenery
 * must sit on this surface, not on terrain_h(): the road follows the
 * terrain but the ground the player sees does not */
static float ground_h(float x, float z)
{
    float best = 1e9f;
    float hw = g_trk.width * 0.5f;
    float d;
    int bi = 0, i;

    for (i = 0; i < g_trk.n; i += 2) {
        float dx = g_trk.s[i].x - x, dz = g_trk.s[i].z - z;
        float dd = dx * dx + dz * dz;
        if (dd < best) { best = dd; bi = i; }
    }
    d = sqrtf(best);
    if (d <= hw + 2.2f)
        return g_trk.s[bi].y;
    if (d >= hw + 34.0f)
        return -0.42f;
    return vlerpf(g_trk.s[bi].y, -0.4f, (d - (hw + 2.2f)) / 31.8f);
}

/* every open track (sprint and drag) gets extra road before the start
 * line and after the finish line */
#define APRON_LEAD(type) ((type) == RT_DRAG ? 170.0f : 130.0f)
#define APRON_RUN(type)  ((type) == RT_DRAG ? 280.0f : 190.0f)

float track_start_d(void)
{
    return (g_trk.type == RT_CIRCUIT) ? 0.0f : APRON_LEAD(g_trk.type);
}

float track_finish_d(void)
{
    return g_trk.len -
           ((g_trk.type == RT_CIRCUIT) ? 5.0f : APRON_RUN(g_trk.type));
}

/* scenery kinds */
enum { SC_PINE = 0, SC_LEAF, SC_ROCK, SC_LAMP, SC_BUILD, SC_TIRES, SC_STAND };

static void place_scenery(void)
{
    unsigned rs = scn_seed;
    int i;
    int pal = g_trk.palette;
    float dens[3] = { 0.6f, 1.0f, 1.7f };
    float density = dens[vclampi(g_cfg.detail, 0, 2)];
    int step = (int)(5.0f / density) + 1;

    g_trk.nobj = 0;
    for (i = 0; i < g_trk.n; i += step) {
        const Samp *sp = &g_trk.s[i];
        float side = (vrndf(&rs) < 0.5f) ? -1.0f : 1.0f;
        float off = g_trk.width * 0.5f + 9.0f + vrndf(&rs) * 30.0f;
        float x = sp->x + sp->rx * off * side;
        float z = sp->z + sp->rz * off * side;
        int kind;
        float scale = 0.75f + vrndf(&rs) * 0.6f;
        float r = vrndf(&rs);

        if (vrndf(&rs) > 0.75f)
            continue;
        if (dist_to_road(x, z) < g_trk.width * 0.5f + 5.0f)
            continue;

        switch (pal) {
        case 0:  kind = (r < 0.70f) ? SC_LEAF : SC_PINE; break;
        case 1:  kind = (r < 0.75f) ? SC_ROCK : SC_LEAF; break;
        case 2:  kind = (r < 0.85f) ? SC_PINE : SC_ROCK; break;
        case 3:  kind = (r < 0.60f) ? SC_BUILD : SC_LAMP; break;
        default: kind = (r < 0.50f) ? SC_LEAF :
                        (r < 0.75f) ? SC_PINE : SC_LAMP; break;
        }
        if (g_trk.type == RT_DRAG && vrndf(&rs) < 0.5f)
            kind = (pal == 3) ? SC_BUILD : SC_LAMP;

        if (g_trk.nobj < MAX_SCENE) {
            SceneObj *o = &g_trk.obj[g_trk.nobj++];
            o->x = x;
            o->z = z;
            o->kind = kind;
            o->rot = vrndf(&rs) * 360.0f;
            if (kind == SC_BUILD) {
                o->s = 9.0f + vrndf(&rs) * 14.0f;       /* half footprint */
                o->y = 18.0f + vrndf(&rs) * 42.0f;      /* height         */
                /* push the whole footprint clear of the road */
                {
                    float need = g_trk.width * 0.5f + o->s * 1.5f + 4.0f;
                    float have = dist_to_road(x, z);
                    if (have < need) {
                        o->x = x = sp->x + sp->rx * (off + need - have) * side;
                        o->z = z = sp->z + sp->rz * (off + need - have) * side;
                    }
                    if (dist_to_road(x, z) < need) {    /* still too close */
                        g_trk.nobj--;
                        continue;
                    }
                }
            } else {
                o->s = scale;
                o->y = ground_h(x, z);
            }
        }
    }

    /* tire stacks on the outside of tight corners */
    if (g_trk.type != RT_DRAG) {
        for (i = 0; i < g_trk.n; i += 8) {
            const Samp *sp = &g_trk.s[i];
            float side;
            if (fabsf(sp->k) < 0.018f || g_trk.nobj >= MAX_SCENE)
                continue;
            side = (sp->k > 0.0f) ? 1.0f : -1.0f;   /* outer side */
            {
                SceneObj *o = &g_trk.obj[g_trk.nobj++];
                float off = g_trk.width * 0.5f + 2.6f;
                o->x = sp->x + sp->rx * off * side;
                o->z = sp->z + sp->rz * off * side;
                o->y = sp->y;
                o->s = 1.0f;
                o->rot = vrndf(&rs) * 360.0f;
                o->kind = SC_TIRES;
            }
        }
        /* grandstands flanking the start line */
        for (i = -1; i <= 1; i += 2) {
            const Samp *sp = &g_trk.s[8];
            float off = g_trk.width * 0.5f + 12.0f;
            float dx = -sp->rx * (float)i, dz = -sp->rz * (float)i;
            if (g_trk.nobj >= MAX_SCENE)
                break;
            {
                SceneObj *o = &g_trk.obj[g_trk.nobj++];
                o->x = sp->x + sp->rx * off * (float)i;
                o->z = sp->z + sp->rz * off * (float)i;
                o->y = ground_h(o->x, o->z);
                o->s = 1.0f;
                /* local +Z faces the road */
                o->rot = RAD2DEG(atan2f(dx, dz));
                o->kind = SC_STAND;
            }
        }
    }
}

void track_build(int type, int idx)
{
    const TrackDef *d = track_def(type, idx);
    const Palette *pal = &palettes[d->palette];
    TrackDef ext;
    static P2 xpts[40];
    int i;

    memset(&g_trk, 0, sizeof(g_trk));
    g_trk.closed = (type == RT_CIRCUIT);
    g_trk.type = type;
    g_trk.width = d->width;
    g_trk.palette = d->palette;
    terrain_amp = (type == RT_DRAG) ? 0.0f : pal->elev;
    scn_seed = d->seed;

    /* open tracks: extend the control polygon straight out at both
     * ends so there is road before the start and after the finish */
    ext = *d;
    if (!g_trk.closed && d->npts + 2 <= (int)(sizeof(xpts) / sizeof(xpts[0]))) {
        float dx = d->pts[0].x - d->pts[1].x;
        float dz = d->pts[0].z - d->pts[1].z;
        float l = sqrtf(dx * dx + dz * dz);
        if (l < 1e-3f) l = 1.0f;
        xpts[0].x = d->pts[0].x + dx / l * APRON_LEAD(type);
        xpts[0].z = d->pts[0].z + dz / l * APRON_LEAD(type);
        for (i = 0; i < d->npts; i++)
            xpts[i + 1] = d->pts[i];
        dx = d->pts[d->npts - 1].x - d->pts[d->npts - 2].x;
        dz = d->pts[d->npts - 1].z - d->pts[d->npts - 2].z;
        l = sqrtf(dx * dx + dz * dz);
        if (l < 1e-3f) l = 1.0f;
        xpts[d->npts + 1].x = d->pts[d->npts - 1].x + dx / l * APRON_RUN(type);
        xpts[d->npts + 1].z = d->pts[d->npts - 1].z + dz / l * APRON_RUN(type);
        ext.pts = xpts;
        ext.npts = d->npts + 2;
    }

    spline_build(&ext, g_trk.closed);
    compute_frames();
    compute_ai_speeds();
    place_scenery();

    g_trk.minx = g_trk.maxx = g_trk.s[0].x;
    g_trk.minz = g_trk.maxz = g_trk.s[0].z;
    for (i = 0; i < g_trk.n; i++) {
        if (g_trk.s[i].x < g_trk.minx) g_trk.minx = g_trk.s[i].x;
        if (g_trk.s[i].x > g_trk.maxx) g_trk.maxx = g_trk.s[i].x;
        if (g_trk.s[i].z < g_trk.minz) g_trk.minz = g_trk.s[i].z;
        if (g_trk.s[i].z > g_trk.maxz) g_trk.maxz = g_trk.s[i].z;
    }
    for (i = 0; i < 3; i++) {
        g_trk.sky_top[i] = pal->sky_top[i];
        g_trk.sky_bot[i] = pal->sky_bot[i];
        g_trk.fog[i] = pal->fog[i];
        g_trk.ground[i] = pal->ground[i];
        g_trk.sun_dir[i] = pal->sun_dir[i];
        g_trk.mount[i] = pal->mount[i];
    }
}

int track_sample_at(float d)
{
    int n = g_trk.n, idx;
    if (n < 2)
        return 0;
    if (g_trk.closed) {
        d = fmodf(d, g_trk.len);
        if (d < 0.0f)
            d += g_trk.len;
    } else {
        d = vclampf(d, 0.0f, g_trk.len);
    }
    idx = (int)(d / g_trk.len * (float)n);
    idx = vclampi(idx, 0, n - 1);
    while (idx < n - 1 && g_trk.s[idx + 1].d <= d)
        idx++;
    while (idx > 0 && g_trk.s[idx].d > d)
        idx--;
    return idx;
}

int track_nearest(float x, float z, int hint)
{
    int n = g_trk.n;
    int best = 0, i;
    float bd = 1e18f;

    if (hint < 0) {
        for (i = 0; i < n; i++) {
            float dx = g_trk.s[i].x - x, dz = g_trk.s[i].z - z;
            float dd = dx * dx + dz * dz;
            if (dd < bd) { bd = dd; best = i; }
        }
        return best;
    }
    for (i = hint - 30; i <= hint + 30; i++) {
        int j = wrap_idx(i);
        float dx = g_trk.s[j].x - x, dz = g_trk.s[j].z - z;
        float dd = dx * dx + dz * dz;
        if (dd < bd) { bd = dd; best = j; }
    }
    return best;
}

/* ------------------------------------------------------------------ */
/* GL lists                                                           */
/* ------------------------------------------------------------------ */

static GLuint list_track, list_rock, list_lamp;
static GLuint list_tires, list_stand;
static int track_lists_ready;

static void cone(float r, float y0, float y1, int segs)
{
    int i;
    float h = y1 - y0;
    glBegin(GL_TRIANGLES);
    for (i = 0; i < segs; i++) {
        float a0 = 2.0f * VPI * (float)i / segs;
        float a1 = 2.0f * VPI * (float)(i + 1) / segs;
        float nx0 = cosf((a0 + a1) * 0.5f), nz0 = sinf((a0 + a1) * 0.5f);
        float ny = (h > 0.0f) ? r / (fabsf(h) + r) : -r / (fabsf(h) + r);
        glNormal3f(nx0 * (1.0f - fabsf(ny)), ny, nz0 * (1.0f - fabsf(ny)));
        glVertex3f(0.0f, y1, 0.0f);
        glVertex3f(cosf(a0) * r, y0, sinf(a0) * r);
        glVertex3f(cosf(a1) * r, y0, sinf(a1) * r);
    }
    glEnd();
}

static void cylinder(float r, float y0, float y1, int segs)
{
    int i;
    glBegin(GL_QUADS);
    for (i = 0; i < segs; i++) {
        float a0 = 2.0f * VPI * (float)i / segs;
        float a1 = 2.0f * VPI * (float)(i + 1) / segs;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        glNormal3f(c0, 0.0f, s0);
        glVertex3f(c0 * r, y0, s0 * r);
        glVertex3f(c1 * r, y0, s1 * r);
        glVertex3f(c1 * r, y1, s1 * r);
        glVertex3f(c0 * r, y1, s0 * r);
    }
    glEnd();
}

static void box(float x0, float y0, float z0, float x1, float y1, float z1)
{
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1);
    glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0);
    glVertex3f(x1, y1, z0); glVertex3f(x1, y0, z0);
    glNormal3f(0, 0, 1);
    glVertex3f(x0, y0, z1); glVertex3f(x1, y0, z1);
    glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
    glNormal3f(-1, 0, 0);
    glVertex3f(x0, y0, z0); glVertex3f(x0, y0, z1);
    glVertex3f(x0, y1, z1); glVertex3f(x0, y1, z0);
    glNormal3f(1, 0, 0);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0);
    glVertex3f(x1, y1, z1); glVertex3f(x1, y0, z1);
    glNormal3f(0, 1, 0);
    glVertex3f(x0, y1, z0); glVertex3f(x0, y1, z1);
    glVertex3f(x1, y1, z1); glVertex3f(x1, y1, z0);
    glEnd();
}

static void build_object_lists(void)
{
    /* rock: squat two-lobed boulder; grey granite everywhere except
     * the desert, which keeps a warm sandstone tint */
    glNewList(list_rock, GL_COMPILE);
    if (g_trk.palette == 1)
        glColor3f(0.60f, 0.51f, 0.40f);
    else
        glColor3f(0.44f, 0.44f, 0.43f);
    cone(2.2f, 0.0f, 1.05f, 7);
    glPushMatrix();
    glTranslatef(0.8f, 0.0f, 0.4f);
    if (g_trk.palette == 1)
        glColor3f(0.67f, 0.57f, 0.45f);
    else
        glColor3f(0.51f, 0.51f, 0.49f);
    cone(1.2f, 0.0f, 1.60f, 5);
    glPopMatrix();
    glEndList();

    /* street lamp */
    glNewList(list_lamp, GL_COMPILE);
    glColor3f(0.25f, 0.26f, 0.28f);
    box(-0.10f, 0.0f, -0.10f, 0.10f, 5.2f, 0.10f);
    box(-0.08f, 5.0f, -1.6f, 0.08f, 5.16f, 0.10f);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.92f, 0.62f);
    box(-0.16f, 4.82f, -1.7f, 0.16f, 5.0f, -1.2f);
    if (g_trk.palette == 3) {
        /* warm halo at dusk */
        int j;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.0f, 0.85f, 0.50f, 0.50f);
        glVertex3f(0.0f, 4.9f, -1.45f);
        glColor4f(1.0f, 0.80f, 0.40f, 0.0f);
        for (j = 0; j <= 10; j++) {
            float a = 2.0f * VPI * (float)j / 10.0f;
            glVertex3f(cosf(a) * 1.1f, 4.9f + sinf(a) * 1.1f, -1.45f);
        }
        glEnd();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
    }
    glEnable(GL_LIGHTING);
    glEndList();

    /* stack of racing tires (red/white/red) */
    glNewList(list_tires, GL_COMPILE);
    glColor3f(0.72f, 0.10f, 0.10f);
    cylinder(0.55f, 0.0f, 0.44f, 10);
    glColor3f(0.88f, 0.88f, 0.88f);
    cylinder(0.55f, 0.44f, 0.88f, 10);
    glColor3f(0.72f, 0.10f, 0.10f);
    cylinder(0.55f, 0.88f, 1.32f, 10);
    glColor3f(0.10f, 0.10f, 0.10f);
    {
        int j;
        glNormal3f(0.0f, 1.0f, 0.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 1.32f, 0.0f);
        for (j = 0; j <= 10; j++) {
            float a = 2.0f * VPI * (float)j / 10.0f;
            glVertex3f(cosf(a) * 0.55f, 1.32f, sinf(a) * 0.55f);
        }
        glEnd();
    }
    glEndList();

    /* grandstand: stepped rows with a colored crowd and a roof
     * (local +Z faces the road) */
    glNewList(list_stand, GL_COMPILE);
    {
        static const float crowd[5][3] = {
            { 0.75f, 0.28f, 0.28f }, { 0.30f, 0.38f, 0.75f },
            { 0.80f, 0.76f, 0.30f }, { 0.78f, 0.78f, 0.82f },
            { 0.30f, 0.62f, 0.38f },
        };
        unsigned srs = 0xC0FFEEu;
        int row, seg;
        glColor3f(0.34f, 0.35f, 0.39f);
        box(-7.0f, 0.0f, -3.2f, 7.0f, 0.9f, 2.4f);
        for (row = 0; row < 5; row++) {
            float y0 = 0.9f + (float)row * 0.62f;
            float z1 = 2.4f - (float)row * 1.05f;
            float z0 = z1 - 1.05f;
            glColor3f(0.40f, 0.41f, 0.45f);
            box(-7.0f, y0 - 0.62f, z0, 7.0f, y0, z1);
            /* crowd blobs on top of each row */
            glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            for (seg = 0; seg < 14; seg++) {
                const float *cc = crowd[vrnd(&srs) % 5];
                float x0 = -6.8f + (float)seg * 0.97f;
                if (vrndf(&srs) < 0.25f)
                    continue;   /* empty seat */
                glColor3f(cc[0], cc[1], cc[2]);
                glVertex3f(x0, y0 + 0.02f, z0 + 0.15f);
                glVertex3f(x0 + 0.7f, y0 + 0.02f, z0 + 0.15f);
                glVertex3f(x0 + 0.7f, y0 + 0.02f, z0 + 0.85f);
                glVertex3f(x0, y0 + 0.02f, z0 + 0.85f);
            }
            glEnd();
        }
        /* roof on pillars */
        glColor3f(0.28f, 0.29f, 0.33f);
        box(-7.0f, 0.9f, -3.2f, -6.75f, 5.0f, -2.95f);
        box(6.75f, 0.9f, -3.2f, 7.0f, 5.0f, -2.95f);
        glColor3f(0.55f, 0.14f, 0.14f);
        box(-7.4f, 5.0f, -3.5f, 7.4f, 5.3f, 1.6f);
    }
    glEndList();
}

/* ---- rolling terrain mesh (flat near the road, hills far away) ---- */

#define HG_MAX 85
static float hg[HG_MAX + 1][HG_MAX + 1];
static int   hg_n;
static float hg_x0, hg_z0, hg_cw, hg_ch;
static float hg_tint[3];

static float hg_flat;   /* grid cell diagonal, set by draw_hills */

static float hill_height(float x, float z)
{
    static const float amp[5] = { 10.0f, 16.0f, 30.0f, 4.0f, 9.0f };
    float hw = g_trk.width * 0.5f;
    /* the flat corridor must exceed the grid cell diagonal: a raised
     * quad whose corners all lie outside the corridor could otherwise
     * span - and bury - the road */
    float corridor = hw + 30.0f + hg_flat;
    float d = dist_to_road(x, z);
    float ramp, n, h;
    if (d < corridor)
        return -0.42f;
    ramp = vclampf((d - corridor) / 140.0f, 0.0f, 1.0f);
    n = gfx_fbm(x * 0.004f, z * 0.004f, 4, scn_seed ^ 0x9E37u);
    h = (n - 0.45f) * 2.0f * amp[g_trk.palette];
    if (h < 0.0f)
        h = 0.0f;
    return -0.42f + h * ramp;
}

static float hg_at(int gz, int gx)
{
    return hg[vclampi(gz, 0, hg_n)][vclampi(gx, 0, hg_n)];
}

static void hg_vertex(int gz, int gx)
{
    float x = hg_x0 + (float)gx * hg_cw;
    float z = hg_z0 + (float)gz * hg_ch;
    float dx = (hg_at(gz, gx + 1) - hg_at(gz, gx - 1)) / (2.0f * hg_cw);
    float dz = (hg_at(gz + 1, gx) - hg_at(gz - 1, gx)) / (2.0f * hg_ch);
    float l = sqrtf(dx * dx + dz * dz + 1.0f);
    /* large-scale color patches break up the uniform lawn look */
    float shade = 0.74f + 0.5f * gfx_fbm(x * 0.006f, z * 0.006f, 3,
                                         scn_seed ^ 0xA11u);
    shade = vclampf(shade, 0.62f, 1.18f);
    glColor3f(hg_tint[0] * shade, hg_tint[1] * shade, hg_tint[2] * shade);
    glNormal3f(-dx / l, 1.0f / l, -dz / l);
    glTexCoord2f(x / 6.0f, z / 6.0f);
    glVertex3f(x, hg[gz][gx], z);
}

static void draw_hills(void)
{
    static const int res[3] = { 56, 72, 84 };
    int gx, gz;

    /* the mesh must reach past the fog so the single huge ground
     * quad below (whose per-vertex fog is wrong up close) is only
     * ever visible fully fogged */
    hg_n = res[vclampi(g_cfg.detail, 0, 2)];
    hg_x0 = g_trk.minx - 1600.0f;
    hg_z0 = g_trk.minz - 1600.0f;
    hg_cw = (g_trk.maxx + 1600.0f - hg_x0) / (float)hg_n;
    hg_ch = (g_trk.maxz + 1600.0f - hg_z0) / (float)hg_n;
    hg_flat = sqrtf(hg_cw * hg_cw + hg_ch * hg_ch);
    for (gz = 0; gz <= hg_n; gz++)
        for (gx = 0; gx <= hg_n; gx++)
            hg[gz][gx] = hill_height(hg_x0 + (float)gx * hg_cw,
                                     hg_z0 + (float)gz * hg_ch);

    if (g_trk.palette == 3) {
        tex_off();
        hg_tint[0] = 0.17f; hg_tint[1] = 0.17f; hg_tint[2] = 0.19f;
    } else {
        tex_bind(TEX_GRASS);
        hg_tint[0] = g_trk.ground[0];
        hg_tint[1] = g_trk.ground[1];
        hg_tint[2] = g_trk.ground[2];
    }
    glBegin(GL_QUADS);
    for (gz = 0; gz < hg_n; gz++) {
        for (gx = 0; gx < hg_n; gx++) {
            /* draw every cell: small quads keep per-vertex fog correct */
            hg_vertex(gz, gx);
            hg_vertex(gz, gx + 1);
            hg_vertex(gz + 1, gx + 1);
            hg_vertex(gz + 1, gx);
        }
    }
    glEnd();
    tex_off();
}

static void road_vertex(const Samp *sp, float lat, float lift)
{
    glVertex3f(sp->x + sp->rx * lat, sp->y + lift, sp->z + sp->rz * lat);
}

/* skirt vertex: blends road height down to the flat plain */
static void skirt_vertex(const Samp *sp, float lat, float t)
{
    float y = vlerpf(sp->y, -0.4f, t);
    glVertex3f(sp->x + sp->rx * lat, y, sp->z + sp->rz * lat);
}

/* two rows of checker squares across the road at sample i0
 * (must be called between glBegin(GL_QUADS)/glEnd) */
static void draw_checker_line(int i0, float halfw)
{
    const Samp *a = &g_trk.s[wrap_idx(i0)];
    int cells = (int)(halfw * 2.0f);
    int c, r;
    for (r = 0; r < 2; r++) {
        float f0 = (float)r, f1 = (float)(r + 1);
        for (c = 0; c < cells; c++) {
            float l0 = -halfw + (float)c, l1 = l0 + 1.0f;
            float m = ((c + r) & 1) ? 0.92f : 0.06f;
            glColor3f(m, m, m);
            glVertex3f(a->x + a->rx * l0 + a->fx * f0, a->y + 0.03f,
                       a->z + a->rz * l0 + a->fz * f0);
            glVertex3f(a->x + a->rx * l1 + a->fx * f0, a->y + 0.03f,
                       a->z + a->rz * l1 + a->fz * f0);
            glVertex3f(a->x + a->rx * l1 + a->fx * f1, a->y + 0.03f,
                       a->z + a->rz * l1 + a->fz * f1);
            glVertex3f(a->x + a->rx * l0 + a->fx * f1, a->y + 0.03f,
                       a->z + a->rz * l0 + a->fz * f1);
        }
    }
}

static void draw_gantry(int i0)
{
    const Samp *sp = &g_trk.s[wrap_idx(i0)];
    float hw = g_trk.width * 0.5f + 1.2f;
    float px[2], pz[2];
    int s;

    px[0] = sp->x - sp->rx * hw; pz[0] = sp->z - sp->rz * hw;
    px[1] = sp->x + sp->rx * hw; pz[1] = sp->z + sp->rz * hw;
    glColor3f(0.30f, 0.31f, 0.34f);
    for (s = 0; s < 2; s++) {
        glPushMatrix();
        glTranslatef(px[s], sp->y, pz[s]);
        box(-0.25f, 0.0f, -0.25f, 0.25f, 6.4f, 0.25f);
        glPopMatrix();
    }
    /* beam */
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(px[0] - sp->fx * 0.4f, sp->y + 6.4f, pz[0] - sp->fz * 0.4f);
    glVertex3f(px[1] - sp->fx * 0.4f, sp->y + 6.4f, pz[1] - sp->fz * 0.4f);
    glVertex3f(px[1] + sp->fx * 0.4f, sp->y + 6.4f, pz[1] + sp->fz * 0.4f);
    glVertex3f(px[0] + sp->fx * 0.4f, sp->y + 6.4f, pz[0] + sp->fz * 0.4f);
    glEnd();
    /* banner */
    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    glColor3f(0.85f, 0.10f, 0.10f);
    glVertex3f(px[0], sp->y + 6.4f, pz[0]);
    glVertex3f(px[1], sp->y + 6.4f, pz[1]);
    glColor3f(0.55f, 0.05f, 0.05f);
    glVertex3f(px[1], sp->y + 5.6f, pz[1]);
    glVertex3f(px[0], sp->y + 5.6f, pz[0]);
    glEnd();
    glEnable(GL_LIGHTING);
}

static void draw_guardrails(void)
{
    static unsigned char need[MAX_SAMP], run[MAX_SAMP];
    int i, j, side;
    float hw = g_trk.width * 0.5f;
    int wall_everywhere = (g_trk.type == RT_DRAG || g_trk.palette == 3);
    int n = g_trk.n;

    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    for (side = -1; side <= 1; side += 2) {
        /* rail on the outside of curves; dilate each stretch a few
         * samples so nearby fragments merge into one continuous rail
         * instead of scattered short pieces */
        for (i = 0; i < n; i++)
            need[i] = (unsigned char)(wall_everywhere ||
                      (g_trk.s[i].k * (float)side > 0.0075f));
        if (wall_everywhere) {
            memcpy(run, need, (size_t)n);
        } else {
            for (i = 0; i < n; i++) {
                int hit = 0;
                for (j = -6; j <= 6 && !hit; j++)
                    hit = need[wrap_idx(i + j)];
                run[i] = (unsigned char)hit;
            }
        }
        for (i = 0; i < n - 1; i++) {
            const Samp *a = &g_trk.s[i];
            const Samp *b = &g_trk.s[wrap_idx(i + 1)];
            float off = hw + 1.0f;
            int na = run[i], nb = run[wrap_idx(i + 1)];
            /* rail height tapers down at the ends of a run so it does
             * not start or stop with a hard vertical cut */
            float ha = na ? 0.95f : 0.32f;
            float hb = nb ? 0.95f : 0.32f;
            if (!na && !nb)
                continue;
            if (wall_everywhere) {
                glColor3f(0.48f, 0.48f, 0.50f);
            } else {
                /* galvanized armco: lighter top edge, darker base */
                glColor3f(0.40f, 0.41f, 0.44f);
            }
            glVertex3f(a->x + a->rx * off * (float)side, a->y + 0.25f,
                       a->z + a->rz * off * (float)side);
            glVertex3f(b->x + b->rx * off * (float)side, b->y + 0.25f,
                       b->z + b->rz * off * (float)side);
            if (!wall_everywhere)
                glColor3f(0.55f, 0.56f, 0.60f);
            glVertex3f(b->x + b->rx * off * (float)side, b->y + hb,
                       b->z + b->rz * off * (float)side);
            glVertex3f(a->x + a->rx * off * (float)side, a->y + ha,
                       a->z + a->rz * off * (float)side);
            /* support posts */
            if (!wall_everywhere && na && nb && (i % 5) == 0) {
                float px = a->x + a->rx * (off + 0.06f) * (float)side;
                float pz = a->z + a->rz * (off + 0.06f) * (float)side;
                glColor3f(0.28f, 0.29f, 0.31f);
                glVertex3f(px - a->fx * 0.07f, a->y + 0.02f, pz - a->fz * 0.07f);
                glVertex3f(px + a->fx * 0.07f, a->y + 0.02f, pz + a->fz * 0.07f);
                glVertex3f(px + a->fx * 0.07f, a->y + 0.92f, pz + a->fz * 0.07f);
                glVertex3f(px - a->fx * 0.07f, a->y + 0.92f, pz - a->fz * 0.07f);
            }
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

/* one ring of mountain silhouettes; haze mixes toward the fog color
 * so distant ridges fade atmospherically */
static void mountain_ring(float rad, float haze, int count,
                          float hmin, float hmax, unsigned seed)
{
    float cx = (g_trk.minx + g_trk.maxx) * 0.5f;
    float cz = (g_trk.minz + g_trk.maxz) * 0.5f;
    unsigned rs = seed;
    int i;

    glBegin(GL_TRIANGLES);
    for (i = 0; i < count; i++) {
        float a = 2.0f * VPI * (float)i / count + vrndf(&rs) * 0.25f;
        float h = hmin + vrndf(&rs) * (hmax - hmin);
        float w = 0.26f + vrndf(&rs) * 0.24f;
        float shade = 0.85f + vrndf(&rs) * 0.30f;
        float r = vlerpf(g_trk.mount[0] * shade, g_trk.fog[0], haze);
        float g = vlerpf(g_trk.mount[1] * shade, g_trk.fog[1], haze);
        float b = vlerpf(g_trk.mount[2] * shade, g_trk.fog[2], haze);
        float px = cx + cosf(a) * rad,        pz = cz + sinf(a) * rad;
        float x0 = cx + cosf(a - w) * rad,    z0 = cz + sinf(a - w) * rad;
        float x1 = cx + cosf(a + w) * rad,    z1 = cz + sinf(a + w) * rad;
        float sx = cx + cosf(a + w * 0.45f) * rad;
        float sz = cz + sinf(a + w * 0.45f) * rad;

        glColor3f(r, g, b);
        glVertex3f(x0, -2.0f, z0);
        glVertex3f(x1, -2.0f, z1);
        glVertex3f(px, h, pz);
        /* secondary summit for a jagged ridge line */
        glColor3f(r * 0.94f, g * 0.94f, b * 0.96f);
        glVertex3f(px, -2.0f, pz);
        glVertex3f(x1, -2.0f, z1);
        glVertex3f(sx, h * 0.62f, sz);
    }
    glEnd();
}

static void draw_mountains(void)
{
    glDisable(GL_LIGHTING);
    mountain_ring(1500.0f, 0.68f, 24, 100.0f, 270.0f, scn_seed ^ 0xBEEFu);
    mountain_ring(1080.0f, 0.40f, 15, 55.0f, 160.0f, scn_seed ^ 0x51DEu);
    glEnable(GL_LIGHTING);
}

/* trees as textured crossed billboards - far closer to a real tree
 * silhouette than solid cones */
static void draw_tree_billboards(int kind)
{
    int i, open = 0;
    for (i = 0; i < g_trk.nobj; i++) {
        const SceneObj *o = &g_trk.obj[i];
        float w, h, ca, sa, y0;
        if (o->kind != kind)
            continue;
        if (!open) {
            tex_bind(kind == SC_PINE ? TEX_TREE_PINE : TEX_TREE_LEAF);
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glEnable(GL_ALPHA_TEST);
            glAlphaFunc(GL_GREATER, 0.40f);
            if (g_trk.palette == 3)
                glColor3f(0.50f, 0.42f, 0.48f);   /* dusk tint */
            else
                glColor3f(0.98f, 0.98f, 0.96f);
            glBegin(GL_QUADS);
            open = 1;
        }
        w = (kind == SC_PINE ? 2.3f : 2.9f) * o->s;
        h = (kind == SC_PINE ? 8.4f : 7.2f) * o->s;
        ca = cosf(DEG2RAD(o->rot));
        sa = sinf(DEG2RAD(o->rot));
        y0 = o->y - 0.3f;
        /* per-tree tint variation breaks up the repeated sprite */
        {
            float sh = 0.72f + 0.36f * (o->rot / 360.0f);
            if (g_trk.palette == 3)
                glColor3f(0.50f * sh, 0.42f * sh, 0.48f * sh);
            else
                glColor3f(0.98f * sh, 0.98f * sh, 0.96f * sh);
        }
        glTexCoord2f(0, 1); glVertex3f(o->x - ca * w, y0, o->z - sa * w);
        glTexCoord2f(1, 1); glVertex3f(o->x + ca * w, y0, o->z + sa * w);
        glTexCoord2f(1, 0); glVertex3f(o->x + ca * w, y0 + h, o->z + sa * w);
        glTexCoord2f(0, 0); glVertex3f(o->x - ca * w, y0 + h, o->z - sa * w);
        glTexCoord2f(0, 1); glVertex3f(o->x + sa * w, y0, o->z - ca * w);
        glTexCoord2f(1, 1); glVertex3f(o->x - sa * w, y0, o->z + ca * w);
        glTexCoord2f(1, 0); glVertex3f(o->x - sa * w, y0 + h, o->z + ca * w);
        glTexCoord2f(0, 0); glVertex3f(o->x + sa * w, y0 + h, o->z - ca * w);
    }
    if (open) {
        glEnd();
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
        tex_off();
    }
}

static void draw_scenery(void)
{
    int i;
    /* untextured objects */
    for (i = 0; i < g_trk.nobj; i++) {
        const SceneObj *o = &g_trk.obj[i];
        if (o->kind == SC_BUILD || o->kind == SC_PINE || o->kind == SC_LEAF)
            continue;
        glPushMatrix();
        glTranslatef(o->x, (o->kind == SC_LAMP) ? 0.0f : o->y, o->z);
        glRotatef(o->rot, 0.0f, 1.0f, 0.0f);
        glScalef(o->s, o->s, o->s);
        switch (o->kind) {
        case SC_ROCK:  glCallList(list_rock);  break;
        case SC_LAMP:  glCallList(list_lamp);  break;
        case SC_TIRES: glCallList(list_tires); break;
        case SC_STAND: glCallList(list_stand); break;
        }
        glPopMatrix();
    }
    /* soft ground shadows under trees and rocks */
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (i = 0; i < g_trk.nobj; i++) {
        const SceneObj *o = &g_trk.obj[i];
        float rad;
        int j;
        if (o->kind != SC_PINE && o->kind != SC_LEAF && o->kind != SC_ROCK)
            continue;
        rad = (o->kind == SC_ROCK ? 2.2f : 2.6f) * o->s;
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.0f, 0.0f, 0.0f, 0.30f);
        glVertex3f(o->x, o->y - 0.24f, o->z);
        glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
        for (j = 0; j <= 10; j++) {
            float a = 2.0f * VPI * (float)j / 10.0f;
            glVertex3f(o->x + cosf(a) * rad, o->y - 0.24f,
                       o->z + sinf(a) * rad);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    draw_tree_billboards(SC_PINE);
    draw_tree_billboards(SC_LEAF);
    /* buildings: all walls with one texture bind, then all roofs */
    tex_bind(TEX_WALL);
    glColor3f(1.0f, 1.0f, 1.0f);
    for (i = 0; i < g_trk.nobj; i++) {
        const SceneObj *o = &g_trk.obj[i];
        float s, h;
        if (o->kind != SC_BUILD)
            continue;
        s = o->s;
        h = o->y;
        glPushMatrix();
        glTranslatef(o->x, -0.5f, o->z);
        glRotatef(o->rot, 0.0f, 1.0f, 0.0f);
        /* darker base fakes ground occlusion */
        glBegin(GL_QUADS);
        glNormal3f(0, 0, -1);
        glColor3f(0.55f, 0.55f, 0.58f);
        glTexCoord2f(0, 0);               glVertex3f(-s, 0, -s);
        glColor3f(1.0f, 1.0f, 1.0f);
        glTexCoord2f(0, h / 12.0f);       glVertex3f(-s, h, -s);
        glTexCoord2f(s / 6.0f, h / 12.0f); glVertex3f(s, h, -s);
        glColor3f(0.55f, 0.55f, 0.58f);
        glTexCoord2f(s / 6.0f, 0);        glVertex3f(s, 0, -s);
        glNormal3f(0, 0, 1);
        glTexCoord2f(0, 0);               glVertex3f(s, 0, s);
        glColor3f(1.0f, 1.0f, 1.0f);
        glTexCoord2f(0, h / 12.0f);       glVertex3f(s, h, s);
        glTexCoord2f(s / 6.0f, h / 12.0f); glVertex3f(-s, h, s);
        glColor3f(0.55f, 0.55f, 0.58f);
        glTexCoord2f(s / 6.0f, 0);        glVertex3f(-s, 0, s);
        glNormal3f(-1, 0, 0);
        glTexCoord2f(0, 0);               glVertex3f(-s, 0, s);
        glColor3f(1.0f, 1.0f, 1.0f);
        glTexCoord2f(0, h / 12.0f);       glVertex3f(-s, h, s);
        glTexCoord2f(s / 6.0f, h / 12.0f); glVertex3f(-s, h, -s);
        glColor3f(0.55f, 0.55f, 0.58f);
        glTexCoord2f(s / 6.0f, 0);        glVertex3f(-s, 0, -s);
        glNormal3f(1, 0, 0);
        glTexCoord2f(0, 0);               glVertex3f(s, 0, -s);
        glColor3f(1.0f, 1.0f, 1.0f);
        glTexCoord2f(0, h / 12.0f);       glVertex3f(s, h, -s);
        glTexCoord2f(s / 6.0f, h / 12.0f); glVertex3f(s, h, s);
        glColor3f(0.55f, 0.55f, 0.58f);
        glTexCoord2f(s / 6.0f, 0);        glVertex3f(s, 0, s);
        glEnd();
        glPopMatrix();
    }
    tex_off();
    glColor3f(0.14f, 0.14f, 0.16f);
    for (i = 0; i < g_trk.nobj; i++) {
        const SceneObj *o = &g_trk.obj[i];
        float s, h;
        if (o->kind != SC_BUILD)
            continue;
        s = o->s;
        h = o->y;
        glPushMatrix();
        glTranslatef(o->x, -0.5f, o->z);
        glRotatef(o->rot, 0.0f, 1.0f, 0.0f);
        glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-s, h, -s); glVertex3f(-s, h, s);
        glVertex3f(s, h, s);   glVertex3f(s, h, -s);
        glEnd();
        glPopMatrix();
    }
}

void track_build_gl(void)
{
    float hw = g_trk.width * 0.5f;
    int i, n = g_trk.n;
    int last = g_trk.closed ? n : n - 1;

    if (g_trk.n < 2)
        return;

    if (!track_lists_ready) {
        list_track = glGenLists(1);
        list_rock = glGenLists(1);
        list_lamp = glGenLists(1);
        list_tires = glGenLists(1);
        list_stand = glGenLists(1);
        track_lists_ready = 1;
    }
    /* scenery density depends on detail setting */
    place_scenery();
    build_object_lists();

    glNewList(list_track, GL_COMPILE);

    /* ground plane */
    {
        float cx = (g_trk.minx + g_trk.maxx) * 0.5f;
        float cz = (g_trk.minz + g_trk.maxz) * 0.5f;
        float ext = 2600.0f;
        if (g_trk.palette == 3) {
            tex_off();
            glColor3f(0.15f, 0.15f, 0.17f);
            glBegin(GL_QUADS);
            glNormal3f(0, 1, 0);
            glVertex3f(cx - ext, -0.45f, cz - ext);
            glVertex3f(cx - ext, -0.45f, cz + ext);
            glVertex3f(cx + ext, -0.45f, cz + ext);
            glVertex3f(cx + ext, -0.45f, cz - ext);
            glEnd();
        } else {
            tex_bind(TEX_GRASS);
            glColor3f(g_trk.ground[0], g_trk.ground[1], g_trk.ground[2]);
            glBegin(GL_QUADS);
            glNormal3f(0, 1, 0);
            glTexCoord2f(0, 0);
            glVertex3f(cx - ext, -0.45f, cz - ext);
            glTexCoord2f(0, ext / 6.0f);
            glVertex3f(cx - ext, -0.45f, cz + ext);
            glTexCoord2f(ext / 6.0f, ext / 6.0f);
            glVertex3f(cx + ext, -0.45f, cz + ext);
            glTexCoord2f(ext / 6.0f, 0);
            glVertex3f(cx + ext, -0.45f, cz - ext);
            glEnd();
            tex_off();
        }
    }

    draw_mountains();
    draw_hills();

    /* grass skirts (blend road elevation into the plain) */
    if (g_trk.palette == 3) {
        tex_off();
        glColor3f(0.22f, 0.22f, 0.24f);
    } else {
        tex_bind(TEX_GRASS);
        glColor3f(g_trk.ground[0], g_trk.ground[1], g_trk.ground[2]);
    }
    for (i = 0; i < last; i++) {
        const Samp *a = &g_trk.s[i];
        const Samp *b = &g_trk.s[wrap_idx(i + 1)];
        int side;
        for (side = -1; side <= 1; side += 2) {
            float l0 = (hw + 2.2f) * (float)side;
            float l1 = (hw + 34.0f) * (float)side;
            glBegin(GL_QUADS);
            glNormal3f(0, 1, 0);
            glTexCoord2f(0.0f, a->d / 7.0f); skirt_vertex(a, l0, 0.0f);
            glTexCoord2f(0.0f, b->d / 7.0f); skirt_vertex(b, l0, 0.0f);
            glTexCoord2f(4.5f, b->d / 7.0f); skirt_vertex(b, l1, 1.0f);
            glTexCoord2f(4.5f, a->d / 7.0f); skirt_vertex(a, l1, 1.0f);
            glEnd();
        }
    }
    tex_off();

    /* gravel shoulders */
    glColor3f(0.52f, 0.48f, 0.42f);
    glBegin(GL_QUADS);
    for (i = 0; i < last; i++) {
        const Samp *a = &g_trk.s[i];
        const Samp *b = &g_trk.s[wrap_idx(i + 1)];
        int side;
        for (side = -1; side <= 1; side += 2) {
            glNormal3f(0, 1, 0);
            road_vertex(a, hw * (float)side, 0.005f);
            road_vertex(b, hw * (float)side, 0.005f);
            road_vertex(b, (hw + 2.2f) * (float)side, -0.02f);
            road_vertex(a, (hw + 2.2f) * (float)side, -0.02f);
        }
    }
    glEnd();

    /* asphalt */
    tex_bind(TEX_ROAD);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    for (i = 0; i < last; i++) {
        const Samp *a = &g_trk.s[i];
        const Samp *b = &g_trk.s[wrap_idx(i + 1)];
        glNormal3f(0, 1, 0);
        glTexCoord2f(0.0f, a->d / 9.0f); road_vertex(a, -hw, 0.01f);
        glTexCoord2f(0.0f, b->d / 9.0f); road_vertex(b, -hw, 0.01f);
        glTexCoord2f(1.0f, b->d / 9.0f); road_vertex(b, hw, 0.01f);
        glTexCoord2f(1.0f, a->d / 9.0f); road_vertex(a, hw, 0.01f);
    }
    glEnd();
    tex_off();

    /* markings */
    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    /* solid edge lines */
    glColor3f(0.80f, 0.80f, 0.78f);
    for (i = 0; i < last; i++) {
        const Samp *a = &g_trk.s[i];
        const Samp *b = &g_trk.s[wrap_idx(i + 1)];
        int side;
        for (side = -1; side <= 1; side += 2) {
            float l0 = (hw - 0.55f) * (float)side;
            float l1 = (hw - 0.30f) * (float)side;
            road_vertex(a, l0, 0.02f); road_vertex(b, l0, 0.02f);
            road_vertex(b, l1, 0.02f); road_vertex(a, l1, 0.02f);
        }
    }
    /* lane dashes: one painted lane per car on the grid */
    if (g_trk.type == RT_DRAG) {
        int lane;
        int lanes = vclampi(g_setup.opponents + 1, 1, MAX_CARS);
        for (lane = 1; lane < lanes; lane++) {
            float lat = -hw + g_trk.width * (float)lane / (float)lanes;
            for (i = 0; i < last; i += 3) {
                const Samp *a = &g_trk.s[i];
                const Samp *b = &g_trk.s[wrap_idx(i + 1)];
                glColor3f(0.85f, 0.85f, 0.35f);
                road_vertex(a, lat - 0.08f, 0.02f);
                road_vertex(b, lat - 0.08f, 0.02f);
                road_vertex(b, lat + 0.08f, 0.02f);
                road_vertex(a, lat + 0.08f, 0.02f);
            }
        }
    } else {
        glColor3f(0.85f, 0.85f, 0.80f);
        for (i = 0; i < last; i += 4) {
            const Samp *a = &g_trk.s[i];
            const Samp *b = &g_trk.s[wrap_idx(i + 1)];
            road_vertex(a, -0.10f, 0.02f); road_vertex(b, -0.10f, 0.02f);
            road_vertex(b, 0.10f, 0.02f);  road_vertex(a, 0.10f, 0.02f);
        }
    }
    /* start / finish */
    draw_checker_line(track_sample_at(track_start_d()), hw);
    if (!g_trk.closed)
        draw_checker_line(track_sample_at(track_finish_d()), hw);
    glEnd();
    glEnable(GL_LIGHTING);

    draw_guardrails();
    draw_gantry(track_sample_at(track_start_d()) + 2);
    if (!g_trk.closed)
        draw_gantry(track_sample_at(track_finish_d()));
    draw_scenery();

    glEndList();
}

void track_draw(void)
{
    if (g_trk.n >= 2)
        glCallList(list_track);
}

/* ------------------------------------------------------------------ */
/* sky                                                                */
/* ------------------------------------------------------------------ */

void track_draw_sky(float camx, float camy, float camz)
{
    const int N = 18;
    float r = 900.0f;
    int i;

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    tex_off();

    glPushMatrix();
    glTranslatef(camx, camy, camz);

    /* dome with a haze band near the horizon (3-stop gradient) */
    {
        float mid[3];
        float ymid = 150.0f;
        for (i = 0; i < 3; i++)
            mid[i] = vlerpf(g_trk.sky_bot[i], g_trk.sky_top[i], 0.42f);
        glBegin(GL_QUADS);
        for (i = 0; i < N; i++) {
            float a0 = 2.0f * VPI * (float)i / N;
            float a1 = 2.0f * VPI * (float)(i + 1) / N;
            glColor3fv(g_trk.sky_bot);
            glVertex3f(cosf(a0) * r, -40.0f, sinf(a0) * r);
            glVertex3f(cosf(a1) * r, -40.0f, sinf(a1) * r);
            glColor3fv(mid);
            glVertex3f(cosf(a1) * r, ymid, sinf(a1) * r);
            glVertex3f(cosf(a0) * r, ymid, sinf(a0) * r);
        }
        glEnd();
        glBegin(GL_TRIANGLES);
        for (i = 0; i < N; i++) {
            float a0 = 2.0f * VPI * (float)i / N;
            float a1 = 2.0f * VPI * (float)(i + 1) / N;
            glColor3fv(g_trk.sky_top);
            glVertex3f(0.0f, r * 0.55f, 0.0f);
            glColor3fv(mid);
            glVertex3f(cosf(a0) * r, ymid, sinf(a0) * r);
            glVertex3f(cosf(a1) * r, ymid, sinf(a1) * r);
        }
        glEnd();
    }

    /* sun glow */
    {
        float sx = g_trk.sun_dir[0], sy = g_trk.sun_dir[1], sz = g_trk.sun_dir[2];
        float l = sqrtf(sx * sx + sy * sy + sz * sz);
        float px, py, pz;
        if (l < 1e-4f) l = 1.0f;
        px = sx / l * r * 0.9f;
        py = sy / l * r * 0.9f;
        pz = sz / l * r * 0.9f;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.0f, 0.98f, 0.85f, 0.9f);
        glVertex3f(px, py, pz);
        glColor4f(1.0f, 0.9f, 0.6f, 0.0f);
        for (i = 0; i <= 12; i++) {
            float a = 2.0f * VPI * (float)i / 12.0f;
            /* billboard-ish: offset in world X/Y */
            glVertex3f(px + cosf(a) * 90.0f, py + sinf(a) * 90.0f, pz);
        }
        glEnd();
        glDisable(GL_BLEND);
    }

    /* clouds: textured billboards around the horizon */
    {
        unsigned crs = scn_seed ^ 0xC10Du;
        int c;
        tex_bind(TEX_CLOUD);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (g_trk.palette == 3)
            glColor4f(0.60f, 0.40f, 0.48f, 0.80f);
        else
            glColor4f(1.0f, 1.0f, 1.0f, 0.82f);
        glBegin(GL_QUADS);
        for (c = 0; c < 8; c++) {
            float az = 2.0f * VPI * vrndf(&crs);
            float dist = 640.0f;
            float y = 150.0f + vrndf(&crs) * 170.0f;
            float w = 170.0f + vrndf(&crs) * 230.0f;
            float h = w * (0.26f + vrndf(&crs) * 0.18f);
            float ax = -sinf(az), azz = cosf(az);
            float cxp = cosf(az) * dist, czp = sinf(az) * dist;
            glTexCoord2f(0.0f, 0.0f);
            glVertex3f(cxp - ax * w * 0.5f, y - h * 0.5f, czp - azz * w * 0.5f);
            glTexCoord2f(1.0f, 0.0f);
            glVertex3f(cxp + ax * w * 0.5f, y - h * 0.5f, czp + azz * w * 0.5f);
            glTexCoord2f(1.0f, 1.0f);
            glVertex3f(cxp + ax * w * 0.5f, y + h * 0.5f, czp + azz * w * 0.5f);
            glTexCoord2f(0.0f, 1.0f);
            glVertex3f(cxp - ax * w * 0.5f, y + h * 0.5f, czp - azz * w * 0.5f);
        }
        glEnd();
        glDisable(GL_BLEND);
        tex_off();
    }

    glPopMatrix();
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}
