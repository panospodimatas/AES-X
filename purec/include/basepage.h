/*
 * basepage.h - a program's basepage for Pure C programs on AES-X (purec\libtos)
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * TOS's layout by name: libtos fills the command line (a length byte, then the text after the
 * program's name, UTF-8), the environment (NAME=VALUE strings, an empty one last) and p_dta; the
 * program's own segments are Windows's, so the TPA's addresses and lengths are 0.
 */
#ifndef _BASEPAGE_H
#define _BASEPAGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct basepage
{
    char           *p_lowtpa;
    char           *p_hitpa;
    char           *p_tbase;
    long            p_tlen;
    char           *p_dbase;
    long            p_dlen;
    char           *p_bbase;
    long            p_blen;
    void           *p_dta;
    struct basepage *p_parent;
    long            p_reserved;
    char           *p_env;
    char            p_resrvd1[80];
    char            p_cmdlin[128];
} BASEPAGE;

typedef BASEPAGE BASPAG;            /* Pure C's name */

extern BASEPAGE *_base;
extern BASEPAGE *_BasPag;           /* Pure C's */

#ifdef __cplusplus
}
#endif

#endif
