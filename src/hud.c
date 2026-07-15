// hud.c - in-race head-up display source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

static void order_by_place(int *order)
{
    int i;
    for (i = 0; i < g_game.ncars; i++)
        order[i] = i;               /* every slot valid even if places
                                       are duplicated or unset */
    for (i = 0; i < g_game.ncars; i++)
        order[vclampi(g_game.car[i].place - 1, 0, g_game.ncars - 1)] = i;
}

static void car_label(int idx, char *buf, int n)
{
    if (g_game.car[idx].is_player)
        snprintf(buf, (size_t)n, "%s", T(S_YOU));
    else
        snprintf(buf, (size_t)n, "%s %d", T(S_DRIVER), idx + 1);
}

/* ------------------------------------------------------------------ */

static void draw_standings(void)
{
    int order[MAX_CARS];
    int i;
    float x = 14.0f, y = 14.0f;
    float rowh = 19.0f, w = 150.0f;

    order_by_place(order);
    ui_rect(x - 6.0f, y - 6.0f, w, rowh * (float)g_game.ncars + 12.0f,
            0.0f, 0.0f, 0.0f, 0.45f);
    for (i = 0; i < g_game.ncars; i++) {
        const Car *c = &g_game.car[order[i]];
        char name[48], line[64];
        car_label(order[i], name, (int)sizeof(name));
        snprintf(line, sizeof(line), "%d %s", i + 1, name);
        if (c->is_player)
            txt_color(1.0f, 0.85f, 0.2f, 1.0f);
        else
            txt_color(0.9f, 0.9f, 0.9f, 0.9f);
        txt_draw(x, y + rowh * (float)i, 13.0f, line);
    }
}

/* ------------------------------------------------------------------ */

static void draw_info(void)
{
    float uiw = ui_width();
    float x = uiw - 170.0f, y = 14.0f;
    char buf[64], tbuf[32];
    const Car *p = &g_game.car[game_player_index()];

    ui_rect(x - 8.0f, y - 6.0f, 170.0f, 78.0f, 0.0f, 0.0f, 0.0f, 0.45f);

    txt_color(0.9f, 0.9f, 0.9f, 1.0f);
    fmt_time(tbuf, (int)sizeof(tbuf), g_game.time);
    snprintf(buf, sizeof(buf), "%s %s", T(S_TIME), tbuf);
    txt_draw(x, y, 13.0f, buf);

    txt_color(1.0f, 0.85f, 0.2f, 1.0f);
    snprintf(buf, sizeof(buf), "%s %d/%d", T(S_POS), p->place, g_game.ncars);
    txt_draw(x, y + 20.0f, 13.0f, buf);

    txt_color(0.9f, 0.9f, 0.9f, 1.0f);
    if (g_trk.type == RT_CIRCUIT) {
        snprintf(buf, sizeof(buf), "%s %d/%d", T(S_LAP),
                 vclampi(p->lap, 1, g_game.laps_total), g_game.laps_total);
        txt_draw(x, y + 40.0f, 13.0f, buf);
        if (p->best_lap > 0.0f) {
            fmt_time(tbuf, (int)sizeof(tbuf), p->best_lap);
            snprintf(buf, sizeof(buf), "%s %s", T(S_BEST), tbuf);
            txt_color(0.6f, 0.85f, 1.0f, 1.0f);
            txt_draw(x, y + 58.0f, 12.0f, buf);
        }
    } else {
        float rem = track_finish_d() - p->trackd;
        if (rem < 0.0f) rem = 0.0f;
        snprintf(buf, sizeof(buf), "%d M", (int)rem);
        txt_draw(x, y + 40.0f, 13.0f, buf);
    }
}

/* ------------------------------------------------------------------ */

