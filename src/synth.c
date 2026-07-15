// synth.c - Software synthesizer source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"
#include "synth.h"

void synth_init(void);

/* ------------------------------------------------------------------ */
/* shared state                                                       */
/* ------------------------------------------------------------------ */

#define SR ((float)AUDIO_RATE)

static unsigned int noise_seed = 0x12345678u;

static float frnd(void)   /* white noise -1..1 */
{
    return vrndf(&noise_seed) * 2.0f - 1.0f;
}

static float midi_freq(int n)
{
    return 440.0f * powf(2.0f, (float)(n - 69) / 12.0f);
}

/* ------------------------------------------------------------------ */
/* music sequencer + voices (one monophonic voice per channel)        */
/* ------------------------------------------------------------------ */

typedef struct {
    int   on;
    float freq;
    float phase;
    float age;              /* seconds since trigger  */
    float dur;              /* gate time in seconds   */
    int   mode;             /* hats: 0 closed, 1 open */
    float lp;               /* filter state           */
} MVoice;

static MVoice mv[CH_COUNT];

static volatile int req_song = MUS_NONE;
static int   cur_song = MUS_NONE;
static int   pat_i, step_i;
static float step_t, step_len = 0.1f;
static float mus_gain;

#define ECHO_LEN 16384      /* ~0.37 s at 44100 Hz */
static float echo_buf[ECHO_LEN];
static int   echo_pos;

void music_play(int song)
{
    req_song = song;
}

static void seq_trigger_step(const Song *s)
{
    const Pat *p = &s->pat[pat_i];
    int i;
    for (i = 0; i < p->n; i++) {
        const Ev *e = &p->ev[i];
        if (e->step != step_i)
            continue;
        {
            MVoice *v = &mv[e->chan];
            v->on    = 1;
            v->age   = 0.0f;
            v->phase = 0.0f;
            v->mode  = e->note;
            v->dur   = (float)e->len * step_len;
            v->freq  = (e->chan >= CH_BASS) ? midi_freq(e->note) : 0.0f;
        }
    }
}

static void seq_advance(void)
{
    const Song *s;

    /* fade towards the requested song */
    if (cur_song != req_song) {
        mus_gain -= 1.0f / (0.25f * SR);
        if (mus_gain <= 0.0f) {
            int i;
            mus_gain = 0.0f;
            cur_song = req_song;
            pat_i = step_i = 0;
            step_t = 0.0f;
            for (i = 0; i < CH_COUNT; i++)
                mv[i].on = 0;
            if (cur_song >= 0) {
                s = music_song(cur_song);
                if (s) {
                    step_len = 60.0f / s->bpm / 4.0f;
                    seq_trigger_step(s);
                }
            }
        }
    } else if (cur_song >= 0 && mus_gain < 1.0f) {
        mus_gain += 1.0f / (0.4f * SR);
        if (mus_gain > 1.0f)
            mus_gain = 1.0f;
    }

    if (cur_song < 0)
        return;
    s = music_song(cur_song);
    if (!s)
        return;

    step_t += 1.0f / SR;
    if (step_t >= step_len) {
        step_t -= step_len;
        step_i++;
        if (step_i >= PAT_STEPS) {
            step_i = 0;
            pat_i = (pat_i + 1) % s->npat;
        }
        seq_trigger_step(s);
    }
}

static float osc_saw(float ph)
{
    return 2.0f * (ph - floorf(ph)) - 1.0f;
}

static float env_gate(float t, float dur, float att, float rel)
{
    float e = 1.0f;
    if (t < att)
        e = t / att;
    if (t > dur)
        e = expf(-(t - dur) / rel);
    return e;
}

