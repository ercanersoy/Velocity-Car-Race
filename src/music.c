// music.c - Music software synthesizer source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"
#include "synth.h"

static Song songs[MUS_COUNT];
static int  built;

static Pat *cp; /* pattern currently being built */

static void ev(int step, int chan, int note, int len)
{
    if (cp->n < MAX_EV) {
        cp->ev[cp->n].step = (unsigned char)step;
        cp->ev[cp->n].chan = (unsigned char)chan;
        cp->ev[cp->n].note = (unsigned char)note;
        cp->ev[cp->n].len  = (unsigned char)(len < 1 ? 1 : len);
        cp->n++;
    }
}

/* four-on-the-floor drum bed; fill=1 adds a snare roll at the end */
static void drums_drive(int fill)
{
    int i;
    for (i = 0; i < 32; i += 4)
        ev(i, CH_KICK, 0, 1);
    ev(4, CH_SNARE, 0, 1);  ev(12, CH_SNARE, 0, 1);
    ev(20, CH_SNARE, 0, 1); ev(28, CH_SNARE, 0, 1);
    for (i = 0; i < 32; i += 2) {
        int open = (i % 8) == 2;
        ev(i, CH_HAT, open ? 1 : 0, 1);
    }
    if (fill) {
        ev(24, CH_SNARE, 0, 1); ev(26, CH_SNARE, 0, 1);
        ev(29, CH_SNARE, 0, 1); ev(30, CH_SNARE, 0, 1);
        ev(31, CH_SNARE, 0, 1);
    }
}

/* sparse drums for the menu theme */
static void drums_soft(void)
{
    int i;
    ev(0, CH_KICK, 0, 1);  ev(8, CH_KICK, 0, 1);
    ev(16, CH_KICK, 0, 1); ev(24, CH_KICK, 0, 1);
    for (i = 4; i < 32; i += 8)
        ev(i, CH_HAT, 1, 1);
    for (i = 2; i < 32; i += 4)
        ev(i, CH_HAT, 0, 1);
}

/* driving 8th-note bass: root/root/octave/root per half-bar,
 * bar 1 on root1, bar 2 on root2 (MIDI notes) */
static void bass_drive(int root1, int root2)
{
    int i;
    for (i = 0; i < 32; i += 2) {
        int root = (i < 16) ? root1 : root2;
        int n = ((i % 8) == 4) ? root + 12 : root;
        ev(i, CH_BASS, n, 2);
    }
}

/* syncopated bass variant */
static void bass_sync(int root1, int root2)
{
    static const int off[] = { 0, 3, 6, 8, 11, 14 };
    int b, i;
    for (b = 0; b < 2; b++) {
        int root = b ? root2 : root1;
        for (i = 0; i < 6; i++) {
            int n = (i == 2 || i == 5) ? root + 12 : root;
            ev(b * 16 + off[i], CH_BASS, n, 2);
        }
    }
}

/* melody/arp from a (step,note,len) triplet list terminated by -1 */
static void notes(int chan, const short *t)
{
    while (*t >= 0) {
        ev(t[0], chan, t[1], t[2]);
        t += 3;
    }
}

/* 16th-note arpeggio over two chords (3 notes each, bar 1 / bar 2) */
static void arp16(int a, int b, int c, int d, int e, int f)
{
    static const int seq[8] = { 0, 1, 2, 1, 0, 1, 2, 1 };
    int i;
    for (i = 0; i < 16; i++) {
        int n1[3], n2[3];
        n1[0] = a; n1[1] = b; n1[2] = c;
        n2[0] = d; n2[1] = e; n2[2] = f;
        ev(i, CH_ARP, n1[seq[i & 7]], 1);
        ev(16 + i, CH_ARP, n2[seq[i & 7]], 1);
    }
}

/* ------------------------------------------------------------------ */
/* Song 1: "OVERDRIVE" - race theme A, 150 BPM, E minor               */
/* ------------------------------------------------------------------ */

static void build_race_a(Song *s)
{
    /* melody phrases (E minor pentatonic) */
    static const short mel1[] = {
        0, 71, 4,   6, 69, 2,   8, 67, 4,   12, 69, 2,  14, 71, 2,
        16, 76, 4,  20, 74, 2,  22, 71, 2,  24, 69, 4,  28, 67, 2,
        30, 69, 2,  -1
    };
    static const short mel2[] = {
        0, 67, 2,   2, 69, 2,   4, 71, 4,   8, 74, 4,   12, 76, 4,
        16, 74, 4,  20, 69, 2,  22, 71, 2,  24, 74, 4,  28, 71, 4,
        -1
    };
    static const short mel3[] = {
        0, 76, 2,   2, 74, 2,   4, 76, 2,   6, 79, 2,   8, 76, 4,
        12, 74, 2,  14, 71, 2,  16, 72, 2,  18, 74, 2,  20, 76, 4,
        24, 74, 2,  26, 72, 2,  28, 71, 4,  -1
    };
    static const short mel4[] = {
        0, 74, 4,   4, 71, 2,   6, 69, 2,   8, 71, 6,   16, 66, 4,
        20, 68, 2,  22, 71, 2,  24, 68, 4,  28, 64, 4,  -1
    };

    s->bpm = 150.0f;
    s->npat = 4;

    cp = &s->pat[0]; /* Em | Em */
    drums_drive(0);
    bass_drive(40, 40);
    notes(CH_LEAD, mel1);

    cp = &s->pat[1]; /* C | D */
    drums_drive(0);
    bass_drive(36, 38);
    notes(CH_LEAD, mel2);
    arp16(48, 52, 55, 50, 54, 57);

    cp = &s->pat[2]; /* Em | C */
    drums_drive(0);
    bass_drive(40, 36);
    notes(CH_LEAD, mel3);
    arp16(52, 55, 59, 48, 52, 55);

    cp = &s->pat[3]; /* D | B */
    drums_drive(1);
    bass_drive(38, 35);
    notes(CH_LEAD, mel4);
    arp16(50, 54, 57, 47, 51, 54);
}

