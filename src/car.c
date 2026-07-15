// car.c - Procedural car models source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

/* section: z, half width, belt height, top height */
typedef struct { float z, w, belt, top; } Sec;

#define NSEC 10

/* Model 1: low, wide sports car - fast, low grip */
static const Sec sec_m1[NSEC] = {
    { -2.25f, 0.86f, 0.60f, 0.66f },
    { -2.05f, 0.92f, 0.64f, 0.70f },
    { -1.60f, 0.94f, 0.68f, 0.94f },
    { -1.05f, 0.95f, 0.70f, 1.04f },
    { -0.55f, 0.95f, 0.70f, 1.06f },
    { -0.15f, 0.95f, 0.70f, 1.05f },
    {  0.45f, 0.94f, 0.66f, 0.82f },
    {  1.20f, 0.90f, 0.60f, 0.68f },
    {  1.90f, 0.84f, 0.52f, 0.58f },
    {  2.25f, 0.72f, 0.44f, 0.48f },
};

/* Model 2: heavy sedan - slower, strong brakes */
static const Sec sec_m2[NSEC] = {
    { -2.35f, 0.86f, 0.74f, 0.82f },
    { -2.15f, 0.92f, 0.78f, 0.86f },
    { -1.70f, 0.94f, 0.80f, 1.12f },
    { -1.15f, 0.95f, 0.80f, 1.30f },
    { -0.45f, 0.95f, 0.80f, 1.34f },
    {  0.10f, 0.95f, 0.80f, 1.30f },
    {  0.65f, 0.94f, 0.78f, 0.96f },
    {  1.35f, 0.92f, 0.72f, 0.84f },
    {  2.00f, 0.86f, 0.64f, 0.72f },
    {  2.35f, 0.76f, 0.56f, 0.62f },
};

/* Model 3: balanced coupe - high grip, good brakes */
static const Sec sec_m3[NSEC] = {
    { -2.30f, 0.86f, 0.66f, 0.74f },
    { -2.10f, 0.92f, 0.70f, 0.78f },
    { -1.65f, 0.94f, 0.73f, 1.02f },
    { -1.10f, 0.95f, 0.75f, 1.14f },
    { -0.50f, 0.95f, 0.75f, 1.17f },
    { -0.05f, 0.95f, 0.74f, 1.14f },
    {  0.55f, 0.93f, 0.70f, 0.90f },
    {  1.30f, 0.90f, 0.63f, 0.76f },
    {  1.95f, 0.85f, 0.55f, 0.64f },
    {  2.30f, 0.74f, 0.47f, 0.52f },
};

static const Sec *sections[CAR_MODELS] = { sec_m1, sec_m2, sec_m3 };

#define BODY_Y0   0.16f      /* lower body edge   */
#define TOPW      0.60f      /* roof width factor */
#define WHEEL_R   0.33f
#define WHEEL_HW  0.115f
#define RING_N    6

/* tire outer face (wheel_x + WHEEL_HW) sits flush with / slightly
 * proud of the widest body section, like a real car */
static const float wheel_x[CAR_MODELS]  = { 0.85f, 0.85f, 0.85f };
static const float wheel_zf[CAR_MODELS] = { 1.45f, 1.55f, 1.50f };
static const float wheel_zr[CAR_MODELS] = { -1.45f, -1.55f, -1.50f };

static GLuint list_body[CAR_MODELS];
static GLuint list_detail[CAR_MODELS];
static GLuint list_wheel;
static int    car_lists_ready;

/* ------------------------------------------------------------------ */
/* small vector helpers                                               */
/* ------------------------------------------------------------------ */

static void lerp3(const float *p, const float *q, float t, float *out)
{
    out[0] = p[0] + (q[0] - p[0]) * t;
    out[1] = p[1] + (q[1] - p[1]) * t;
    out[2] = p[2] + (q[2] - p[2]) * t;
}

static void norm3(float *v)
{
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 1e-6f) { v[0] /= l; v[1] /= l; v[2] /= l; }
}

static void cross3(const float *a, const float *b, float *out)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

