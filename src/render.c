// render.c - OpenGL rendering source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

/* font.c */
const unsigned char *font_bitmap(int *w, int *h);
int      font_glyph_uv(unsigned cp, float *u0, float *v0, float *u1, float *v1);
unsigned font_next_cp(const char **p);

static GLuint tex_lists[TEX_COUNT];
static int    lists_ready;

/* Texture objects (glBindTexture) arrived in OpenGL 1.1. When the
 * driver reports 1.1+ (i.e. everywhere since 1995) each texture is
 * uploaded once and merely bound afterwards; on a true 1.0 context we
 * fall back to re-specifying the image from a display list. This is
 * purely an optimization - the code still runs on plain OpenGL 1.0. */
#define TEX_OBJ_BASE 1024u
static int use_tex_objects = -1;

static int tex_objects_ok(void)
{
    if (use_tex_objects < 0) {
        const char *v = (const char *)glGetString(GL_VERSION);
        use_tex_objects =
            (v && !(v[0] == '1' && v[1] == '.' && v[2] == '0')) ? 1 : 0;
    }
    return use_tex_objects;
}

static void tex_upload_begin(int id)
{
    if (tex_objects_ok())
        glBindTexture(GL_TEXTURE_2D, TEX_OBJ_BASE + (GLuint)id);
    else
        glNewList(tex_lists[id], GL_COMPILE);
}

static void tex_upload_end(void)
{
    if (!tex_objects_ok())
        glEndList();
}

/* ------------------------------------------------------------------ */
/* value noise                                                        */
/* ------------------------------------------------------------------ */

static float hash2(int x, int y, unsigned seed)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float)(h & 0xFFFFFF) / 16777216.0f;
}

static float vnoise(float x, float y, unsigned seed)
{
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    float sx = fx * fx * (3.0f - 2.0f * fx);
    float sy = fy * fy * (3.0f - 2.0f * fy);
    float a = hash2(ix, iy, seed),     b = hash2(ix + 1, iy, seed);
    float c = hash2(ix, iy + 1, seed), d = hash2(ix + 1, iy + 1, seed);
    return vlerpf(vlerpf(a, b, sx), vlerpf(c, d, sx), sy);
}

static float fbm(float x, float y, int oct, unsigned seed)
{
    float sum = 0.0f, amp = 0.5f, tot = 0.0f;
    int i;
    for (i = 0; i < oct; i++) {
        sum += vnoise(x, y, seed + (unsigned)i * 101u) * amp;
        tot += amp;
        x *= 2.03f; y *= 2.01f; amp *= 0.5f;
    }
    return sum / tot;
}

float gfx_fbm(float x, float y, int oct, unsigned seed)
{
    return fbm(x, y, oct, seed);
}

/* ------------------------------------------------------------------ */
/* texture creation                                                   */
/* ------------------------------------------------------------------ */

static void upload_rgb(int id, const unsigned char *px, int w, int h)
{
    tex_upload_begin(id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, px);
    tex_upload_end();
}

static void upload_rgba(int id, const unsigned char *px, int w, int h)
{
    tex_upload_begin(id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, px);
    tex_upload_end();
}

