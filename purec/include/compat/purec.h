/* AES-X -- the Pure C profile's header (GemX's gem/lib/compat/purec.h), included ahead of
 * every source by -include compat/purec.h, with -I<sdk>/include/compat/purec (purec\build.py;
 * bin\aesxcl-purec.cmd).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * What Pure C gave an Atari program: __PUREC__ and __TOS__, cdecl and
 * pascal defined away; <aes.h> and <vdi.h> with Pure C's int bindings
 * (compat/purec/, made by tools/gen-purec.py over the native short ones);
 * <tos.h>, <ext.h> and <linea.h>.  AES-X's names and text are UTF-8: a
 * source in the ST's character set keeps its bytes as they are.
 */
#ifndef _COMPAT_PUREC_H
#define _COMPAT_PUREC_H

#define __PUREC__   0x0110
#define __TOS__     1
#define cdecl
#define pascal

#endif
