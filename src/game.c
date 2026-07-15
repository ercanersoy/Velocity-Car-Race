// game.c - Game simulation source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

void track_light(float *r, float *g, float *b, float *amb); /* track.c */

Game g_game;

#define PHYS_STEP (1.0f / 120.0f)

/* 6-speed gearbox: per-gear top speed fraction and torque multiplier.
 * The ratios sit inside the speed band air drag actually allows, so
 * the automatic really uses all six gears */
static const float gear_top[NUM_GEARS]  = { 0.16f, 0.27f, 0.40f, 0.55f,
                                            0.72f, 1.00f };
static const float gear_pull[NUM_GEARS] = { 2.50f, 2.05f, 1.70f, 1.42f,
                                            1.20f, 1.00f };

static float cam_x, cam_y, cam_z;
static float cam_yaw;
static float phys_acc;

/* ------------------------------------------------------------------ */
/* helpers                                                            */
/* ------------------------------------------------------------------ */

static float ang_wrap(float a)
{
    while (a > VPI)  a -= 2.0f * VPI;
    while (a < -VPI) a += 2.0f * VPI;
    return a;
}

static int seg_wrap(int i)
{
    int n = g_trk.n;
    if (g_trk.closed)
        return (i % n + n) % n;
    return vclampi(i, 0, n - 1);
}

int game_player_index(void)
{
    int i;
    for (i = 0; i < g_game.ncars; i++)
        if (g_game.car[i].is_player)
            return i;
    return 0;
}

static int has_walls(void)
{
    return g_trk.type == RT_DRAG || g_trk.palette == 3;
}

static float total_race_dist(void)
{
    if (g_trk.type == RT_CIRCUIT)
        return (float)g_game.laps_total * g_trk.len;
    return track_finish_d();
}

/* ------------------------------------------------------------------ */
/* race setup                                                         */
/* ------------------------------------------------------------------ */

static void place_car_at(Car *c, float d, float lat)
{
    int i = track_sample_at(d);
    const Samp *sp = &g_trk.s[i];
    c->x = sp->x + sp->rx * lat;
    c->z = sp->z + sp->rz * lat;
    c->y = sp->y;
    c->heading = atan2f(sp->fx, sp->fz);
    c->vx = c->vz = 0.0f;
    c->seg = i;
    c->trackd = sp->d;
    c->lap = 0;
    c->progress = 0.0f;
}

