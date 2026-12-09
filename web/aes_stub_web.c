/* AESXCL for the web (A10, W2): what libaes asks of the parts left out of a page.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * xlate.c copies a message's pointed-to data into GEM's global memory for another process: a page is one process,
 * the pointers are good as they are. */
void aes_xlate_out(short *msg) { (void)msg; }
void aes_xlate_in(short *msg) { (void)msg; }
