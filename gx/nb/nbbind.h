/*
 * gx (AES Everywhere A5): NappBuilder's nbbind on AESXCL -- a component of a form as a program has it, for
 * NappBasic's forms (nbgui.c) and NappPascal's: its NCtl (gx's, its AESXCL control), the events the program wants
 * (nbevent_t, the components' NC_EV_ numbers) to fire(data, event, key): a KeyPress with its key, which the handler
 * may change or, as 0, take back; the others with NULL.  NappBuilder's src/nbgui/nbbind.h is the model: the same
 * calls, a form's AESXCL control where NAppGUI's layout and window were.
 *
 * The control is found by its .nform name (gx_form_find), not by its cell's path: a menu item by nformc's field, one
 * not in a cell by nformc's NCtl.  Its design properties are set already (gx's form builder).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef NBBIND_H
#define NBBIND_H

#include <nbrt/nbrt.h>
#include <ncomp/ncomprt.h>

typedef void (*NBFire)(void *data, int32_t event, int16_t *key);

typedef struct _nbbind_t NBBind;
typedef struct _nbgfx_t NBGfx;

struct _nbbind_t
{
    NCtl nc;            /* the component: its AESXCL control */
    int32_t kind;       /* nbkind_t */
    uint32_t wants;     /* the events handed to fire: 1 << nbevent_t */
    NBGfx *gfx;         /* a picture box's, image's, shape's or file list's more (gxdraw.c) */
    NBFire fire;
    void *data;
};

/* A form's component, from its table's line: base is what the table's offsets count from (the form's object,
 * nformc's struct in it); form its AESXCL form */
void nbbind_init(NBBind *b, const NBCtlDef *d, void *base, AxControl *form, NBFire fire, void *data);

/* A component a program makes (not in a form): a timer, a dialog, an image list ... (its .nform word) */
int nbbind_alone(NBBind *b, const char *word, NBFire fire, void *data);

/* event (nbevent_t) wanted */
void nbbind_want(NBBind *b, int32_t event);

/* Every event its component has (ncomp_events) */
void nbbind_want_all(NBBind *b);

/* After the wants: what the user does is listened to; a timer ticks from now on */
void nbbind_listen(NBBind *b);

/* A member by its name in a language. op: NB_GET (args: an indexed one's), NB_LET (args[0]: the value),
 * NB_METHOD; NC_OK, NC_NONE or an error (ncomprt.h); out's string good until the control changes. What it makes
 * happen (VB6's: a list's Click as its ListIndex is set) goes to fire, or to *event when event is not NULL */
int nbbind_member(NBBind *b, const char *name, const nclang_t lang, const int32_t op, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event);

/* A timer stops ticking */
void nbbind_stop(NBBind *b);

void nbbind_fini(NBBind *b);

/* ---- gxdraw.c: what VB6's PictureBox, Image, Shape, DriveListBox, DirListBox and FileListBox have beyond a
 * control's members, and LoadPicture's pictures (NappBuilder's nbdraw.c on AESXCL) ---- */

/* fire(ctl, event): the control's handlers of an event (nbevent_t); NULL when the kind has nothing more */
NBGfx *nbgfx_create(const int32_t kind, AxControl *c, const NBCtlDef *def, void (*fire)(void *ctl, int32_t event), void *ctl);
void nbgfx_destroy(NBGfx **gfx);

/* A member of the control's kind: 0 when it has none of that name; *change: the program changed the drive */
int nbgfx_invoke(NBGfx *gfx, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result, int *change);

NBObj *nbgfx_loadpicture(NBStr path);

/* What the user did, its own first (a folder list's double click opens the folder): 1 when it was its */
int nbgfx_event(NBGfx *gfx, int32_t event);

#endif