void game_start(void)
{
    unsigned rs;
    int i, n;

    track_build(g_setup.type, g_setup.track);
    track_build_gl();

    memset(&g_game, 0, sizeof(g_game));
    n = vclampi(g_setup.opponents, 0, MAX_CARS - 1) + 1;
    g_game.ncars = n;
    g_game.laps_total = (g_setup.type == RT_CIRCUIT) ?
                        vclampi(g_setup.laps, 1, 9) : 1;
    g_game.phase = RACE_COUNTDOWN;
    g_game.countdown = 3.99f;
    g_game.active = 1;
    g_game.hint_timer = 6.0f;

    rs = track_def(g_setup.type, g_setup.track)->seed * 7u + 13u;

    for (i = 0; i < n; i++) {
        Car *c = &g_game.car[i];
        memset(c, 0, sizeof(*c));
        c->is_player = (i == n - 1);   /* player starts at the back */
        if (c->is_player) {
            c->model = g_setup.model;
            c->color = g_setup.color;
            c->st = car_stats(g_setup.model, g_setup.part_engine,
                              g_setup.part_tires, g_setup.part_brakes);
            c->ai_skill = 1.0f;
        } else {
            c->model = (int)(vrnd(&rs) % CAR_MODELS);
            c->color = (int)(vrnd(&rs) % CAR_COLORS);
            c->st = car_stats(c->model, (int)(vrnd(&rs) % PART_LEVELS),
                              (int)(vrnd(&rs) % PART_LEVELS),
                              (int)(vrnd(&rs) % PART_LEVELS));
            c->ai_skill = 0.90f + vrndf(&rs) * 0.12f;
            c->ai_lane = (vrndf(&rs) - 0.5f) * g_trk.width * 0.30f;
        }
        c->best_lap = -1.0f;
        c->lap_start = 0.0f;
        c->gear = 1;
        c->autobox = c->is_player ? (g_setup.transmission == 0) : 1;
        /* valid standings before the first update_places() call: the
         * first frame is rendered before the first game_update() */
        c->place = i + 1;

        if (g_setup.type == RT_DRAG) {
            float lanew = g_trk.width / (float)n;
            float lat = -g_trk.width * 0.5f + lanew * ((float)i + 0.5f);
            place_car_at(c, track_start_d() - 5.0f, lat);
            c->ai_lane = lat;   /* the AI holds its own lane */
        } else if (g_setup.type == RT_CIRCUIT) {
            int row = i / 2;
            float lat = (i % 2 == 0) ? -g_trk.width * 0.22f
                                     :  g_trk.width * 0.22f;
            place_car_at(c, g_trk.len - 10.0f - (float)row * 9.0f, lat);
        } else { /* sprint: grid behind the start line on the lead-in */
            int row = i / 2;
            float lat = (i % 2 == 0) ? -g_trk.width * 0.22f
                                     :  g_trk.width * 0.22f;
            place_car_at(c, track_start_d() - 10.0f - (float)row * 9.0f, lat);
        }
        c->progress = 0.0f;
    }

    /* start camera behind the player */
    {
        Car *p = &g_game.car[game_player_index()];
        cam_yaw = p->heading;
        cam_x = p->x - sinf(p->heading) * 9.0f;
        cam_z = p->z - cosf(p->heading) * 9.0f;
        cam_y = p->y + 3.2f;
    }
    phys_acc = 0.0f;

    music_play((g_setup.track % 2 == 0) ? MUS_RACE_A : MUS_RACE_B);
}

void game_end(void)
{
    g_game.active = 0;
    aud_engine(0.0f, 0.0f, 0);
    aud_skid(0.0f);
    aud_wind(0.0f);
    music_play(MUS_MENU);
}

/* ------------------------------------------------------------------ */
/* car physics                                                        */
/* ------------------------------------------------------------------ */

