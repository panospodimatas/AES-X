/*
 * gx (AES Everywhere A5): the components at run time on AESXCL -- NappBuilder's ncomprt.h API (nctl_get, nctl_set,
 * nctl_call by the descriptors' members), so its generated ncompc.h and NappBasic's and NappPascal's run times reach
 * AESXCL's controls as they reached NAppGUI's.  An NCtl is a component of a form: its AESXCL control.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef NCOMPRT_H
#define NCOMPRT_H

#include "ncomp.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* NAppGUI's basic types, as NappBuilder's generated code has them */
#ifndef GX_TYPES
#define GX_TYPES
typedef int bool_t;
typedef char char_t;
typedef unsigned char byte_t;
typedef float real32_t;
typedef double real64_t;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

typedef struct AxControl AxControl;

/* A member's value, in or out; type says which of i, r, s (NCT_BOOL, NCT_INT, NCT_COLOR: i) */
typedef struct _ncval_t
{
    nctype_t type;
    int64_t i;
    double r;
    const char *s;
} NCVal;

typedef struct _nctl_t NCtl;

struct _nctl_t
{
    const NComp *comp;
    AxControl *ax;                          /* its AESXCL control (a menu item's, a timer's, a dialog's too) */
    void (*fn)(void *data, uint32_t event); /* where what the user does goes (nctl_listen) */
    void *data;
    uint32_t listening;                     /* the NC_EV_ events handed to fn */
};

#define NC_OK 0
#define NC_NONE (-1)
#define NC_ERR_CALL 5     /* invalid procedure call */
#define NC_ERR_VALUE 380  /* invalid property value */
#define NC_ERR_INDEX 381  /* invalid property array index */
#define NC_ERR_MEMBER 438 /* the object does not do that */

#define NC_NOEVENT UINT32_MAX

/* A component of its control (ax NULL: none yet) */
void nctl_init(NCtl *ctl, const NComp *comp, AxControl *ax);

void nctl_fini(NCtl *ctl);

/* Its control */
AxControl *nctl_control(const NCtl *ctl);

int nctl_get(NCtl *ctl, const NCMember *m, const NCVal *args, const uint32_t nargs, NCVal *out);

/* event: what the change makes happen -- AESXCL fires a control's events itself, so always NC_NOEVENT here */
int nctl_set(NCtl *ctl, const NCMember *m, const NCVal *value, uint32_t *event);

int nctl_call(NCtl *ctl, const NCMember *m, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event);

/* A design property as the .nform writes it (word, value) */
int nctl_design(NCtl *ctl, const char *word, const char *value);

/* What the user does with it, to fn as NC_EV_ events (the component's events, ncomp_events) */
void nctl_listen(NCtl *ctl, void (*fn)(void *data, uint32_t event), void *data);

/* What a set or a call made happen (here: nothing), r as it was */
int nctl_tell(NCtl *ctl, const int r, const uint32_t *event);

/* A timer: AESXCL's own tick while it is Enabled; nothing to start */
void nctl_start(NCtl *ctl, const int on);

NCVal ncval_int(const int64_t i);
NCVal ncval_real(const double r);
NCVal ncval_bool(const int b);
NCVal ncval_str(const char *s);

/* a design property onto an AESXCL control, as .nform writes it: by the component's descriptor (gxform.c) */
int gx_design(AxControl *c, const NComp *comp, const char *word, const char *value);

/* The component a control is: what its maker remembered (a .nform's check3), else its VCL class's */
const NComp *gx_comp_of(AxControl *c);
void gx_comp_remember(AxControl *c, const NComp *comp);

#ifdef __cplusplus
}
#endif

#endif
