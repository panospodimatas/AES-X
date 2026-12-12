/*
 * AES-X
 * npstgem.c: ST Pascal Plus's and Personal Pascal's GEM library (PASGEM: rtl/gemsubs.pas) on
 * GemX's AES and VDI. Personal Pascal's manual (section 7) is the reference: its routines,
 * their parameters and what they do. The Pascal side declares each EXTERNAL NAME 'npg_...';
 * the types here are gxPascal's C for them: Short_Integer int16_t, Long_Integer int32_t,
 * Boolean and enumerations uint8_t, a string a short string (its length, then its bytes).
 *
 * As on the Atari:
 *   - a dialog is a tree New_Dialog makes and Add_DItem fills, positions and sizes in
 *     characters; a menu is a tree New_Menu makes and Add_MTitle and Add_MItem fill, GEM's
 *     layout (the Desk title 3, its About, a line and six places for accessories), the
 *     indexes they return the objects' (MN_SELECTED's msg[3] and msg[4]);
 *   - graphics are relative to the window Set_Window chose (its work area's top left), the
 *     screen for 0; Set_Clip, Work_Rect, Border_Rect, First_Rect and the mouse the screen's;
 *   - a tree from the resource (Find_Dialog, Find_Menu) takes the same routines; its strings
 *     are changed where they are, no longer than they were, as GEM's.
 * GemX's: strings UTF-8; paths the system's (Get_In_File's 'A:\*.*' the current folder).
 * Not here: Save_Scrn, Restr_Scrn, Read_Scrn and Write_Scrn (the ST screen's DEGAS pictures).
 */

#if defined(__GEMX__) || defined(__MINT__)

#if defined(__MINT__)
#define __GEMLIB_OLDNAMES                   /* (TOS: gemlib's -- GEM's old names, LASTOB ..., as GemX's aes.h has them) */
#endif
#include <aes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vdi.h>

#define MAXWIN 64

static short g_ap = -1, g_vh;                   /* the application, the VDI workstation */
static short g_cw = 8, g_ch = 16;               /* the system font's cell */
static short g_win;                             /* Set_Window's */
static short g_px, g_py;                        /* Move_To's */
static char *g_wname[MAXWIN], *g_winfo[MAXWIN];

/*---------------------------------------------------------------------------*/
/* Strings: Pascal's short strings, C's */

static char *i_cstr(const uint8_t *s)
{
    char *c = malloc((size_t)s[0] + 1);
    if (c != NULL)
    {
        memcpy(c, s + 1, s[0]);
        c[s[0]] = '\0';
    }
    return c;
}

static void i_tocstr(const uint8_t *s, char *buf, size_t n)
{
    size_t k = s[0] < n - 1 ? s[0] : n - 1;
    memcpy(buf, s + 1, k);
    buf[k] = '\0';
}

static void i_topstr(const char *c, uint8_t *s, size_t max)
{
    size_t k = c != NULL ? strlen(c) : 0;
    if (k > max)
        k = max;
    s[0] = (uint8_t)k;
    if (k > 0)
        memcpy(s + 1, c, k);
}

/*---------------------------------------------------------------------------*/
/* Trees of the program's own: dialogs and menus made here; a resource's are GEM's */

typedef struct _tree_t Tree;
struct _tree_t
{
    Tree *next;
    OBJECT *obj;
    int max, n;
    int menu;                                   /* a menu's: */
    int ntitles, sealed, nextbox, screen, built;
    short boxof[256];                           /* each title's box */
};

static Tree *g_trees;

static Tree *i_tree(void *p)
{
    Tree *t;
    for (t = g_trees; t != NULL; t = t->next)
        if (t->obj == p)
            return t;
    return NULL;
}

static Tree *i_newtree(int max, int menu)
{
    Tree *t = calloc(1, sizeof(Tree));
    if (t == NULL)
        return NULL;
    t->obj = calloc((size_t)max, sizeof(OBJECT));
    if (t->obj == NULL)
    {
        free(t);
        return NULL;
    }
    t->max = max;
    t->menu = menu;
    t->next = g_trees;
    g_trees = t;
    return t;
}

static int i_isted(int type)
{
    type &= 0xff;
    return type == G_TEXT || type == G_BOXTEXT || type == G_FTEXT || type == G_FBOXTEXT;
}

static int i_isstr(int type)
{
    type &= 0xff;
    return type == G_STRING || type == G_BUTTON || type == G_TITLE;
}

static void i_freetree(Tree *t)
{
    Tree **pp;
    int i;
    for (i = 0; i < t->n; i++)
    {
        OBJECT *o = &t->obj[i];
        if (i_isted(o->ob_type) && o->ob_spec.tedinfo != NULL)
        {
            free(o->ob_spec.tedinfo->te_ptext);
            free(o->ob_spec.tedinfo->te_ptmplt);
            free(o->ob_spec.tedinfo->te_pvalid);
            free(o->ob_spec.tedinfo);
        }
        else if (i_isstr(o->ob_type))
            free(o->ob_spec.free_string);
    }
    for (pp = &g_trees; *pp != NULL; pp = &(*pp)->next)
        if (*pp == t)
        {
            *pp = t->next;
            break;
        }
    free(t->obj);
    free(t);
}