/* render one music sample; *echo_send accumulates the delay send */
static float music_sample(float *echo_send)
{
    float out = 0.0f;
    float dt = 1.0f / SR;
    MVoice *v;

    /* kick */
    v = &mv[CH_KICK];
    if (v->on) {
        float f = 42.0f + 110.0f * expf(-v->age * 34.0f);
        v->phase += f * dt;
        out += sinf(2.0f * VPI * v->phase) * expf(-v->age * 9.0f) * 1.05f;
        v->age += dt;
        if (v->age > 0.5f) v->on = 0;
    }
    /* snare */
    v = &mv[CH_SNARE];
    if (v->on) {
        float n = frnd();
        float hp = n - v->lp;
        v->lp += (n - v->lp) * 0.25f;
        out += (sinf(2.0f * VPI * 186.0f * v->age) * expf(-v->age * 26.0f) * 0.5f +
                hp * expf(-v->age * 17.0f) * 0.75f) * 0.8f;
        v->age += dt;
        if (v->age > 0.4f) v->on = 0;
    }
    /* hat */
    v = &mv[CH_HAT];
    if (v->on) {
        float n = frnd();
        float hp = n - v->lp;
        v->lp += (n - v->lp) * 0.6f;
        out += hp * expf(-v->age * (v->mode ? 9.0f : 55.0f)) * 0.33f;
        v->age += dt;
        if (v->age > 0.6f) v->on = 0;
    }
    /* bass: filtered saw */
    v = &mv[CH_BASS];
    if (v->on) {
        float e = env_gate(v->age, v->dur, 0.004f, 0.03f);
        float x;
        v->phase += v->freq * dt;
        x = osc_saw(v->phase) * e;
        {
            float fc = 180.0f + 1900.0f * e;
            float a = 1.0f - expf(-2.0f * VPI * fc * dt);
            v->lp += (x - v->lp) * a;
        }
        out += v->lp * 0.6f;
        v->age += dt;
        if (v->age > v->dur + 0.25f) v->on = 0;
    }
    /* lead: pulse with vibrato, echo send */
    v = &mv[CH_LEAD];
    if (v->on) {
        float e = env_gate(v->age, v->dur, 0.01f, 0.12f);
        float vib = (v->age > 0.12f) ? 1.0f + 0.007f * sinf(2.0f * VPI * 5.5f * v->age) : 1.0f;
        float x;
        v->phase += v->freq * vib * dt;
        x = ((v->phase - floorf(v->phase)) < 0.32f ? 1.0f : -1.0f) * e * 0.42f;
        out += x;
        *echo_send += x * 0.55f;
        v->age += dt;
        if (v->age > v->dur + 0.8f) v->on = 0;
    }
    /* arp: thin saw, echo send */
    v = &mv[CH_ARP];
    if (v->on) {
        float e = env_gate(v->age, v->dur * 0.8f, 0.003f, 0.05f);
        float x;
        v->phase += v->freq * dt;
        x = osc_saw(v->phase) * e * 0.24f;
        out += x;
        *echo_send += x * 0.5f;
        v->age += dt;
        if (v->age > v->dur + 0.4f) v->on = 0;
    }
    return out;
}

/* ------------------------------------------------------------------ */
/* one-shot sound effects                                             */
/* ------------------------------------------------------------------ */

enum { SFX_BEEP = 1, SFX_CRASH, SFX_CLICK };
#define NSFX 8

typedef struct {
    int   on, type;
    float t, dur, freq, vol;
    float phase, lp;
} SVoice;

static SVoice sv[NSFX];

static void sfx_start(int type, float freq, float dur, float vol)
{
    int i;
    for (i = 0; i < NSFX; i++) {
        if (!sv[i].on) {
            sv[i].on = 1;
            sv[i].type = type;
            sv[i].t = 0.0f;
            sv[i].dur = dur;
            sv[i].freq = freq;
            sv[i].vol = vol;
            sv[i].phase = 0.0f;
            sv[i].lp = 0.0f;
            return;
        }
    }
}

void sfx_beep(float freq, float dur, float vol)
{
    sfx_start(SFX_BEEP, freq, dur, vol);
}

void sfx_click(void)
{
    sfx_start(SFX_CLICK, 1100.0f, 0.05f, 0.5f);
}

void sfx_crash(float strength01)
{
    sfx_start(SFX_CRASH, 0.0f, 0.5f,
              0.4f + 0.6f * vclampf(strength01, 0.0f, 1.0f));
}

static float sfx_sample(void)
{
    float out = 0.0f;
    float dt = 1.0f / SR;
    int i;
    for (i = 0; i < NSFX; i++) {
        SVoice *s = &sv[i];
        if (!s->on)
            continue;
        switch (s->type) {
        case SFX_BEEP: {
            float e = env_gate(s->t, s->dur, 0.004f, 0.03f);
            s->phase += s->freq * dt;
            out += sinf(2.0f * VPI * s->phase) * e * s->vol;
            if (s->t > s->dur + 0.15f) s->on = 0;
            break;
        }
        case SFX_CLICK: {
            s->phase += s->freq * dt;
            out += sinf(2.0f * VPI * s->phase) * expf(-s->t * 70.0f) * s->vol;
            if (s->t > 0.12f) s->on = 0;
            break;
        }
        case SFX_CRASH: {
            float n = frnd();
            s->lp += (n - s->lp) * 0.12f;
            s->phase += (110.0f * expf(-s->t * 5.0f) + 28.0f) * dt;
            out += (s->lp * 1.6f * expf(-s->t * 6.0f) +
                    sinf(2.0f * VPI * s->phase) * expf(-s->t * 5.0f)) * s->vol;
            if (s->t > 1.0f) s->on = 0;
            break;
        }
        }
        s->t += dt;
    }
    return out;
}

/* ------------------------------------------------------------------ */
/* continuous sounds: engine, skid, wind                              */
/* ------------------------------------------------------------------ */

