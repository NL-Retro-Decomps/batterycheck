/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* port.h: what the files of the port know of each other. */
#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include <stdio.h>

extern char game_memory[];                      /* vars.S: the original's 0x446000 to 0x4dd000 */
#define GAME_MEMORY_START 0x446000
#define GAME_MEMORY_SIZE 0x97000

/* data.c: the first values of the game's variables, from Battery.exe; 0 and a message in `why` when that fails */
int data_load(const char *exe, char *why, size_t size);

/* files.c: the player's game is only read; what the game writes goes to a folder of its own. Names don't mind capitals. */
void files_init(const char *game, const char *save);
FILE *files_open(const char *name, int writing);
int files_exists(const char *name);
const char *files_game(void);
int files_has_game(const char *folder);         /* all its files, whatever is in them */
int files_copy_game(const char *from, const char *to, const char *save, char *why, size_t size);

/* chooser.c: asks for the installed game and copies it; 1 done, 0 the player stopped, -1 no window */
int chooser_run(const char *to, const char *save);

/* video.c: SDL3 */
int video_start(int fullscreen);
void video_stop(void);
void video_size(int width, int height);         /* of the game's picture */
void video_client(int *width, int *height);     /* of the window */
void video_show(const void *pixels, int pitch, int width, int height, const uint32_t *colours);
void video_message(const char *title, const char *text);
void video_events(void);                        /* hands what happened to win32.c */

/* win32.c: called by video_events */
void win_post(unsigned int message, unsigned int wParam, int lParam);
void win_key(int vk, int extended, int down, int repeat);

/* pad.c: a gamepad or joystick */
union SDL_Event;
void pad_start(void);
void pad_event(const union SDL_Event *e);
void pad_keys(void);                            /* presses the keys of the menu */
int pad_get(int *x, int *y, unsigned int *buttons);    /* for the game: -32768 to 32767, and Windows' buttons; 0 without a pad */
void pad_test(int bits);

/* saves.c: number and function of each behaviour, for replay.c */
const void *saves_list(void);

/* libc.c */
void port_copy(void *to, const void *from, unsigned int size);

/* audio.c: keeps the mixer out while the game changes something of the sound */
void audio_lock(void);
void audio_unlock(void);

/* scene.c: --scene */
const char *scene_choose(const char *name);     /* the level to start with; 0 when there is no such scene */
void scene_list(void);
void scene_again(int step);                     /* 0 the same one, 1 the next, -1 the one before */
void scene_stop(int kind);                      /* as port_stop */

/* replay.c: for tools/replay.py */
int replay_started(void);                       /* from the first level on the keys come from there */
int replay_clock(int64_t *count);               /* 0 when the real clock counts */

#endif
