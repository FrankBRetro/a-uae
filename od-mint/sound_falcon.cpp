/* UAE.TTP: sound with the XBIOS calls of the Falcon: a ring in ST RAM that is played for ever, 16 bits, stereo, 49170 Hz.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#include "sysconfig.h"
#include "sysdeps.h"
#ifdef __MINT__
#include <SDL3/SDL.h>
#include <mint/osbind.h>
#include <mint/cookie.h>
#include <mint/falcon.h>
#include <stdlib.h>
#include <string.h>

enum { RING = 65536, RATE = 49170 };            /* a third of a second */
struct SDL_AudioStream { char *ring; long put; bool on; };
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
    return at < 0 || at >= RING ? 0 : at & ~3L;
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

SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec *, void *, void *)
{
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
    Setbuffer(SR_PLAY, stream.ring, stream.ring + RING);
    Devconnect(DMAPLAY, DAC, CLK25M, CLK50K, NO_SHAKE);
    stream.on = false;
    stream.put = 0;
    return &stream;
}

bool SDL_GetAudioStreamFormat(SDL_AudioStream *, SDL_AudioSpec *in, SDL_AudioSpec *)
{
    in->format = SDL_AUDIO_S16;
    in->channels = 2;
    in->freq = RATE;
    return true;
}

bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *s)
{
    if (!s->on)
    {
        Buffoper(SB_PLA_ENA | SB_PLA_RPT);
        s->on = true;
        s->put = (place() + RING / 4) & (RING - 1);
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
    memset(s->ring, 0, RING);
    s->put = s->on ? (place() + 4096) & (RING - 1) : 0;
    return true;
}

void SDL_DestroyAudioStream(SDL_AudioStream *)
{
    quiet();
}

int SDL_GetAudioStreamQueued(SDL_AudioStream *s)
{
    return s->on ? (int)((s->put - place()) & (RING - 1)) : 0;
}

bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *data, int bytes)
{
    const char *p = (const char *)data;
    long free_;
    if (!s->on)
    {
        return true;
    }
    free_ = RING - SDL_GetAudioStreamQueued(s) - 1024;
    if (bytes > free_)                          /* it runs faster than the sound: what is too much is left out */
    {
        bytes = free_ > 0 ? free_ & ~3L : 0;
    }
    while (bytes > 0)
    {
        long n = RING - s->put < bytes ? RING - s->put : bytes;
        memcpy(s->ring + s->put, p, n);
        s->put = (s->put + n) & (RING - 1);
        p += n;
        bytes -= n;
    }
    return true;
}
#endif