/* An object of a tree of ours: the next one, a child of parent (its siblings' last), the last */
static int i_add(Tree *t, int parent, int type, int x, int y, int w, int h)
{
    OBJECT *o;
    int n = t->n;
    if (n >= t->max)
        return -1;
    o = &t->obj[n];
    memset(o, 0, sizeof(*o));
    o->ob_next = o->ob_head = o->ob_tail = -1;
    o->ob_type = (unsigned short)type;
    o->ob_x = (short)x;
    o->ob_y = (short)y;
    o->ob_width = (short)w;
    o->ob_height = (short)h;
    if (n > 0)
    {
        OBJECT *p = &t->obj[parent];
        if (p->ob_head < 0)
            p->ob_head = (short)n;
        else
            t->obj[p->ob_tail].ob_next = (short)n;
        p->ob_tail = (short)n;
        o->ob_next = (short)parent;
        t->obj[n - 1].ob_flags &= (unsigned short)~LASTOB;
    }
    o->ob_flags = LASTOB;
    t->n = n + 1;
    return n;
}

/* A string an object of ours owns, or a resource's changed where it is (no longer than it was) */
static void i_setstr(Tree *t, char **where, const uint8_t *s)
{
    if (t != NULL)
    {
        free(*where);
        *where = i_cstr(s);
    }
    else if (*where != NULL)
    {
        size_t room = strlen(*where);
        size_t k = s[0] < room ? s[0] : room;
        memcpy(*where, s + 1, k);
        (*where)[k] = '\0';
    }
}

/*---------------------------------------------------------------------------*/
/* Access */

int16_t npg_Init_Gem(void)
{
    short wi[11] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2}, wo[57], bw, bh;
    g_ap = appl_init();
    if (g_ap < 0)
        return -1;
    g_vh = graf_handle(&g_cw, &g_ch, &bw, &bh);
    v_opnvwk(wi, &g_vh, wo);
    if (g_vh <= 0)
    {
        appl_exit();
        g_ap = -1;
        return -1;
    }
    /* as TOS's: FMD_FINISH has the windows under it redrawn */
    ot_form_redraws(1);
    vswr_mode(g_vh, 1);
    vst_color(g_vh, 1);
    vsl_color(g_vh, 1);
    vsm_color(g_vh, 1);
    vsf_color(g_vh, 1);
    vsf_interior(g_vh, 1);
    vsf_perimeter(g_vh, 1);
    graf_mouse(ARROW, NULL);
    return g_ap;
}

void npg_Exit_Gem(void)
{
    int i;
    while (g_trees != NULL)
        i_freetree(g_trees);
    for (i = 0; i < MAXWIN; i++)
    {
        free(g_wname[i]);
        free(g_winfo[i]);
        g_wname[i] = g_winfo[i] = NULL;
    }
    if (g_vh > 0)
        v_clsvwk(g_vh);
    g_vh = 0;
    if (g_ap >= 0)
        appl_exit();
    g_ap = -1;
}

/*---------------------------------------------------------------------------*/
/* Alerts */

int16_t npg_Do_Alert(const uint8_t *prompt, int16_t dflt)
{
    char buf[512];
    i_tocstr(prompt, buf, sizeof(buf));
    return form_alert(dflt, buf);
}

/*---------------------------------------------------------------------------*/
/* Dialogs */

void *npg_New_Dialog(int16_t count, int16_t left, int16_t top, int16_t width, int16_t height)
{
    Tree *t = i_newtree(count + 1, 0);
    int r;
    if (t == NULL)
        return NULL;
    r = i_add(t, 0, G_BOX, left * g_cw, top * g_ch, width * g_cw, height * g_ch);
    t->obj[r].ob_spec.index = 0x00021100L;      /* a frame of 2, black, the fill white */
    t->obj[r].ob_state = OUTLINED;
    return t->obj;
}

int16_t npg_Add_DItem(void *box, int16_t type, int16_t flags, int16_t x, int16_t y, int16_t w, int16_t h, int16_t border,
                      int16_t color)
{
    Tree *t = i_tree(box);
    int n;
    OBJECT *o;
    if (t == NULL || t->menu)
        return -1;
    n = i_add(t, 0, type, x * g_cw, y * g_ch, w * g_cw, h * g_ch);
    if (n < 0)
        return -1;
    o = &t->obj[n];
    o->ob_flags = (unsigned short)(flags | LASTOB);
    if (i_isted(type))
    {
        TEDINFO *te = calloc(1, sizeof(TEDINFO));
        if (te == NULL)
            return -1;
        te->te_ptext = calloc(1, 1);
        te->te_ptmplt = calloc(1, 1);
        te->te_pvalid = calloc(1, 1);
        te->te_font = 3;
        te->te_color = color;
        te->te_thickness = border;
        te->te_txtlen = 1;
        te->te_tmplen = 1;
        o->ob_spec.tedinfo = te;
    }
    else if (i_isstr(type))
        o->ob_spec.free_string = calloc(1, 1);
    else
        o->ob_spec.index = ((long)(border & 0xff) << 16) | (color & 0xffff);
    return (int16_t)n;
}

int16_t npg_D_Color(int16_t border, int16_t text, uint8_t text_mode, int16_t pattern, int16_t fill)
{
    return (int16_t)(((border & 15) << 12) | ((text & 15) << 8) | (text_mode ? 0x80 : 0) | ((pattern & 7) << 4) | (fill & 15));
}

void npg_Set_DText(void *box, int16_t item, const uint8_t *text, int16_t font, uint8_t justify)
{
    Tree *t = i_tree(box);
    OBJECT *o = &((OBJECT *)box)[item];
    if (box == NULL)
        return;
    if (i_isted(o->ob_type))
    {
        TEDINFO *te = o->ob_spec.tedinfo;
        i_setstr(t, &te->te_ptext, text);
        te->te_font = font;
        te->te_just = justify;
        if (t != NULL)
            te->te_txtlen = (short)(strlen(te->te_ptext) + 1);
    }
    else if (i_isstr(o->ob_type))
        i_setstr(t, &o->ob_spec.free_string, text);
}