static volatile float p_eng_rpm, p_eng_thr, p_eng_on;
static volatile float p_skid, p_wind;

static float e_rpm, e_amp, e_ph1, e_ph2, e_ph3, e_lp;
static float sk_amp, sk_bp1, sk_bp2;
static float wn_amp, wn_lp;

void aud_engine(float rpm01, float throttle01, int on)
{
    p_eng_rpm = vclampf(rpm01, 0.0f, 1.0f);
    p_eng_thr = vclampf(throttle01, 0.0f, 1.0f);
    p_eng_on  = on ? 1.0f : 0.0f;
}

void aud_skid(float amount01)
{
    p_skid = vclampf(amount01, 0.0f, 1.0f);
}

void aud_wind(float amount01)
{
    p_wind = vclampf(amount01, 0.0f, 1.0f);
}

static float cont_sample(void)
{
    float dt = 1.0f / SR;
    float out = 0.0f;
    float sm = dt * 9.0f;

    /* engine */
    {
        float target = p_eng_on > 0.5f ? (0.17f + 0.5f * p_eng_thr) : 0.0f;
        float f;
        e_rpm += (p_eng_rpm - e_rpm) * sm;
        e_amp += (target - e_amp) * sm;
        if (e_amp > 0.003f) {
            float x;
            f = 36.0f + 168.0f * e_rpm;
            e_ph1 += f * dt;
            e_ph2 += f * 1.013f * dt;
            e_ph3 += f * 0.5f * dt;
            x = osc_saw(e_ph1) * 0.45f + osc_saw(e_ph2) * 0.35f +
                ((e_ph3 - floorf(e_ph3)) < 0.5f ? 1.0f : -1.0f) * 0.5f +
                frnd() * 0.06f;
            {
                float fc = 350.0f + 2800.0f * e_rpm;
                float a = 1.0f - expf(-2.0f * VPI * fc * dt);
                e_lp += (x - e_lp) * a;
            }
            out += e_lp * e_amp;
        }
    }
    /* tire skid: band-passed noise */
    {
        sk_amp += (p_skid - sk_amp) * sm * 2.0f;
        if (sk_amp > 0.01f) {
            float n = frnd();
            float a1 = 1.0f - expf(-2.0f * VPI * 1400.0f * dt);
            float a2 = 1.0f - expf(-2.0f * VPI * 450.0f * dt);
            sk_bp1 += (n - sk_bp1) * a1;
            sk_bp2 += (sk_bp1 - sk_bp2) * a2;
            out += (sk_bp1 - sk_bp2) * sk_amp * 0.9f;
        }
    }
    /* wind rush */
    {
        wn_amp += (p_wind - wn_amp) * sm;
        if (wn_amp > 0.01f) {
            float n = frnd();
            float a = 1.0f - expf(-2.0f * VPI * 900.0f * dt);
            wn_lp += (n - wn_lp) * a;
            out += wn_lp * wn_amp * 0.35f;
        }
    }
    return out;
}

/* ------------------------------------------------------------------ */
/* main mix                                                           */
/* ------------------------------------------------------------------ */

void synth_init(void)
{
    music_init();
    memset(mv, 0, sizeof(mv));
    memset(sv, 0, sizeof(sv));
    memset(echo_buf, 0, sizeof(echo_buf));
    echo_pos = 0;
    cur_song = MUS_NONE;
    req_song = MUS_NONE;
    mus_gain = 0.0f;
}

void synth_mix(short *out, int frames)
{
    float vol_m = (float)g_cfg.vol_master / 10.0f;
    float vol_mus = (float)g_cfg.vol_music / 10.0f;
    float vol_sfx = (float)g_cfg.vol_sfx / 10.0f;
    int i;

    vol_m *= vol_m;
    vol_mus *= vol_mus;
    vol_sfx *= vol_sfx;

    for (i = 0; i < frames; i++) {
        float send = 0.0f;
        float m, s, e, x;
        short q;

        seq_advance();
        m = music_sample(&send);

        /* tempo-ish delay on the lead/arp send */
        {
            int dpos = echo_pos - 12800;
            float d;
            if (dpos < 0)
                dpos += ECHO_LEN;
            d = echo_buf[dpos];
            echo_buf[echo_pos] = send + d * 0.34f;
            echo_pos = (echo_pos + 1) % ECHO_LEN;
            m += d * 0.5f;
        }

        s = sfx_sample();
        e = cont_sample();

        x = m * mus_gain * vol_mus + (s + e) * vol_sfx;
        x *= vol_m;
        x = x / (1.0f + 0.55f * fabsf(x));   /* soft clip */
        x = vclampf(x, -1.0f, 1.0f);
        q = (short)(x * 31000.0f);
        out[i * 2 + 0] = q;
        out[i * 2 + 1] = q;
    }
}
