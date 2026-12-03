/*
 * gx (AES Everywhere A5): the program's loop for NappBuilder's generated main (osapp/osmain.h): AESXCL started,
 * the program's create function, AESXCL's rounds of events until osapp_finish() (or a time given: a test's), then
 * its destroy function and AESXCL's end.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include "aesxcl.h"
#include <osapp/osmain.h>

long long ax_now_ms(void);

static int g_finished;
static long long g_until;                   /* ax_now_ms() the loop ends by; 0 none */

void osapp_finish(void)
{
    g_finished = 1;
}

void gx_osmain_until(long long ms)
{
    g_until = ax_now_ms() + ms;
}

static void (*g_round)(void);               /* called each round of the loop (gxPascal: threads' Synchronize) */

void gx_osmain_round(void (*fn)(void))
{
    g_round = fn;
}

int gx_osmain(int argc, char **argv, void *(*create)(void), void (*destroy)(void *app))
{
    if (ax_init(argc, argv)) {
        fprintf(stderr, "gx: the AES did not start\n");
        return 1;
    }
    void *app = create();
    while (!g_finished && !(g_until && ax_now_ms() >= g_until))
    {
        if (g_round != NULL)
            g_round();
        if (!ax_process_messages())
            break;
    }
    destroy(app);
    ax_done();
    return 0;
}
