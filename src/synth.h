// synth.h - Software synthesizer header file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#ifndef SYNTH_H
#define SYNTH_H

/* music channels */
enum {
    CH_KICK = 0,
    CH_SNARE,
    CH_HAT,     /* note 0 = closed, 1 = open */
    CH_BASS,
    CH_LEAD,
    CH_ARP,
    CH_COUNT
};

typedef struct {
    unsigned char step;     /* 0..PAT_STEPS-1          */
    unsigned char chan;     /* CH_*                    */
    unsigned char note;     /* MIDI note (drums: mode) */
    unsigned char len;      /* duration in steps       */
} Ev;

#define PAT_STEPS 32
#define MAX_EV    180
#define MAX_PAT   6

typedef struct {
    Ev  ev[MAX_EV];
    int n;
} Pat;

typedef struct {
    Pat   pat[MAX_PAT];
    int   npat;
    float bpm;
} Song;

void        music_init(void);       /* build all songs (idempotent) */
const Song *music_song(int id);     /* id = MUS_*                   */

#endif /* SYNTH_H */
