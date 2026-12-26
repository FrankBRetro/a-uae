/* Amiga: configurations. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef CONFIG_H
#define CONFIG_H
extern char home[130];                          /* the program's folder, with a \ at the end */
/* A configuration is a text file of WinUAE's, key=value. What only this program needs stands in its comments: "; amiga key=value" */
char *get(const char *text, const char *key, char *value, int size);             /* "" if it is not there */
char *put(char *text, const char *key, const char *value);      /* text is one from malloc; the new one, or NULL. value NULL: the line goes */
/* the Kickstart with this version (34 is 1.3, 37 is 2.04, 40 is 3.1) in the folder KICK. 0: there is none */
int kick_find(int version, char *path);
int kick_version(const char *name);             /* "1.3" is 34 */
const char *kick_name(int version);
int kick_count(char *names);                    /* "1.3, 2.04, 3.1" */
/* starts it; disk: another first disk, or NULL. NULL: done, or else what is missing */
const char *amiga_start(const char *config, const char *disk);
int amigas_running(void);                       /* how many UAE.TTPs there are now */
int second_disk(const char *first, char *second);               /* GAME-1.ADF: GAME-2.ADF, if that is there */
#endif
