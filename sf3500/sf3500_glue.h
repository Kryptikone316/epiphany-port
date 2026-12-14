// SPDX-License-Identifier: GPL-2.0-or-later
/* Datafrog SF3500 glue for Epiphany: display, gamepad, audio.
 * Everything the game needs from the device goes through the functions below. */
#ifndef SF3500_GLUE_H
#define SF3500_GLUE_H

#include <SDL/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Call before SDL_Init: picks SDL's dummy video driver, opens the display
 * driver and the gamepad reader. */
void sf3500_init(void);

/* Registered with atexit by sf3500_init(); safe to call more than once. */
void sf3500_shutdown(void);

/* Replacement for SDL_Flip: presents the screen surface through the display driver. */
int sf3500_flip(SDL_Surface *s);

/* Turns gamepad changes into SDL key events; call once before draining the SDL event queue. */
void sf3500_pad_update(void);

/* A level is being played (1) or a menu is showing (0): decides what the face buttons
 * and Start do (snap and pause in a level, select in a menu). */
void sf3500_set_in_game(int in_game);

/* Implemented by the game (main.cpp): saves the settings and exits. Called when
 * Select + Start are pressed together. */
void sf3500_game_exit(void);

#ifdef __cplusplus
}
#endif

#endif
