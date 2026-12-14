// SPDX-License-Identifier: GPL-2.0-or-later
/* Stand-in for SDL_mixer's header on the Datafrog SF3500.
 *
 * The device has no SDL audio device (and no SDL_mixer library), so the few Mix_*
 * calls Epiphany makes are answered by sf3500_glue.cpp, which mixes in software and
 * hands the result to the device's own audio driver (hwaudio / sf3500_mixer).
 * Only the subset Epiphany uses is declared. */
#ifndef SF3500_SDL_MIXER_H
#define SF3500_SDL_MIXER_H

#include <SDL/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIX_MAX_VOLUME 128
#define MIX_DEFAULT_FORMAT AUDIO_S16LSB

typedef struct Mix_Chunk Mix_Chunk;
typedef struct Mix_Music Mix_Music;

int         Mix_OpenAudio(int frequency, Uint16 format, int channels, int chunksize);
void        Mix_CloseAudio(void);
const char *Mix_GetError(void);
int         Mix_AllocateChannels(int numchans);

Mix_Chunk  *Mix_LoadWAV_RW(SDL_RWops *src, int freesrc);
#define Mix_LoadWAV(file) Mix_LoadWAV_RW(SDL_RWFromFile(file, "rb"), 1)
void        Mix_FreeChunk(Mix_Chunk *chunk);

int         Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops);
int         Mix_Volume(int channel, int volume);
int         Mix_HaltChannel(int channel);
int         Mix_GroupChannel(int which, int tag);
int         Mix_GroupChannels(int from, int to, int tag);
int         Mix_GroupAvailable(int tag);

Mix_Music  *Mix_LoadMUS(const char *file);
void        Mix_FreeMusic(Mix_Music *music);
int         Mix_PlayMusic(Mix_Music *music, int loops);
int         Mix_HaltMusic(void);
int         Mix_VolumeMusic(int volume);

#ifdef __cplusplus
}
#endif

#endif
