/* UAE.TTP: sound with the XBIOS calls of the Falcon: a ring in ST RAM that is played for ever, 16 bits, stereo, 49170 Hz
 * or, with less to do for the mixer, 24585 or 16390 (sound_frequency).
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#if defined(__MINT__) || defined(UAE_NATIVE)       /* UAE_NATIVE: a 64-bit program for SpriNTtoMac */
#include <SDL3/SDL.h>
#include <mint/osbind.h>
#include <mint/cookie.h>
#include <mint/falcon.h>
#include <stdlib.h>
#include <string.h>
#ifdef UAE_NATIVE
#define Supexec(f) f()
#endif

enum { RING = 65536, RATE = 49170 };            /* a third of a second */
static const struct { int freq, clock; long size; } rates[] = { { RATE, CLK50K, RING }, { RATE / 2, CLK25K, RING / 2 }, { RATE / 3, CLK16K, RING / 4 } };
static int rate;                                /* one of these. A slower one has a shorter ring: the sound does not come later */
#define SIZE (rates[rate].size)
struct SDL_AudioStream { char *ring; long put; bool on; };
/* The places alone do not say who is ahead: a ring that has run dry looks like a full one. So what waits is counted. */
static long waits, was;                         /* bytes that are not played yet; where it played when that was counted */
static unsigned long then;                      /* in 1/200 s */
static SDL_AudioStream stream;
static bool locked;

static void quiet(void)
{
    if (locked)
    {
        Buffoper(0);
        Unlocksnd();
        locked = false;
    }
}

static long place(void)                         /* where it plays */
{
    SndBufPtr p;
    long at;
    Buffptr(&p);
    at = (long)p.play - (long)stream.ring;
    return at < 0 || at >= SIZE ? 0 : at & ~3L;
}

static long counter(void)
{
#ifdef UAE_NATIVE
    return (long)hz200();
#else
    return *(volatile long *)0x4ba;
#endif
}

static void silence(long at, long n)
{
    long k = SIZE - at < n ? SIZE - at : n;
    memset(stream.ring + at, 0, k);
    memset(stream.ring, 0, n - k);
}

/* Takes off what has been played, and wipes it: if the emulator is held up there is silence, not the same bit again
 * and again. If the ring has run dry it goes on 3/8 of the ring further. */
static void count(void)
{
    unsigned long t, gone;
    long at, n;

    if (!stream.on)
    {
        return;
    }
    t = (unsigned long)Supexec(counter);
    at = place();
    n = (at - was) & (SIZE - 1);
    gone = t - then;
    if (waits < 0 || gone > (unsigned long)(SIZE / 4 * 150 / rates[rate].freq))     /* it may have been round more than once */
    {
        waits = -1;
    }
    else
    {
        silence(was, n);
        waits -= n;
    }
    was = at;
    then = t;
    if (waits < 0)
    {
        silence(0, SIZE);
        waits = SIZE * 3 / 8;
        stream.put = (at + waits) & (SIZE - 1);
    }
}

void sound_look(void)                           /* now and then, also when no sound comes */
{
    count();
}

void SDL_SetMainReady(void)
{
}

bool SDL_InitSubSystem(int)
{
    long v;
    return Getcookie(C__SND, &v) == C_FOUND && (v & 4);         /* 16 bit DMA sound */
}

const char *SDL_GetError(void)
{
    return "no Falcon sound";
}

SDL_AudioDeviceID *SDL_GetAudioPlaybackDevices(int *count)
{
    SDL_AudioDeviceID *d = (SDL_AudioDeviceID *)malloc(sizeof *d);
    *count = d ? 1 : 0;
    if (d)
    {
        *d = 1;
    }
    return d;
}

const char *SDL_GetAudioDeviceName(SDL_AudioDeviceID)
{
    return "Falcon";
}

void SDL_free(void *p)
{
    free(p);
}

SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec *want, void *, void *)
{
    int f = want ? want->freq : RATE;
    rate = f > 36000 ? 0 : f > 20000 ? 1 : 2;
    if (!stream.ring)
    {
        stream.ring = (char *)Mxalloc(RING, 0);
        if ((long)stream.ring <= 0)
        {
            stream.ring = NULL;
            return NULL;
        }
    }
    if (!locked && Locksnd() != 1)
    {
        return NULL;                            /* another program has it */
    }
    if (!locked)
    {
        atexit(quiet);
    }
    locked = true;
    memset(stream.ring, 0, RING);
    Buffoper(0);
    Setmode(MODE_STEREO16);
    Settracks(0, 0);
    Setmontracks(0);
    Soundcmd(ADDERIN, MATIN);
    Setbuffer(SR_PLAY, stream.ring, stream.ring + SIZE);
    Devconnect(DMAPLAY, DAC, CLK25M, rates[rate].clock, NO_SHAKE);
    stream.on = false;
    stream.put = 0;
    return &stream;
}

bool SDL_GetAudioStreamFormat(SDL_AudioStream *, SDL_AudioSpec *in, SDL_AudioSpec *)
{
    in->format = SDL_AUDIO_S16;
    in->channels = 2;
    in->freq = rates[rate].freq;
    return true;
}

bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *s)
{
    if (!s->on)
    {
        Buffoper(SB_PLA_ENA | SB_PLA_RPT);
        s->on = true;
        waits = -1;                             /* starts afresh */
        count();
    }
    return true;
}

bool SDL_PauseAudioStreamDevice(SDL_AudioStream *s)
{
    Buffoper(0);
    s->on = false;
    return true;
}

bool SDL_AudioStreamDevicePaused(SDL_AudioStream *s)
{
    return !s->on;
}

bool SDL_ClearAudioStream(SDL_AudioStream *s)
{
    waits = -1;
    count();
    return true;
}

void SDL_DestroyAudioStream(SDL_AudioStream *)
{
    quiet();
}

int SDL_GetAudioStreamQueued(SDL_AudioStream *s)
{
    count();
    return s->on ? (int)waits : 0;
}

bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *data, int bytes)
{
    const char *p = (const char *)data;
    long free_;
    if (!s->on)
    {
        return true;
    }
    free_ = SIZE - SDL_GetAudioStreamQueued(s) - 1024;
    if (bytes > free_)                          /* it runs faster than the sound: what is too much is left out */
    {
        bytes = free_ > 0 ? free_ & ~3L : 0;
    }
    while (bytes > 0)
    {
        long n = SIZE - s->put < bytes ? SIZE - s->put : bytes;
#ifdef UAE_NATIVE                               /* the highest byte first */
        for (long i = 0; i + 1 < n; i += 2)
        {
            s->ring[s->put + i] = p[i + 1];
            s->ring[s->put + i + 1] = p[i];
        }
#else
        memcpy(s->ring + s->put, p, n);
#endif
        s->put = (s->put + n) & (SIZE - 1);
        waits += n;
        p += n;
        bytes -= n;
    }
    return true;
}
#endif