/* emit a quad with its face normal */
static void quadn(const float *a, const float *b, const float *c, const float *d)
{
    float u[3], v[3], n[3];
    u[0] = b[0] - a[0]; u[1] = b[1] - a[1]; u[2] = b[2] - a[2];
    v[0] = d[0] - a[0]; v[1] = d[1] - a[1]; v[2] = d[2] - a[2];
    cross3(u, v, n);
    norm3(n);
    glNormal3fv(n);
    glVertex3fv(a); glVertex3fv(b); glVertex3fv(c); glVertex3fv(d);
}

/* quad offset outward along its normal (for glass panes and trim);
 * the normal is flipped if it points into the car's interior */
static void quadn_off(const float *a, const float *b, const float *c,
                      const float *d, float off)
{
    float u[3], v[3], n[3];
    float aa[3], bb[3], cc[3], dd[3];
    float cen[3], out[3];
    int i;
    u[0] = b[0] - a[0]; u[1] = b[1] - a[1]; u[2] = b[2] - a[2];
    v[0] = d[0] - a[0]; v[1] = d[1] - a[1]; v[2] = d[2] - a[2];
    cross3(u, v, n);
    norm3(n);
    for (i = 0; i < 3; i++)
        cen[i] = (a[i] + b[i] + c[i] + d[i]) * 0.25f;
    /* interior reference: the car's core line at this z */
    out[0] = cen[0] - 0.0f;
    out[1] = cen[1] - 0.55f;
    out[2] = 0.0f;
    if (n[0] * out[0] + n[1] * out[1] + n[2] * out[2] < 0.0f) {
        n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2];
    }
    for (i = 0; i < 3; i++) {
        aa[i] = a[i] + n[i] * off; bb[i] = b[i] + n[i] * off;
        cc[i] = c[i] + n[i] * off; dd[i] = d[i] + n[i] * off;
    }
    glNormal3fv(n);
    glVertex3fv(aa); glVertex3fv(bb); glVertex3fv(cc); glVertex3fv(dd);
}

/* ring of RING_N points around a section, left-bottom to right-bottom */
static void ring_pts(const Sec *s, float p[RING_N][3])
{
    float wt = s->w * TOPW;
    p[0][0] = -s->w; p[0][1] = BODY_Y0; p[0][2] = s->z;
    p[1][0] = -s->w; p[1][1] = s->belt; p[1][2] = s->z;
    p[2][0] = -wt;   p[2][1] = s->top;  p[2][2] = s->z;
    p[3][0] =  wt;   p[3][1] = s->top;  p[3][2] = s->z;
    p[4][0] =  s->w; p[4][1] = s->belt; p[4][2] = s->z;
    p[5][0] =  s->w; p[5][1] = BODY_Y0; p[5][2] = s->z;
}

/* loft vertex normal: smooth ALONG the car (rounded hood/roof flow)
 * but flat around the ring within panel e, keeping the belt-line
 * crease that defines a car silhouette */
static void loft_normal(const Sec *sc, int i, int j, int e, float *n)
{
    float pm[RING_N][3], pp[RING_N][3], pc[RING_N][3];
    float t[3], r[3];
    int im = vclampi(i - 1, 0, NSEC - 1);
    int ip = vclampi(i + 1, 0, NSEC - 1);

    ring_pts(&sc[im], pm);
    ring_pts(&sc[ip], pp);
    ring_pts(&sc[i], pc);
    t[0] = pp[j][0] - pm[j][0];
    t[1] = pp[j][1] - pm[j][1];
    t[2] = pp[j][2] - pm[j][2];
    r[0] = pc[e + 1][0] - pc[e][0];
    r[1] = pc[e + 1][1] - pc[e][1];
    r[2] = pc[e + 1][2] - pc[e][2];
    cross3(t, r, n);   /* t (along +Z) x r (ring, clockwise) -> outward */
    norm3(n);
}

/* ------------------------------------------------------------------ */
/* body                                                               */
/* ------------------------------------------------------------------ */

