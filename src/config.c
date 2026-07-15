// config.c - Settings source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

Config    g_cfg;
RaceSetup g_setup;

#define CFG_FILE "velocity-car-race.cfg"

/* full path of the config file, next to the executable */
static void cfg_path(char *buf, size_t size)
{
    snprintf(buf, size, "%s/" CFG_FILE, plat_exe_dir());
}

void cfg_defaults(void)
{
    g_cfg.win_w      = 1024;
    g_cfg.win_h      = 768;
    g_cfg.fullscreen = 0;
    g_cfg.draw_dist  = 1;
    g_cfg.detail     = 1;
    g_cfg.vol_master = 8;
    g_cfg.vol_music  = 7;
    g_cfg.vol_sfx    = 8;
    g_cfg.language   = LANG_EN_US;
    g_cfg.key[ACT_ACCEL]     = K_UP;
    g_cfg.key[ACT_BRAKE]     = K_DOWN;
    g_cfg.key[ACT_LEFT]      = K_LEFT;
    g_cfg.key[ACT_RIGHT]     = K_RIGHT;
    g_cfg.key[ACT_HANDBRAKE] = K_SPACE;
    g_cfg.key[ACT_GEARUP]    = K_A;
    g_cfg.key[ACT_GEARDOWN]  = K_Z;

    g_setup.type          = RT_CIRCUIT;
    g_setup.track         = 0;
    g_setup.model         = 2;
    g_setup.color         = 6; /* red, middle tone */
    g_setup.part_engine   = 0;
    g_setup.part_tires    = 0;
    g_setup.part_brakes   = 0;
    g_setup.transmission  = 0;   /* automatic */
    g_setup.opponents     = 3;
    g_setup.laps          = 3;
    g_setup.hud_standings = 1;
    g_setup.hud_map       = 1;
    g_setup.hud_speedo    = 1;
    g_setup.hud_mirror    = 1;
}

void cfg_load(void)
{
    char path[1152];
    char line[256] = { 0 };
    char key[64] = { 0 };
    int val;
    FILE *f;

    cfg_defaults();
    cfg_path(path, sizeof(path));
    f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, (int)sizeof(line), f)) {
        if (sscanf(line, "%63[a-z_]=%d", key, &val) != 2)
            continue;
        if      (!strcmp(key, "win_w"))      g_cfg.win_w      = vclampi(val, 320, 7680);
        else if (!strcmp(key, "win_h"))      g_cfg.win_h      = vclampi(val, 240, 4320);
        else if (!strcmp(key, "fullscreen")) g_cfg.fullscreen = val ? 1 : 0;
        else if (!strcmp(key, "draw_dist"))  g_cfg.draw_dist  = vclampi(val, 0, 2);
        else if (!strcmp(key, "detail"))     g_cfg.detail     = vclampi(val, 0, 2);
        else if (!strcmp(key, "vol_master")) g_cfg.vol_master = vclampi(val, 0, 10);
        else if (!strcmp(key, "vol_music"))  g_cfg.vol_music  = vclampi(val, 0, 10);
        else if (!strcmp(key, "vol_sfx"))    g_cfg.vol_sfx    = vclampi(val, 0, 10);
        else if (!strcmp(key, "language"))   g_cfg.language   = vclampi(val, 0, LANG_COUNT - 1);
        else if (!strcmp(key, "key_accel"))     g_cfg.key[ACT_ACCEL]     = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_brake"))     g_cfg.key[ACT_BRAKE]     = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_left"))      g_cfg.key[ACT_LEFT]      = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_right"))     g_cfg.key[ACT_RIGHT]     = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_handbrake")) g_cfg.key[ACT_HANDBRAKE] = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_gearup"))    g_cfg.key[ACT_GEARUP]    = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "key_geardown"))  g_cfg.key[ACT_GEARDOWN]  = vclampi(val, 1, K_COUNT - 1);
        else if (!strcmp(key, "setup_trans"))   g_setup.transmission = val ? 1 : 0;
        else if (!strcmp(key, "setup_type"))    g_setup.type      = vclampi(val, 0, RT_COUNT - 1);
        else if (!strcmp(key, "setup_track"))   g_setup.track     = vclampi(val, 0, TRACKS_PER_TYPE - 1);
        else if (!strcmp(key, "setup_model"))   g_setup.model     = vclampi(val, 0, CAR_MODELS - 1);
        else if (!strcmp(key, "setup_color"))   g_setup.color     = vclampi(val, 0, CAR_COLORS - 1);
        else if (!strcmp(key, "setup_engine"))  g_setup.part_engine = vclampi(val, 0, PART_LEVELS - 1);
        else if (!strcmp(key, "setup_tires"))   g_setup.part_tires  = vclampi(val, 0, PART_LEVELS - 1);
        else if (!strcmp(key, "setup_brakes"))  g_setup.part_brakes = vclampi(val, 0, PART_LEVELS - 1);
        else if (!strcmp(key, "setup_opp"))     g_setup.opponents = vclampi(val, 0, MAX_CARS - 1);
        else if (!strcmp(key, "setup_laps"))    g_setup.laps      = vclampi(val, 1, 9);
        else if (!strcmp(key, "hud_standings")) g_setup.hud_standings = val ? 1 : 0;
        else if (!strcmp(key, "hud_map"))       g_setup.hud_map       = val ? 1 : 0;
        else if (!strcmp(key, "hud_speedo"))    g_setup.hud_speedo    = val ? 1 : 0;
        else if (!strcmp(key, "hud_mirror"))    g_setup.hud_mirror    = val ? 1 : 0;
    }
    fclose(f);
}