void npg_Set_DEdit(void *box, int16_t item, const uint8_t *tmplt, const uint8_t *valid, const uint8_t *initial, int16_t font,
                   uint8_t justify)
{
    Tree *t = i_tree(box);
    OBJECT *o = &((OBJECT *)box)[item];
    TEDINFO *te;
    if (box == NULL || !i_isted(o->ob_type))
        return;
    te = o->ob_spec.tedinfo;
    te->te_font = font;
    te->te_just = justify;
    if (t != NULL)
    {
        /* the template's _ the places, the text as many characters */
        int places = 0, i;
        for (i = 1; i <= tmplt[0]; i++)
            places += tmplt[i] == '_';
        free(te->te_ptmplt);
        free(te->te_pvalid);
        free(te->te_ptext);
        te->te_ptmplt = i_cstr(tmplt);
        te->te_pvalid = i_cstr(valid);
        te->te_ptext = calloc((size_t)places + 1, 1);
        if (te->te_ptext != NULL)
            memcpy(te->te_ptext, initial + 1, initial[0] < places ? initial[0] : (size_t)places);
        te->te_txtlen = (short)(places + 1);
        te->te_tmplen = (short)(tmplt[0] + 1);
    }
    else
    {
        i_setstr(NULL, &te->te_ptmplt, tmplt);
        i_setstr(NULL, &te->te_pvalid, valid);
        i_setstr(NULL, &te->te_ptext, initial);
    }
}

void npg_Get_DEdit(void *box, int16_t item, uint8_t *edited)
{
    OBJECT *o = &((OBJECT *)box)[item];
    edited[0] = 0;
    if (box == NULL)
        return;
    if (i_isted(o->ob_type))
        i_topstr(o->ob_spec.tedinfo->te_ptext, edited, 255);
    else if (i_isstr(o->ob_type))
        i_topstr(o->ob_spec.free_string, edited, 255);
}

/* A dialog's place on the screen, with its frame's */
static void i_dialrect(OBJECT *tree, short *x, short *y, short *w, short *h)
{
    *x = tree[0].ob_x - 4;
    *y = tree[0].ob_y - 4;
    *w = tree[0].ob_width + 8;
    *h = tree[0].ob_height + 8;
}

void npg_Obj_SetState(void *box, int16_t item, int16_t state, uint8_t redraw)
{
    OBJECT *tree = box;
    short x, y, w, h;
    if (tree == NULL)
        return;
    if (redraw)
    {
        i_dialrect(tree, &x, &y, &w, &h);
        objc_change(tree, item, 0, x, y, w, h, state, 1);
    }
    else
        tree[item].ob_state = (unsigned short)state;
}

int16_t npg_Obj_State(void *box, int16_t item)
{
    return box != NULL ? (int16_t)((OBJECT *)box)[item].ob_state : 0;
}

void npg_Obj_SetFlags(void *box, int16_t item, int16_t flags)
{
    OBJECT *o = &((OBJECT *)box)[item];
    if (box != NULL)
        o->ob_flags = (unsigned short)((flags & ~LASTOB) | (o->ob_flags & LASTOB));
}

int16_t npg_Obj_Flags(void *box, int16_t item)
{
    return box != NULL ? (int16_t)(((OBJECT *)box)[item].ob_flags & ~LASTOB) : 0;
}

void npg_Obj_ReDraw(void *box, int16_t item)
{
    OBJECT *tree = box;
    short x, y, w, h;
    if (tree == NULL)
        return;
    i_dialrect(tree, &x, &y, &w, &h);
    wind_update(BEG_UPDATE);
    objc_draw(tree, item, MAX_DEPTH, x, y, w, h);
    wind_update(END_UPDATE);
}

void npg_Center_Dialog(void *box)
{
    short x, y, w, h;
    if (box != NULL)
        form_center(box, &x, &y, &w, &h);
}

static int16_t i_form_do(OBJECT *tree, int16_t start)
{
    short r;
    if (start > 0 && !(tree[start].ob_flags & EDITABLE))
        start = 0;
    wind_update(BEG_UPDATE);
    wind_update(BEG_MCTRL);
    r = form_do(tree, start);
    wind_update(END_MCTRL);
    wind_update(END_UPDATE);
    return (int16_t)(r < 0 ? r : r & 0x7fff);
}

void npg_Show_Dialog(void *box)
{
    OBJECT *tree = box;
    short x, y, w, h;
    if (tree == NULL)
        return;
    i_dialrect(tree, &x, &y, &w, &h);
    form_dial(FMD_START, 0, 0, 0, 0, x, y, w, h);
    wind_update(BEG_UPDATE);
    objc_draw(tree, ROOT, MAX_DEPTH, x, y, w, h);
    wind_update(END_UPDATE);
}

int16_t npg_Do_Dialog(void *box, int16_t start)
{
    if (box == NULL)
        return -1;
    npg_Show_Dialog(box);
    return i_form_do(box, start);
}

int16_t npg_Redo_Dialog(void *box, int16_t start)
{
    return box != NULL ? i_form_do(box, start) : -1;
}

void npg_End_Dialog(void *box)
{
    OBJECT *tree = box;
    short x, y, w, h;
    if (tree == NULL)
        return;
    i_dialrect(tree, &x, &y, &w, &h);
    form_dial(FMD_FINISH, 0, 0, 0, 0, x, y, w, h);
}

void npg_Delete_Dialog(void *box)
{
    Tree *t = i_tree(box);
    if (t != NULL)
        i_freetree(t);
}

/*---------------------------------------------------------------------------*/
/* The file selector */

/* An Atari path as GemX's: \ as /, the drive dropped (libtos's rule); a drive's root alone
   ("A:\*.*") the current folder. The folder in dir (with its /), the mask in mask */
