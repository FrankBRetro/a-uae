/* UAE.TTP: flows of control that take turns. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Some of WinUAE's routines for the Amiga call the Amiga's own routines and go on when those are done (traps.cpp: the graphics card's
 * driver, drives that appear later). WinUAE has a thread for each; but as only one of the two ever runs, a stack for each is enough. The other
 * one's turn comes when this one waits for a semaphore that is not there. */
#include "sysconfig.h"
#include "sysdeps.h"
#include "threaddep/thread.h"
#include "turns.h"
#include <stdlib.h>
#include <string.h>
#ifndef __MINT__
#include <ucontext.h>
#endif

enum { STACK = 256 * 1024, MOST = 32 };

struct flow
{
    int used, ended;                            /* ended: its stack can be taken again */
    uae_sem_t *waits;                           /* for this one; NULL: it can go on */
    uae_thread_function routine;
    void *arg;
    char *stack;
#ifdef __MINT__
    void *sp;
#else
    ucontext_t context;
#endif
};
static struct flow flows[MOST + 1];             /* 0: the program itself */
static int now;

#ifdef __MINT__
extern "C" void uae_change_stack(void **from, void *to);
__asm__(
    "   .text\n   .even\n"
    "   .globl _uae_change_stack\n"
    "_uae_change_stack:\n"
    "   move.l  4(%sp),%a0\n"
    "   move.l  8(%sp),%a1\n"
    "   movem.l %d2-%d7/%a2-%a6,-(%sp)\n"
    "   fmovem.x %fp2-%fp7,-(%sp)\n"
    "   move.l  %sp,(%a0)\n"
    "   move.l  %a1,%sp\n"
    "   fmovem.x (%sp)+,%fp2-%fp7\n"
    "   movem.l (%sp)+,%d2-%d7/%a2-%a6\n"
    "   rts\n");
enum { KEPT = 11 * 4 + 6 * 12 };                /* what is on the stack below the return address */
#endif

static void change_to(int n)
{
    struct flow *from = &flows[now], *to = &flows[n];
    now = n;
#ifdef __MINT__
    uae_change_stack(&from->sp, to->sp);
#else
    swapcontext(&from->context, &to->context);
#endif
}

static int ready(int n)
{
    struct flow *f = &flows[n];
    return (n == 0 || (f->used && !f->ended)) && (!f->waits || (*f->waits && (*f->waits)->signaled));
}

/* somebody else's turn. false: nobody can go on */
static bool next_one(void)
{
    int i;
    for (i = 1; i <= MOST; i++)
    {
        int n = (now + i) % (MOST + 1);
        if (n != now && ready(n))
        {
            change_to(n);
            return true;
        }
    }
    return false;
}

static void body(void)
{
    struct flow *f = &flows[now];
    f->routine(f->arg);
    f->ended = 1;
    if (!next_one())                            /* the program itself waits for something that never comes: it goes on without */
    {
        change_to(0);
    }
    abort();                                    /* nobody comes back here */
}

bool turns_wait(uae_sem_t *s)
{
    int i;
    for (i = 1; i <= MOST && (!flows[i].used || flows[i].ended); i++)
    {
    }
    if (i > MOST && !now)
    {
        return false;                           /* there is nobody else */
    }
    flows[now].waits = s;
    while (*s && !(*s)->signaled && next_one())
    {
    }
    flows[now].waits = NULL;
    return *s && (*s)->signaled;
}

int turns_start(uae_thread_function f, void *arg, uae_thread_id *thread)
{
    int n;
    struct flow *g;
    for (n = 1; n <= MOST && flows[n].used && !flows[n].ended; n++)
    {
    }
    if (n > MOST)
    {
        return 0;
    }
    g = &flows[n];
    if (!g->stack)
    {
        g->stack = (char *)malloc(STACK);
        if (!g->stack)
        {
            return 0;
        }
    }
    g->used = 1;
    g->ended = 0;
    g->waits = NULL;
    g->routine = f;
    g->arg = arg;
#ifdef __MINT__
    {
        long *top = (long *)(((long)g->stack + STACK) & ~3L);
        *--top = 0;                             /* body() does not return */
        *--top = (long)body;
        g->sp = (char *)top - KEPT;
        memset(g->sp, 0, KEPT);
    }
#else
    getcontext(&g->context);
    g->context.uc_stack.ss_sp = g->stack;
    g->context.uc_stack.ss_size = STACK;
    g->context.uc_link = NULL;
    makecontext(&g->context, body, 0);
#endif
    if (thread)
    {
        *thread = n + 1;
    }
    return 1;
}
