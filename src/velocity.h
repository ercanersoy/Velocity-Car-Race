// velocity.h - Main header file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#ifndef VELOCITY_H
#define VELOCITY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define GAME_NAME    "Velocity Car Race"
#define GAME_VERSION "1.0"

#ifndef VPI
#define VPI  3.14159265358979323846f
#endif
#define DEG2RAD(a) ((a) * (VPI / 180.0f))
#define RAD2DEG(a) ((a) * (180.0f / VPI))

/* ------------------------------------------------------------------ */
/* Small utilities                                                    */
/* ------------------------------------------------------------------ */

static inline float vclampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int vclampi(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float vlerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

/* xorshift32 PRNG for all procedural generation */
static inline unsigned int vrnd(unsigned int *s)
{
    unsigned int x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float vrndf(unsigned int *s) /* [0,1) */
{
    return (float)(vrnd(s) & 0xFFFFFF) / 16777216.0f;
}

/* ------------------------------------------------------------------ */
/* Key codes (platform independent)                                   */
/* ------------------------------------------------------------------ */

enum {
    K_NONE = 0,
    K_A, K_B, K_C, K_D, K_E, K_F, K_G, K_H, K_I, K_J, K_K, K_L, K_M,
    K_N, K_O, K_P, K_Q, K_R, K_S, K_T, K_U, K_V, K_W, K_X, K_Y, K_Z,
    K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9,
    K_UP, K_DOWN, K_LEFT, K_RIGHT,
    K_SPACE, K_ENTER, K_ESC, K_TAB, K_BACKSPACE,
    K_SHIFT, K_CTRL, K_ALT,
    K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8,
    K_F9, K_F10, K_F11, K_F12,
    K_COUNT
};

/* Player actions (rebindable) */
enum {
    ACT_ACCEL = 0,
    ACT_BRAKE,
    ACT_LEFT,
    ACT_RIGHT,
    ACT_HANDBRAKE,
    ACT_GEARUP,
    ACT_GEARDOWN,
    ACT_COUNT
};

/* ------------------------------------------------------------------ */
/* Languages                                                          */
/* ------------------------------------------------------------------ */

enum { LANG_EN_UK = 0, LANG_EN_US, LANG_TR, LANG_COUNT };

/* String identifiers, see i18n.c */
enum {
    S_MENU_PLAY = 0, S_MENU_SETTINGS, S_MENU_ABOUT, S_MENU_EXIT,
    S_BACK, S_APPLY, S_ON, S_OFF,
    /* race setup */
    S_RACE_TYPE, S_TYPE_CIRCUIT, S_TYPE_SPRINT, S_TYPE_DRAG,
    S_TRACK, S_CAR_MODEL, S_CAR_COLOR,
    S_PART_ENGINE, S_PART_TIRES, S_PART_BRAKES, S_LEVEL,
    S_OPPONENTS, S_LAPS,
    S_HUD_STANDINGS, S_HUD_MAP, S_HUD_SPEEDO, S_HUD_MIRROR,
    S_START_RACE, S_MODEL,
    S_STAT_TOPSPEED, S_STAT_ACCEL, S_STAT_GRIP, S_STAT_BRAKES,
    /* settings */
    S_SET_GRAPHICS, S_SET_SOUND, S_SET_KEYBOARD, S_SET_LANGUAGE,
    S_RESOLUTION, S_FULLSCREEN, S_DRAW_DIST, S_DETAIL,
    S_LOW, S_MEDIUM, S_HIGH, S_NEAR, S_FAR,
    S_VOL_MASTER, S_VOL_MUSIC, S_VOL_SFX,
    S_ACT_ACCEL, S_ACT_BRAKE, S_ACT_LEFT, S_ACT_RIGHT,
    S_ACT_HANDBRAKE,
    S_PRESS_KEY, S_RESET_DEFAULTS,
    /* pause */
    S_PAUSED, S_RESUME, S_QUIT_RACE,
    /* race hud + messages */
    S_LAP, S_FINAL_LAP, S_WRONG_WAY, S_GO, S_FINISH,
    S_POS, S_TIME, S_BEST, S_GEAR, S_HUD_HINT, S_UNIT_SPEED,
    /* results */
    S_RESULTS, S_DRIVER, S_YOU, S_PRESS_ENTER, S_BEST_LAP,
    /* colors */
    S_COL_BLACK, S_COL_WHITE, S_COL_GRAY,
    S_COL_RED, S_COL_ORANGE, S_COL_YELLOW,
    S_COL_GREEN, S_COL_BLUE, S_COL_PURPLE,
    /* about */
    S_ABOUT_TEXT,
    /* transmission */
    S_TRANSMISSION, S_TRANS_AUTO, S_TRANS_MANUAL,
    S_ACT_GEARUP, S_ACT_GEARDOWN,
    S_COUNT
};

const char *T(int id);          /* translated string for current language */
void i18n_set_language(int lang);
const char *i18n_lang_name(int lang);

/* ------------------------------------------------------------------ */
/* Configuration (persisted)                                          */
/* ------------------------------------------------------------------ */

typedef struct {
    int win_w, win_h;       /* windowed resolution           */
    int fullscreen;         /* borderless fullscreen         */
    int draw_dist;          /* 0 near / 1 medium / 2 far     */
    int detail;             /* 0 low / 1 medium / 2 high     */
    int vol_master;         /* 0..10                         */
    int vol_music;          /* 0..10                         */
    int vol_sfx;            /* 0..10                         */
    int language;           /* LANG_*                        */
    int key[ACT_COUNT];     /* K_* binding per action        */
} Config;

extern Config g_cfg;

void cfg_defaults(void);
void cfg_load(void);
void cfg_save(void);

/* ------------------------------------------------------------------ */
/* Race setup (chosen in the Play menu)                               */
/* ------------------------------------------------------------------ */

enum { RT_CIRCUIT = 0, RT_SPRINT, RT_DRAG, RT_COUNT };

#define TRACKS_PER_TYPE 5
#define CAR_MODELS      3
#define CAR_COLORS      33   /* black, white, gray + 6 hues x 5 tones */
#define PART_LEVELS     3
#define MAX_CARS        8
#define NUM_GEARS       6

typedef struct {
    int type;               /* RT_*                    */
    int track;              /* 0..TRACKS_PER_TYPE-1    */
    int model;              /* 0..CAR_MODELS-1         */
    int color;              /* 0..CAR_COLORS-1         */
    int part_engine;        /* 0..PART_LEVELS-1        */
    int part_tires;
    int part_brakes;
    int transmission;       /* 0 automatic, 1 manual   */
    int opponents;          /* 0..MAX_CARS-1           */
    int laps;               /* circuit only, 1..9      */
    int hud_standings;      /* HUD toggles             */
    int hud_map;
    int hud_speedo;
    int hud_mirror;
} RaceSetup;

extern RaceSetup g_setup;

void car_color_rgb(int idx, float *r, float *g, float *b);
void car_color_name(int idx, char *buf, int bufsize);

/* Effective car statistics (base model + parts) */
typedef struct {
    float topspeed;         /* m/s          */
    float accel;            /* m/s^2        */
    float grip;             /* arbitrary    */
    float brake;            /* m/s^2        */
} CarStats;

CarStats car_stats(int model, int eng, int tir, int brk);
/* normalized 0..1 bars for the setup screen */
void car_stat_bars(int model, int eng, int tir, int brk,
                   float *spd, float *acc, float *grp, float *bra);

/* ------------------------------------------------------------------ */
/* Track                                                              */
/* ------------------------------------------------------------------ */

typedef struct { float x, z; } P2;

typedef struct {
    const char *name;
    const P2   *pts;
    int         npts;
    float       width;      /* full road width in meters */
    int         palette;    /* scenery/sky style 0..4    */
    unsigned    seed;
} TrackDef;

const TrackDef *track_def(int type, int idx);

#define MAX_SAMP 4096

typedef struct {
    float x, y, z;          /* center position           */
    float fx, fz;           /* forward (unit, XZ)        */
    float rx, rz;           /* right (unit, XZ)          */
    float k;                /* curvature (1/m, signed)   */
    float d;                /* distance from start       */
    float aiv;              /* AI target speed (m/s)     */
} Samp;

typedef struct { float x, y, z, s, rot; int kind; } SceneObj;
#define MAX_SCENE 900

typedef struct {
    Samp     s[MAX_SAMP];
    int      n;
    int      closed;        /* circuit? */
    int      type;          /* RT_*     */
    float    len;
    float    width;         /* full width */
    int      palette;
    SceneObj obj[MAX_SCENE];
    int      nobj;
    float    minx, minz, maxx, maxz;   /* for the minimap */
    /* palette colors, filled by track_build */
    float sky_top[3], sky_bot[3], fog[3], ground[3], sun_dir[3], mount[3];
} Track;

extern Track g_trk;

void track_build(int type, int idx);   /* geometry + scenery data     */
void track_build_gl(void);             /* (re)build GL display lists  */
void track_draw(void);                 /* world (road+scenery+ground) */
void track_draw_sky(float camx, float camy, float camz);
int  track_sample_at(float d);         /* sample index at distance d  */
int  track_nearest(float x, float z, int hint);
float track_start_d(void);             /* start line position         */
float track_finish_d(void);            /* finish line position        */

/* ------------------------------------------------------------------ */
/* Cars / game                                                        */
/* ------------------------------------------------------------------ */

typedef struct {
    /* dynamic state */
    float x, z;             /* position on XZ plane      */
    float y;                /* visual height             */
    float heading;          /* radians, 0 = +Z           */
    float vx, vz;           /* velocity                  */
    float steer;            /* smoothed steer -1..1      */
    float wheel_roll;       /* wheel spin angle          */
    /* configuration */
    int model, color;
    CarStats st;
    /* track tracking */
    int   seg;
    float trackd;           /* distance along track      */
    int   lap;
    float progress;         /* lap*len+trackd, ranking   */
    /* timing */
    float lap_start;
    float best_lap;
    int   finished;
    float fin_time;
    int   place;
    /* gearbox */
    int   gear;             /* 1..NUM_GEARS              */
    int   autobox;          /* automatic transmission?   */
    float rpm;              /* 0..~1.05 for sound/HUD    */
    /* status */
    float slip;             /* lateral slip amount       */
    float offroad;
    float col_cool;
    float wrong_way;
    /* AI */
    int   is_player;
    float ai_skill;
    float ai_lane;
} Car;

enum {
    RACE_COUNTDOWN = 0,
    RACE_RUNNING,
    RACE_FINISHED           /* player crossed the line */
};

typedef struct {
    Car   car[MAX_CARS];
    int   ncars;
    int   phase;            /* RACE_* */
    float time;             /* seconds since GO */
    float countdown;        /* seconds until GO */
    int   laps_total;
    float msg_timer;
    int   msg_id;
    float finish_timer;
    int   active;           /* race exists (also while paused) */
    float hint_timer;
} Game;

extern Game g_game;

void game_start(void);
void game_update(float dt);
void game_render(void);                 /* full frame incl. HUD */
void game_end(void);                    /* discard race         */
int  game_player_index(void);

/* ------------------------------------------------------------------ */
/* Renderer                                                           */
/* ------------------------------------------------------------------ */

enum { TEX_ROAD = 0, TEX_GRASS, TEX_WALL, TEX_CLOUD,
       TEX_TREE_PINE, TEX_TREE_LEAF, TEX_FONT, TEX_COUNT };

void gfx_init(void);        /* build textures, fonts, car lists (call
                               after every GL context (re)creation)   */
void tex_bind(int t);
void tex_off(void);
void gfx_light_setup(float dx, float dy, float dz,
                     float r, float g, float b, float ambient);
void car_build_lists(void);

void gfx_perspective(float fovy_deg, float aspect, float znear, float zfar);
float gfx_fog_end(void);
float gfx_fbm(float x, float y, int oct, unsigned seed); /* value noise */

/* car drawing: pass body color; steer/roll animate wheels */
void car_draw(int model, float r, float g, float b,
              float steer, float wheel_roll, int braking);

/* 2D UI space: height fixed 600 units, y grows downward */
float ui_width(void);       /* 600 * aspect */
void ui_begin(void);
void ui_end(void);
void ui_rect(float x, float y, float w, float h,
             float r, float g, float b, float a);

/* text (uppercase bitmap font, UTF-8 with Turkish support) */
void  txt_draw(float x, float y, float h, const char *s);
float txt_width(float h, const char *s);
void  txt_center(float cx, float y, float h, const char *s);
void  txt_color(float r, float g, float b, float a);

void fmt_time(char *buf, int bufsize, float seconds); /* M:SS.mmm */

/* ------------------------------------------------------------------ */
/* HUD                                                                */
/* ------------------------------------------------------------------ */

void hud_draw(void);        /* called by game_render */

/* ------------------------------------------------------------------ */
/* Menus / application state                                          */
/* ------------------------------------------------------------------ */

enum {
    GS_MAIN = 0,
    GS_SETUP,
    GS_SETTINGS,            /* settings root         */
    GS_SET_GFX,
    GS_SET_SOUND,
    GS_SET_KEYS,
    GS_SET_LANG,
    GS_ABOUT,
    GS_RACE,
    GS_PAUSE,
    GS_RESULTS
};

extern int g_state;
extern int g_settings_from_pause;  /* settings opened from pause menu */
extern int g_want_quit;

void menu_update(float dt);
void menu_render(float dt);
void menu_on_enter(int state);

/* main.c services */
void video_apply(void);     /* recreate window + regenerate graphics */

/* ------------------------------------------------------------------ */
/* Platform layer                                                     */
/* ------------------------------------------------------------------ */

int    plat_open(int w, int h, int fullscreen, const char *title);
void   plat_close(void);
int    plat_pump(void);     /* process events; 0 = quit requested */
void   plat_swap(void);
double plat_now(void);
void   plat_sleep_ms(int ms);
int    plat_w(void);
int    plat_h(void);
const char *plat_exe_dir(void); /* directory containing the executable */

extern unsigned char g_key_down[K_COUNT];
extern unsigned char g_key_press[K_COUNT];
extern int g_last_key;      /* last key pressed this frame (rebinding) */

void input_new_frame(void);
int  act_down(int action);
int  act_press(int action);
const char *key_name(int k);

/* ------------------------------------------------------------------ */
/* Audio                                                              */
/* ------------------------------------------------------------------ */

enum { MUS_NONE = -1, MUS_MENU = 0, MUS_RACE_A, MUS_RACE_B, MUS_COUNT };

int  audio_init(void);
void audio_quit(void);
void music_play(int song);

void aud_engine(float rpm01, float throttle01, int on);
void aud_skid(float amount01);
void aud_wind(float amount01);
void sfx_beep(float freq, float dur, float vol);
void sfx_click(void);
void sfx_crash(float strength01);

/* mixer entry point used by the platform audio backends */
void synth_mix(short *out, int frames); /* interleaved stereo 44100 Hz */

#define AUDIO_RATE 44100

#endif /* VELOCITY_H */
