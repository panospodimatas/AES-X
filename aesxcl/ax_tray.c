/* AESXCL (A13): an icon in the system's notification area, Delphi's TTrayIcon.  Windows's own (spike\tray_win.c); the
 * other systems have none here: ax_tray_show answers 0, the rest does nothing.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

#ifdef AESXCL_GDI
/* on 1: there, or as it is now; 0: gone */
int aesw_tray(int id, int on, const char *hint, const uint32_t *argb, int w, int h);
int aesw_tray_balloon(int id, const char *title, const char *text, int icon, int ms);
int aesw_tray_next(int *id, int *what, int *button, int *x, int *y);
void aesw_tray_icon_size(int *w, int *h);
#endif

struct AxTray {
    AxTrayEvent fn;
    void *data;
    char *hint;
    uint32_t *px;
    int w, h, shown, id;
    AxTray *next;
};

static AxTray *g_trays;
static int g_id;

static int tray_tell(AxTray *t)
{
#ifdef AESXCL_GDI
    return aesw_tray(t->id, t->shown, t->hint, t->px, t->w, t->h);
#else
    (void)t;
    return 0;
#endif
}

AxTray *ax_tray_new(AxTrayEvent fn, void *data)
{
    AxTray *t = calloc(1, sizeof(*t));
    t->fn = fn, t->data = data, t->id = ++g_id, t->hint = ax_strdup("");
    t->next = g_trays;
    g_trays = t;
    return t;
}

void ax_tray_free(AxTray *t)
{
    if (!t)
        return;
    ax_tray_show(t, 0);
    for (AxTray **p = &g_trays; *p; p = &(*p)->next)
        if (*p == t) {
            *p = t->next;
            break;
        }
    free(t->hint), free(t->px), free(t);
}

int ax_tray_show(AxTray *t, int on)
{
    if (!t || (!on && !t->shown))
        return 0;
    t->shown = on != 0;
    int ok = tray_tell(t);
    if (!ok)
        t->shown = 0;
    return on ? ok : 1;
}

void ax_tray_set_hint(AxTray *t, const char *s)
{
    if (!t)
        return;
    free(t->hint);
    t->hint = ax_strdup(s ? s : "");
    if (t->shown)
        tray_tell(t);
}

void ax_tray_set_picture(AxTray *t, const uint32_t *argb, int w, int h)
{
    if (!t)
        return;
    free(t->px);
    t->px = NULL, t->w = t->h = 0;
#ifdef AESXCL_GDI
    if (argb && w > 0 && h > 0) {
        aesw_tray_icon_size(&t->w, &t->h);
        t->px = ax_scale_argb(argb, w, h, t->w, t->h);
    }
#else
    (void)argb, (void)w, (void)h;
#endif
    if (t->shown)
        tray_tell(t);
}

int ax_tray_balloon(AxTray *t, const char *title, const char *text, int icon, int ms)
{
#ifdef AESXCL_GDI
    if (t && t->shown)
        return aesw_tray_balloon(t->id, title ? title : "", text ? text : "", icon, ms);
#else
    (void)t, (void)title, (void)text, (void)icon, (void)ms;
#endif
    return 0;
}

/* what the mouse did on them, in the program's loop (AX_WM_NATIVE) */
void ax_tray_deliver(void)
{
#ifdef AESXCL_GDI
    int id, what, button, x, y;
    while (aesw_tray_next(&id, &what, &button, &x, &y))
        for (AxTray *t = g_trays; t; t = t->next)
            if (t->id == id) {
                if (t->fn)
                    t->fn(t, what, button, x, y, t->data);      /* (it may be freed there) */
                break;
            }
#endif
}

void ax_tray_done(void)
{
    while (g_trays)
        ax_tray_free(g_trays);
}
