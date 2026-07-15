// main.c - Main source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

/* recreate the window/GL context and regenerate every GL resource
 * (textures, fonts, model and track display lists) */
void video_apply(void)
{
    plat_close();
    if (!plat_open(g_cfg.win_w, g_cfg.win_h, g_cfg.fullscreen, GAME_NAME)) {
        /* fall back to a safe windowed mode */
        g_cfg.win_w = 1024;
        g_cfg.win_h = 768;
        g_cfg.fullscreen = 0;
        if (!plat_open(g_cfg.win_w, g_cfg.win_h, 0, GAME_NAME)) {
            fprintf(stderr, "%s: cannot recreate window\n", GAME_NAME);
            exit(1);
        }
    }
    gfx_init();
}

int main(int argc, char **argv)
{
    double prev;

    (void)argc; (void)argv;

    cfg_load();
    i18n_set_language(g_cfg.language);

    if (!plat_open(g_cfg.win_w, g_cfg.win_h, g_cfg.fullscreen, GAME_NAME))
        return 1;
    gfx_init();
    audio_init();
    music_play(MUS_MENU);
    menu_on_enter(GS_MAIN);

    prev = plat_now();
    while (!g_want_quit) {
        double now, frame_start;
        float dt;

        input_new_frame();
        if (!plat_pump())
            break;

        now = plat_now();
        frame_start = now;
        dt = (float)(now - prev);
        prev = now;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0.0f) dt = 0.0f;

        if (g_state == GS_RACE) {
            game_update(dt);
            if (g_state == GS_RACE)
                game_render();
            else
                menu_render(dt);    /* switched to pause/results */
        } else {
            menu_update(dt);
            if (g_state == GS_RACE)
                game_render();      /* resumed from pause */
            else
                menu_render(dt);
        }

        plat_swap();

        /* cap the frame rate (~240 fps) to keep CPU usage sane when
         * the driver does not block in swap */
        {
            double ft = plat_now() - frame_start;
            int ms = (int)((1.0 / 240.0 - ft) * 1000.0);
            if (ms > 0)
                plat_sleep_ms(ms);
        }
    }

    cfg_save();
    audio_quit();
    plat_close();
    return 0;
}
