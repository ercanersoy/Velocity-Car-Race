// menu.c - Menu system source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

int g_state = GS_MAIN;
int g_settings_from_pause = 0;
int g_want_quit = 0;

static int   sel;
static float show_rot;
static int   capture_action = -1;

/* pending graphics settings (applied with APPLY) */
static int p_res, p_fs, p_dd, p_det;

static const int res_list[][2] = {
    { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 960 },
    { 1366, 768 }, { 1600, 900 }, { 1920, 1080 }
};
#define NRES ((int)(sizeof(res_list) / sizeof(res_list[0])))

/* ------------------------------------------------------------------ */
/* helpers                                                            */
/* ------------------------------------------------------------------ */

static int in_pause_context(void)
{
    return g_game.active &&
           (g_state == GS_PAUSE || g_state == GS_RESULTS ||
            g_settings_from_pause);
}

static void nav(int nitems)
{
    if (g_key_press[K_UP]) {
        sel = (sel + nitems - 1) % nitems;
        sfx_click();
    }
    if (g_key_press[K_DOWN]) {
        sel = (sel + 1) % nitems;
        sfx_click();
    }
}

static int lr(void)
{
    if (g_key_press[K_LEFT])  { sfx_click(); return -1; }
    if (g_key_press[K_RIGHT]) { sfx_click(); return 1; }
    return 0;
}

static int cycle(int v, int delta, int count)
{
    return (v + delta + count) % count;
}

static void item_c(float y, float size, const char *label, int selected)
{
    float cx = ui_width() * 0.5f;
    if (selected) {
        char buf[96];
        txt_color(1.0f, 0.85f, 0.2f, 1.0f);
        snprintf(buf, sizeof(buf), "< %s >", label);
        txt_center(cx, y, size, buf);
    } else {
        txt_color(0.85f, 0.85f, 0.88f, 0.95f);
        txt_center(cx, y, size, label);
    }
}

static void item_lv(float x, float y, float w, const char *label,
                    const char *val, int selected)
{
    float lw = txt_width(14.0f, label);

    if (selected) {
        ui_rect(x - 8.0f, y - 4.0f, w + 16.0f, 22.0f, 1.0f, 0.85f, 0.2f, 0.18f);
        txt_color(1.0f, 0.85f, 0.2f, 1.0f);
    } else {
        txt_color(0.85f, 0.85f, 0.88f, 0.95f);
    }
    txt_draw(x, y, 14.0f, label);
    if (val && val[0]) {
        char buf[80];
        float vs = 14.0f, vw, avail;
        if (selected)
            snprintf(buf, sizeof(buf), "< %s >", val);
        else
            snprintf(buf, sizeof(buf), "%s", val);
        /* shrink long values so they never run into the label */
        vw = txt_width(vs, buf);
        avail = w - lw - 16.0f;
        if (avail < 40.0f)
            avail = 40.0f;
        if (vw > avail) {
            vs *= avail / vw;
            if (vs < 9.0f)
                vs = 9.0f;
            vw = txt_width(vs, buf);
        }
        txt_draw(x + w - vw, y + (14.0f - vs) * 0.5f, vs, buf);
    }
}

static void draw_title(void)
{
    float cx = ui_width() * 0.5f;
    txt_color(0.0f, 0.0f, 0.0f, 0.6f);
    txt_center(cx + 3.0f, 43.0f, 46.0f, "VELOCITY");
    txt_color(1.0f, 0.82f, 0.15f, 1.0f);
    txt_center(cx, 40.0f, 46.0f, "VELOCITY");
    txt_color(0.9f, 0.9f, 0.95f, 1.0f);
    txt_center(cx, 90.0f, 24.0f, "CAR RACE");
}

static void draw_heading(const char *s)
{
    txt_color(1.0f, 0.82f, 0.15f, 1.0f);
    txt_center(ui_width() * 0.5f, 34.0f, 30.0f, s);
    ui_rect(ui_width() * 0.5f - 180.0f, 72.0f, 360.0f, 2.0f,
            1.0f, 0.82f, 0.15f, 0.7f);
}

