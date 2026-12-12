/* nointl/libintl.h - (A12) the three gettext calls libaes makes, where the system has no gettext: FreeBSD riscv64,
 * whose ports have no packages (gettext-runtime's libintl): linux/nointl.c answers each message itself, as Windows's
 * aes_stub.c -- the AES's own words in English there
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AESXCL_NOINTL_H
#define AESXCL_NOINTL_H
char *bindtextdomain(const char *domain, const char *dir);
char *bind_textdomain_codeset(const char *domain, const char *codeset);
char *dgettext(const char *domain, const char *msgid);
#endif
