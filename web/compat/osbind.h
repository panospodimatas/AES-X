/* osbind.h for the web (A10): spike's TOS calls (spike\compat\osbind.h, the build's src\compat) and those a page adds
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AXWEB_OSBIND_H
#define AXWEB_OSBIND_H
#include_next <osbind.h>

#ifdef __cplusplus
extern "C" {
#endif
/* XBIOS 16: the keyboard's tables -- a page has none of its own (NULL: AESXCL takes the US layout's) */
void *Keytbl(void *unshift, void *shift, void *caps);
#ifdef __cplusplus
}
#endif
#endif
