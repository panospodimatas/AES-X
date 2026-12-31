/*
 * gx (AES-X A5): a component of a form as a program has it, for gxBasic's forms (gxgui.c) and gxPascal's: its NCtl (gx's, its AESXCL control), the events the program wants
 * (gxevent_t, the components' NC_EV_ numbers) to fire(data, event, key): a KeyPress with its key, which the handler
 * may change or, as 0, take back; the others with NULL.  NappBuilder's nbbind.h (on NAppGUI) was the model: the same
 * calls, a form's AESXCL control where NAppGUI's layout and window were.
 *
 * The control is found by its name in the form its .xfm made (an array's element: opt_1); its design properties are
 * set already (AESXCL's .xfm loader).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef GXBIND_H
#define GXBIND_H

#include <gxrt/gxrt.h>
#include <ncomp/ncomprt.h>

typedef void (*GxFire)(void *data, int32_t event, int16_t *key);

typedef struct _gxbind_t GxBind;
typedef struct _gxdraw_t GxDraw;

struct _gxbind_t
{
    NCtl nc;            /* the component: its AESXCL control */
    int32_t kind;       /* gxkind_t */
    uint32_t wants;     /* the events handed to fire: 1 << gxevent_t */
    GxDraw *gfx;         /* a picture box's, image's, shape's or file list's more (gxdraw.c) */
    GxFire fire;
    void *data;
};

/* A form's component, from its table's line: base is what the table's offsets count from (the form's object,
 * its controls' GxObj fields); form its AESXCL form */
void gxbind_init(GxBind *b, const GxCtlDef *d, void *base, AxControl *form, GxFire fire, void *data);

/* (A13 V4) The same of a control already made (Load's, Controls.Add's): c, NULL none */
/* a control a program makes, no form's yet (gxPascal's: its Parent puts it on one); 0: not a control's word */
void gxbind_sheet(GxBind *b, AxControl *sheet, GxFire fire, void *data);    /* a page control's page; NULL: a new one */
AxControl *gxbind_nowhere_sheet(void);      /* ... and where those of no page control are */
AxControl *gxbind_nowhere_tools(void);      /* ... and tool buttons */
void gxbind_tool(GxBind *b, AxControl *button, GxFire fire, void *data);
void gxbind_code(GxBind *b, AxControl *code, GxFire fire, void *data);    /* a TCodeEdit; NULL: a new one */
AxControl *gxbind_nowhere(void);            /* where those with no Parent are: a form never shown */
int gxbind_new(GxBind *b, const char *word, GxFire fire, void *data);
void gxbind_made(GxBind *b, const GxCtlDef *d, AxControl *c, GxFire fire, void *data);

/* A component a program makes (not in a form): a timer, a dialog, an image list ... (its descriptor's word) */
int gxbind_alone(GxBind *b, const char *word, GxFire fire, void *data);

/* event (gxevent_t) wanted: the components' NC_EV_ ones, and gxBasic's own (GXE_KEYDOWN ...: A13) */
void gxbind_want(GxBind *b, int32_t event);

/* Every event its component has (ncomp_events) */
void gxbind_want_all(GxBind *b);

/* After the wants: what the user does is listened to; a timer ticks from now on */
void gxbind_listen(GxBind *b);

/* A member by its name in a language. op: GX_GET (args: an indexed one's), GX_LET (args[0]: the value),
 * GX_METHOD; NC_OK, NC_NONE or an error (ncomprt.h); out's string good until the control changes. What it makes
 * happen (VB6's: a list's Click as its ListIndex is set) goes to fire, or to *event when event is not NULL */
int gxbind_member(GxBind *b, const char *name, const nclang_t lang, const int32_t op, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event);

/* (A13) GEM's key (scan << 8 | ASCII) as Windows' virtual key (VB6's vbKey, Delphi's VK_), 0 none of them */
int32_t gxbind_vk(uint16_t key);

/* A timer stops ticking */
void gxbind_stop(GxBind *b);

void gxbind_fini(GxBind *b);

/* ---- gxdraw.c: what VB6's PictureBox, Image, Shape, DriveListBox, DirListBox and FileListBox have beyond a
 * control's members, and LoadPicture's pictures (NappBuilder's nbdraw.c on AESXCL) ---- */

