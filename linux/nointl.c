/* nointl.c - (A12) libaes's gettext calls without gettext (nointl/libintl.h): each message is its own answer
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "nointl/libintl.h"

char *bindtextdomain(const char *d, const char *dir) { (void)d; return (char *)dir; }
char *bind_textdomain_codeset(const char *d, const char *cs) { (void)d; return (char *)cs; }
char *dgettext(const char *d, const char *msg) { (void)d; return (char *)msg; }