/* plain dark backdrop for menu screens without a car preview */
static void draw_menu_bg(void)
{
    glViewport(0, 0, plat_w(), plat_h());
    glClearColor(0.030f, 0.040f, 0.075f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    ui_begin();
    tex_off();
    glBegin(GL_QUADS);
    glColor4f(0.050f, 0.070f, 0.125f, 1.0f);
    glVertex2f(0.0f, 0.0f);
    glVertex2f(ui_width(), 0.0f);
    glColor4f(0.016f, 0.022f, 0.045f, 1.0f);
    glVertex2f(ui_width(), 600.0f);
    glVertex2f(0.0f, 600.0f);
    glEnd();
    ui_end();
}

/* static car podium (race setup screen only); xoff shifts the podium
 * sideways so the left-hand option list stays clear of the car */
static void draw_showroom(int model, int color, float xoff)
{
    float aspect = (plat_h() > 0) ? (float)plat_w() / (float)plat_h() : 1.33f;
    float r, g, b;
    int i;

    glViewport(0, 0, plat_w(), plat_h());
    glClearColor(0.030f, 0.040f, 0.075f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gfx_perspective(38.0f, aspect, 0.3f, 120.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    /* camera looking at the podium */
    glRotatef(12.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(xoff, -1.7f, -9.5f);

    gfx_light_setup(0.45f, 0.85f, 0.40f, 1.0f, 0.97f, 0.9f, 0.30f);

    /* podium disc */
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(0.10f, 0.11f, 0.16f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glColor3f(0.045f, 0.055f, 0.09f);
    for (i = 0; i <= 20; i++) {
        float a = 2.0f * VPI * (float)i / 20.0f;
        glVertex3f(cosf(a) * 4.2f, 0.0f, sinf(a) * 4.2f);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    glPushMatrix();
    glRotatef(331.0f, 0.0f, 1.0f, 0.0f);   /* fixed 3/4 front view */
    car_color_rgb(color, &r, &g, &b);
    car_draw(model, r, g, b, 0.0f, 0.0f, 0);
    glPopMatrix();
    glDisable(GL_LIGHTING);
}

static void back_to_settings_parent(void)
{
    g_state = GS_SETTINGS;
    menu_on_enter(GS_SETTINGS);
}

/* ------------------------------------------------------------------ */
/* state entry                                                        */
/* ------------------------------------------------------------------ */

void menu_on_enter(int state)
{
    sel = 0;
    capture_action = -1;
    if (state == GS_SET_GFX) {
        int i;
        p_res = 1;
        for (i = 0; i < NRES; i++)
            if (res_list[i][0] == g_cfg.win_w && res_list[i][1] == g_cfg.win_h)
                p_res = i;
        p_fs  = g_cfg.fullscreen;
        p_dd  = g_cfg.draw_dist;
        p_det = g_cfg.detail;
    }
}

/* ------------------------------------------------------------------ */
/* update: input handling per state                                   */
/* ------------------------------------------------------------------ */

static void update_main(void)
{
    nav(4);
    if (g_key_press[K_ENTER]) {
        sfx_beep(660.0f, 0.08f, 0.5f);
        switch (sel) {
        case 0: g_state = GS_SETUP;    menu_on_enter(GS_SETUP);    break;
        case 1: g_settings_from_pause = 0;
                g_state = GS_SETTINGS; menu_on_enter(GS_SETTINGS); break;
        case 2: g_state = GS_ABOUT;    menu_on_enter(GS_ABOUT);    break;
        case 3: g_want_quit = 1; break;
        }
    }
}

/* dynamic setup rows */
enum {
    R_TYPE, R_TRACK, R_MODEL, R_COLOR, R_ENG, R_TIR, R_BRA, R_TRANS,
    R_OPP, R_LAPS, R_HS, R_HM, R_HSP, R_HMIR, R_START
};

static int setup_rows(int *rows)
{
    int n = 0;
    rows[n++] = R_TYPE;
    rows[n++] = R_TRACK;
    rows[n++] = R_MODEL;
    rows[n++] = R_COLOR;
    rows[n++] = R_ENG;
    rows[n++] = R_TIR;
    rows[n++] = R_BRA;
    rows[n++] = R_TRANS;
    rows[n++] = R_OPP;
    if (g_setup.type == RT_CIRCUIT)
        rows[n++] = R_LAPS;
    rows[n++] = R_HS;
    rows[n++] = R_HM;
    rows[n++] = R_HSP;
    rows[n++] = R_HMIR;
    rows[n++] = R_START;
    return n;
}

static void update_setup(void)
{
    int rows[16];
    int n = setup_rows(rows);
    int d;

    nav(n);
    d = lr();
    if (d != 0) {
        switch (rows[sel]) {
        case R_TYPE:  g_setup.type = cycle(g_setup.type, d, RT_COUNT);
                      g_setup.track = 0; break;
        case R_TRACK: g_setup.track = cycle(g_setup.track, d, TRACKS_PER_TYPE); break;
        case R_MODEL: g_setup.model = cycle(g_setup.model, d, CAR_MODELS); break;
        case R_COLOR: g_setup.color = cycle(g_setup.color, d, CAR_COLORS); break;
        case R_ENG:   g_setup.part_engine = cycle(g_setup.part_engine, d, PART_LEVELS); break;
        case R_TIR:   g_setup.part_tires = cycle(g_setup.part_tires, d, PART_LEVELS); break;
        case R_BRA:   g_setup.part_brakes = cycle(g_setup.part_brakes, d, PART_LEVELS); break;
        case R_TRANS: g_setup.transmission ^= 1; break;
        case R_OPP:   g_setup.opponents = vclampi(g_setup.opponents + d, 0, MAX_CARS - 1); break;
        case R_LAPS:  g_setup.laps = vclampi(g_setup.laps + d, 1, 9); break;
        case R_HS:    g_setup.hud_standings ^= 1; break;
        case R_HM:    g_setup.hud_map ^= 1; break;
        case R_HSP:   g_setup.hud_speedo ^= 1; break;
        case R_HMIR:  g_setup.hud_mirror ^= 1; break;
        }
        if (sel >= setup_rows(rows))
            sel = setup_rows(rows) - 1;
    }
    if (g_key_press[K_ENTER]) {
        int r = rows[sel];
        if (r == R_START) {
            sfx_beep(660.0f, 0.08f, 0.5f);
            cfg_save();
            game_start();
            g_state = GS_RACE;
        } else if (r == R_HS || r == R_HM || r == R_HSP || r == R_HMIR) {
            sfx_click();
            if (r == R_HS)   g_setup.hud_standings ^= 1;
            if (r == R_HM)   g_setup.hud_map ^= 1;
            if (r == R_HSP)  g_setup.hud_speedo ^= 1;
            if (r == R_HMIR) g_setup.hud_mirror ^= 1;
        }
    }
    if (g_key_press[K_ESC]) {
        cfg_save();
        g_state = GS_MAIN;
        menu_on_enter(GS_MAIN);
    }
}

static void update_settings_root(void)
{
    nav(6);
    if (g_key_press[K_ENTER]) {
        sfx_beep(660.0f, 0.08f, 0.5f);
        switch (sel) {
        case 0: g_state = GS_SET_GFX;   menu_on_enter(GS_SET_GFX);   break;
        case 1: g_state = GS_SET_SOUND; menu_on_enter(GS_SET_SOUND); break;
        case 2: g_state = GS_SET_KEYS;  menu_on_enter(GS_SET_KEYS);  break;
        case 3: g_state = GS_SET_LANG;  menu_on_enter(GS_SET_LANG);  break;
        case 4: {                       /* reset every setting */
            RaceSetup keep = g_setup;   /* race setup is not a setting */
            int ow = g_cfg.win_w, oh = g_cfg.win_h;
            int ofs = g_cfg.fullscreen, odet = g_cfg.detail;
            cfg_defaults();
            g_setup = keep;
            i18n_set_language(g_cfg.language);
            cfg_save();
            if (ow != g_cfg.win_w || oh != g_cfg.win_h ||
                ofs != g_cfg.fullscreen || odet != g_cfg.detail)
                video_apply();
            break;
        }
        case 5:
            cfg_save();
            if (g_settings_from_pause) {
                g_settings_from_pause = 0;
                g_state = GS_PAUSE;
            } else {
                g_state = GS_MAIN;
            }
            menu_on_enter(g_state);
            break;
        }
    }
    if (g_key_press[K_ESC]) {
        cfg_save();
        if (g_settings_from_pause) {
            g_settings_from_pause = 0;
            g_state = GS_PAUSE;
        } else {
            g_state = GS_MAIN;
        }
        menu_on_enter(g_state);
    }
}

static void update_gfx(void)
{
    int d;
    nav(6);
    d = lr();
    if (d != 0) {
        switch (sel) {
        case 0: p_res = cycle(p_res, d, NRES); break;
        case 1: p_fs ^= 1; break;
        case 2: p_dd = cycle(p_dd, d, 3); break;
        case 3: p_det = cycle(p_det, d, 3); break;
        }
    }
    if (g_key_press[K_ENTER]) {
        if (sel == 4) {                       /* apply */
            sfx_beep(660.0f, 0.08f, 0.5f);
            g_cfg.win_w = res_list[p_res][0];
            g_cfg.win_h = res_list[p_res][1];
            g_cfg.fullscreen = p_fs;
            g_cfg.draw_dist = p_dd;
            g_cfg.detail = p_det;
            cfg_save();
            video_apply();                    /* rebuild window + graphics */
            if (g_settings_from_pause) {
                g_settings_from_pause = 0;
                g_state = GS_PAUSE;
            } else {
                g_state = GS_SETTINGS;
            }
            menu_on_enter(g_state);
        } else if (sel == 5) {
            back_to_settings_parent();
        } else if (sel == 1) {
            p_fs ^= 1;
            sfx_click();
        }
    }
    if (g_key_press[K_ESC])
        back_to_settings_parent();
}

static void update_sound(void)
{
    int d;
    nav(4);
    d = lr();
    if (d != 0) {
        switch (sel) {
        case 0: g_cfg.vol_master = vclampi(g_cfg.vol_master + d, 0, 10); break;
        case 1: g_cfg.vol_music  = vclampi(g_cfg.vol_music + d, 0, 10);  break;
        case 2: g_cfg.vol_sfx    = vclampi(g_cfg.vol_sfx + d, 0, 10);    break;
        }
    }
    if ((g_key_press[K_ENTER] && sel == 3) || g_key_press[K_ESC]) {
        cfg_save();
        back_to_settings_parent();
    }
}

static void update_keys(void)
{
    if (capture_action >= 0) {
        if (g_key_press[K_ESC]) {
            capture_action = -1;
            return;
        }
        if (g_last_key != K_NONE && g_last_key != K_ESC) {
            int i;
            /* swap with any action already using this key */
            for (i = 0; i < ACT_COUNT; i++)
                if (g_cfg.key[i] == g_last_key)
                    g_cfg.key[i] = g_cfg.key[capture_action];
            g_cfg.key[capture_action] = g_last_key;
            capture_action = -1;
            sfx_beep(660.0f, 0.08f, 0.5f);
        }
        return;
    }
    nav(ACT_COUNT + 1);
    if (g_key_press[K_ENTER]) {
        if (sel < ACT_COUNT) {
            capture_action = sel;
            sfx_click();
        } else {
            cfg_save();
            back_to_settings_parent();
        }
    }
    if (g_key_press[K_ESC]) {
        cfg_save();
        back_to_settings_parent();
    }
}

static void update_lang(void)
{
    nav(LANG_COUNT + 1);
    if (g_key_press[K_ENTER]) {
        if (sel < LANG_COUNT) {
            g_cfg.language = sel;
            i18n_set_language(sel);
            cfg_save();
            sfx_beep(660.0f, 0.08f, 0.5f);
        } else {
            back_to_settings_parent();
        }
    }
    if (g_key_press[K_ESC])
        back_to_settings_parent();
}

static void update_about(void)
{
    if (g_key_press[K_ESC] || g_key_press[K_ENTER]) {
        g_state = GS_MAIN;
        menu_on_enter(GS_MAIN);
    }
}

static void update_pause(void)
{
    nav(3);
    if (g_key_press[K_ESC]) {
        g_state = GS_RACE;
        sfx_click();
        return;
    }
    if (g_key_press[K_ENTER]) {
        sfx_beep(660.0f, 0.08f, 0.5f);
        switch (sel) {
        case 0: g_state = GS_RACE; break;
        case 1: g_settings_from_pause = 1;
                g_state = GS_SETTINGS; menu_on_enter(GS_SETTINGS); break;
        case 2: game_end(); g_state = GS_MAIN; menu_on_enter(GS_MAIN); break;
        }
    }
}

static void update_results(void)
{
    if (g_key_press[K_ENTER] || g_key_press[K_ESC]) {
        sfx_click();
        game_end();
        g_state = GS_MAIN;
        menu_on_enter(GS_MAIN);
    }
}

void menu_update(float dt)
{
    (void)dt;
    switch (g_state) {
    case GS_MAIN:      update_main(); break;
    case GS_SETUP:     update_setup(); break;
    case GS_SETTINGS:  update_settings_root(); break;
    case GS_SET_GFX:   update_gfx(); break;
    case GS_SET_SOUND: update_sound(); break;
    case GS_SET_KEYS:  update_keys(); break;
    case GS_SET_LANG:  update_lang(); break;
    case GS_ABOUT:     update_about(); break;
    case GS_PAUSE:     update_pause(); break;
    case GS_RESULTS:   update_results(); break;
    }
}

/* ------------------------------------------------------------------ */
/* render                                                             */
/* ------------------------------------------------------------------ */

static void render_main(void)
{
    float y = 220.0f;
    draw_title();
    item_c(y, 20.0f, T(S_MENU_PLAY), sel == 0);
    item_c(y + 46.0f, 20.0f, T(S_MENU_SETTINGS), sel == 1);
    item_c(y + 92.0f, 20.0f, T(S_MENU_ABOUT), sel == 2);
    item_c(y + 138.0f, 20.0f, T(S_MENU_EXIT), sel == 3);
    txt_color(0.55f, 0.55f, 0.6f, 0.8f);
    txt_draw(12.0f, 578.0f, 11.0f, GAME_NAME " " GAME_VERSION);
}

static void render_setup(void)
{
    int rows[16];
    int n = setup_rows(rows);
    float x = 30.0f, w = 330.0f;
    float y0 = 92.0f, rowh = 27.0f;
    char val[80];
    int i;

    draw_heading(T(S_MENU_PLAY));
    for (i = 0; i < n; i++) {
        float y = y0 + rowh * (float)i;
        const char *label = "";
        val[0] = 0;
        switch (rows[i]) {
        case R_TYPE:
            label = T(S_RACE_TYPE);
            snprintf(val, sizeof(val), "%s",
                     T(g_setup.type == RT_CIRCUIT ? S_TYPE_CIRCUIT :
                       g_setup.type == RT_SPRINT ? S_TYPE_SPRINT : S_TYPE_DRAG));
            break;
        case R_TRACK:
            label = T(S_TRACK);
            snprintf(val, sizeof(val), "%s",
                     track_def(g_setup.type, g_setup.track)->name);
            break;
        case R_MODEL:
            label = T(S_CAR_MODEL);
            snprintf(val, sizeof(val), "%s %d", T(S_MODEL), g_setup.model + 1);
            break;
        case R_COLOR:
            label = T(S_CAR_COLOR);
            car_color_name(g_setup.color, val, (int)sizeof(val));
            break;
        case R_ENG:
            label = T(S_PART_ENGINE);
            snprintf(val, sizeof(val), "%s %d", T(S_LEVEL), g_setup.part_engine + 1);
            break;
        case R_TIR:
            label = T(S_PART_TIRES);
            snprintf(val, sizeof(val), "%s %d", T(S_LEVEL), g_setup.part_tires + 1);
            break;
        case R_BRA:
            label = T(S_PART_BRAKES);
            snprintf(val, sizeof(val), "%s %d", T(S_LEVEL), g_setup.part_brakes + 1);
            break;
        case R_TRANS:
            label = T(S_TRANSMISSION);
            snprintf(val, sizeof(val), "%s",
                     T(g_setup.transmission ? S_TRANS_MANUAL : S_TRANS_AUTO));
            break;
        case R_OPP:
            label = T(S_OPPONENTS);
            snprintf(val, sizeof(val), "%d", g_setup.opponents);
            break;
        case R_LAPS:
            label = T(S_LAPS);
            snprintf(val, sizeof(val), "%d", g_setup.laps);
            break;
        case R_HS:
            label = T(S_HUD_STANDINGS);
            snprintf(val, sizeof(val), "%s", T(g_setup.hud_standings ? S_ON : S_OFF));
            break;
        case R_HM:
            label = T(S_HUD_MAP);
            snprintf(val, sizeof(val), "%s", T(g_setup.hud_map ? S_ON : S_OFF));
            break;
        case R_HSP:
            label = T(S_HUD_SPEEDO);
            snprintf(val, sizeof(val), "%s", T(g_setup.hud_speedo ? S_ON : S_OFF));
            break;
        case R_HMIR:
            label = T(S_HUD_MIRROR);
            snprintf(val, sizeof(val), "%s", T(g_setup.hud_mirror ? S_ON : S_OFF));
            break;
        case R_START:
            label = T(S_START_RACE);
            break;
        }
        item_lv(x, y + (rows[i] == R_START ? 8.0f : 0.0f), w, label, val,
                sel == i);
    }

    /* stat bars for the current car */
    {
        float bx = ui_width() - 250.0f, by = 420.0f;
        float spd, acc, grp, bra;
        const int lbl[4] = { S_STAT_TOPSPEED, S_STAT_ACCEL,
                             S_STAT_GRIP, S_STAT_BRAKES };
        float bar[4];
        car_stat_bars(g_setup.model, g_setup.part_engine, g_setup.part_tires,
                      g_setup.part_brakes, &spd, &acc, &grp, &bra);
        bar[0] = spd; bar[1] = acc; bar[2] = grp; bar[3] = bra;
        for (i = 0; i < 4; i++) {
            float y = by + 34.0f * (float)i;
            txt_color(0.85f, 0.85f, 0.88f, 0.95f);
            txt_draw(bx, y, 11.0f, T(lbl[i]));
            ui_rect(bx, y + 13.0f, 210.0f, 9.0f, 0.2f, 0.2f, 0.25f, 0.8f);
            ui_rect(bx, y + 13.0f, 210.0f * bar[i], 9.0f,
                    1.0f, 0.82f, 0.15f, 0.95f);
        }
    }
}

static void render_settings_root(void)
{
    float y = 170.0f;
    draw_heading(T(S_MENU_SETTINGS));
    item_c(y, 18.0f, T(S_SET_GRAPHICS), sel == 0);
    item_c(y + 44.0f, 18.0f, T(S_SET_SOUND), sel == 1);
    item_c(y + 88.0f, 18.0f, T(S_SET_KEYBOARD), sel == 2);
    item_c(y + 132.0f, 18.0f, T(S_SET_LANGUAGE), sel == 3);
    item_c(y + 176.0f, 18.0f, T(S_RESET_DEFAULTS), sel == 4);
    item_c(y + 234.0f, 18.0f, T(S_BACK), sel == 5);
}

static void render_gfx(void)
{
    float x = ui_width() * 0.5f - 240.0f, w = 480.0f;
    float y0 = 150.0f, rowh = 34.0f;
    char val[64];

    draw_heading(T(S_SET_GRAPHICS));
    snprintf(val, sizeof(val), "%dX%d", res_list[p_res][0], res_list[p_res][1]);
    item_lv(x, y0, w, T(S_RESOLUTION), val, sel == 0);
    item_lv(x, y0 + rowh, w, T(S_FULLSCREEN), T(p_fs ? S_ON : S_OFF), sel == 1);
    item_lv(x, y0 + rowh * 2.0f, w, T(S_DRAW_DIST),
            T(p_dd == 0 ? S_NEAR : p_dd == 1 ? S_MEDIUM : S_FAR), sel == 2);
    item_lv(x, y0 + rowh * 3.0f, w, T(S_DETAIL),
            T(p_det == 0 ? S_LOW : p_det == 1 ? S_MEDIUM : S_HIGH), sel == 3);
    item_c(y0 + rowh * 4.0f + 24.0f, 16.0f, T(S_APPLY), sel == 4);
    item_c(y0 + rowh * 5.0f + 24.0f, 16.0f, T(S_BACK), sel == 5);
}

static void render_sound(void)
{
    float x = ui_width() * 0.5f - 240.0f, w = 480.0f;
    float y0 = 160.0f, rowh = 40.0f;
    const int vols[3] = { g_cfg.vol_master, g_cfg.vol_music, g_cfg.vol_sfx };
    const int lbl[3] = { S_VOL_MASTER, S_VOL_MUSIC, S_VOL_SFX };
    char val[32];
    int i;

    draw_heading(T(S_SET_SOUND));
    for (i = 0; i < 3; i++) {
        float y = y0 + rowh * (float)i;
        snprintf(val, sizeof(val), "%d/10", vols[i]);
        item_lv(x, y, w, T(lbl[i]), val, sel == i);
        ui_rect(x, y + 20.0f, w, 6.0f, 0.2f, 0.2f, 0.25f, 0.8f);
        ui_rect(x, y + 20.0f, w * (float)vols[i] / 10.0f, 6.0f,
                1.0f, 0.82f, 0.15f, 0.95f);
    }
    item_c(y0 + rowh * 3.0f + 30.0f, 16.0f, T(S_BACK), sel == 3);
}

static void render_keys(void)
{
    float x = ui_width() * 0.5f - 240.0f, w = 480.0f;
    float y0 = 116.0f, rowh = 28.0f;
    const int lbl[ACT_COUNT] = { S_ACT_ACCEL, S_ACT_BRAKE, S_ACT_LEFT,
                                 S_ACT_RIGHT, S_ACT_HANDBRAKE,
                                 S_ACT_GEARUP, S_ACT_GEARDOWN };
    int i;

    draw_heading(T(S_SET_KEYBOARD));
    for (i = 0; i < ACT_COUNT; i++) {
        const char *val = (capture_action == i) ? T(S_PRESS_KEY)
                                                : key_name(g_cfg.key[i]);
        item_lv(x, y0 + rowh * (float)i, w, T(lbl[i]), val, sel == i);
    }
    item_c(y0 + rowh * (float)ACT_COUNT + 30.0f, 16.0f,
           T(S_BACK), sel == ACT_COUNT);
}

static void render_lang(void)
{
    float y0 = 170.0f;
    int i;

    draw_heading(T(S_SET_LANGUAGE));
    for (i = 0; i < LANG_COUNT; i++) {
        char buf[64];
        if (g_cfg.language == i)
            snprintf(buf, sizeof(buf), "[%s]", i18n_lang_name(i));
        else
            snprintf(buf, sizeof(buf), "%s", i18n_lang_name(i));
        item_c(y0 + 44.0f * (float)i, 18.0f, buf, sel == i);
    }
    item_c(y0 + 44.0f * (float)LANG_COUNT + 24.0f, 16.0f,
           T(S_BACK), sel == LANG_COUNT);
}

static void render_about(void)
{
    draw_heading(T(S_MENU_ABOUT));
    txt_color(0.88f, 0.88f, 0.9f, 0.95f);
    txt_draw(ui_width() * 0.5f - 310.0f, 110.0f, 13.0f, T(S_ABOUT_TEXT));
    txt_color(0.6f, 0.6f, 0.65f, 0.8f);
    txt_center(ui_width() * 0.5f, 566.0f, 12.0f, T(S_PRESS_ENTER));
}

static void render_pause(void)
{
    float cx = ui_width() * 0.5f;
    ui_rect(cx - 190.0f, 160.0f, 380.0f, 240.0f, 0.02f, 0.03f, 0.06f, 0.85f);
    txt_color(1.0f, 0.82f, 0.15f, 1.0f);
    txt_center(cx, 185.0f, 26.0f, T(S_PAUSED));
    item_c(250.0f, 17.0f, T(S_RESUME), sel == 0);
    item_c(294.0f, 17.0f, T(S_MENU_SETTINGS), sel == 1);
    item_c(338.0f, 17.0f, T(S_QUIT_RACE), sel == 2);
}

static void results_order(int *order)
{
    int i;
    for (i = 0; i < g_game.ncars; i++)
        order[i] = i;               /* every slot valid even if places
                                       are duplicated or unset */
    for (i = 0; i < g_game.ncars; i++)
        order[vclampi(g_game.car[i].place - 1, 0, g_game.ncars - 1)] = i;
}

static void render_results(void)
{
    float cx = ui_width() * 0.5f;
    float x = cx - 280.0f;
    float y0 = 150.0f, rowh = 26.0f;
    int order[MAX_CARS];
    int i;
    char buf[96], tbuf[32], bbuf[32];

    ui_rect(x - 20.0f, 80.0f, 600.0f,
            rowh * (float)g_game.ncars + 160.0f, 0.02f, 0.03f, 0.06f, 0.88f);
    txt_color(1.0f, 0.82f, 0.15f, 1.0f);
    txt_center(cx, 96.0f, 26.0f, T(S_RESULTS));

    results_order(order);
    for (i = 0; i < g_game.ncars; i++) {
        const Car *c = &g_game.car[order[i]];
        char name[48];
        if (c->is_player)
            snprintf(name, sizeof(name), "%s", T(S_YOU));
        else
            snprintf(name, sizeof(name), "%s %d", T(S_DRIVER), order[i] + 1);
        fmt_time(tbuf, (int)sizeof(tbuf), c->fin_time);
        if (g_trk.type == RT_CIRCUIT && c->best_lap > 0.0f)
            fmt_time(bbuf, (int)sizeof(bbuf), c->best_lap);
        else
            snprintf(bbuf, sizeof(bbuf), "-:--.---");
        snprintf(buf, sizeof(buf), "%d", i + 1);
        txt_color(c->is_player ? 1.0f : 0.88f,
                  c->is_player ? 0.85f : 0.88f,
                  c->is_player ? 0.2f : 0.9f, 1.0f);
        txt_draw(x, y0 + rowh * (float)i, 15.0f, buf);
        txt_draw(x + 40.0f, y0 + rowh * (float)i, 15.0f, name);
        txt_draw(x + 280.0f, y0 + rowh * (float)i, 15.0f, tbuf);
        txt_draw(x + 430.0f, y0 + rowh * (float)i, 15.0f, bbuf);
    }
    txt_color(0.7f, 0.7f, 0.75f, 0.9f);
    snprintf(buf, sizeof(buf), "%s / %s", T(S_TIME), T(S_BEST_LAP));
    txt_draw(x + 280.0f, y0 - 24.0f, 11.0f, buf);
    txt_color(0.9f, 0.9f, 0.9f, 0.7f + 0.3f * sinf(show_rot * 0.3f));
    txt_center(cx, y0 + rowh * (float)g_game.ncars + 40.0f, 14.0f,
               T(S_PRESS_ENTER));
}

void menu_render(float dt)
{
    /* background */
    if (in_pause_context()) {
        game_render();
        ui_begin();
        ui_rect(0.0f, 0.0f, ui_width(), 600.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        ui_end();
        show_rot += dt * 24.0f;   /* reused as a blink timer */
    } else if (g_state == GS_SETUP) {
        draw_showroom(g_setup.model, g_setup.color, 2.4f);
    } else {
        draw_menu_bg();
    }

    ui_begin();
    switch (g_state) {
    case GS_MAIN:      render_main(); break;
    case GS_SETUP:     render_setup(); break;
    case GS_SETTINGS:  render_settings_root(); break;
    case GS_SET_GFX:   render_gfx(); break;
    case GS_SET_SOUND: render_sound(); break;
    case GS_SET_KEYS:  render_keys(); break;
    case GS_SET_LANG:  render_lang(); break;
    case GS_ABOUT:     render_about(); break;
    case GS_PAUSE:     render_pause(); break;
    case GS_RESULTS:   render_results(); break;
    }
    ui_end();
}