static void build_body(int m)
{
    const Sec *sc = sections[m];
    float a[RING_N][3], b[RING_N][3];
    float na[3], nb[3];
    int i, e;

    glNewList(list_body[m], GL_COMPILE);
    glBegin(GL_QUADS);
    for (i = 0; i < NSEC - 1; i++) {
        ring_pts(&sc[i], a);
        ring_pts(&sc[i + 1], b);
        for (e = 0; e < RING_N - 1; e++) {
            loft_normal(sc, i, e, e, na);
            glNormal3fv(na); glVertex3fv(a[e]);
            loft_normal(sc, i, e + 1, e, na);
            glNormal3fv(na); glVertex3fv(a[e + 1]);
            loft_normal(sc, i + 1, e + 1, e, nb);
            glNormal3fv(nb); glVertex3fv(b[e + 1]);
            loft_normal(sc, i + 1, e, e, nb);
            glNormal3fv(nb); glVertex3fv(b[e]);
        }
    }
    /* rear cap */
    ring_pts(&sc[0], a);
    quadn(a[5], a[4], a[1], a[0]);
    quadn(a[4], a[3], a[2], a[1]);
    /* front cap */
    ring_pts(&sc[NSEC - 1], a);
    quadn(a[0], a[1], a[4], a[5]);
    quadn(a[1], a[2], a[3], a[4]);
    glEnd();
    glEndList();
}

/* ------------------------------------------------------------------ */
/* detail: glass with pillars, trim, lights, mirrors, spoiler         */
/* ------------------------------------------------------------------ */

