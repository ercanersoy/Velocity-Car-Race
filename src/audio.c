// audio.c - Audio software synthesizer source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"
#include "synth.h"

void synth_init(void);

#define BLOCK_FRAMES 768

#ifdef _WIN32
/* ================================================================== */
/* Windows: waveOut                                                   */
/* ================================================================== */

#include <windows.h>
#include <mmsystem.h>

#define NBUF 4

static HWAVEOUT       wo;
static WAVEHDR        hdr[NBUF];
static short          wbuf[NBUF][BLOCK_FRAMES * 2];
static HANDLE         wev, wthr;
static volatile int   running;
static int            audio_ok;

static DWORD WINAPI audio_thread(LPVOID arg)
{
    (void)arg;
    while (running) {
        int i;
        WaitForSingleObject(wev, 100);
        for (i = 0; i < NBUF && running; i++) {
            if (hdr[i].dwFlags & WHDR_DONE) {
                hdr[i].dwFlags &= ~WHDR_DONE;
                synth_mix(wbuf[i], BLOCK_FRAMES);
                waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
            }
        }
    }
    return 0;
}

int audio_init(void)
{
    WAVEFORMATEX wfx;
    int i;

    synth_init();
    memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag      = WAVE_FORMAT_PCM;
    wfx.nChannels       = 2;
    wfx.nSamplesPerSec  = AUDIO_RATE;
    wfx.wBitsPerSample  = 16;
    wfx.nBlockAlign     = (WORD)(wfx.nChannels * wfx.wBitsPerSample / 8);
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    wev = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&wo, WAVE_MAPPER, &wfx, (DWORD_PTR)wev, 0,
                    CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(wev);
        return 0;
    }
    running = 1;
    for (i = 0; i < NBUF; i++) {
        memset(&hdr[i], 0, sizeof(WAVEHDR));
        hdr[i].lpData         = (LPSTR)wbuf[i];
        hdr[i].dwBufferLength = BLOCK_FRAMES * 2 * sizeof(short);
        waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
        synth_mix(wbuf[i], BLOCK_FRAMES);
        waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
    }
    wthr = CreateThread(NULL, 0, audio_thread, NULL, 0, NULL);
    audio_ok = 1;
    return 1;
}

void audio_quit(void)
{
    int i;
    if (!audio_ok)
        return;
    running = 0;
    SetEvent(wev);
    WaitForSingleObject(wthr, 1000);
    CloseHandle(wthr);
    waveOutReset(wo);
    for (i = 0; i < NBUF; i++)
        waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
    waveOutClose(wo);
    CloseHandle(wev);
    audio_ok = 0;
}

#else
/* ================================================================== */
/* Linux: ALSA                                                        */
/* ================================================================== */

#include <alsa/asoundlib.h>
#include <pthread.h>

static snd_pcm_t     *pcm;
static pthread_t      thr;
static volatile int   running;
static int            audio_ok;

static void *audio_thread(void *arg)
{
    static short buf[BLOCK_FRAMES * 2];
    (void)arg;
    while (running) {
        snd_pcm_sframes_t r;
        synth_mix(buf, BLOCK_FRAMES);
        r = snd_pcm_writei(pcm, buf, BLOCK_FRAMES);
        if (r < 0)
            snd_pcm_recover(pcm, (int)r, 1);
    }
    return NULL;
}

int audio_init(void)
{
    synth_init();
    if (snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
        fprintf(stderr, "%s: audio unavailable\n", GAME_NAME);
        return 0;
    }
    if (snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16,
                           SND_PCM_ACCESS_RW_INTERLEAVED,
                           2, AUDIO_RATE, 1, 70000) < 0) {
        snd_pcm_close(pcm);
        pcm = NULL;
        fprintf(stderr, "%s: audio format not supported\n", GAME_NAME);
        return 0;
    }
    running = 1;
    if (pthread_create(&thr, NULL, audio_thread, NULL) != 0) {
        running = 0;
        snd_pcm_close(pcm);
        pcm = NULL;
        return 0;
    }
    audio_ok = 1;
    return 1;
}

void audio_quit(void)
{
    if (!audio_ok)
        return;
    running = 0;
    pthread_join(thr, NULL);
    snd_pcm_drain(pcm);
    snd_pcm_close(pcm);
    pcm = NULL;
    audio_ok = 0;
}

#endif /* _WIN32 */
