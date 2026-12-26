/* UAE.TTP: the few calls that od-unix/sound.cpp makes, for the Falcon's sound. Nothing of SDL is in here, only its names.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef UAE_MINT_SDL_H
#define UAE_MINT_SDL_H
typedef unsigned int SDL_AudioDeviceID;
typedef struct SDL_AudioSpec { int format, channels, freq; } SDL_AudioSpec;
typedef struct SDL_AudioStream SDL_AudioStream;
enum { SDL_INIT_AUDIO = 16, SDL_AUDIO_S16 = 1 };
#define SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK 1u
void SDL_SetMainReady(void);
bool SDL_InitSubSystem(int what);
const char *SDL_GetError(void);
SDL_AudioDeviceID *SDL_GetAudioPlaybackDevices(int *count);
const char *SDL_GetAudioDeviceName(SDL_AudioDeviceID id);
void SDL_free(void *p);
SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID id, const SDL_AudioSpec *spec, void *callback, void *data);
bool SDL_GetAudioStreamFormat(SDL_AudioStream *s, SDL_AudioSpec *in, SDL_AudioSpec *out);
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *s);
bool SDL_PauseAudioStreamDevice(SDL_AudioStream *s);
bool SDL_AudioStreamDevicePaused(SDL_AudioStream *s);
bool SDL_ClearAudioStream(SDL_AudioStream *s);
void SDL_DestroyAudioStream(SDL_AudioStream *s);
bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *data, int bytes);
int SDL_GetAudioStreamQueued(SDL_AudioStream *s);
#endif