/* fire(ctl, event): the control's handlers of an event (gxevent_t); NULL when the kind has nothing more */
GxDraw *gxdraw_create(const int32_t kind, AxControl *c, const GxCtlDef *def, void (*fire)(void *ctl, int32_t event), void *ctl);
GxDraw *gxdraw_form(AxControl *form);       /* (A13 V3) a form's: what a picture box has, on the form's ground */
void gxdraw_like(GxDraw *g, const GxDraw *of);  /* (A13 V4) what of has set beyond its AESXCL control's (Load's copy) */
void gxdraw_destroy(GxDraw **gfx);
double gxdraw_pixels(const GxDraw *g, double v, int across);  /* a place in a form's coordinates */
/* (A13 V7) what is in it, and its mouse, is in its coordinates: a ScaleMode other than pixels, or its own Scale */
int gxdraw_scaled(const GxDraw *g);         /* NULL: no */
double gxdraw_topx(const GxDraw *g, double v, int across, int size);
double gxdraw_toscale(const GxDraw *g, double px, int across, int size);
void gxdraw_mouse(const GxDraw *g, int x, int y, int16_t args[8]);  /* a mouse event's X and Y (gx_evt_xy's) */

/* A member of the control's kind: 0 when it has none of that name; *change: the program changed the drive */
int gxdraw_invoke(GxDraw *gfx, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int *change);

GxObj *gxdraw_loadpicture(GxStr path);
void gxdraw_clip_set(GxObj *pic);           /* Clipboard.SetData, GetData, GetFormat(vbCFBitmap) (A6c) */
GxObj *gxdraw_clip_get(void);
int gxdraw_clip_has(void);
void gxdraw_savepicture(GxObj *o, GxStr path);     /* (A13 V5) SavePicture */

/* ---- gxitems.c (A13 V3): a text box's selection, a list's List(i), ItemData, a list view's ListItems and
 * ColumnHeaders, a tab strip's tabs ---- */

typedef struct _gxitems_t GxItems;          /* a control's, made as it is needed */

/* A member of the control's kind: 0 when it has none of that name; *event: what it made happen (gxevent_t), -1 nothing */
int gxitems_invoke(GxItems **items, const GxBind *b, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int32_t *event);
void gxitems_free(GxItems **items);         /* before its control goes */
/* An event's argument as an object: a list view's row clicked, its column (at: from 1); NULL none; the caller's to free */
GxObj *gxitems_event(GxItems **items, const GxBind *b, int32_t event, int32_t at);

/* ---- gxprint.c (A13 V6): the Printer ---- */

GxDraw *gxdraw_page(AxControl *page);       /* gxdraw.c: a printer's page: twips until it has another ScaleMode */
void gxdraw_dpi(GxDraw *g, int dpi);
int gxgui_hidden(void);                     /* gxgui.c: no window is shown (GXRT_GUI_HIDDEN) */
char *gxprint_ask(const char *title);       /* gxprint.c: the file a PDF goes to, the user asked (malloc'd; NULL none) */
/* FontName ... FontStrikethru, ForeColor of an AESXCL control as VB6's */
int gxgui_look(AxControl *a, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
void gxprint_init(void);
void gxprint_form(AxControl *form);         /* PrintForm */

typedef struct _gxprintdlg_t                /* CommonDialog's, for ShowPrinter */
{
    int32_t flags, copies, from, to, min, max, orientation;
    int set;                                /* PrinterDefault: the Printer is the one chosen */
} GxPrintDlg;
int gxprint_dialog(GxPrintDlg *d);          /* 1 chosen, 0 cancelled, -1 it could not open */

/* ---- gxdata.c (A13 V7): Data controls and what is bound to them; NULL in a program with none ---- */

typedef struct _gxdatafns_t
{
    void (*made)(GxObj *ctl);           /* a control's object is */
    void (*form)(GxForm *f);            /* all of a form's are */
    void (*showing)(GxForm *f);         /* it is to show, its Form_Load done */
    int (*unloading)(GxForm *f, int user);  /* 0: it stays; else its Recordsets are closed */
    void (*gone)(GxObj *ctl);
    void (*clicked)(GxObj *ctl);        /* the user, a Data control's button */
    int (*invoke)(GxObj *ctl, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);    /* 0: not a member of it */
} GxDataFns;
extern const GxDataFns *gx_data_fns;        /* (gxgui.c) */
GxForm *gxgui_form(GxObj *ctl);
GxObj *gxgui_named(GxForm *f, const char *name);    /* its control, name or name(i); NULL none, the form's to free */
void gxgui_fire(GxObj *ctl, int32_t event, int16_t *args);
GxObj *gxdraw_picture(const void *bytes, int32_t n);    /* a picture file's bytes as a Picture; NULL none it knows; n 0: an empty one */
GxVar gxdraw_picture_bytes(GxObj *pic);     /* a Picture as a BMP file's bytes (VB6's), a Byte array; Null for an empty one */

AxControl *gxgui_control(GxObj *o);         /* gxgui.c: a form's control's, a form's AESXCL one; NULL neither */

/* What the user did, its own first (a folder list's double click opens the folder): 1 when it was its */
int gxdraw_event(GxDraw *gfx, int32_t event);

#endif