/* ------------------------------------------------------------------ */
/* Song 2: "REDLINE" - race theme B, 142 BPM, A minor                 */
/* ------------------------------------------------------------------ */

static void build_race_b(Song *s)
{
    static const short mel1[] = {
        0, 76, 2,   2, 72, 2,   4, 74, 4,   8, 69, 4,   12, 72, 2,
        14, 74, 2,  16, 76, 4,  20, 77, 2,  22, 76, 2,  24, 74, 4,
        28, 72, 4,  -1
    };
    static const short mel2[] = {
        0, 72, 4,   4, 74, 2,   6, 76, 2,   8, 77, 4,   12, 76, 2,
        14, 74, 2,  16, 72, 2,  18, 71, 2,  20, 72, 4,  24, 71, 4,
        28, 67, 4,  -1
    };
    static const short mel3[] = {
        0, 81, 4,   4, 79, 2,   6, 77, 2,   8, 76, 4,   12, 74, 4,
        16, 77, 4,  20, 76, 2,  22, 74, 2,  24, 72, 6,  -1
    };
    static const short mel4[] = {
        0, 74, 2,   2, 76, 2,   4, 77, 2,   6, 79, 2,   8, 81, 8,
        16, 79, 4,  20, 77, 2,  22, 76, 2,  24, 77, 2,  26, 79, 2,
        28, 80, 4,  -1
    };

    s->bpm = 142.0f;
    s->npat = 4;

    cp = &s->pat[0]; /* Am | Am */
    drums_drive(0);
    bass_sync(33, 33);
    notes(CH_LEAD, mel1);

    cp = &s->pat[1]; /* F | C */
    drums_drive(0);
    bass_sync(29, 36);
    notes(CH_LEAD, mel2);
    arp16(53, 57, 60, 48, 52, 55);

    cp = &s->pat[2]; /* Dm | F */
    drums_drive(0);
    bass_sync(38, 29);
    notes(CH_LEAD, mel3);
    arp16(50, 53, 57, 53, 57, 60);

    cp = &s->pat[3]; /* G | E */
    drums_drive(1);
    bass_sync(31, 28);
    notes(CH_LEAD, mel4);
    arp16(55, 59, 62, 52, 56, 59);
}

/* ------------------------------------------------------------------ */
/* Song 3: "SHOWROOM" - menu theme, 96 BPM, A minor, atmospheric      */
/* ------------------------------------------------------------------ */

static void build_menu(Song *s)
{
    static const short mel1[] = {
        0, 76, 8,   8, 74, 4,   12, 72, 4,  16, 74, 12, -1
    };
    static const short mel2[] = {
        0, 72, 8,   8, 71, 4,   12, 69, 4,  16, 71, 12, -1
    };
    static const short mel3[] = {
        4, 69, 4,   8, 72, 4,   12, 74, 4,  16, 76, 8,  24, 74, 8, -1
    };
    static const short mel4[] = {
        0, 71, 8,   8, 72, 4,   12, 71, 4,  16, 69, 12, -1
    };

    s->bpm = 96.0f;
    s->npat = 4;

    cp = &s->pat[0]; /* Am */
    drums_soft();
    ev(0, CH_BASS, 33, 14); ev(16, CH_BASS, 33, 14);
    arp16(57, 60, 64, 57, 60, 64);
    notes(CH_LEAD, mel1);

    cp = &s->pat[1]; /* F */
    drums_soft();
    ev(0, CH_BASS, 29, 14); ev(16, CH_BASS, 29, 14);
    arp16(53, 57, 60, 53, 57, 60);
    notes(CH_LEAD, mel2);

    cp = &s->pat[2]; /* C */
    drums_soft();
    ev(0, CH_BASS, 36, 14); ev(16, CH_BASS, 36, 14);
    arp16(55, 60, 64, 55, 60, 64);
    notes(CH_LEAD, mel3);

    cp = &s->pat[3]; /* G */
    drums_soft();
    ev(0, CH_BASS, 31, 14); ev(16, CH_BASS, 31, 14);
    arp16(55, 59, 62, 55, 59, 62);
    notes(CH_LEAD, mel4);
}

void music_init(void)
{
    if (built)
        return;
    built = 1;
    memset(songs, 0, sizeof(songs));
    build_menu(&songs[MUS_MENU]);
    build_race_a(&songs[MUS_RACE_A]);
    build_race_b(&songs[MUS_RACE_B]);
}

const Song *music_song(int id)
{
    if (id < 0 || id >= MUS_COUNT)
        return NULL;
    return &songs[id];
}