static void update_car(Car *c, float throttle, float brake, float steer_in,
                       int handbrake, float dt)
{
    float fx = sinf(c->heading), fz = cosf(c->heading);
    float rx = fz, rz = -fx;
    float vfwd = c->vx * fx + c->vz * fz;
    float vlat = c->vx * rx + c->vz * rz;
    float speed = fabsf(vfwd);
    float grip_eff = c->st.grip;
    const Samp *sp;

    /* steering */
    {
        float ds = steer_in - c->steer;
        float mx = dt * 4.0f;
        c->steer += vclampf(ds, -mx, mx);
    }
    {
        float agility = 2.0f * vclampf(vfwd / 7.0f, -1.0f, 1.0f);
        agility *= 1.0f - 0.55f * vclampf(speed / c->st.topspeed, 0.0f, 1.0f);
        if (handbrake)
            agility *= 1.45f;
        /* positive steer = screen right; with the camera looking along
         * +heading, screen right is -X, i.e. decreasing heading */
        c->heading -= c->steer * agility * dt;
    }
    fx = sinf(c->heading); fz = cosf(c->heading);
    rx = fz; rz = -fx;

    /* gearbox + forward force */
    if (c->autobox) {
        int ng = 1;
        while (ng < NUM_GEARS &&
               vfwd > c->st.topspeed * gear_top[ng - 1] * 0.92f)
            ng++;
        c->gear = ng;
    }
    c->gear = vclampi(c->gear, 1, NUM_GEARS);
    {
        float vg = c->st.topspeed * gear_top[c->gear - 1];
        if (throttle > 0.0f) {
            if (vfwd < vg) {
                /* torque tapers gently inside a gear; past the top
                 * gear's band the rev limiter takes over and the real
                 * ceiling comes from air drag */
                float f = 1.0f - 0.55f * vclampf(vfwd, 0.0f, vg) / vg;
                float a = c->st.accel * gear_pull[c->gear - 1] * f * throttle;
                if (a > 15.0f)
                    a = 15.0f;          /* traction limit */
                vfwd += a * dt;
            } else {
                vfwd -= 1.6f * dt;      /* rev limiter / engine braking */
            }
        }
        c->rpm = vclampf(vfwd / vg, 0.0f, 1.08f);
    }
    if (brake > 0.0f) {
        if (vfwd > 0.5f)
            vfwd -= c->st.brake * brake * dt;
        else
            vfwd -= c->st.accel * 0.45f * brake * dt;   /* reverse */
        if (vfwd < -c->st.topspeed * 0.2f)
            vfwd = -c->st.topspeed * 0.2f;
    }
    if (handbrake && vfwd > 0.0f)
        vfwd -= 6.5f * dt;

    /* rolling resistance + air drag (tuned so a stock car tops out
     * around 72% of its rated speed, high enough to need 6th gear) */
    vfwd -= vfwd * (0.035f + 0.0012f * fabsf(vfwd)) * dt;

    /* lateral grip */
    if (handbrake)
        grip_eff *= 0.30f;
    if (c->offroad > 0.5f)
        grip_eff *= 0.50f;
    vlat *= expf(-grip_eff * dt);
    c->slip = fabsf(vlat);

    /* off-road drag */
    if (c->offroad > 0.5f && vfwd > 8.0f)
        vfwd -= vfwd * 0.55f * dt;

    c->vx = fx * vfwd + rx * vlat;
    c->vz = fz * vfwd + rz * vlat;
    c->x += c->vx * dt;
    c->z += c->vz * dt;
    c->wheel_roll += vfwd * dt / 0.33f;
    if (c->wheel_roll > 1000.0f) c->wheel_roll -= 1000.0f;

    /* track tracking */
    c->seg = track_nearest(c->x, c->z, c->seg);
    sp = &g_trk.s[c->seg];
    {
        float dx = c->x - sp->x, dz = c->z - sp->z;
        float lat = dx * sp->rx + dz * sp->rz;
        float along = dx * sp->fx + dz * sp->fz;
        float newd = sp->d + along;
        float hw = g_trk.width * 0.5f;
        float lim = hw + (has_walls() ? 0.9f : 9.0f);
        float prev = c->trackd;
        float delta;

        c->offroad = (fabsf(lat) > hw + 0.3f) ? 1.0f : 0.0f;

        /* height: blend between the neighbouring samples; snapping to
         * the nearest one makes cars tremble on hilly tracks */
        {
            const Samp *sq =
                &g_trk.s[seg_wrap(c->seg + (along >= 0.0f ? 1 : -1))];
            float sdx = sq->x - sp->x, sdz = sq->z - sp->z;
            float sl2 = sdx * sdx + sdz * sdz;
            float t = (sl2 > 1e-6f)
                ? vclampf(fabsf(along) / sqrtf(sl2), 0.0f, 1.0f) : 0.0f;
            c->y = vlerpf(sp->y, sq->y, t);
        }

        /* boundary */
        if (fabsf(lat) > lim) {
            float sgn = (lat > 0.0f) ? 1.0f : -1.0f;
            float vn = c->vx * sp->rx * sgn + c->vz * sp->rz * sgn;
            c->x -= sp->rx * sgn * (fabsf(lat) - lim);
            c->z -= sp->rz * sgn * (fabsf(lat) - lim);
            if (vn > 0.0f) {
                c->vx -= sp->rx * sgn * vn * 1.5f;
                c->vz -= sp->rz * sgn * vn * 1.5f;
            }
            if (c->col_cool <= 0.0f && vn > 3.0f) {
                if (c->is_player)
                    sfx_crash(vclampf(vn / 18.0f, 0.0f, 1.0f));
                c->col_cool = 0.5f;
            }
        }
        if (c->col_cool > 0.0f)
            c->col_cool -= dt;

        /* lap / progress */
        c->trackd = newd;
        delta = newd - prev;
        if (g_trk.closed) {
            if (delta < -g_trk.len * 0.5f) {        /* crossed the line */
                c->lap++;
                if (c->lap > 1 && c->is_player) {
                    float lt = g_game.time - c->lap_start;
                    if (c->best_lap < 0.0f || lt < c->best_lap)
                        c->best_lap = lt;
                }
                if (!c->is_player && c->lap > 1) {
                    float lt = g_game.time - c->lap_start;
                    if (c->best_lap < 0.0f || lt < c->best_lap)
                        c->best_lap = lt;
                }
                c->lap_start = g_game.time;
                if (c->is_player && c->lap == g_game.laps_total &&
                    !c->finished) {
                    g_game.msg_id = S_FINAL_LAP;
                    g_game.msg_timer = 2.5f;
                }
            } else if (delta > g_trk.len * 0.5f) {  /* reversed over it */
                c->lap--;
            }
            c->progress = (float)c->lap * g_trk.len + c->trackd;
        } else {
            c->progress = c->trackd;
        }

        /* wrong way */
        {
            float vtrk = c->vx * sp->fx + c->vz * sp->fz;
            if (vtrk < -3.0f)
                c->wrong_way += dt;
            else
                c->wrong_way = 0.0f;
        }

        /* finish */
        if (!c->finished) {
            int done = 0;
            if (g_trk.closed) {
                if (c->lap > g_game.laps_total)
                    done = 1;
            } else if (c->trackd >= track_finish_d()) {
                done = 1;
            }
            if (done) {
                c->finished = 1;
                c->fin_time = g_game.time;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* AI driver                                                          */
/* ------------------------------------------------------------------ */

static void drive_ai(Car *c, float *throttle, float *brake, float *steer,
                     int *handbrake)
{
    float fx = sinf(c->heading), fz = cosf(c->heading);
    float vfwd = c->vx * fx + c->vz * fz;
    float hw = g_trk.width * 0.5f;
    float look = vclampf(6.0f + vfwd * 0.55f, 9.0f, 55.0f);
    int ti = track_sample_at(c->trackd + look);
    const Samp *tp = &g_trk.s[ti];
    float lane, tx, tz, want, diff, vdes, dv;
    int j;

    *handbrake = 0;

    /* racing line: hug the inside of the corner ahead (k > 0 turns
     * screen right and the inside is -right); relax back to the
     * driver's preferred lane on straights */
    if (g_trk.type == RT_DRAG) {
        lane = c->ai_lane;      /* stay in the assigned lane */
    } else {
        float inside = vclampf(-tp->k * 220.0f, -1.0f, 1.0f);
        lane = inside * (hw - 2.4f) * c->ai_skill +
               c->ai_lane * (1.0f - fabsf(inside));
    }
    tx = tp->x + tp->rx * lane;
    tz = tp->z + tp->rz * lane;
    want = atan2f(tx - c->x, tz - c->z);
    diff = ang_wrap(want - c->heading);
    /* positive steer decreases heading (screen right) */
    *steer = vclampf(-diff * 2.6f, -1.0f, 1.0f);

    /* target speed: brake as late as the car's own brakes allow.  For
     * every sample of the window ahead, the speed we may carry *now*
     * is limited by that sample's corner speed plus what braking can
     * shed over the distance to it */
    if (g_trk.type == RT_DRAG) {
        vdes = c->st.topspeed;
    } else {
        float bdec = c->st.brake * (0.50f + 0.38f * c->ai_skill);
        float bdist = vfwd * vfwd / (2.0f * bdec) + 16.0f;
        int win = (int)(bdist / 4.0f) + 1;
        vdes = c->st.topspeed;
        for (j = 0; j <= win; j++) {
            float dj = (float)j * 4.0f;
            const Samp *sj = &g_trk.s[track_sample_at(c->trackd + dj)];
            float vcorner = sj->aiv * c->ai_skill;
            float vlim = sqrtf(vcorner * vcorner + 2.0f * bdec * dj);
            if (vlim < vdes)
                vdes = vlim;
        }
    }

    /* traffic: swerve around the car ahead, match its pace only while
     * boxed in close behind */
    for (j = 0; j < g_game.ncars; j++) {
        const Car *o = &g_game.car[j];
        float dx, dz, ahead, side, reach;
        if (o == c || g_trk.type == RT_DRAG)
            continue;
        dx = o->x - c->x; dz = o->z - c->z;
        ahead = dx * fx + dz * fz;
        side = dx * fz - dz * fx;
        reach = 11.0f + vfwd * 0.35f;
        if (ahead > 0.0f && ahead < reach && fabsf(side) < 3.0f) {
            float urgency = 1.0f - ahead / reach;
            /* side > 0 is +X-ish = screen left: dodge to the right */
            *steer += (side > 0.0f ? 0.55f : -0.55f) * urgency;
            if (ahead < 7.5f) {
                float ov = o->vx * fx + o->vz * fz;
                if (ov < vfwd && vdes > ov + 1.5f)
                    vdes = ov + 1.5f;
            }
        }
    }

    /* proportional pedals: full throttle when well below the target,
     * feathered near it, brake force scaled by the overshoot */
    dv = vdes - vfwd;
    *throttle = vclampf(dv * 0.55f, 0.0f, 1.0f);
    *brake = (dv < -1.0f) ? vclampf(-dv * 0.30f, 0.0f, 1.0f) : 0.0f;
    *steer = vclampf(*steer, -1.0f, 1.0f);

    /* after the finish line: roll out and stop */
    if (c->finished) {
        *throttle = 0.0f;
        *brake = 0.6f;
    }
}

/* ------------------------------------------------------------------ */
/* car vs car collisions                                              */
/* ------------------------------------------------------------------ */

static void collide_cars(void)
{
    int i, j;
    for (i = 0; i < g_game.ncars; i++) {
        for (j = i + 1; j < g_game.ncars; j++) {
            Car *a = &g_game.car[i], *b = &g_game.car[j];
            float dx = b->x - a->x, dz = b->z - a->z;
            float dd = dx * dx + dz * dz;
            const float R = 2.45f;
            if (dd < R * R && dd > 1e-6f) {
                float d = sqrtf(dd);
                float nx = dx / d, nz = dz / d;
                float pen = (R - d) * 0.5f;
                float rvx = b->vx - a->vx, rvz = b->vz - a->vz;
                float rel = rvx * nx + rvz * nz;
                a->x -= nx * pen; a->z -= nz * pen;
                b->x += nx * pen; b->z += nz * pen;
                if (rel < 0.0f) {
                    float imp = -rel * 0.65f;
                    a->vx -= nx * imp; a->vz -= nz * imp;
                    b->vx += nx * imp; b->vz += nz * imp;
                    if ((a->is_player || b->is_player) && rel < -4.0f) {
                        Car *p = a->is_player ? a : b;
                        if (p->col_cool <= 0.0f) {
                            sfx_crash(vclampf(-rel / 15.0f, 0.0f, 1.0f));
                            p->col_cool = 0.5f;
                        }
                    }
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* standings                                                          */
/* ------------------------------------------------------------------ */

static void update_places(void)
{
    int order[MAX_CARS];
    int i, j, n = g_game.ncars;

    for (i = 0; i < n; i++)
        order[i] = i;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            Car *a = &g_game.car[order[j]];
            Car *b = &g_game.car[order[j + 1]];
            int swap = 0;
            if (a->finished && b->finished)
                swap = b->fin_time < a->fin_time;
            else if (a->finished != b->finished)
                swap = b->finished;
            else
                swap = b->progress > a->progress;
            if (swap) {
                int t = order[j];
                order[j] = order[j + 1];
                order[j + 1] = t;
            }
        }
    }
    for (i = 0; i < n; i++)
        g_game.car[order[i]].place = i + 1;
}

/* ------------------------------------------------------------------ */
/* per-frame update                                                   */
/* ------------------------------------------------------------------ */

static void physics_step(float dt)
{
    int i;
    int locked = (g_game.phase == RACE_COUNTDOWN);

    for (i = 0; i < g_game.ncars; i++) {
        Car *c = &g_game.car[i];
        float th = 0.0f, br = 0.0f, st = 0.0f;
        int hb = 0;

        if (c->is_player && !c->finished) {
            th = act_down(ACT_ACCEL) ? 1.0f : 0.0f;
            br = act_down(ACT_BRAKE) ? 1.0f : 0.0f;
            st = (act_down(ACT_RIGHT) ? 1.0f : 0.0f) -
                 (act_down(ACT_LEFT) ? 1.0f : 0.0f);
            hb = act_down(ACT_HANDBRAKE);
        } else if (!c->is_player) {
            drive_ai(c, &th, &br, &st, &hb);
        } else {
            /* player after finish: coast to a stop */
            br = 0.35f;
            st = 0.0f;
        }
        if (locked) {
            /* grid is frozen until GO */
            c->vx = c->vz = 0.0f;
            c->steer = 0.0f;
            continue;
        }
        update_car(c, th, br, st, hb, dt);
    }
    collide_cars();
}

void game_update(float dt)
{
    Car *p;
    int i;

    if (!g_game.active)
        return;
    p = &g_game.car[game_player_index()];

    /* HUD toggles */
    if (g_key_press[K_F1]) g_setup.hud_standings ^= 1;
    if (g_key_press[K_F2]) g_setup.hud_map ^= 1;
    if (g_key_press[K_F3]) g_setup.hud_speedo ^= 1;
    if (g_key_press[K_F4]) g_setup.hud_mirror ^= 1;

    /* manual gearbox */
    if (!p->autobox && !p->finished) {
        if (act_press(ACT_GEARUP) && p->gear < NUM_GEARS) {
            p->gear++;
            sfx_click();
        }
        if (act_press(ACT_GEARDOWN) && p->gear > 1) {
            p->gear--;
            sfx_click();
        }
    }

    /* countdown */
    if (g_game.phase == RACE_COUNTDOWN) {
        int before = (int)ceilf(g_game.countdown);
        int after;
        g_game.countdown -= dt;
        after = (int)ceilf(g_game.countdown);
        if (after != before && after >= 1 && after <= 3)
            sfx_beep(880.0f, 0.12f, 0.6f);
        if (g_game.countdown <= 0.0f) {
            g_game.phase = RACE_RUNNING;
            g_game.msg_id = S_GO;
            g_game.msg_timer = 1.2f;
            sfx_beep(1320.0f, 0.4f, 0.7f);
        }
    } else {
        g_game.time += dt;
    }

    if (g_game.msg_timer > 0.0f)
        g_game.msg_timer -= dt;
    if (g_game.hint_timer > 0.0f)
        g_game.hint_timer -= dt;

    /* fixed step simulation */
    phys_acc += dt;
    if (phys_acc > 0.25f)
        phys_acc = 0.25f;
    while (phys_acc >= PHYS_STEP) {
        physics_step(PHYS_STEP);
        phys_acc -= PHYS_STEP;
    }
    update_places();

    /* wrong way message */
    if (p->wrong_way > 1.2f && !p->finished) {
        g_game.msg_id = S_WRONG_WAY;
        g_game.msg_timer = 0.3f;
    }

    /* player finished -> show results shortly after */
    if (p->finished && g_game.phase == RACE_RUNNING) {
        g_game.phase = RACE_FINISHED;
        g_game.finish_timer = 3.5f;
        g_game.msg_id = S_FINISH;
        g_game.msg_timer = 3.0f;
        sfx_beep(1560.0f, 0.5f, 0.6f);
        /* estimate times for cars still on track */
        for (i = 0; i < g_game.ncars; i++) {
            Car *c = &g_game.car[i];
            if (!c->finished) {
                float rem = total_race_dist() - c->progress;
                float vavg = c->st.topspeed * 0.62f;
                c->fin_time = g_game.time + (rem > 0.0f ? rem / vavg : 0.0f);
            }
        }
    }
    if (g_game.phase == RACE_FINISHED && g_game.finish_timer > 0.0f) {
        g_game.finish_timer -= dt;
        if (g_game.finish_timer <= 0.0f) {
            g_state = GS_RESULTS;
            menu_on_enter(GS_RESULTS);
            aud_engine(0.0f, 0.0f, 0);
            aud_skid(0.0f);
            aud_wind(0.0f);
        }
    }

    /* audio: engine pitch follows the real gearbox rpm */
    {
        float fx = sinf(p->heading), fz = cosf(p->heading);
        float v = fabsf(p->vx * fx + p->vz * fz);
        float th = act_down(ACT_ACCEL) && !p->finished ? 1.0f : 0.0f;
        float rpm = (v < 1.0f) ? 0.12f + th * 0.30f
                               : 0.16f + 0.76f * vclampf(p->rpm, 0.0f, 1.05f);
        aud_engine(rpm, th, 1);
        aud_skid((p->slip > 2.2f && v > 4.0f) ?
                 vclampf((p->slip - 2.2f) / 6.0f, 0.0f, 1.0f) : 0.0f);
        aud_wind(vclampf(v / p->st.topspeed, 0.0f, 1.0f) * 0.8f);
    }

    /* camera follow */
    {
        float fx = sinf(p->heading), fz = cosf(p->heading);
        float v = fabsf(p->vx * fx + p->vz * fz);
        float dist = 8.0f + v * 0.07f;
        float k = 1.0f - expf(-dt * 4.5f);
        float dyaw = ang_wrap(p->heading - cam_yaw);
        float tx, ty, tz;
        cam_yaw = ang_wrap(cam_yaw + dyaw * k * 1.4f);
        tx = p->x - sinf(cam_yaw) * dist;
        tz = p->z - cosf(cam_yaw) * dist;
        ty = p->y + 3.1f;
        cam_x += (tx - cam_x) * (1.0f - expf(-dt * 10.0f));
        cam_z += (tz - cam_z) * (1.0f - expf(-dt * 10.0f));
        cam_y += (ty - cam_y) * (1.0f - expf(-dt * 6.0f));
    }

    /* pause */
    if (g_key_press[K_ESC]) {
        g_state = GS_PAUSE;
        menu_on_enter(GS_PAUSE);
        aud_engine(0.0f, 0.0f, 0);
        aud_skid(0.0f);
        aud_wind(0.0f);
        sfx_click();
    }
}

/* ------------------------------------------------------------------ */
/* rendering                                                          */
/* ------------------------------------------------------------------ */

static void look_at(float ex, float ey, float ez,
                    float cx, float cy, float cz)
{
    float f[3], s[3], u[3], m[16];
    float l;

    f[0] = cx - ex; f[1] = cy - ey; f[2] = cz - ez;
    l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (l < 1e-6f) l = 1.0f;
    f[0] /= l; f[1] /= l; f[2] /= l;
    /* s = f x up(0,1,0) */
    s[0] = f[1] * 0.0f - f[2] * 1.0f;
    s[1] = f[2] * 0.0f - f[0] * 0.0f;
    s[2] = f[0] * 1.0f - f[1] * 0.0f;
    l = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    if (l < 1e-6f) l = 1.0f;
    s[0] /= l; s[1] /= l; s[2] /= l;
    /* u = s x f */
    u[0] = s[1] * f[2] - s[2] * f[1];
    u[1] = s[2] * f[0] - s[0] * f[2];
    u[2] = s[0] * f[1] - s[1] * f[0];

    m[0] = s[0]; m[4] = s[1]; m[8]  = s[2];  m[12] = 0.0f;
    m[1] = u[0]; m[5] = u[1]; m[9]  = u[2];  m[13] = 0.0f;
    m[2] = -f[0]; m[6] = -f[1]; m[10] = -f[2]; m[14] = 0.0f;
    m[3] = 0.0f; m[7] = 0.0f; m[11] = 0.0f;  m[15] = 1.0f;
    glMultMatrixf(m);
    glTranslatef(-ex, -ey, -ez);
}

static int mirror_skip = -1;   /* car hidden in the mirror pass */

static void draw_cars(void)
{
    int i;
    for (i = 0; i < g_game.ncars; i++) {
        Car *c = &g_game.car[i];
        if (i == mirror_skip)
            continue;
        float r, g, b;
        int braking = c->is_player ? act_down(ACT_BRAKE) : 0;
        car_color_rgb(c->color, &r, &g, &b);
        glPushMatrix();
        glTranslatef(c->x, c->y, c->z);
        glRotatef(RAD2DEG(c->heading), 0.0f, 1.0f, 0.0f);
        car_draw(c->model, r, g, b, c->steer, c->wheel_roll, braking);
        if (g_trk.palette == 3) {
            /* headlight glow at dusk */
            int s, j;
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            for (s = -1; s <= 1; s += 2) {
                glBegin(GL_TRIANGLE_FAN);
                glColor4f(1.0f, 0.97f, 0.80f, 0.85f);
                glVertex3f((float)s * 0.55f, 0.60f, 2.30f);
                glColor4f(1.0f, 0.90f, 0.60f, 0.0f);
                for (j = 0; j <= 10; j++) {
                    float a = 2.0f * VPI * (float)j / 10.0f;
                    glVertex3f((float)s * 0.55f + cosf(a) * 0.34f,
                               0.60f + sinf(a) * 0.34f, 2.32f);
                }
                glEnd();
            }
            glDepthMask(GL_TRUE);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
        }
        glPopMatrix();
    }
}

static void setup_fog(void)
{
    float fe = gfx_fog_end();
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, fe * 0.42f);
    glFogf(GL_FOG_END, fe);
    glFogfv(GL_FOG_COLOR, (const GLfloat[]){ g_trk.fog[0], g_trk.fog[1],
                                             g_trk.fog[2], 1.0f });
}

static void draw_world(float ex, float ey, float ez)
{
    float lr, lg, lb, amb;

    track_draw_sky(ex, ey, ez);
    setup_fog();
    glEnable(GL_DEPTH_TEST);
    track_light(&lr, &lg, &lb, &amb);
    gfx_light_setup(g_trk.sun_dir[0], g_trk.sun_dir[1], g_trk.sun_dir[2],
                    lr, lg, lb, amb);
    track_draw();
    draw_cars();
    glDisable(GL_FOG);
}

void game_render(void)
{
    Car *p = &g_game.car[game_player_index()];
    float fx = sinf(p->heading), fz = cosf(p->heading);
    float v = fabsf(p->vx * fx + p->vz * fz);
    float fov = vclampf(66.0f + v * 0.16f, 66.0f, 84.0f);
    float aspect = (plat_h() > 0) ? (float)plat_w() / (float)plat_h() : 1.33f;
    float fe = gfx_fog_end();

    glViewport(0, 0, plat_w(), plat_h());
    glClearColor(g_trk.fog[0], g_trk.fog[1], g_trk.fog[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    /* main view */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gfx_perspective(fov, aspect, 0.4f, fe + 600.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    look_at(cam_x, cam_y, cam_z,
            p->x + fx * 5.0f, p->y + 1.3f, p->z + fz * 5.0f);
    draw_world(cam_x, cam_y, cam_z);

    /* rear-view mirror */
    if (g_setup.hud_mirror) {
        int mw = (int)(plat_w() * 0.36f);
        int mh = (int)(plat_h() * 0.16f);
        int mx = (plat_w() - mw) / 2;
        int my = (int)(plat_h() * 0.985f) - mh;
        float masp = (mh > 0) ? (float)mw / (float)mh : 2.0f;
        float ex = p->x - fx * 0.5f, ey = p->y + 1.6f, ez = p->z - fz * 0.5f;

        glViewport(mx, my, mw, mh);
        glEnable(GL_SCISSOR_TEST);
        glScissor(mx, my, mw, mh);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glScalef(-1.0f, 1.0f, 1.0f);           /* mirror flip */
        gfx_perspective(58.0f, masp, 0.4f, fe + 600.0f);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        look_at(ex, ey, ez, ex - fx * 10.0f, ey - 0.4f, ez - fz * 10.0f);
        mirror_skip = game_player_index();  /* don't show our own car */
        draw_world(ex, ey, ez);
        mirror_skip = -1;

        glDisable(GL_SCISSOR_TEST);
        glViewport(0, 0, plat_w(), plat_h());
    }

    hud_draw();
}
