/* linked into aesxcl.dll: frees what the DLL's own C library has allocated (aesxcl-raw-memory.ads)
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <stdlib.h>

void ax_ada_free(void *block) { free(block); }