static void build_detail(int m)
{
    const Sec *sc = sections[m];
    float a[RING_N][3], b[RING_N][3];
    float p0[3], p1[3], p2[3], p3[3];
    int i;

    glNewList(list_detail[m], GL_COMPILE);
    glBegin(GL_QUADS);

    /* glass: cabin spans sections 2..6; side panes are shrunk along
     * the car so body-colored pillars appear between them */
    glColor3f(0.09f, 0.12f, 0.17f);
    for (i = 2; i <= 5; i++) {
        ring_pts(&sc[i], a);
        ring_pts(&sc[i + 1], b);
        /* left pane */
        lerp3(a[1], b[1], 0.08f, p0); lerp3(a[2], b[2], 0.08f, p1);
        lerp3(a[2], b[2], 0.92f, p2); lerp3(a[1], b[1], 0.92f, p3);
        quadn_off(p0, p1, p2, p3, 0.018f);
        /* right pane */
        lerp3(a[4], b[4], 0.08f, p0); lerp3(a[3], b[3], 0.08f, p1);
        lerp3(a[3], b[3], 0.92f, p2); lerp3(a[4], b[4], 0.92f, p3);
        quadn_off(p3, p2, p1, p0, 0.018f);
        /* rear window (i==2) and windshield (i==5): full top faces */
        if (i == 2 || i == 5)
            quadn_off(a[2], a[3], b[3], b[2], 0.018f);
    }

    /* underbody */
    glColor3f(0.05f, 0.05f, 0.06f);
    ring_pts(&sc[0], a);
    ring_pts(&sc[NSEC - 1], b);
    quadn(a[5], a[0], b[0], b[5]);

    /* bumpers */
    glColor3f(0.11f, 0.11f, 0.12f);
    {
        float z0 = sc[0].z - 0.09f;
        float w = sc[0].w + 0.02f;
        p0[0] = -w; p0[1] = 0.20f; p0[2] = z0;
        p1[0] =  w; p1[1] = 0.20f; p1[2] = z0;
        p2[0] =  w; p2[1] = 0.50f; p2[2] = z0;
        p3[0] = -w; p3[1] = 0.50f; p3[2] = z0;
        quadn(p1, p0, p3, p2);
        z0 = sc[NSEC - 1].z + 0.09f;
        w = sc[NSEC - 1].w + 0.02f;
        p0[0] = -w; p0[1] = 0.20f; p0[2] = z0;
        p1[0] =  w; p1[1] = 0.20f; p1[2] = z0;
        p2[0] =  w; p2[1] = 0.46f; p2[2] = z0;
        p3[0] = -w; p3[1] = 0.46f; p3[2] = z0;
        quadn(p0, p1, p2, p3);
    }

    /* grille */
    glColor3f(0.06f, 0.06f, 0.07f);
    {
        float z = sc[NSEC - 1].z + 0.005f;
        float w = sc[NSEC - 1].w * 0.46f;
        p0[0] = -w; p0[1] = 0.48f; p0[2] = z;
        p1[0] =  w; p1[1] = 0.48f; p1[2] = z;
        p2[0] =  w; p2[1] = sc[NSEC - 1].belt - 0.03f; p2[2] = z;
        p3[0] = -w; p3[1] = sc[NSEC - 1].belt - 0.03f; p3[2] = z;
        quadn(p0, p1, p2, p3);
    }
    glEnd();

    /* lights: unlit bright quads with dark surrounds */
    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    {
        float z = sc[NSEC - 1].z + 0.012f;
        float wc = sc[NSEC - 1].w;
        float y1 = sc[NSEC - 1].belt - 0.01f;
        float y0 = y1 - 0.11f;
        glColor3f(0.05f, 0.05f, 0.06f);   /* housings */
        glVertex3f(-wc * 0.88f, y0 - 0.02f, z - 0.004f);
        glVertex3f(-wc * 0.34f, y0 - 0.02f, z - 0.004f);
        glVertex3f(-wc * 0.34f, y1 + 0.02f, z - 0.004f);
        glVertex3f(-wc * 0.88f, y1 + 0.02f, z - 0.004f);
        glVertex3f(wc * 0.34f, y0 - 0.02f, z - 0.004f);
        glVertex3f(wc * 0.88f, y0 - 0.02f, z - 0.004f);
        glVertex3f(wc * 0.88f, y1 + 0.02f, z - 0.004f);
        glVertex3f(wc * 0.34f, y1 + 0.02f, z - 0.004f);
        glColor3f(0.92f, 0.92f, 0.80f);   /* headlights */
        glVertex3f(-wc * 0.84f, y0, z); glVertex3f(-wc * 0.38f, y0, z);
        glVertex3f(-wc * 0.38f, y1, z); glVertex3f(-wc * 0.84f, y1, z);
        glVertex3f(wc * 0.38f, y0, z);  glVertex3f(wc * 0.84f, y0, z);
        glVertex3f(wc * 0.84f, y1, z);  glVertex3f(wc * 0.38f, y1, z);
    }
    glColor3f(0.42f, 0.03f, 0.03f);       /* tail lights (off) */
    {
        float z = sc[0].z - 0.012f;
        float wc = sc[0].w;
        float y0 = sc[0].belt - 0.13f, y1 = sc[0].belt - 0.03f;
        glVertex3f(-wc * 0.88f, y0, z); glVertex3f(-wc * 0.28f, y0, z);
        glVertex3f(-wc * 0.28f, y1, z); glVertex3f(-wc * 0.88f, y1, z);
        glVertex3f(wc * 0.28f, y0, z);  glVertex3f(wc * 0.88f, y0, z);
        glVertex3f(wc * 0.88f, y1, z);  glVertex3f(wc * 0.28f, y1, z);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    /* side mirrors */
    glBegin(GL_QUADS);
    glColor3f(0.09f, 0.09f, 0.10f);
    {
        float z = sc[6].z, y = sc[6].belt + 0.05f, w = sc[6].w;
        int s;
        for (s = -1; s <= 1; s += 2) {
            float x0 = (float)s * w, x1 = (float)s * (w + 0.15f);
            glNormal3f(0, 0, 1);
            glVertex3f(x0, y, z); glVertex3f(x1, y, z);
            glVertex3f(x1, y + 0.09f, z); glVertex3f(x0, y + 0.09f, z);
        }
    }

    /* rear spoiler on models 1 and 3 */
    if (m != 1) {
        float z = sc[0].z + 0.06f, y = sc[0].top + (m == 0 ? 0.22f : 0.14f);
        float w = sc[0].w * 0.92f;
        glColor3f(0.09f, 0.09f, 0.10f);
        glNormal3f(0, 0, 1);
        glVertex3f(-w * 0.7f, sc[0].top, z); glVertex3f(-w * 0.7f + 0.08f, sc[0].top, z);
        glVertex3f(-w * 0.7f + 0.08f, y, z); glVertex3f(-w * 0.7f, y, z);
        glVertex3f(w * 0.7f - 0.08f, sc[0].top, z); glVertex3f(w * 0.7f, sc[0].top, z);
        glVertex3f(w * 0.7f, y, z); glVertex3f(w * 0.7f - 0.08f, y, z);
        glNormal3f(0, 1, 0);
        glVertex3f(-w, y, z - 0.18f); glVertex3f(w, y, z - 0.18f);
        glVertex3f(w, y + 0.03f, z + 0.22f); glVertex3f(-w, y + 0.03f, z + 0.22f);
        glNormal3f(0, -1, 0);
        glVertex3f(-w, y - 0.015f, z - 0.18f); glVertex3f(-w, y + 0.015f, z + 0.22f);
        glVertex3f(w, y + 0.015f, z + 0.22f); glVertex3f(w, y - 0.015f, z - 0.18f);
    }
    glEnd();

    /* dark rocker panels along the lower body sides */
    glColor3f(0.07f, 0.07f, 0.078f);
    glBegin(GL_QUADS);
    for (i = 1; i < NSEC - 2; i++) {
        float am[3], bm[3];
        ring_pts(&sc[i], a);
        ring_pts(&sc[i + 1], b);
        lerp3(a[0], a[1], 0.30f, am);
        lerp3(b[0], b[1], 0.30f, bm);
        quadn_off(a[0], am, bm, b[0], 0.012f);
        lerp3(a[5], a[4], 0.30f, am);
        lerp3(b[5], b[4], 0.30f, bm);
        quadn_off(a[5], am, bm, b[5], 0.012f);
    }
    glEnd();

    /* wheel arches: dark half-discs just inboard of the tire's outer
     * face, so they read as the wheel well behind the wheel instead
     * of covering it */
    glColor3f(0.05f, 0.05f, 0.055f);
    for (i = 0; i < 4; i++) {
        int sd = (i % 2) ? 1 : -1;
        float wz = (i < 2) ? wheel_zf[m] : wheel_zr[m];
        float x = (float)sd * (wheel_x[m] + WHEEL_HW - 0.015f);
        int j;
        glNormal3f((float)sd, 0.0f, 0.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x, WHEEL_R + 0.02f, wz);
        for (j = 0; j <= 8; j++) {
            float ang = VPI * (float)j / 8.0f;
            glVertex3f(x, WHEEL_R + 0.02f + 0.46f * sinf(ang),
                       wz + 0.46f * cosf(ang));
        }
        glEnd();
    }
    glEndList();
}

/* ------------------------------------------------------------------ */
/* wheel                                                              */
/* ------------------------------------------------------------------ */

static void build_wheel(void)
{
    int i;
    const int N = 18;

    glNewList(list_wheel, GL_COMPILE);
    /* tire tread */
    glColor3f(0.07f, 0.07f, 0.07f);
    glBegin(GL_QUADS);
    for (i = 0; i < N; i++) {
        float a0 = 2.0f * VPI * (float)i / N;
        float a1 = 2.0f * VPI * (float)(i + 1) / N;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        glNormal3f(0.0f, c0, s0);
        glVertex3f(-WHEEL_HW, c0 * WHEEL_R, s0 * WHEEL_R);
        glVertex3f( WHEEL_HW, c0 * WHEEL_R, s0 * WHEEL_R);
        glVertex3f( WHEEL_HW, c1 * WHEEL_R, s1 * WHEEL_R);
        glVertex3f(-WHEEL_HW, c1 * WHEEL_R, s1 * WHEEL_R);
    }
    glEnd();
    /* side walls, hubs and rim spokes, both sides */
    for (i = -1; i <= 1; i += 2) {
        float x = (float)i * WHEEL_HW;
        int j;
        glNormal3f((float)i, 0.0f, 0.0f);
        glColor3f(0.09f, 0.09f, 0.09f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x, 0.0f, 0.0f);
        for (j = 0; j <= N; j++) {
            float a = 2.0f * VPI * (float)(i > 0 ? j : N - j) / N;
            glVertex3f(x, cosf(a) * WHEEL_R, sinf(a) * WHEEL_R);
        }
        glEnd();
        glColor3f(0.24f, 0.24f, 0.27f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x + (float)i * 0.005f, 0.0f, 0.0f);
        for (j = 0; j <= N; j++) {
            float a = 2.0f * VPI * (float)(i > 0 ? j : N - j) / N;
            glVertex3f(x + (float)i * 0.005f,
                       cosf(a) * WHEEL_R * 0.58f, sinf(a) * WHEEL_R * 0.58f);
        }
        glEnd();
        /* five bright spokes + hub cap */
        glColor3f(0.78f, 0.78f, 0.82f);
        glBegin(GL_QUADS);
        for (j = 0; j < 5; j++) {
            float sa = 2.0f * VPI * (float)j / 5.0f;
            float ca = cosf(sa), sn = sinf(sa);
            float xo = x + (float)i * 0.010f;
            float hwd = 0.024f, r0 = 0.05f, r1 = 0.175f;
            glVertex3f(xo, ca * r0 - sn * hwd, sn * r0 + ca * hwd);
            glVertex3f(xo, ca * r0 + sn * hwd, sn * r0 - ca * hwd);
            glVertex3f(xo, ca * r1 + sn * hwd, sn * r1 - ca * hwd);
            glVertex3f(xo, ca * r1 - sn * hwd, sn * r1 + ca * hwd);
        }
        glEnd();
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x + (float)i * 0.012f, 0.0f, 0.0f);
        for (j = 0; j <= 8; j++) {
            float a = 2.0f * VPI * (float)(i > 0 ? j : 8 - j) / 8.0f;
            glVertex3f(x + (float)i * 0.012f,
                       cosf(a) * 0.05f, sinf(a) * 0.05f);
        }
        glEnd();
    }
    glEndList();
}