static void i_gemxpath(const char *atari, char *dir, size_t dn, char *mask, size_t mn)
{
    char p[512];
    char *slash;
    size_t i;
    strncpy(p, atari, sizeof(p) - 1);
    p[sizeof(p) - 1] = '\0';
    for (i = 0; p[i]; i++)
        if (p[i] == '\\')
            p[i] = '/';
    if (p[0] != '\0' && p[1] == ':')
        memmove(p, p + 2, strlen(p + 2) + 1);
    slash = strrchr(p, '/');
    if (slash == NULL)
    {
        dir[0] = '\0';
        strncpy(mask, p, mn - 1);
    }
    else
    {
        strncpy(mask, slash + 1, mn - 1);
        slash[1] = '\0';
        if (strcmp(p, "/") == 0)
            p[0] = '\0';
        strncpy(dir, p, dn - 1);
    }
    dir[dn - 1] = mask[mn - 1] = '\0';
    if (mask[0] == '\0')
        strncpy(mask, "*", mn - 1);
    if (dir[0] == '\0' && getcwd(dir, dn - 2) != NULL && dir[strlen(dir) - 1] != '/')
        strcat(dir, "/");
}

static int i_select(const char *path, const char *name, const char *label, char *full, size_t fn, char *file, size_t filen)
{
    char dir[512], mask[128], sel[256];
    short button = 0;
    i_gemxpath(path, dir, sizeof(dir), mask, sizeof(mask));
    if (strlen(dir) + strlen(mask) < sizeof(dir))
        strcat(dir, mask);
    strncpy(sel, name, sizeof(sel) - 1);
    sel[sizeof(sel) - 1] = '\0';
    if ((label != NULL ? fsel_exinput(dir, sel, &button, label) : fsel_input(dir, sel, &button)) == 0 || button == 0 ||
        sel[0] == '\0')
        return 0;
    /* the folder: the path up to its last / */
    {
        char *slash = strrchr(dir, '/');
        if (slash != NULL)
            slash[1] = '\0';
        else
            dir[0] = '\0';
    }
    snprintf(full, fn, "%s%s", dir, sel);
    strncpy(file, sel, filen - 1);
    file[filen - 1] = '\0';
    return 1;
}

uint8_t npg_Get_In_File(uint8_t *path, uint8_t *name)
{
    char p[512], n[256], full[768], file[256];
    i_tocstr(path, p, sizeof(p));
    i_tocstr(name, n, sizeof(n));
    if (!i_select(p, n, NULL, full, sizeof(full), file, sizeof(file)))
        return 0;
    /* the name, then the whole path (WO's Get_In_File(startpath, startpath): the path wins) */
    i_topstr(file, name, 255);
    i_topstr(full, path, 255);
    return 1;
}

uint8_t npg_Get_Out_File(const uint8_t *prompt, uint8_t *name)
{
    char label[256], n[256], full[768], file[256];
    struct stat sb;
    i_tocstr(prompt, label, sizeof(label));
    i_tocstr(name, n, sizeof(n));
    for (;;)
    {
        if (!i_select("", n, label, full, sizeof(full), file, sizeof(file)))
            return 0;
        if (stat(full, &sb) != 0 || form_alert(2, "[2][The file exists.|Replace it?][Replace|Cancel]") == 1)
            break;
    }
    i_topstr(full, name, 255);
    return 1;
}

/*---------------------------------------------------------------------------*/
/* Menus: GEM's tree -- 0 the screen, 1 the bar, 2 the titles' box, 3 Desk, the titles; then the
   drop-downs' box, Desk's (About, a line, six accessories), each title's box with its items */

#define M_ACTIVE 2
#define M_DESK 3

void *npg_New_Menu(int16_t count, const uint8_t *about)
{
    Tree *t = i_newtree(count * 2 + 20, 1);
    short sx, sy, sw, sh;
    int r, d;
    char *a;
    if (t == NULL)
        return NULL;
    wind_get(0, WF_CURRXYWH, &sx, &sy, &sw, &sh);
    r = i_add(t, 0, G_IBOX, 0, 0, sw, sh);
    t->obj[r].ob_spec.index = 0;
    r = i_add(t, 0, G_BOX, 0, 0, sw, g_ch + 3);
    t->obj[r].ob_spec.index = 0x00001100L;
    r = i_add(t, 1, G_IBOX, 2 * g_cw, 0, 0, g_ch + 3);
    t->obj[r].ob_spec.index = 0;
    d = i_add(t, M_ACTIVE, G_TITLE, 0, 0, 6 * g_cw, g_ch + 3);
    t->obj[d].ob_spec.free_string = strdup(" Desk ");
    t->obj[M_ACTIVE].ob_width = (short)(6 * g_cw);
    t->ntitles = 1;
    /* the About text kept in the Desk box's first item, made when the titles are done */
    a = i_cstr(about);
    t->boxof[0] = -1;
    t->screen = -1;
    t->nextbox = M_DESK;
    t->built = 0;
    /* (the About text waits in the screen object's spec until then) */
    t->obj[0].ob_spec.free_string = a;
    return t->obj;
}

int16_t npg_Add_MTitle(void *menu, const uint8_t *title)
{
    Tree *t = i_tree(menu);
    int n;
    OBJECT *act;
    if (t == NULL || !t->menu || t->sealed || t->ntitles >= 255)
        return -1;
    act = &t->obj[M_ACTIVE];
    n = i_add(t, M_ACTIVE, G_TITLE, act->ob_width, 0, title[0] * g_cw, g_ch + 3);
    if (n < 0)
        return -1;
    t->obj[n].ob_spec.free_string = i_cstr(title);
    act->ob_width = (short)(act->ob_width + title[0] * g_cw);
    t->ntitles++;
    return (int16_t)n;
}

