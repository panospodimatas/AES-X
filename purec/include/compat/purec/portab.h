/* AES-X -- Pure C's <portab.h>: the portable types by their sizes on the ST (GemX's gem/lib/gemlib/portab.h).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef _PORTAB_H
#define _PORTAB_H

#include <stdint.h>

typedef int8_t      BYTE;
typedef uint8_t     UBYTE;
typedef int16_t     WORD;
typedef uint16_t    UWORD;
typedef int32_t     LONG;
typedef uint32_t    ULONG;
typedef int16_t     BOOLEAN;
typedef void        VOID;

#ifndef TRUE
#define TRUE    1
#define FALSE   0
#endif
#ifndef NULL
#define NULL    ((void *)0)
#endif

#define GLOBAL
#define LOCAL   static
#define EXTERN  extern
#define REG     register

#endif