void car_build_lists(void)
{
    int m;
    if (!car_lists_ready) {
        for (m = 0; m < CAR_MODELS; m++) {
            list_body[m]   = glGenLists(1);
            list_detail[m] = glGenLists(1);
        }
        list_wheel = glGenLists(1);
        car_lists_ready = 1;
    }
    for (m = 0; m < CAR_MODELS; m++) {
        build_body(m);
        build_detail(m);
    }
    build_wheel();
}

/* ------------------------------------------------------------------ */
/* drawing                                                            */
/* ------------------------------------------------------------------ */

void car_draw(int model, float r, float g, float b,
              float steer, float wheel_roll, int braking)
{
    static const GLfloat spec_hi[4] = { 0.55f, 0.57f, 0.62f, 1.0f };
    static const GLfloat spec_no[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    const Sec *sc;
    float roll_deg, steer_deg;
    int i;

    model = vclampi(model, 0, CAR_MODELS - 1);
    sc = sections[model];
    roll_deg  = RAD2DEG(wheel_roll);
    steer_deg = steer * 26.0f;

    /* soft shadow blob under the car */
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.0f, 0.0f, 0.0f, 0.40f);
    glVertex3f(0.0f, 0.025f, 0.0f);
    glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i <= 14; i++) {
        float a = 2.0f * VPI * (float)i / 14.0f;
        glVertex3f(cosf(a) * 1.30f, 0.025f, sinf(a) * 2.60f);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    /* glossy paint and glass */
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec_hi);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 42.0f);
    glColor3f(r, g, b);
    glCallList(list_body[model]);
    glCallList(list_detail[model]);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec_no);

    for (i = 0; i < 4; i++) {
        float wx = (i % 2 == 0) ? -wheel_x[model] : wheel_x[model];
        float wz = (i < 2) ? wheel_zf[model] : wheel_zr[model];
        glPushMatrix();
        glTranslatef(wx, WHEEL_R, wz);
        if (i < 2)
            glRotatef(-steer_deg, 0.0f, 1.0f, 0.0f);
        glRotatef(-roll_deg, 1.0f, 0.0f, 0.0f);
        glCallList(list_wheel);
        glPopMatrix();
    }

    if (braking) {
        float z = sc[0].z - 0.02f;
        float wc = sc[0].w;
        float y0 = sc[0].belt - 0.13f, y1 = sc[0].belt - 0.03f;
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 0.12f, 0.08f);
        glBegin(GL_QUADS);
        glVertex3f(-wc * 0.88f, y0, z); glVertex3f(-wc * 0.28f, y0, z);
        glVertex3f(-wc * 0.28f, y1, z); glVertex3f(-wc * 0.88f, y1, z);
        glVertex3f(wc * 0.28f, y0, z);  glVertex3f(wc * 0.88f, y0, z);
        glVertex3f(wc * 0.88f, y1, z);  glVertex3f(wc * 0.28f, y1, z);
        glEnd();
        glEnable(GL_LIGHTING);
    }
}