/* A title's drop-down box, after the others (they are made in the titles' order) */
static int i_titlebox(Tree *t, int title)
{
    int b = i_add(t, t->screen, G_BOX, t->obj[M_ACTIVE].ob_x + t->obj[title].ob_x, 0, 0, 0);
    if (b < 0)
        return -1;
    t->obj[b].ob_spec.index = 0x00FF1100L;      /* a frame of -1, black, the fill white */
    t->boxof[title - M_DESK] = (short)b;
    return b;
}

static int i_item(Tree *t, int box, const char *text, int disabled)
{
    OBJECT *b = &t->obj[box];
    int n = i_add(t, box, G_STRING, 0, b->ob_height, 0, g_ch);
    if (n < 0)
        return -1;
    t->obj[n].ob_spec.free_string = strdup(text);
    if (disabled)
        t->obj[n].ob_state = DISABLED;
    b->ob_height = (short)(b->ob_height + g_ch);
    return n;
}

/* The titles done: the drop-downs' box and Desk's */
static void i_seal(Tree *t)
{
    char *about = t->obj[0].ob_spec.free_string;
    char line[64];
    int b, i;
    if (t->sealed)
        return;
    t->sealed = 1;
    t->obj[0].ob_spec.index = 0;
    t->screen = i_add(t, 0, G_IBOX, 0, g_ch + 3, t->obj[0].ob_width, 19 * g_ch);
    t->obj[t->screen].ob_spec.index = 0;
    b = i_titlebox(t, M_DESK);
    if (b >= 0)
    {
        i_item(t, b, about != NULL ? about : "", 0);
        memset(line, '-', 20);
        line[20] = '\0';
        i_item(t, b, line, 1);
        for (i = 1; i <= 6; i++)
        {
            char acc[32];
            snprintf(acc, sizeof(acc), "  Desk Accessory %d ", i);
            i_item(t, b, acc, 0);
        }
    }
    free(about);
    t->nextbox = M_DESK + 1;
}

int16_t npg_Add_MItem(void *menu, int16_t title, const uint8_t *item)
{
    Tree *t = i_tree(menu);
    char *s;
    int n;
    if (t == NULL || !t->menu || title <= M_DESK || title >= M_DESK + t->ntitles)
        return -1;
    i_seal(t);
    /* the boxes of the titles before it (they have no items), then its own */
    while (t->nextbox <= title)
        i_titlebox(t, t->nextbox++);
    s = i_cstr(item);
    if (s == NULL)
        return -1;
    n = i_item(t, t->boxof[title - M_DESK], s, 0);
    free(s);
    if (n >= 0 && item[0] > 0 && item[1] == '-')
        t->obj[n].ob_state = DISABLED;
    return (int16_t)n;
}

/* Each box as wide as its longest item, its items as wide as it */
static void i_build(Tree *t)
{
    int title;
    i_seal(t);
    while (t->nextbox < M_DESK + t->ntitles)
        i_titlebox(t, t->nextbox++);
    for (title = M_DESK; title < M_DESK + t->ntitles; title++)
    {
        OBJECT *b = &t->obj[t->boxof[title - M_DESK]];
        int k, w = 0;
        for (k = b->ob_head; k >= 0 && k != t->boxof[title - M_DESK]; k = t->obj[k].ob_next)
        {
            int len = (int)strlen(t->obj[k].ob_spec.free_string) * g_cw;
            if (len > w)
                w = len;
        }
        b->ob_width = (short)w;
        for (k = b->ob_head; k >= 0 && k != t->boxof[title - M_DESK]; k = t->obj[k].ob_next)
            t->obj[k].ob_width = (short)w;
    }
    t->built = 1;
}

void npg_Draw_Menu(void *menu)
{
    Tree *t = i_tree(menu);
    if (menu == NULL)
        return;
    if (t != NULL && t->menu)
        i_build(t);
    menu_bar(menu, 1);
}

void npg_Erase_Menu(void *menu)
{
    if (menu != NULL)
        menu_bar(menu, 0);
}

void npg_Delete_Menu(void *menu)
{
    Tree *t = i_tree(menu);
    if (t != NULL)
    {
        if (!t->sealed)
            free(t->obj[0].ob_spec.free_string);
        t->obj[0].ob_spec.index = 0;
        i_freetree(t);
    }
}

void npg_Menu_Check(void *menu, int16_t item, uint8_t check)
{
    if (menu != NULL)
        menu_icheck(menu, item, check ? 1 : 0);
}

void npg_Menu_Enable(void *menu, int16_t item)
{
    if (menu != NULL)
        menu_ienable(menu, item, 1);
}

void npg_Menu_Disable(void *menu, int16_t item)
{
    if (menu != NULL)
        menu_ienable(menu, item, 0);
}

void npg_Menu_Hilight(void *menu, int16_t title)
{
    if (menu != NULL)
        menu_tnormal(menu, title, 0);
}

void npg_Menu_Normal(void *menu, int16_t title)
{
    if (menu != NULL)
        menu_tnormal(menu, title, 1);
}

void npg_Menu_Text(void *menu, int16_t item, const uint8_t *text)
{
    Tree *t = i_tree(menu);
    char buf[256];
    if (menu == NULL)
        return;
    if (t != NULL)
    {
        /* ours: as long as it likes; menu_text copies the bar again */
        i_setstr(t, &((OBJECT *)menu)[item].ob_spec.free_string, text);
        i_tocstr(text, buf, sizeof(buf));
        menu_text(menu, item, buf);
    }
    else
    {
        char *old = ((OBJECT *)menu)[item].ob_spec.free_string;
        size_t room = old != NULL ? strlen(old) : 0;
        i_tocstr(text, buf, sizeof(buf));
        if (strlen(buf) > room)
            buf[room] = '\0';
        menu_text(menu, item, buf);
    }
}

