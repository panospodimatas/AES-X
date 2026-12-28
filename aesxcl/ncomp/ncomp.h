/*
 * NappBuilder
 * ncomp: the component library's descriptors
 *
 * One table describes every component that forms can hold, for all the
 * languages: what NAppGUI control makes it, its palette page, the properties
 * a .nform keeps for it (and the Object Inspector shows), the members programs
 * reach at run time, under their Delphi (VCL) and VB6 names, and its events.
 * The designer, nform, NappBasic and NappPascal read this table, and ncompgen
 * writes the C header (and later the Pascal units) from it.
 *
 * Plain C: the compilers link it without NAppGUI. ncomprt.h is the run-time
 * half, on NAppGUI (libncomp has both: a program that uses only these gets
 * only these).
 */

#ifndef NCOMP_H
#define NCOMP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The kinds of control: nform's nfkind_t, and NappBasic's NBK numbers */
#define NC_KIND_LABEL 1
#define NC_KIND_BUTTON 2
#define NC_KIND_CHECK 3
#define NC_KIND_CHECK3 4
#define NC_KIND_RADIO 5
#define NC_KIND_EDIT 6
#define NC_KIND_POPUP 7
#define NC_KIND_COMBO 8
#define NC_KIND_LISTBOX 9
#define NC_KIND_SLIDER 10
#define NC_KIND_PROGRESS 11
#define NC_KIND_UPDOWN 12
#define NC_KIND_TEXTVIEW 13
#define NC_KIND_VIEW 14
#define NC_KIND_HLINE 15
#define NC_KIND_VLINE 16
#define NC_KIND_IMAGEVIEW 17
#define NC_KIND_TABLEVIEW 18
#define NC_KIND_WEBVIEW 19
#define NC_KIND_PICTURE 20
#define NC_KIND_SHAPE 21
#define NC_KIND_DRIVELIST 22
#define NC_KIND_DIRLIST 23
#define NC_KIND_FILELIST 24
#define NC_KIND_LAYOUT 25
#define NC_KIND_MENUITEM 26 /* not in a cell: the form's menu bar */
#define NC_KIND_TIMER 27    /* not in a cell: the form's timers */
#define NC_KIND_NONVISUAL 28 /* not in a cell: the form's other components (a dialog, an image list) */

/* A member's type */
typedef enum _nctype_t
{
    NCT_VOID = 0, /* a method that gives nothing */
    NCT_STR,      /* one line of text */
    NCT_TEXT,     /* text of several lines */
    NCT_BOOL,
    NCT_INT,
    NCT_REAL,
    NCT_COLOR,    /* .nform "#RRGGBB" */
    NCT_ENUM,     /* one of NCMember.values */
    NCT_LIST,     /* lines of text, one element each */
    NCT_FILE,     /* a file's name, from the form's folder */
    NCT_SIZE      /* .nform "size w h": the member is Width, its pair Height */
} nctype_t;

/* What a member is */
typedef enum _ncflag_t
{
    NCM_DESIGN = 1,  /* set in the designer, kept in the .nform under NCMember.nform */
    NCM_GET = 2,     /* programs read it */
    NCM_SET = 4,     /* programs write it */
    NCM_METHOD = 8,  /* programs call it; params says its parameters */
    NCM_INVERT = 16, /* a .nform flag that is the property's opposite: "disabled" is Enabled */
    NCM_HIDDEN = 32, /* not listed by code completion */
    NCM_EXTRA = 64   /* a design property nform keeps as text (NFCell.extra): the run time sets it, not nformc's code */
} ncflag_t;

#define NCM_RW (NCM_GET | NCM_SET)

/*
 * A property or method. name is Delphi's (NULL: Pascal has none), basic VB6's
 * (NULL: BASIC has none); a .nform word only for NCM_DESIGN.
 */
typedef struct _ncmember_t
{
    const char *name;
    const char *basic;
    const char *nform;
    nctype_t type;
    uint32_t flags;     /* ncflag_t */
    const char *values; /* NCT_ENUM: the .nform words, '|' between them */
    const char *params; /* NCM_METHOD: "Item: string; Index: Integer = -1" */
} NCMember;