/* billboard tree sprite: pine (triangular) or broadleaf (round crown) */
static void make_tree_tex(int id, int size, int pine)
{
    unsigned char *px = (unsigned char *)malloc((size_t)size * size * 4);
    int x, y;
    if (!px)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            float u = (float)x / size;
            float v = 1.0f - (float)y / size;   /* v: 0 bottom, 1 top */
            float du = u - 0.5f;
            float n = fbm(u * 9.0f, v * 9.0f, 4, pine ? 201u : 305u);
            float a = 0.0f, r = 0, g = 0, b = 0;
            float shade;

            /* trunk */
            if (v < (pine ? 0.22f : 0.34f) &&
                fabsf(du) < 0.035f + 0.015f * (1.0f - v)) {
                a = 1.0f;
                shade = 0.75f + n * 0.5f;
                r = 0.30f * shade; g = 0.22f * shade; b = 0.13f * shade;
            }
            /* crown */
            if (pine) {
                if (v > 0.12f) {
                    float half = 0.40f * (1.0f - (v - 0.12f) / 0.88f) + 0.02f;
                    /* layered branches: jagged noisy edge */
                    half *= 0.70f + 0.45f * fbm(u * 3.0f, v * 22.0f, 3, 77u);
                    if (fabsf(du) < half) {
                        a = 1.0f;
                        shade = 0.55f + 0.65f * n + 0.35f * (v - 0.4f);
                        r = 0.10f * shade; g = 0.30f * shade; b = 0.13f * shade;
                    }
                }
            } else {
                float dx = du, dy = v - 0.66f;
                float rad = 0.34f * (0.72f + 0.5f * fbm(u * 5.0f, v * 5.0f, 3, 88u));
                if (dx * dx + dy * dy * 1.35f < rad * rad) {
                    a = 1.0f;
                    shade = 0.50f + 0.70f * n + 0.45f * dy;
                    r = 0.13f * shade; g = 0.34f * shade; b = 0.12f * shade;
                }
            }
            px[(y * size + x) * 4 + 0] = (unsigned char)(vclampf(r, 0, 1) * 255.0f);
            px[(y * size + x) * 4 + 1] = (unsigned char)(vclampf(g, 0, 1) * 255.0f);
            px[(y * size + x) * 4 + 2] = (unsigned char)(vclampf(b, 0, 1) * 255.0f);
            px[(y * size + x) * 4 + 3] = (unsigned char)(a * 255.0f);
        }
    }
    upload_rgba(id, px, size, size);
    free(px);
}

static void make_road_tex(int id, int size)
{
    unsigned char *px = (unsigned char *)malloc((size_t)size * size * 3);
    int x, y;
    if (!px)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            float u = (float)x / size;
            float v = (float)y / size;
            float n = fbm(u * 24.0f, v * 24.0f, 4, 71u);
            float g = 52.0f + n * 22.0f;
            /* darker tire bands */
            float du1 = u - 0.28f, du2 = u - 0.72f;
            g -= 14.0f * expf(-du1 * du1 / 0.006f);
            g -= 14.0f * expf(-du2 * du2 / 0.006f);
            /* large-scale wear variation */
            g += (fbm(u * 3.0f, v * 3.0f, 3, 44u) - 0.5f) * 16.0f;
            /* speckle + cracks */
            if (hash2(x, y, 5u) > 0.985f)
                g += 22.0f;
            if (fbm(u * 6.0f, v * 60.0f, 3, 91u) > 0.72f)
                g -= 12.0f;
            g = vclampf(g, 22.0f, 110.0f);
            px[(y * size + x) * 3 + 0] = (unsigned char)g;
            px[(y * size + x) * 3 + 1] = (unsigned char)g;
            px[(y * size + x) * 3 + 2] = (unsigned char)(g + 4.0f);
        }
    }
    upload_rgb(id, px, size, size);
    free(px);
}

static void make_grass_tex(int id, int size)
{
    unsigned char *px = (unsigned char *)malloc((size_t)size * size * 3);
    int x, y;
    if (!px)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            float u = (float)x / size;
            float v = (float)y / size;
            float n = fbm(u * 18.0f, v * 18.0f, 4, 33u);
            float dry = fbm(u * 4.0f, v * 4.0f, 3, 77u);
            float dark = fbm(u * 2.5f, v * 2.5f, 3, 121u);
            float r = 58.0f + n * 26.0f;
            float g = 82.0f + n * 34.0f;
            float b = 44.0f + n * 18.0f;
            if (dry > 0.60f) {          /* dry, earthy patches */
                float m = (dry - 0.60f) / 0.40f;
                r = vlerpf(r, 116.0f + n * 22.0f, m);
                g = vlerpf(g, 98.0f + n * 18.0f, m);
                b = vlerpf(b, 58.0f, m);
            }
            if (dark < 0.38f) {         /* moist, darker patches */
                float m = (0.38f - dark) / 0.38f;
                r *= 1.0f - 0.30f * m;
                g *= 1.0f - 0.25f * m;
                b *= 1.0f - 0.25f * m;
            }
            if (hash2(x, y, 15u) > 0.99f)
                g += 26.0f;
            px[(y * size + x) * 3 + 0] = (unsigned char)vclampf(r, 0, 255);
            px[(y * size + x) * 3 + 1] = (unsigned char)vclampf(g, 0, 255);
            px[(y * size + x) * 3 + 2] = (unsigned char)vclampf(b, 0, 255);
        }
    }
    upload_rgb(id, px, size, size);
    free(px);
}

