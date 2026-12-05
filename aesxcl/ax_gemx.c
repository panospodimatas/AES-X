/* AESXCL (A7a): the system's small parts on GemX that Windows's shell has (aes_win.c, tip_win.c there).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "ax_int.h"

/* a Hint's tool tip at x, y (NULL: none): not drawn yet on GemX -- the AES's own tips come with A7b; AXTRACE still
 * says where it would be (ax_form.c) */
void aesw_tooltip(const char *s, short x, short y)
{
    (void)s, (void)x, (void)y;
}
