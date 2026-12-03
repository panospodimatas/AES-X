/*
 * gx (AES Everywhere A5): NAppGUI's osmain() for programs NappBasic and NappPascal write, on AESXCL -- the
 * program's create function, AESXCL's loop until osapp_finish(), then its destroy function.  The generated main
 * (nbmain.c) is NappBuilder's, unchanged.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef GX_OSMAIN_H
#define GX_OSMAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* AESXCL started, create(), the loop until osapp_finish() (or no form is left to wait for), destroy(&app) */
int gx_osmain(int argc, char **argv, void *(*create)(void), void (*destroy)(void *app));

/* The loop ends (after the round it is in) */
void osapp_finish(void);

#ifdef __cplusplus
}
#endif

#define osmain(func_create, func_destroy, options, type)                                     \
    static void gx__destroy(void *app)                                                       \
    {                                                                                        \
        type *a = (type *)app;                                                               \
        func_destroy(&a);                                                                    \
    }                                                                                        \
    int main(int argc, char **argv)                                                          \
    {                                                                                        \
        (void)options;                                                                       \
        return gx_osmain(argc, argv, (void *(*)(void))func_create, gx__destroy);             \
    }

#endif