void cfg_save(void)
{
    char path[1152];
    FILE *f;

    cfg_path(path, sizeof(path));
    f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "win_w=%d\n",      g_cfg.win_w);
    fprintf(f, "win_h=%d\n",      g_cfg.win_h);
    fprintf(f, "fullscreen=%d\n", g_cfg.fullscreen);
    fprintf(f, "draw_dist=%d\n",  g_cfg.draw_dist);
    fprintf(f, "detail=%d\n",     g_cfg.detail);
    fprintf(f, "vol_master=%d\n", g_cfg.vol_master);
    fprintf(f, "vol_music=%d\n",  g_cfg.vol_music);
    fprintf(f, "vol_sfx=%d\n",    g_cfg.vol_sfx);
    fprintf(f, "language=%d\n",   g_cfg.language);
    fprintf(f, "key_accel=%d\n",     g_cfg.key[ACT_ACCEL]);
    fprintf(f, "key_brake=%d\n",     g_cfg.key[ACT_BRAKE]);
    fprintf(f, "key_left=%d\n",      g_cfg.key[ACT_LEFT]);
    fprintf(f, "key_right=%d\n",     g_cfg.key[ACT_RIGHT]);
    fprintf(f, "key_handbrake=%d\n", g_cfg.key[ACT_HANDBRAKE]);
    fprintf(f, "key_gearup=%d\n",    g_cfg.key[ACT_GEARUP]);
    fprintf(f, "key_geardown=%d\n",  g_cfg.key[ACT_GEARDOWN]);
    fprintf(f, "setup_trans=%d\n",   g_setup.transmission);
    fprintf(f, "setup_type=%d\n",   g_setup.type);
    fprintf(f, "setup_track=%d\n",  g_setup.track);
    fprintf(f, "setup_model=%d\n",  g_setup.model);
    fprintf(f, "setup_color=%d\n",  g_setup.color);
    fprintf(f, "setup_engine=%d\n", g_setup.part_engine);
    fprintf(f, "setup_tires=%d\n",  g_setup.part_tires);
    fprintf(f, "setup_brakes=%d\n", g_setup.part_brakes);
    fprintf(f, "setup_opp=%d\n",    g_setup.opponents);
    fprintf(f, "setup_laps=%d\n",   g_setup.laps);
    fprintf(f, "hud_standings=%d\n", g_setup.hud_standings);
    fprintf(f, "hud_map=%d\n",       g_setup.hud_map);
    fprintf(f, "hud_speedo=%d\n",    g_setup.hud_speedo);
    fprintf(f, "hud_mirror=%d\n",    g_setup.hud_mirror);
    fclose(f);
}