static void draw_minimap(void)
{
    float uiw = ui_width();
    float size = 140.0f;
    float mx = uiw - size - 16.0f;
    float my = 600.0f - size - 16.0f;
    float tw = g_trk.maxx - g_trk.minx;
    float th = g_trk.maxz - g_trk.minz;
    float sc;
    float cx, cz;
    int i;

    if (tw < 1.0f) tw = 1.0f;
    if (th < 1.0f) th = 1.0f;
    sc = (size - 24.0f) / (tw > th ? tw : th);
    cx = (g_trk.minx + g_trk.maxx) * 0.5f;
    cz = (g_trk.minz + g_trk.maxz) * 0.5f;

    ui_rect(mx, my, size, size, 0.0f, 0.0f, 0.0f, 0.45f);

    /* track line: true top-down view, Z up on screen (with +Z up,
     * screen right is -X, matching the corrected steering) */
    tex_off();
    glColor4f(0.85f, 0.85f, 0.85f, 0.9f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    for (i = 0; i < g_trk.n; i += 3) {
        float px = mx + size * 0.5f - (g_trk.s[i].x - cx) * sc;
        float py = my + size * 0.5f - (g_trk.s[i].z - cz) * sc;
        glVertex2f(px, py);
    }
    if (g_trk.closed) {
        glVertex2f(mx + size * 0.5f - (g_trk.s[0].x - cx) * sc,
                   my + size * 0.5f - (g_trk.s[0].z - cz) * sc);
    }
    glEnd();
    glLineWidth(1.0f);

    /* start/finish: checkered bar across the track line (open tracks
     * get one marker for the start and one for the finish) */
    {
        int marks = g_trk.closed ? 1 : 2;
        int m, rr, cc;
        glBegin(GL_QUADS);
        for (m = 0; m < marks; m++) {
            float d = (m == 0) ? track_start_d() : track_finish_d();
            const Samp *sp = &g_trk.s[track_sample_at(d)];
            float px = mx + size * 0.5f - (sp->x - cx) * sc;
            float py = my + size * 0.5f - (sp->z - cz) * sc;
            /* world axes are mirrored on the map, so both unit vectors
             * flip sign: across the track and along it */
            float ax = -sp->rx, ay = -sp->rz;
            float bx = -sp->fx, by = -sp->fz;
            float cell = 2.2f;
            for (rr = 0; rr < 2; rr++) {
                for (cc = 0; cc < 6; cc++) {
                    float g = ((cc + rr) & 1) ? 0.95f : 0.05f;
                    float a0 = ((float)cc - 3.0f) * cell, a1 = a0 + cell;
                    float b0 = ((float)rr - 1.0f) * cell, b1 = b0 + cell;
                    glColor4f(g, g, g, 1.0f);
                    glVertex2f(px + ax * a0 + bx * b0, py + ay * a0 + by * b0);
                    glVertex2f(px + ax * a1 + bx * b0, py + ay * a1 + by * b0);
                    glVertex2f(px + ax * a1 + bx * b1, py + ay * a1 + by * b1);
                    glVertex2f(px + ax * a0 + bx * b1, py + ay * a0 + by * b1);
                }
            }
        }
        glEnd();
    }

    /* cars */
    for (i = 0; i < g_game.ncars; i++) {
        const Car *c = &g_game.car[i];
        float px = mx + size * 0.5f - (c->x - cx) * sc;
        float py = my + size * 0.5f - (c->z - cz) * sc;
        float s = c->is_player ? 4.0f : 3.0f;
        if (c->is_player)
            glColor4f(1.0f, 0.85f, 0.2f, 1.0f);
        else
            glColor4f(0.95f, 0.25f, 0.2f, 1.0f);
        glBegin(GL_QUADS);
        glVertex2f(px - s, py - s); glVertex2f(px + s, py - s);
        glVertex2f(px + s, py + s); glVertex2f(px - s, py + s);
        glEnd();
    }
}

/* ------------------------------------------------------------------ */

static void draw_speedo(void)
{
    float cx = 90.0f, cy = 600.0f - 92.0f, rad = 64.0f;
    const Car *p = &g_game.car[game_player_index()];
    float fx = sinf(p->heading), fz = cosf(p->heading);
    float v = fabsf(p->vx * fx + p->vz * fz);
    int tr = (g_cfg.language == LANG_TR);
    float disp = v * (tr ? 3.6f : 2.23694f);
    float vmax = tr ? 320.0f : 200.0f;
    float tick = tr ? 40.0f : 25.0f;
    float a0 = DEG2RAD(210.0f), a1 = DEG2RAD(-30.0f);
    char buf[48];
    int i;

    /* dial background */
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (i = 0; i <= 24; i++) {
        float a = 2.0f * VPI * (float)i / 24.0f;
        glVertex2f(cx + cosf(a) * (rad + 8.0f), cy + sinf(a) * (rad + 8.0f));
    }
    glEnd();

    /* ticks */
    glColor4f(0.9f, 0.9f, 0.9f, 0.9f);
    glBegin(GL_LINES) ;
    for (i = 0; i * tick <= vmax; i++) {
        float t = (float)i * tick / vmax;
        float a = a0 + (a1 - a0) * t;
        /* screen y grows downward: flip sin */
        glVertex2f(cx + cosf(a) * (rad - 10.0f), cy - sinf(a) * (rad - 10.0f));
        glVertex2f(cx + cosf(a) * rad, cy - sinf(a) * rad);
    }
    glEnd();

    /* needle */
    {
        float t = vclampf(disp / vmax, 0.0f, 1.0f);
        float a = a0 + (a1 - a0) * t;
        glColor4f(1.0f, 0.25f, 0.15f, 1.0f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(cx, cy);
        glVertex2f(cx + cosf(a) * (rad - 14.0f), cy - sinf(a) * (rad - 14.0f));
        glEnd();
        glLineWidth(1.0f);
    }

    /* digital speed + gear */
    txt_color(1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "%3d %s", (int)disp, T(S_UNIT_SPEED));
    txt_center(cx, cy + 22.0f, 14.0f, buf);
    {
        /* over-revving in manual: warn in red */
        if (!p->autobox && p->rpm > 1.0f)
            txt_color(1.0f, 0.3f, 0.2f, 1.0f);
        else
            txt_color(0.7f, 0.85f, 1.0f, 1.0f);
        snprintf(buf, sizeof(buf), "%s %d", T(S_GEAR),
                 vclampi(p->gear, 1, NUM_GEARS));
        txt_center(cx, cy + 42.0f, 11.0f, buf);
    }
}

/* ------------------------------------------------------------------ */

static void draw_mirror_frame(void)
{
    /* must match the mirror viewport in game_render() */
    float uiw = ui_width();
    float sx = uiw / (float)plat_w();
    float mw = (float)plat_w() * 0.36f * sx;
    float mh = (float)plat_h() * 0.16f * (600.0f / (float)plat_h());
    float mx = (uiw - mw) * 0.5f;
    float my = 600.0f * 0.015f;
    float b = 3.0f;

    ui_rect(mx - b, my - b, mw + 2.0f * b, b, 0.85f, 0.85f, 0.88f, 0.9f);
    ui_rect(mx - b, my + mh, mw + 2.0f * b, b, 0.85f, 0.85f, 0.88f, 0.9f);
    ui_rect(mx - b, my, b, mh, 0.85f, 0.85f, 0.88f, 0.9f);
    ui_rect(mx + mw, my, b, mh, 0.85f, 0.85f, 0.88f, 0.9f);
}

/* ------------------------------------------------------------------ */

static void draw_messages(void)
{
    float uiw = ui_width();

    if (g_game.phase == RACE_COUNTDOWN) {
        int num = (int)ceilf(g_game.countdown);
        char buf[8];
        if (num >= 1 && num <= 3) {
            float frac = g_game.countdown - floorf(g_game.countdown);
            float size = 70.0f + frac * 26.0f;
            snprintf(buf, sizeof(buf), "%d", num);
            txt_color(1.0f, 0.85f, 0.2f, 0.5f + frac * 0.5f);
            txt_center(uiw * 0.5f, 220.0f, size, buf);
        }
        return;
    }
    if (g_game.msg_timer > 0.0f && g_game.msg_id > 0) {
        if (g_game.msg_id == S_WRONG_WAY)
            txt_color(1.0f, 0.2f, 0.15f, 0.95f);
        else
            txt_color(1.0f, 0.85f, 0.2f, 0.95f);
        txt_center(uiw * 0.5f, 200.0f, 46.0f, T(g_game.msg_id));
    }
    if (g_game.hint_timer > 0.0f && g_game.phase == RACE_RUNNING) {
        txt_color(0.9f, 0.9f, 0.9f, 0.6f);
        txt_center(uiw * 0.5f, 566.0f, 12.0f, T(S_HUD_HINT));
    }
}

/* ------------------------------------------------------------------ */

void hud_draw(void)
{
    ui_begin();
    if (g_setup.hud_standings)
        draw_standings();
    draw_info();
    if (g_setup.hud_map)
        draw_minimap();
    if (g_setup.hud_speedo)
        draw_speedo();
    if (g_setup.hud_mirror)
        draw_mirror_frame();
    draw_messages();
    ui_end();
}