static void make_wall_tex(int id, int size)
{
    unsigned char *px = (unsigned char *)malloc((size_t)size * size * 3);
    int x, y;
    if (!px)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            /* building facade: concrete grid with window cells */
            int cw = size / 8, ch = size / 8;
            int cx = x / cw, cy = y / ch;
            int lx = x % cw,  ly = y % ch;
            float n = fbm((float)x / size * 12.0f, (float)y / size * 12.0f, 3, 55u);
            float r = 116.0f + n * 26.0f;
            float g = 112.0f + n * 26.0f;
            float b = 108.0f + n * 26.0f;
            int inwin = lx > cw / 5 && lx < cw - cw / 5 &&
                        ly > ch / 5 && ly < ch - ch / 5;
            if (inwin) {
                if (hash2(cx, cy, 99u) > 0.68f) {   /* lit window */
                    r = 226.0f + n * 20.0f;
                    g = 196.0f + n * 18.0f;
                    b = 120.0f;
                } else {                            /* dark glass */
                    r = 36.0f + n * 16.0f;
                    g = 48.0f + n * 16.0f;
                    b = 70.0f + n * 20.0f;
                }
            }
            px[(y * size + x) * 3 + 0] = (unsigned char)vclampf(r, 0, 255);
            px[(y * size + x) * 3 + 1] = (unsigned char)vclampf(g, 0, 255);
            px[(y * size + x) * 3 + 2] = (unsigned char)vclampf(b, 0, 255);
        }
    }
    upload_rgb(id, px, size, size);
    free(px);
}

static void make_cloud_tex(int id, int size)
{
    unsigned char *px = (unsigned char *)malloc((size_t)size * size);
    int x, y;
    if (!px)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            float u = (float)x / size;
            float v = (float)y / size;
            float n = fbm(u * 5.0f, v * 5.0f, 4, 133u);
            float a = vclampf((n - 0.50f) * 5.0f, 0.0f, 1.0f);
            /* fade near the texture edges so cloud quads have no seams */
            float eu = u < 0.5f ? u : 1.0f - u;
            float ev = v < 0.5f ? v : 1.0f - v;
            a *= vclampf(eu * 8.0f, 0.0f, 1.0f) * vclampf(ev * 8.0f, 0.0f, 1.0f);
            px[y * size + x] = (unsigned char)(a * 255.0f);
        }
    }
    tex_upload_begin(id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, size, size, 0, GL_ALPHA,
                 GL_UNSIGNED_BYTE, px);
    tex_upload_end();
    free(px);
}

static void make_font_tex(int id)
{
    int w, h;
    const unsigned char *bmp = font_bitmap(&w, &h);
    tex_upload_begin(id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, w, h, 0, GL_ALPHA,
                 GL_UNSIGNED_BYTE, bmp);
    tex_upload_end();
}

/* ------------------------------------------------------------------ */
/* init                                                               */
/* ------------------------------------------------------------------ */

void car_build_lists(void);            /* car.c   */

void gfx_init(void)
{
    static const int tex_size[3] = { 128, 256, 512 };
    int ts = tex_size[vclampi(g_cfg.detail, 0, 2)];

    if (!tex_objects_ok() && !lists_ready) {
        int i;
        for (i = 0; i < TEX_COUNT; i++)
            tex_lists[i] = glGenLists(1);
        lists_ready = 1;
    }
    make_road_tex(TEX_ROAD, ts);
    make_grass_tex(TEX_GRASS, ts);
    make_wall_tex(TEX_WALL, ts / 2 < 64 ? 64 : ts / 2);
    make_cloud_tex(TEX_CLOUD, 256);
    make_tree_tex(TEX_TREE_PINE, 192, 1);
    make_tree_tex(TEX_TREE_LEAF, 192, 0);
    make_font_tex(TEX_FONT);

    glShadeModel(GL_SMOOTH);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_NORMALIZE);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glHint(GL_FOG_HINT, GL_NICEST);

    car_build_lists();
    if (g_trk.n > 0)
        track_build_gl();
}

void tex_bind(int t)
{
    if (t < 0 || t >= TEX_COUNT)
        return;
    glEnable(GL_TEXTURE_2D);
    if (tex_objects_ok())
        glBindTexture(GL_TEXTURE_2D, TEX_OBJ_BASE + (GLuint)t);
    else
        glCallList(tex_lists[t]);
}

