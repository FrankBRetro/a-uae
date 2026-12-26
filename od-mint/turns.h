/* UAE.TTP: see turns.cpp. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef UAE_OD_MINT_TURNS_H
#define UAE_OD_MINT_TURNS_H
int turns_start(uae_thread_function f, void *arg, uae_thread_id *thread);       /* begins when somebody waits. 0: no room */
bool turns_wait(uae_sem_t *s);                  /* lets the others go on until it is there. false: nobody will signal it */
#endif
