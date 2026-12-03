/*
 * gx (AES Everywhere A5): a form for AESXCL as nformc -ax writes it -- its tables (layouts, cells and their
 * properties as the .nform writes them, menus, components not in a cell, the struct's fields by name), which
 * gx_form_layout makes into an AESXCL form: each cell's component by its .nform word, its properties through the
 * components' descriptors, the layouts AESXCL's grids (TLayout), the struct's fields filled.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef GX_GXFORM_H
#define GX_GXFORM_H

#include <ncomp/ncomprt.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GxLayout {
    int32_t parent, col, row;               /* its cell in its parent (-1: the root) */
    int32_t ncols, nrows;
    const char *name, *group;               /* its field's name, its group's title; NULL none */
    const char *word;                       /* what it is: layout, panel, groupbox, scrollbox, toolbar, pagecontrol,
                                             * tabcontrol, splitter */
    int32_t halign, valign;                 /* in its parent's cell: 0 the default, 1 left/top, 2 centre, 3 right/bottom,
                                             * 4 justify */
    float margin[4];                        /* top, right, bottom, left */
    int32_t dims;                           /* its columns' then rows' size, margin, expand in the dims table */
    int32_t props, nprops;                  /* a container's own properties (pairs) */
} GxLayout;

typedef struct GxCell {
    int32_t layout, col, row;
    const char *word, *name;                /* the component's .nform word; its field's name (NULL none) */
    int32_t index;                          /* an element of a control array; -1 none */
    int32_t halign, valign;
    int32_t props, nprops;                  /* its properties: pairs in the props table */
    const unsigned char *picture;           /* its picture's bytes (a file's: PNG, BMP...); NULL none */
    const uint32_t *npicture;
} GxCell;

typedef struct GxMenu {
    int32_t parent, owner;                  /* its menu (-1 a top one); its owner: -1 the menu bar, else a component */
    const char *name;
    int32_t index;
    const char *text, *key;
    int32_t checked, disabled, separator;
} GxMenu;

typedef struct GxComp {
    const char *word, *name;                /* a timer, a dialog, an image list, a popup menu... */
    int32_t props, nprops, menus, nmenus;   /* its properties; a popup menu's items */
} GxComp;

typedef struct GxField {
    const char *name;
    size_t offset;
    int32_t kind, len;                      /* 0 a control, layout or menu item (len: an array's), 1 an NCtl, 2 a
                                             * splitter's halves, 3 the root layout, 4 the form (gx) */
} GxField;

typedef struct GxForm {
    const char *name, *title;
    const GxLayout *layouts;
    int32_t nlayouts;
    const float *dims;
    const GxCell *cells;
    int32_t ncells;
    const char *const *props;
    const GxMenu *menus;
    int32_t nmenus;
    const GxComp *comps;
    int32_t ncomps;
    const GxField *fields;
    int32_t nfields;
} GxForm;

/* The form made: its AESXCL form (not shown; the struct's gx), its root layout given back, its fields filled */
void *gx_form_layout(const GxForm *f, void *form);
void gx_form_fini(const GxForm *f, void *form);
void *gx_form_menubar(const GxForm *f, void *form);   /* its TMainMenu (made with the form) */

/* The AESXCL form of a layout gx_form_layout gave */
AxControl *gx_form_of_layout(void *layout);

/* A form's control (a layout, a menu item, a timer...) by its .nform name; index: an array's element, -1 none */
AxControl *gx_form_find(AxControl *form, const char *name, int index);

#ifdef __cplusplus
}
#endif

#endif