int16_t npg_Menu_Register(int16_t id, uint8_t *name)
{
    static char reg[64];
    i_tocstr(name, reg, sizeof(reg));
    return menu_register(id, reg);
}

/*---------------------------------------------------------------------------*/
/* Windows */

static void i_settitle(short h, int field, char **slot, const uint8_t *title)
{
    if (h <= 0 || h >= MAXWIN)
        return;
    free(*slot);
    *slot = i_cstr(title);
    if (*slot != NULL)
        wind_set_str(h, field, *slot);
}

int16_t npg_New_Window(int16_t flags, uint8_t *title, int16_t x, int16_t y, int16_t w, int16_t h)
{
    short wh;
    if (w == 0 || h == 0)
    {
        short dx, dy, dw, dh;
        wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
        x = dx, y = dy, w = dw, h = dh;
    }
    wh = wind_create(flags, x, y, w, h);
    if (wh <= 0)
        return -1;
    if (wh < MAXWIN)
    {
        if (flags & NAME)
            i_settitle(wh, WF_NAME, &g_wname[wh], title);
        if (flags & INFO)
        {
            free(g_winfo[wh]);
            g_winfo[wh] = strdup("");
            wind_set_str(wh, WF_INFO, g_winfo[wh]);
        }
    }
    return wh;
}

void npg_Open_Window(int16_t handle, int16_t x, int16_t y, int16_t w, int16_t h)
{
    if (w == 0 || h == 0)
    {
        short fx, fy, fw, fh;
        wind_get(handle, WF_FULLXYWH, &fx, &fy, &fw, &fh);
        x = fx, y = fy, w = fw, h = fh;
    }
    wind_open(handle, x, y, w, h);
}

void npg_Close_Window(int16_t handle)
{
    wind_close(handle);
}

void npg_Delete_Window(int16_t handle)
{
    wind_delete(handle);
    if (handle > 0 && handle < MAXWIN)
    {
        free(g_wname[handle]);
        free(g_winfo[handle]);
        g_wname[handle] = g_winfo[handle] = NULL;
    }
    if (g_win == handle)
        g_win = 0;
}

void npg_Set_WName(int16_t handle, uint8_t *title)
{
    if (handle > 0 && handle < MAXWIN)
        i_settitle(handle, WF_NAME, &g_wname[handle], title);
}

void npg_Set_WInfo(int16_t handle, uint8_t *info)
{
    if (handle > 0 && handle < MAXWIN)
        i_settitle(handle, WF_INFO, &g_winfo[handle], info);
}

void npg_Set_Window(int16_t handle)
{
    g_win = handle;
}

int16_t npg_Get_Window(void)
{
    return g_win;
}

void npg_Bring_To_Front(int16_t handle)
{
    wind_set(handle, WF_TOP, 0, 0, 0, 0);
}

int16_t npg_Front_Window(void)
{
    short top = 0, d;
    wind_get(0, WF_TOP, &top, &d, &d, &d);
    return top;
}

void npg_Work_Rect(int16_t handle, int16_t *x, int16_t *y, int16_t *w, int16_t *h)
{
    wind_get(handle, WF_WORKXYWH, x, y, w, h);
}

void npg_Border_Rect(int16_t handle, int16_t *x, int16_t *y, int16_t *w, int16_t *h)
{
    wind_get(handle, WF_CURRXYWH, x, y, w, h);
}

void npg_Set_WSize(int16_t handle, int16_t x, int16_t y, int16_t w, int16_t h)
{
    wind_set(handle, WF_CURRXYWH, x, y, w, h);
}

void npg_Set_Clip(int16_t x, int16_t y, int16_t w, int16_t h)
{
    short pxy[4];
    pxy[0] = x;
    pxy[1] = y;
    pxy[2] = (short)(x + w - 1);
    pxy[3] = (short)(y + h - 1);
    vs_clip(g_vh, w > 0 && h > 0, pxy);
}

void npg_First_Rect(int16_t handle, int16_t *x, int16_t *y, int16_t *w, int16_t *h)
{
    wind_get(handle, WF_FIRSTXYWH, x, y, w, h);
}

void npg_Next_Rect(int16_t handle, int16_t *x, int16_t *y, int16_t *w, int16_t *h)
{
    wind_get(handle, WF_NEXTXYWH, x, y, w, h);
}

uint8_t npg_Rect_Intersect(int16_t x1, int16_t y1, int16_t w1, int16_t h1, int16_t *x2, int16_t *y2, int16_t *w2, int16_t *h2)
{
    int l = x1 > *x2 ? x1 : *x2, t = y1 > *y2 ? y1 : *y2;
    int r = x1 + w1 < *x2 + *w2 ? x1 + w1 : *x2 + *w2;
    int b = y1 + h1 < *y2 + *h2 ? y1 + h1 : *y2 + *h2;
    *x2 = (int16_t)l;
    *y2 = (int16_t)t;
    *w2 = (int16_t)(r > l ? r - l : 0);
    *h2 = (int16_t)(b > t ? b - t : 0);
    return r > l && b > t;
}

void npg_Wind_Get(int16_t handle, int16_t request, int16_t *v1, int16_t *v2, int16_t *v3, int16_t *v4)
{
    wind_get(handle, request, v1, v2, v3, v4);
}

void npg_Wind_Set(int16_t handle, int16_t request, int16_t v1, int16_t v2, int16_t v3, int16_t v4)
{
    wind_set(handle, request, v1, v2, v3, v4);
}