void tex_off(void)
{
    glDisable(GL_TEXTURE_2D);
}

/* ------------------------------------------------------------------ */
/* projection / lighting                                              */
/* ------------------------------------------------------------------ */

void gfx_perspective(float fovy_deg, float aspect, float znear, float zfar)
{
    float fh = tanf(DEG2RAD(fovy_deg) * 0.5f) * znear;
    float fw = fh * aspect;
    glFrustum(-fw, fw, -fh, fh, znear, zfar);
}

float gfx_fog_end(void)
{
    static const float dist[3] = { 420.0f, 800.0f, 1500.0f };
    return dist[vclampi(g_cfg.draw_dist, 0, 2)];
}

void gfx_light_setup(float dx, float dy, float dz,
                     float r, float g, float b, float ambient)
{
    float pos[4], dif[4], amb[4];
    pos[0] = dx; pos[1] = dy; pos[2] = dz; pos[3] = 0.0f; /* directional */
    dif[0] = r; dif[1] = g; dif[2] = b; dif[3] = 1.0f;
    amb[0] = ambient * r; amb[1] = ambient * g; amb[2] = ambient * b;
    amb[3] = 1.0f;
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

/* ------------------------------------------------------------------ */
/* 2D UI                                                              */
/* ------------------------------------------------------------------ */

float ui_width(void)
{
    float aspect = (plat_h() > 0) ? (float)plat_w() / (float)plat_h() : 1.333f;
    return 600.0f * aspect;
}

void ui_begin(void)
{
    glViewport(0, 0, plat_w(), plat_h());
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)ui_width(), 600.0, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    tex_off();
}

void ui_end(void)
{
    glDisable(GL_BLEND);
}

void ui_rect(float x, float y, float w, float h,
             float r, float g, float b, float a)
{
    tex_off();
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

/* ------------------------------------------------------------------ */
/* text                                                               */
/* ------------------------------------------------------------------ */

static float txt_r = 1.0f, txt_g = 1.0f, txt_b = 1.0f, txt_a = 1.0f;

void txt_color(float r, float g, float b, float a)
{
    txt_r = r; txt_g = g; txt_b = b; txt_a = a;
}

void txt_draw(float x, float y, float h, const char *s)
{
    float cw = h * (5.0f / 7.0f);
    float adv = h * (6.0f / 7.0f);
    float cx = x, cy = y;
    unsigned cp;

    tex_bind(TEX_FONT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4f(txt_r, txt_g, txt_b, txt_a);
    glBegin(GL_QUADS);
    while ((cp = font_next_cp(&s)) != 0) {
        float u0, v0, u1, v1;
        if (cp == '\n') {
            cx = x;
            cy += h * 1.4f;
            continue;
        }
        if (font_glyph_uv(cp, &u0, &v0, &u1, &v1) && cp != ' ') {
            glTexCoord2f(u0, v0); glVertex2f(cx, cy);
            glTexCoord2f(u1, v0); glVertex2f(cx + cw, cy);
            glTexCoord2f(u1, v1); glVertex2f(cx + cw, cy + h);
            glTexCoord2f(u0, v1); glVertex2f(cx, cy + h);
        }
        cx += adv;
    }
    glEnd();
    tex_off();
}

float txt_width(float h, const char *s)
{
    float adv = h * (6.0f / 7.0f);
    float best = 0.0f, cur = 0.0f;
    unsigned cp;
    while ((cp = font_next_cp(&s)) != 0) {
        if (cp == '\n') {
            if (cur > best) best = cur;
            cur = 0.0f;
            continue;
        }
        cur += adv;
    }
    return cur > best ? cur : best;
}

void txt_center(float cx, float y, float h, const char *s)
{
    txt_draw(cx - txt_width(h, s) * 0.5f, y, h, s);
}

void fmt_time(char *buf, int bufsize, float seconds)
{
    int ms, m, s;
    if (seconds < 0.0f || seconds > 5999.0f) {
        snprintf(buf, (size_t)bufsize, "-:--.---");
        return;
    }
    ms = (int)(seconds * 1000.0f + 0.5f);
    m = ms / 60000;
    s = (ms / 1000) % 60;
    ms %= 1000;
    snprintf(buf, (size_t)bufsize, "%d:%02d.%03d", m, s, ms);
}