/* ------------------------------------------------------------------ */
/* colors                                                             */
/* ------------------------------------------------------------------ */

static const float hue_rgb[6][3] = {
    { 0.72f, 0.06f, 0.07f },   /* red    */
    { 0.82f, 0.40f, 0.06f },   /* orange */
    { 0.85f, 0.76f, 0.10f },   /* yellow */
    { 0.07f, 0.48f, 0.14f },   /* green  */
    { 0.08f, 0.18f, 0.65f },   /* blue   */
    { 0.44f, 0.10f, 0.55f },   /* purple */
};

static const int hue_str[6] = {
    S_COL_RED, S_COL_ORANGE, S_COL_YELLOW,
    S_COL_GREEN, S_COL_BLUE, S_COL_PURPLE
};

void car_color_rgb(int idx, float *r, float *g, float *b)
{
    idx = vclampi(idx, 0, CAR_COLORS - 1);
    if (idx == 0) { *r = 0.05f; *g = 0.05f; *b = 0.055f; return; }
    if (idx == 1) { *r = 0.90f; *g = 0.90f; *b = 0.92f;  return; }
    if (idx == 2) { *r = 0.45f; *g = 0.46f; *b = 0.48f;  return; }
    {
        int hue  = (idx - 3) / 5;
        int tone = (idx - 3) % 5;
        float br = hue_rgb[hue][0], bg = hue_rgb[hue][1], bb = hue_rgb[hue][2];
        switch (tone) {
        case 0: br *= 0.38f; bg *= 0.38f; bb *= 0.38f; break;
        case 1: br *= 0.66f; bg *= 0.66f; bb *= 0.66f; break;
        case 2: break;
        case 3: br = vlerpf(br, 1.0f, 0.28f); bg = vlerpf(bg, 1.0f, 0.28f);
                bb = vlerpf(bb, 1.0f, 0.28f); break;
        case 4: br = vlerpf(br, 1.0f, 0.55f); bg = vlerpf(bg, 1.0f, 0.55f);
                bb = vlerpf(bb, 1.0f, 0.55f); break;
        }
        *r = br; *g = bg; *b = bb;
    }
}