/*---------------------------------------------------------------------------*/
/* Text and graphics: relative to Set_Window's window */

static void i_origin(short *ox, short *oy)
{
    short w, h;
    *ox = *oy = 0;
    if (g_win > 0)
        wind_get(g_win, WF_WORKXYWH, ox, oy, &w, &h);
}

void npg_Set_Color(int16_t reg, int16_t red, int16_t green, int16_t blue)
{
    short rgb[3];
    rgb[0] = red;
    rgb[1] = green;
    rgb[2] = blue;
    vs_color(g_vh, reg, rgb);
}

void npg_Text_Color(int16_t color)
{
    vst_color(g_vh, color);
}

void npg_Line_Color(int16_t color)
{
    vsl_color(g_vh, color);
    vsm_color(g_vh, color);
}

void npg_Paint_Color(int16_t color)
{
    vsf_color(g_vh, color);
}

void npg_Text_Style(int16_t style)
{
    vst_effects(g_vh, style);
}

void npg_Text_Height(int16_t height)
{
    short cw, ch, bw, bh;
    vst_height(g_vh, height, &cw, &ch, &bw, &bh);
}

void npg_Draw_Mode(int16_t mode)
{
    vswr_mode(g_vh, mode);
}

void npg_Line_Style(int16_t style)
{
    vsl_type(g_vh, style);
}

void npg_Paint_Style(int16_t style)
{
    /* 0 none, 1 solid, 2-25 the patterns, 26-37 the hatches */
    if (style <= 0)
        vsf_interior(g_vh, 0);
    else if (style == 1)
        vsf_interior(g_vh, 1);
    else if (style <= 25)
    {
        vsf_interior(g_vh, 2);
        vsf_style(g_vh, style - 1);
    }
    else
    {
        vsf_interior(g_vh, 3);
        vsf_style(g_vh, style - 25);
    }
}

void npg_Paint_Outline(uint8_t flag)
{
    vsf_perimeter(g_vh, flag ? 1 : 0);
}

void npg_Draw_String(int16_t x, int16_t y, const uint8_t *text)
{
    char buf[512];
    short ox, oy;
    i_origin(&ox, &oy);
    i_tocstr(text, buf, sizeof(buf));
    v_gtext(g_vh, ox + x, oy + y, buf);
}

void npg_Move_To(int16_t x, int16_t y)
{
    g_px = x;
    g_py = y;
}

static void i_line(short x1, short y1, short x2, short y2)
{
    short pxy[4], ox, oy;
    i_origin(&ox, &oy);
    pxy[0] = ox + x1;
    pxy[1] = oy + y1;
    pxy[2] = ox + x2;
    pxy[3] = oy + y2;
    v_pline(g_vh, 2, pxy);
}

void npg_Plot(int16_t x, int16_t y)
{
    i_line(x, y, x, y);
    g_px = x;
    g_py = y;
}

void npg_Line(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    i_line(x1, y1, x2, y2);
    g_px = x2;
    g_py = y2;
}

void npg_Line_To(int16_t x, int16_t y)
{
    i_line(g_px, g_py, x, y);
    g_px = x;
    g_py = y;
}

static void i_rect(short x, short y, short w, short h, short *pxy)
{
    short ox, oy;
    i_origin(&ox, &oy);
    pxy[0] = ox + x;
    pxy[1] = oy + y;
    pxy[2] = (short)(ox + x + w - 1);
    pxy[3] = (short)(oy + y + h - 1);
}

void npg_Paint_Rect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    short pxy[4];
    i_rect(x, y, w, h, pxy);
    v_bar(g_vh, pxy);
}

void npg_Frame_Rect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    short r[4], pxy[10];
    i_rect(x, y, w, h, r);
    pxy[0] = r[0], pxy[1] = r[1];
    pxy[2] = r[2], pxy[3] = r[1];
    pxy[4] = r[2], pxy[5] = r[3];
    pxy[6] = r[0], pxy[7] = r[3];
    pxy[8] = r[0], pxy[9] = r[1];
    v_pline(g_vh, 5, pxy);
}

void npg_Paint_Round_Rect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    short pxy[4];
    i_rect(x, y, w, h, pxy);
    v_rfbox(g_vh, pxy);
}

void npg_Frame_Round_Rect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    short pxy[4];
    i_rect(x, y, w, h, pxy);
    v_rbox(g_vh, pxy);
}

void npg_Paint_Oval(int16_t xc, int16_t yc, int16_t xr, int16_t yr)
{
    short ox, oy;
    i_origin(&ox, &oy);
    v_ellipse(g_vh, ox + xc, oy + yc, xr, yr);
}

void npg_Frame_Oval(int16_t xc, int16_t yc, int16_t xr, int16_t yr)
{
    short ox, oy;
    i_origin(&ox, &oy);
    v_ellarc(g_vh, ox + xc, oy + yc, xr, yr, 0, 3600);
}

void npg_Paint_Arc(int16_t xc, int16_t yc, int16_t xr, int16_t yr, int16_t a1, int16_t a2)
{
    short ox, oy;
    i_origin(&ox, &oy);
    v_ellpie(g_vh, ox + xc, oy + yc, xr, yr, a1, a2);
}

void npg_Frame_Arc(int16_t xc, int16_t yc, int16_t xr, int16_t yr, int16_t a1, int16_t a2)
{
    short ox, oy;
    i_origin(&ox, &oy);
    v_ellarc(g_vh, ox + xc, oy + yc, xr, yr, a1, a2);
}

/*---------------------------------------------------------------------------*/
/* The mouse */