/* The events programs handle (NappBasic's NBE numbers) */
#define NC_EV_CLICK 0
#define NC_EV_CHANGE 1
#define NC_EV_TIMER 2
#define NC_EV_GOTFOCUS 3
#define NC_EV_LOSTFOCUS 4
#define NC_EV_KEYPRESS 5
#define NC_EV_DBLCLICK 6
#define NC_EV_PAINT 7
#define NC_EV_PATHCHANGE 8
#define NC_EV_PATTERNCHANGE 9
#define NC_EV_FIND 10    /* a find or replace dialog's Find Next */
#define NC_EV_REPLACE 11 /* a replace dialog's Replace or Replace All */
#define NC_EV_EXECUTE 12 /* an action list's action */
#define NC_EV_DRAWCELL 13 /* a draw grid's cell, as it is drawn: the program draws in it */
#define NC_EV_MOUSEDOWN 14 /* a view's (paint box, picture box, shape): the mouse's button, Shift, X, Y */
#define NC_EV_MOUSEMOVE 15
#define NC_EV_MOUSEUP 16
#define NC_EV_COUNT 17

/* An event of a language's handlers: Delphi's name, VB6's, the parameters */
typedef struct _ncevent_t
{
    const char *name;
    const char *basic;
    uint32_t id; /* NC_EV_ */
    const char *params; /* Delphi's: "Sender: TObject" */
} NCEvent;

typedef struct _ncomp_t
{
    const char *name;    /* Delphi's class: TButton */
    const char *basic;   /* VB6's: CommandButton */
    const char *nform;   /* the .nform word: button */
    const char *title;   /* in the palette: "Button" */
    const char *unit;    /* NappPascal's unit: StdCtrls */
    const char *page;    /* the palette's page: "buttons"; NULL: not in the palette */
    uint32_t kind;       /* NC_KIND_: the NAppGUI control that makes it */
    const char *ctype;   /* NAppGUI's type: Button */
    const char *preset;  /* .nform flags it always has, ' ' between them: "checkbox" */
    const char *cevents; /* the NAppGUI events a C form handles, by .nform word, ' ' between them */
    const NCMember *members;
    uint32_t nmembers;
    const NCEvent *events;
    uint32_t nevents;
    const char *help;
    const char *wrap; /* its control in a small layout of its own: "label" (a caption beside it,
                         the control in column 1), "frame" (framed), "bar" (framed, a bar); NULL none */
} NComp;

/* Which language's names */
typedef enum _nclang_t
{
    NCL_PASCAL = 0,
    NCL_BASIC
} nclang_t;

uint32_t ncomp_count(void);

const NComp *ncomp_at(const uint32_t i);

/* By its .nform word (as written), then by its Delphi name (ignoring case); NULL: none */
const NComp *ncomp_find(const char *name);

/* (A13 V4) By VB6's name of a control or its ProgID (CommandButton, VB.CommandButton, MSComctlLib.ListViewCtrl.2), then,
 * where no library is said, by Delphi's or gxBasic's own (TStringGrid, StringGrid); NULL: none a form holds as a control
 * (a menu item is none) */
const NComp *ncomp_vb6(const char *name);

/* The component a kind of control is when nothing else is said (button: TButton) */
const NComp *ncomp_of_kind(const uint32_t kind);

uint32_t ncomp_index(const NComp *comp);

/* The members every control in a cell has (Name, Enabled, Visible, ...), or a menu item's, a timer's */
const NCMember *ncomp_common(const NComp *comp, uint32_t *count);

/* A member by its name in a language, ignoring case; its own, then the common ones */
const NCMember *ncomp_member(const NComp *comp, const char *name, const nclang_t lang);

/* A design property by its .nform word */
const NCMember *ncomp_design(const NComp *comp, const char *word);

/* The member's name in a language (NULL: none there) */
const char *ncmember_name(const NCMember *m, const nclang_t lang);

/* Does it have this preset flag, this C event (.nform words)? */
int ncomp_preset(const NComp *comp, const char *word);

int ncomp_cevent(const NComp *comp, const char *word);

/* Its events, as bits by NC_EV_ number */
uint32_t ncomp_events(const NComp *comp);

const NCEvent *ncomp_event(const NComp *comp, const uint32_t id);

/* The palette's pages, in order */
uint32_t ncomp_npages(void);

const char *ncomp_page(const uint32_t i);

/* Is it drawn by the run time (ncdraw.c)? A component of the view kind other than the plain view */
int ncomp_drawn(const NComp *comp);

/* Its control's column in its wrap's layout (NComp.wrap; row 0); UINT32_MAX: not wrapped */
uint32_t ncomp_wrap_col(const NComp *comp);

/* "a|b|c": the index of word in values, or -1 */
int ncomp_enum_index(const char *values, const char *word);

/* A method's (or an indexed property's) parameters, from NCMember.params: their types
 * (string, Integer, Single, Boolean...), at most max; required: those without a default */
uint32_t ncomp_params(const NCMember *m, nctype_t *types, const uint32_t max, uint32_t *required);

#ifdef __cplusplus
}
#endif

#endif