void car_color_name(int idx, char *buf, int bufsize)
{
    idx = vclampi(idx, 0, CAR_COLORS - 1);
    if (idx == 0) { snprintf(buf, (size_t)bufsize, "%s", T(S_COL_BLACK)); return; }
    if (idx == 1) { snprintf(buf, (size_t)bufsize, "%s", T(S_COL_WHITE)); return; }
    if (idx == 2) { snprintf(buf, (size_t)bufsize, "%s", T(S_COL_GRAY));  return; }
    {
        int hue  = (idx - 3) / 5;
        int tone = (idx - 3) % 5;
        snprintf(buf, (size_t)bufsize, "%s %d", T(hue_str[hue]), tone + 1);
    }
}

/* ------------------------------------------------------------------ */
/* statistics                                                         */
/* ------------------------------------------------------------------ */

/* base: topspeed (m/s), accel (m/s^2), grip, brake (m/s^2) */
static const float base_stats[CAR_MODELS][4] = {
    { 78.0f, 9.6f, 6.2f, 10.5f },   /* model 1: fast, low grip      */
    { 63.0f, 6.8f, 7.8f, 15.0f },   /* model 2: slow, strong brakes */
    { 71.0f, 8.2f, 9.6f, 13.0f },   /* model 3: balanced, grippy    */
};

CarStats car_stats(int model, int eng, int tir, int brk)
{
    CarStats s;
    model = vclampi(model, 0, CAR_MODELS - 1);
    s.topspeed = base_stats[model][0] * (1.0f + 0.05f * (float)eng);
    s.accel    = base_stats[model][1] * (1.0f + 0.07f * (float)eng);
    s.grip     = base_stats[model][2] * (1.0f + 0.10f * (float)tir);
    s.brake    = base_stats[model][3] * (1.0f + 0.12f * (float)brk);
    return s;
}

void car_stat_bars(int model, int eng, int tir, int brk,
                   float *spd, float *acc, float *grp, float *bra)
{
    CarStats s = car_stats(model, eng, tir, brk);
    *spd = vclampf((s.topspeed - 58.0f) / 32.0f, 0.05f, 1.0f);
    *acc = vclampf((s.accel - 6.0f) / 5.5f, 0.05f, 1.0f);
    *grp = vclampf((s.grip - 5.5f) / 6.5f, 0.05f, 1.0f);
    *bra = vclampf((s.brake - 9.0f) / 10.0f, 0.05f, 1.0f);
}