void npg_Hide_Mouse(void)
{
    graf_mouse(M_OFF, NULL);
}

void npg_Show_Mouse(void)
{
    graf_mouse(M_ON, NULL);
}

void npg_Init_Mouse(void)
{
    graf_mouse(ARROW, NULL);
    graf_mouse(M_ON, NULL);
}

void npg_Set_Mouse(uint8_t shape)
{
    graf_mouse(shape, NULL);
}

void npg_Set_MForm(void *form)
{
    /* Mouse_Form's 37 words are GEM's MFORM: the hot spot, the planes, the colours, mask, data */
    graf_mouse(USER_DEF, form);
}

void npg_Begin_Mouse(void)
{
    wind_update(BEG_MCTRL);
}

void npg_End_Mouse(void)
{
    wind_update(END_MCTRL);
}

/*---------------------------------------------------------------------------*/
/* Events */

int16_t npg_Get_Event(int16_t mask, int16_t btn_mask, int16_t btn_state, int16_t n_clicks, int32_t ticks, uint8_t r1_flag,
                      int16_t r1x, int16_t r1y, int16_t r1w, int16_t r1h, uint8_t r2_flag, int16_t r2x, int16_t r2y,
                      int16_t r2w, int16_t r2h, int16_t *msg, int16_t *key, int16_t *bstate, int16_t *bcnt, int16_t *mx,
                      int16_t *my, int16_t *kbd_state)
{
    short buf[16];
    short ev;
    memset(buf, 0, sizeof(buf));
    ev = evnt_multi(mask, n_clicks, btn_mask, btn_state, r1_flag ? 1 : 0, r1x, r1y, r1w, r1h, r2_flag ? 1 : 0, r2x, r2y, r2w,
                    r2h, buf, ticks > 0 ? (unsigned long)ticks : 0, mx, my, bstate, kbd_state, key, bcnt);
    if (ev & MU_MESAG)
        memcpy(msg, buf, sizeof(buf));
    return ev;
}

void npg_Begin_Update(void)
{
    wind_update(BEG_UPDATE);
}

void npg_End_Update(void)
{
    wind_update(END_UPDATE);
}

/*---------------------------------------------------------------------------*/
/* The rest */

void npg_Sys_Font_Size(int16_t *cw, int16_t *ch, int16_t *bw, int16_t *bh)
{
    graf_handle(cw, ch, bw, bh);
}

void npg_Clear_Screen(void)
{
    short x, y, w, h, pxy[4];
    wind_get(0, WF_CURRXYWH, &x, &y, &w, &h);
    pxy[0] = x;
    pxy[1] = y;
    pxy[2] = (short)(x + w - 1);
    pxy[3] = (short)(y + h - 1);
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, NULL);
    vs_clip(g_vh, 0, pxy);
    vswr_mode(g_vh, 1);
    vsf_interior(g_vh, 0);
    vr_recfl(g_vh, pxy);
    vsf_interior(g_vh, 1);
    graf_mouse(M_ON, NULL);
    wind_update(END_UPDATE);
}

uint8_t npg_Load_Resource(const uint8_t *file)
{
    char p[512];
    size_t i;
    i_tocstr(file, p, sizeof(p));
    for (i = 0; p[i]; i++)
        if (p[i] == '\\')
            p[i] = '/';
    if (p[0] != '\0' && p[1] == ':')
        memmove(p, p + 2, strlen(p + 2) + 1);
    return rsrc_load(p) != 0;
}

void npg_Free_Resource(void)
{
    rsrc_free();
}

void npg_Find_Menu(int16_t index, void **menu)
{
    *menu = NULL;
    rsrc_gaddr(R_TREE, index, menu);
}

void npg_Find_Dialog(int16_t index, void **dial)
{
    *dial = NULL;
    rsrc_gaddr(R_TREE, index, dial);
}

void npg_Find_Alert(int16_t index, uint8_t *alert)
{
    char *s = NULL;
    rsrc_gaddr(R_FRSTR, index, &s);
    i_topstr(s, alert, 255);
}

/*---------------------------------------------------------------------------*/
/* ST Pascal Plus's VDI_Call: the program's arrays, the workstation's handle */

void npg_VDI_Call(int16_t opcode, int16_t subop, int16_t nintin, int16_t nptsin, int16_t *control, int16_t *intin,
                  int16_t *intout, int16_t *ptsin, int16_t *ptsout, uint8_t translate)
{
    short contrl[16], in[128], pin[128], out[128], pout[128];
    VDIPB pb;
    int k;
    (void)translate;
    memset(contrl, 0, sizeof(contrl));
    memcpy(contrl, control, 12 * sizeof(short));
    memcpy(in, intin, sizeof(in));
    memcpy(pin, ptsin, sizeof(pin));
    memset(out, 0, sizeof(out));
    memset(pout, 0, sizeof(pout));
    contrl[0] = opcode;
    contrl[1] = nptsin;
    contrl[3] = nintin;
    contrl[5] = subop;
    contrl[6] = g_vh;
#if defined(__MINT__)
    pb.control = contrl;                    /* (gemlib's VDIPB: control) */
#else
    pb.contrl = contrl;
#endif
    pb.intin = in;
    pb.ptsin = pin;
    pb.intout = out;
    pb.ptsout = pout;
    vdi(&pb);
    memcpy(control, contrl, 12 * sizeof(short));
    k = contrl[4] < 128 ? contrl[4] : 128;
    memcpy(intout, out, (size_t)k * sizeof(short));
    k = contrl[2] * 2 < 128 ? contrl[2] * 2 : 128;
    memcpy(ptsout, pout, (size_t)k * sizeof(short));
}

#else

typedef int npstgem_unused_t; /* GemX's only */

#endif
