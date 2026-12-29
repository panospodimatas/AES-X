/*
 * AES-X
 * ncompc.h - the components for C programs; made by ncompgen from the descriptors (ncomp.h), do not edit
 *
 * A form whose controls are components (nformc gives it an NCtl, nc_<name>, for each named one)
 * reaches their members with these: ncomp_<component>_<member>(c, value) sets a property,
 * ncomp_<component>_get_<member>(c) reads it, ncomp_<component>_<method>(c, ...) calls a method.
 * Setters and methods give NC_OK or an error (ncomprt.h), a method that gives a value that value;
 * getters 0, FALSE or "" when the run time has nothing. What a set or a call makes happen (a
 * grid's Click, an action's Execute) goes to the listener nctl_listen gave. Strings it gives
 * are NAppGUI's, good until the control changes.
 */

#ifndef NCOMPC_H
#define NCOMPC_H

#include "ncomprt.h"

#if defined(_MSC_VER)
#define NCOMP_INLINE static __inline
#else
#define NCOMP_INLINE static inline
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*---------------------------------------------------------------------------*/
/* TLabel (VB6's Label, .nform label): Text the user does not edit */

/* TLabel.Enabled */
NCOMP_INLINE bool_t ncomp_label_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_label_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TLabel.Visible */
NCOMP_INLINE bool_t ncomp_label_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_label_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TLabel.Caption */
NCOMP_INLINE const char_t *ncomp_label_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_label_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TLabel.Text */
NCOMP_INLINE const char_t *ncomp_label_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_label_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TButton (VB6's CommandButton, .nform button): A push button */

/* TButton.Enabled */
NCOMP_INLINE bool_t ncomp_button_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_button_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TButton.Visible */
NCOMP_INLINE bool_t ncomp_button_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_button_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TButton.Caption */
NCOMP_INLINE const char_t *ncomp_button_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_button_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TButton.Text */
NCOMP_INLINE const char_t *ncomp_button_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_button_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/* TButton.Value */
NCOMP_INLINE bool_t ncomp_button_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_button_value(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TCheckBox (VB6's CheckBox, .nform check): On or off */

/* TCheckBox.Enabled */
NCOMP_INLINE bool_t ncomp_check_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox.Visible */
NCOMP_INLINE bool_t ncomp_check_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox.Caption */
NCOMP_INLINE const char_t *ncomp_check_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_check_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox.Checked */
NCOMP_INLINE bool_t ncomp_check_get_checked(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check_checked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox.Text */
NCOMP_INLINE const char_t *ncomp_check_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_check_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/* TCheckBox.Value */
NCOMP_INLINE int32_t ncomp_check_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_check_value(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TCheckBox3 (VB6's CheckBox, .nform check3): On, off or mixed (Delphi's TCheckBox with AllowGrayed) */

/* TCheckBox3.Enabled */
NCOMP_INLINE bool_t ncomp_check3_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check3_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox3.Visible */
NCOMP_INLINE bool_t ncomp_check3_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check3_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox3.Caption */
NCOMP_INLINE const char_t *ncomp_check3_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_check3_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox3.Checked */
NCOMP_INLINE bool_t ncomp_check3_get_checked(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_check3_checked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), &v, &e), &e);
}

/* TCheckBox3.Text */
NCOMP_INLINE const char_t *ncomp_check3_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_check3_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/* TCheckBox3.Value */
NCOMP_INLINE int32_t ncomp_check3_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_check3_value(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TRadioButton (VB6's OptionButton, .nform radio): One of a group: the radio buttons of one layout */

/* TRadioButton.Enabled */
NCOMP_INLINE bool_t ncomp_radio_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radio_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TRadioButton.Visible */
NCOMP_INLINE bool_t ncomp_radio_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radio_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TRadioButton.Caption */
NCOMP_INLINE const char_t *ncomp_radio_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_radio_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TRadioButton.Checked */
NCOMP_INLINE bool_t ncomp_radio_get_checked(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radio_checked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), &v, &e), &e);
}

/* TRadioButton.Text */
NCOMP_INLINE const char_t *ncomp_radio_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_radio_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/* TRadioButton.Value */
NCOMP_INLINE bool_t ncomp_radio_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radio_value(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TEdit (VB6's TextBox, .nform edit): A line of text the user edits (or several, multiline) */

/* TEdit.Enabled */
NCOMP_INLINE bool_t ncomp_edit_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_edit_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TEdit.Visible */
NCOMP_INLINE bool_t ncomp_edit_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_edit_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TEdit.Text */
NCOMP_INLINE const char_t *ncomp_edit_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_edit_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

/* TEdit.ReadOnly */
NCOMP_INLINE bool_t ncomp_edit_get_readonly(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_edit_readonly(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_edit_locked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Locked", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TMaskEdit (VB6's MaskEdBox, .nform maskedit): An edit that takes only what its mask lets in (EditMask: 0 digit, L letter, A either, C any; lower case: may be left out) */

/* TMaskEdit.Enabled */
NCOMP_INLINE bool_t ncomp_maskedit_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_maskedit_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TMaskEdit.Visible */
NCOMP_INLINE bool_t ncomp_maskedit_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_maskedit_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TMaskEdit.Text */
NCOMP_INLINE const char_t *ncomp_maskedit_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_maskedit_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

/* TMaskEdit.ReadOnly */
NCOMP_INLINE bool_t ncomp_maskedit_get_readonly(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_maskedit_readonly(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), &v, &e), &e);
}

/* TMaskEdit.EditMask */
NCOMP_INLINE const char_t *ncomp_maskedit_get_editmask(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "EditMask", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_maskedit_editmask(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "EditMask", NCL_PASCAL), &v, &e), &e);
}

/* TMaskEdit.ClipText */
NCOMP_INLINE const char_t *ncomp_maskedit_get_cliptext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ClipText", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/* TMaskEdit.IsComplete */
NCOMP_INLINE bool_t ncomp_maskedit_get_iscomplete(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "IsComplete", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TComboBox (VB6's ComboBox, .nform combo): An edit with a list to choose from */

/* TComboBox.Enabled */
NCOMP_INLINE bool_t ncomp_combo_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_combo_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TComboBox.Visible */
NCOMP_INLINE bool_t ncomp_combo_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_combo_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TComboBox.Text */
NCOMP_INLINE const char_t *ncomp_combo_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_combo_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

/* TComboBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_combo_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_combo_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TComboBox.Items */
NCOMP_INLINE const char_t *ncomp_combo_get_items(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Items", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_combo_items(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Items", NCL_PASCAL), &v, &e), &e);
}

/* TComboBox.AddItem(Item: string) */
NCOMP_INLINE int ncomp_combo_additem(NCtl *c, const char_t *item)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(item);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TComboBox.Clear() */
NCOMP_INLINE int ncomp_combo_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TComboBox.RemoveItem(Index: Integer) */
NCOMP_INLINE int ncomp_combo_removeitem(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "RemoveItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TComboBox.ListCount */
NCOMP_INLINE int32_t ncomp_combo_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TComboBox.List */
NCOMP_INLINE const char_t *ncomp_combo_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TDropDownList (VB6's ComboBox, .nform popup): A list that drops down, one element chosen (Delphi's TComboBox with csDropDownList) */

/* TDropDownList.Enabled */
NCOMP_INLINE bool_t ncomp_popup_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_popup_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDropDownList.Visible */
NCOMP_INLINE bool_t ncomp_popup_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_popup_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDropDownList.ItemIndex */
NCOMP_INLINE int32_t ncomp_popup_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_popup_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TDropDownList.Items */
NCOMP_INLINE const char_t *ncomp_popup_get_items(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Items", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_popup_items(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Items", NCL_PASCAL), &v, &e), &e);
}

/* TDropDownList.AddItem(Item: string) */
NCOMP_INLINE int ncomp_popup_additem(NCtl *c, const char_t *item)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(item);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TDropDownList.Clear() */
NCOMP_INLINE int ncomp_popup_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TDropDownList.RemoveItem(Index: Integer) */
NCOMP_INLINE int ncomp_popup_removeitem(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "RemoveItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TDropDownList.ListCount */
NCOMP_INLINE int32_t ncomp_popup_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDropDownList.List */
NCOMP_INLINE const char_t *ncomp_popup_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TDropDownList.Text */
NCOMP_INLINE const char_t *ncomp_popup_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TListBox (VB6's ListBox, .nform listbox): A list of elements */

/* TListBox.Enabled */
NCOMP_INLINE bool_t ncomp_listbox_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_listbox_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TListBox.Visible */
NCOMP_INLINE bool_t ncomp_listbox_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_listbox_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TListBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_listbox_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_listbox_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TListBox.Items */
NCOMP_INLINE const char_t *ncomp_listbox_get_items(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Items", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_listbox_items(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Items", NCL_PASCAL), &v, &e), &e);
}

/* TListBox.AddItem(Item: string) */
NCOMP_INLINE int ncomp_listbox_additem(NCtl *c, const char_t *item)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(item);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TListBox.Clear() */
NCOMP_INLINE int ncomp_listbox_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TListBox.RemoveItem(Index: Integer) */
NCOMP_INLINE int ncomp_listbox_removeitem(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "RemoveItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TListBox.ListCount */
NCOMP_INLINE int32_t ncomp_listbox_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TListBox.List */
NCOMP_INLINE const char_t *ncomp_listbox_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TListBox.Text */
NCOMP_INLINE const char_t *ncomp_listbox_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TCheckListBox (VB6's ListBox, .nform checklistbox): A list of elements, each with a check box */

/* TCheckListBox.Enabled */
NCOMP_INLINE bool_t ncomp_checklistbox_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_checklistbox_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TCheckListBox.Visible */
NCOMP_INLINE bool_t ncomp_checklistbox_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_checklistbox_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TCheckListBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_checklistbox_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_checklistbox_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TCheckListBox.Items */
NCOMP_INLINE const char_t *ncomp_checklistbox_get_items(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Items", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_checklistbox_items(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Items", NCL_PASCAL), &v, &e), &e);
}

/* TCheckListBox.AddItem(Item: string) */
NCOMP_INLINE int ncomp_checklistbox_additem(NCtl *c, const char_t *item)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(item);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TCheckListBox.Clear() */
NCOMP_INLINE int ncomp_checklistbox_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TCheckListBox.RemoveItem(Index: Integer) */
NCOMP_INLINE int ncomp_checklistbox_removeitem(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "RemoveItem", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TCheckListBox.ListCount */
NCOMP_INLINE int32_t ncomp_checklistbox_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TCheckListBox.List */
NCOMP_INLINE const char_t *ncomp_checklistbox_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TCheckListBox.Text */
NCOMP_INLINE const char_t *ncomp_checklistbox_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TDriveComboBox (VB6's DriveListBox, .nform drivelist): The drives, to choose one */

/* TDriveComboBox.Enabled */
NCOMP_INLINE bool_t ncomp_drivelist_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_drivelist_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDriveComboBox.Visible */
NCOMP_INLINE bool_t ncomp_drivelist_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_drivelist_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDriveComboBox.Drive */
NCOMP_INLINE const char_t *ncomp_drivelist_get_drive(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Drive", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_drivelist_drive(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Drive", NCL_PASCAL), &v, &e), &e);
}

/* TDriveComboBox.List */
NCOMP_INLINE const char_t *ncomp_drivelist_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TDriveComboBox.ListCount */
NCOMP_INLINE int32_t ncomp_drivelist_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDriveComboBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_drivelist_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drivelist_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TDriveComboBox.Refresh() */
NCOMP_INLINE int ncomp_drivelist_refresh(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Refresh", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TDirectoryListBox (VB6's DirListBox, .nform dirlist): The folders down to one, and its folders */

/* TDirectoryListBox.Enabled */
NCOMP_INLINE bool_t ncomp_dirlist_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_dirlist_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDirectoryListBox.Visible */
NCOMP_INLINE bool_t ncomp_dirlist_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_dirlist_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDirectoryListBox.Directory */
NCOMP_INLINE const char_t *ncomp_dirlist_get_directory(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Directory", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_dirlist_directory(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Directory", NCL_PASCAL), &v, &e), &e);
}

/* TDirectoryListBox.List */
NCOMP_INLINE const char_t *ncomp_dirlist_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TDirectoryListBox.ListCount */
NCOMP_INLINE int32_t ncomp_dirlist_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDirectoryListBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_dirlist_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_dirlist_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TDirectoryListBox.Refresh() */
NCOMP_INLINE int ncomp_dirlist_refresh(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Refresh", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TFileListBox (VB6's FileListBox, .nform filelist): A folder's files */

/* TFileListBox.Enabled */
NCOMP_INLINE bool_t ncomp_filelist_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_filelist_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.Visible */
NCOMP_INLINE bool_t ncomp_filelist_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_filelist_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.Mask */
NCOMP_INLINE const char_t *ncomp_filelist_get_mask(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Mask", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_filelist_mask(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Mask", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.Directory */
NCOMP_INLINE const char_t *ncomp_filelist_get_directory(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Directory", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_filelist_directory(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Directory", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.FileName */
NCOMP_INLINE const char_t *ncomp_filelist_get_filename(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_filelist_filename(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.Selected */
NCOMP_INLINE bool_t ncomp_filelist_get_selected(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Selected", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_filelist_selected(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Selected", NCL_BASIC), &v, &e), &e);
}

/* TFileListBox.Hidden */
NCOMP_INLINE bool_t ncomp_filelist_get_hidden(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Hidden", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_filelist_hidden(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Hidden", NCL_BASIC), &v, &e), &e);
}

/* TFileListBox.System */
NCOMP_INLINE bool_t ncomp_filelist_get_system(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "System", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_filelist_system(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "System", NCL_BASIC), &v, &e), &e);
}

/* TFileListBox.List */
NCOMP_INLINE const char_t *ncomp_filelist_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/* TFileListBox.ListCount */
NCOMP_INLINE int32_t ncomp_filelist_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TFileListBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_filelist_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_filelist_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TFileListBox.Refresh() */
NCOMP_INLINE int ncomp_filelist_refresh(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Refresh", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TTrackBar (VB6's Slider, .nform slider): A value the user drags */

/* TTrackBar.Enabled */
NCOMP_INLINE bool_t ncomp_slider_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_slider_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TTrackBar.Visible */
NCOMP_INLINE bool_t ncomp_slider_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_slider_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TTrackBar.Position */
NCOMP_INLINE real64_t ncomp_slider_get_position(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Position", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_slider_position(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Position", NCL_PASCAL), &v, &e), &e);
}

/* TTrackBar.Min */
NCOMP_INLINE real64_t ncomp_slider_get_min(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Min", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_slider_min(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Min", NCL_PASCAL), &v, &e), &e);
}

/* TTrackBar.Max */
NCOMP_INLINE real64_t ncomp_slider_get_max(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Max", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_slider_max(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Max", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TScrollBar (VB6's HScrollBar, .nform scrollbar): A scroll bar, across or upright (Vertical) */

/* TScrollBar.Enabled */
NCOMP_INLINE bool_t ncomp_scrollbar_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_scrollbar_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.Visible */
NCOMP_INLINE bool_t ncomp_scrollbar_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_scrollbar_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.Min */
NCOMP_INLINE int32_t ncomp_scrollbar_get_min(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Min", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_min(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Min", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.Max */
NCOMP_INLINE int32_t ncomp_scrollbar_get_max(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Max", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_max(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Max", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.Position */
NCOMP_INLINE int32_t ncomp_scrollbar_get_position(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Position", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_position(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Position", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.SmallChange */
NCOMP_INLINE int32_t ncomp_scrollbar_get_smallchange(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "SmallChange", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_smallchange(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SmallChange", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.LargeChange */
NCOMP_INLINE int32_t ncomp_scrollbar_get_largechange(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "LargeChange", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_largechange(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "LargeChange", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBar.PageSize */
NCOMP_INLINE int32_t ncomp_scrollbar_get_pagesize(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "PageSize", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_scrollbar_pagesize(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "PageSize", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TUpDown (VB6's UpDown, .nform updown): Two arrows, up and down */

/* TUpDown.Enabled */
NCOMP_INLINE bool_t ncomp_updown_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_updown_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TUpDown.Visible */
NCOMP_INLINE bool_t ncomp_updown_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_updown_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TRichEdit (VB6's RichTextBox, .nform richedit): Text of many lines in fonts, sizes and colours */

/* TRichEdit.Enabled */
NCOMP_INLINE bool_t ncomp_richedit_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_richedit_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TRichEdit.Visible */
NCOMP_INLINE bool_t ncomp_richedit_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_richedit_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TRichEdit.Text */
NCOMP_INLINE const char_t *ncomp_richedit_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_richedit_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_selattributes_name(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelAttributes.Name", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_selattributes_size(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelAttributes.Size", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_selattributes_bold(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelAttributes.Bold", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_selattributes_italic(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelAttributes.Italic", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_selattributes_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelAttributes.Color", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_richedit_seltext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SelText", NCL_PASCAL), &v, &e), &e);
}

/* TRichEdit.Append(Text: string) */
NCOMP_INLINE int ncomp_richedit_append(NCtl *c, const char_t *text)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(text);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Append", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TRichEdit.Select(Start, Length: Integer) */
NCOMP_INLINE int ncomp_richedit_select(NCtl *c, int32_t start, int32_t length)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(start);
    a[1] = ncval_int(length);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Select", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/* TRichEdit.ApplyToSelection() */
NCOMP_INLINE int ncomp_richedit_applytoselection(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "ApplyToSelection", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TRichEdit.Clear() */
NCOMP_INLINE int ncomp_richedit_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TMemo (VB6's TextView, .nform textview): Text of many lines */

/* TMemo.Enabled */
NCOMP_INLINE bool_t ncomp_textview_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_textview_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TMemo.Visible */
NCOMP_INLINE bool_t ncomp_textview_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_textview_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TMemo.Text */
NCOMP_INLINE const char_t *ncomp_textview_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_textview_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_textview_locked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Locked", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TProgressBar (VB6's ProgressBar, .nform progress): How far something has got */

/* TProgressBar.Enabled */
NCOMP_INLINE bool_t ncomp_progress_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_progress_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TProgressBar.Visible */
NCOMP_INLINE bool_t ncomp_progress_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_progress_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TProgressBar.Position */
NCOMP_INLINE real64_t ncomp_progress_get_position(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Position", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_progress_position(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Position", NCL_PASCAL), &v, &e), &e);
}

/* TProgressBar.Min */
NCOMP_INLINE real64_t ncomp_progress_get_min(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Min", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_progress_min(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Min", NCL_PASCAL), &v, &e), &e);
}

/* TProgressBar.Max */
NCOMP_INLINE real64_t ncomp_progress_get_max(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Max", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_progress_max(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Max", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TImage (VB6's Image, .nform imageview): A picture */

/* TImage.Enabled */
NCOMP_INLINE bool_t ncomp_imageview_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_imageview_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TImage.Visible */
NCOMP_INLINE bool_t ncomp_imageview_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_imageview_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TImage.Picture */
NCOMP_INLINE const char_t *ncomp_imageview_get_picture(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Picture", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_imageview_picture(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Picture", NCL_PASCAL), &v, &e), &e);
}

/* TImage.Stretch */
NCOMP_INLINE bool_t ncomp_imageview_get_stretch(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Stretch", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_imageview_stretch(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Stretch", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TPictureBox (VB6's PictureBox, .nform picture): A picture, a colour, and what the program draws */

/* TPictureBox.Enabled */
NCOMP_INLINE bool_t ncomp_picture_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_picture_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TPictureBox.Visible */
NCOMP_INLINE bool_t ncomp_picture_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_picture_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TPictureBox.Picture */
NCOMP_INLINE const char_t *ncomp_picture_get_picture(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Picture", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_picture_picture(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Picture", NCL_PASCAL), &v, &e), &e);
}

/* TPictureBox.Font.Color */
NCOMP_INLINE uint32_t ncomp_picture_get_font_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_picture_font_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Color", NCL_PASCAL), &v, &e), &e);
}

/* TPictureBox.Color */
NCOMP_INLINE uint32_t ncomp_picture_get_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_picture_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Color", NCL_PASCAL), &v, &e), &e);
}

/* TPictureBox.Cls() */
NCOMP_INLINE int ncomp_picture_cls(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Cls", NCL_BASIC), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.PSet(X, Y: Single; Color: Integer = -1) */
NCOMP_INLINE int ncomp_picture_pset(NCtl *c, real64_t x, real64_t y, int32_t color)
{
    NCVal a[3], v;
    uint32_t e;
    int r;
    a[0] = ncval_real(x);
    a[1] = ncval_real(y);
    a[2] = ncval_int(color);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "PSet", NCL_BASIC), a, 3, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.Line(X1, Y1, X2, Y2: Single; Color: Integer = -1) */
NCOMP_INLINE int ncomp_picture_line(NCtl *c, real64_t x1, real64_t y1, real64_t x2, real64_t y2, int32_t color)
{
    NCVal a[5], v;
    uint32_t e;
    int r;
    a[0] = ncval_real(x1);
    a[1] = ncval_real(y1);
    a[2] = ncval_real(x2);
    a[3] = ncval_real(y2);
    a[4] = ncval_int(color);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Line", NCL_BASIC), a, 5, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.Circle(X, Y, Radius: Single; Color: Integer = -1) */
NCOMP_INLINE int ncomp_picture_circle(NCtl *c, real64_t x, real64_t y, real64_t radius, int32_t color)
{
    NCVal a[4], v;
    uint32_t e;
    int r;
    a[0] = ncval_real(x);
    a[1] = ncval_real(y);
    a[2] = ncval_real(radius);
    a[3] = ncval_int(color);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Circle", NCL_BASIC), a, 4, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.Print(Text: string) */
NCOMP_INLINE int ncomp_picture_print(NCtl *c, const char_t *text)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(text);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Print", NCL_BASIC), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.Refresh() */
NCOMP_INLINE int ncomp_picture_refresh(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Refresh", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TPictureBox.FillColor */
NCOMP_INLINE uint32_t ncomp_picture_get_fillcolor(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FillColor", NCL_BASIC), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_picture_fillcolor(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FillColor", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.FillStyle */
NCOMP_INLINE int32_t ncomp_picture_get_fillstyle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FillStyle", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_picture_fillstyle(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FillStyle", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.DrawWidth */
NCOMP_INLINE int32_t ncomp_picture_get_drawwidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DrawWidth", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_picture_drawwidth(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DrawWidth", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.CurrentX */
NCOMP_INLINE real64_t ncomp_picture_get_currentx(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "CurrentX", NCL_BASIC), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_picture_currentx(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "CurrentX", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.CurrentY */
NCOMP_INLINE real64_t ncomp_picture_get_currenty(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "CurrentY", NCL_BASIC), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_picture_currenty(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "CurrentY", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.ScaleWidth */
NCOMP_INLINE real64_t ncomp_picture_get_scalewidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ScaleWidth", NCL_BASIC), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

/* TPictureBox.ScaleHeight */
NCOMP_INLINE real64_t ncomp_picture_get_scaleheight(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ScaleHeight", NCL_BASIC), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

/* TPictureBox.AutoRedraw */
NCOMP_INLINE bool_t ncomp_picture_get_autoredraw(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "AutoRedraw", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_picture_autoredraw(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "AutoRedraw", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.FontSize */
NCOMP_INLINE real64_t ncomp_picture_get_fontsize(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FontSize", NCL_BASIC), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_picture_fontsize(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FontSize", NCL_BASIC), &v, &e), &e);
}

/* TPictureBox.FontBold */
NCOMP_INLINE bool_t ncomp_picture_get_fontbold(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FontBold", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_picture_fontbold(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FontBold", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TShape (VB6's Shape, .nform shape): A rectangle, a square, an oval or a circle */

/* TShape.Enabled */
NCOMP_INLINE bool_t ncomp_shape_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_shape_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TShape.Visible */
NCOMP_INLINE bool_t ncomp_shape_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_shape_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TShape.Shape */
NCOMP_INLINE const char_t *ncomp_shape_get_shape(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Shape", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_shape_shape(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Shape", NCL_PASCAL), &v, &e), &e);
}

/* TShape.Pen.Color */
NCOMP_INLINE uint32_t ncomp_shape_get_pen_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Pen.Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_shape_pen_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Pen.Color", NCL_PASCAL), &v, &e), &e);
}

/* TShape.Brush.Color */
NCOMP_INLINE uint32_t ncomp_shape_get_brush_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Brush.Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_shape_brush_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Brush.Color", NCL_PASCAL), &v, &e), &e);
}

/* TShape.Pen.Width */
NCOMP_INLINE real64_t ncomp_shape_get_pen_width(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Pen.Width", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_shape_pen_width(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Pen.Width", NCL_PASCAL), &v, &e), &e);
}

/* TShape.FillStyle */
NCOMP_INLINE int32_t ncomp_shape_get_fillstyle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FillStyle", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_shape_fillstyle(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FillStyle", NCL_BASIC), &v, &e), &e);
}

/* TShape.BackColor */
NCOMP_INLINE uint32_t ncomp_shape_get_backcolor(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "BackColor", NCL_BASIC), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_shape_backcolor(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "BackColor", NCL_BASIC), &v, &e), &e);
}

/* TShape.BackStyle */
NCOMP_INLINE int32_t ncomp_shape_get_backstyle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "BackStyle", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_shape_backstyle(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "BackStyle", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TListView (VB6's TableView, .nform tableview): Rows and columns */

/* TListView.Enabled */
NCOMP_INLINE bool_t ncomp_tableview_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_tableview_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TListView.Visible */
NCOMP_INLINE bool_t ncomp_tableview_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_tableview_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TWebBrowser (VB6's WebBrowser, .nform webview): A web page */

/* TWebBrowser.Enabled */
NCOMP_INLINE bool_t ncomp_webview_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_webview_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TWebBrowser.Visible */
NCOMP_INLINE bool_t ncomp_webview_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_webview_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TWebBrowser.Navigate(URL: string) */
NCOMP_INLINE int ncomp_webview_navigate(NCtl *c, const char_t *url)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(url);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Navigate", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TPaintBox (VB6's View, .nform view): A surface the program draws (its OnDraw) */

/* TPaintBox.Enabled */
NCOMP_INLINE bool_t ncomp_view_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_view_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TPaintBox.Visible */
NCOMP_INLINE bool_t ncomp_view_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_view_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* THLine (VB6's Line, .nform hline): A horizontal line */

/* THLine.Enabled */
NCOMP_INLINE bool_t ncomp_hline_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_hline_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* THLine.Visible */
NCOMP_INLINE bool_t ncomp_hline_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_hline_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TVLine (VB6's Line, .nform vline): A vertical line */

/* TVLine.Enabled */
NCOMP_INLINE bool_t ncomp_vline_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_vline_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TVLine.Visible */
NCOMP_INLINE bool_t ncomp_vline_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_vline_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TLine (VB6's Line, .nform line): A line from X1, Y1 to X2, Y2 */

/* TLine.Enabled */
NCOMP_INLINE bool_t ncomp_line_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_line_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TLine.Visible */
NCOMP_INLINE bool_t ncomp_line_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_line_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TLine.X1 */
NCOMP_INLINE real64_t ncomp_line_get_x1(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "X1", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_line_x1(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "X1", NCL_PASCAL), &v, &e), &e);
}

/* TLine.Y1 */
NCOMP_INLINE real64_t ncomp_line_get_y1(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Y1", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_line_y1(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Y1", NCL_PASCAL), &v, &e), &e);
}

/* TLine.X2 */
NCOMP_INLINE real64_t ncomp_line_get_x2(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "X2", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_line_x2(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "X2", NCL_PASCAL), &v, &e), &e);
}

/* TLine.Y2 */
NCOMP_INLINE real64_t ncomp_line_get_y2(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Y2", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_line_y2(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Y2", NCL_PASCAL), &v, &e), &e);
}

/* TLine.Pen.Color */
NCOMP_INLINE uint32_t ncomp_line_get_pen_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Pen.Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_line_pen_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Pen.Color", NCL_PASCAL), &v, &e), &e);
}

/* TLine.Pen.Width */
NCOMP_INLINE real64_t ncomp_line_get_pen_width(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Pen.Width", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_line_pen_width(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Pen.Width", NCL_PASCAL), &v, &e), &e);
}

/* TLine.BorderStyle */
NCOMP_INLINE int32_t ncomp_line_get_borderstyle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "BorderStyle", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_line_borderstyle(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "BorderStyle", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TDataControl (VB6's Data, .nform data): Four buttons that go through records: first, previous, next, last */

/* TDataControl.Enabled */
NCOMP_INLINE bool_t ncomp_data_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_data_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDataControl.Visible */
NCOMP_INLINE bool_t ncomp_data_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_data_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDataControl.Caption */
NCOMP_INLINE const char_t *ncomp_data_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_data_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TDataControl.Button */
NCOMP_INLINE int32_t ncomp_data_get_button(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Button", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/*---------------------------------------------------------------------------*/
/* TUserControl (VB6's UserControl, .nform usercontrol): A control of the program's own (gxBasic's .ctl) */

/* TUserControl.Enabled */
NCOMP_INLINE bool_t ncomp_usercontrol_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_usercontrol_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TUserControl.Visible */
NCOMP_INLINE bool_t ncomp_usercontrol_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_usercontrol_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TMenuItem (VB6's Menu, .nform item): A menu of the menu bar, or an item of one */

/* TMenuItem.Enabled */
NCOMP_INLINE bool_t ncomp_item_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_item_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TMenuItem.Visible */
NCOMP_INLINE bool_t ncomp_item_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_item_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TMenuItem.Caption */
NCOMP_INLINE const char_t *ncomp_item_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_item_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TMenuItem.Checked */
NCOMP_INLINE bool_t ncomp_item_get_checked(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_item_checked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Checked", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TTimer (VB6's Timer, .nform timer): Calls its OnTimer every Interval milliseconds */

/* TTimer.Enabled */
NCOMP_INLINE bool_t ncomp_timer_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_timer_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TTimer.Interval */
NCOMP_INLINE int32_t ncomp_timer_get_interval(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Interval", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_timer_interval(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Interval", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TOpenDialog (VB6's OpenDialog, .nform opendialog): The system's dialog to choose a file to open */

/* TOpenDialog.Title */
NCOMP_INLINE const char_t *ncomp_opendialog_get_title(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Title", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_opendialog_title(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Title", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.Filter */
NCOMP_INLINE const char_t *ncomp_opendialog_get_filter(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Filter", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_opendialog_filter(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Filter", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.FilterIndex */
NCOMP_INLINE int32_t ncomp_opendialog_get_filterindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FilterIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_opendialog_filterindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FilterIndex", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.InitialDir */
NCOMP_INLINE const char_t *ncomp_opendialog_get_initialdir(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_opendialog_initialdir(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.DefaultExt */
NCOMP_INLINE const char_t *ncomp_opendialog_get_defaultext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultExt", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_opendialog_defaultext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultExt", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.FileName */
NCOMP_INLINE const char_t *ncomp_opendialog_get_filename(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_opendialog_filename(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), &v, &e), &e);
}

/* TOpenDialog.FileTitle */
NCOMP_INLINE const char_t *ncomp_opendialog_get_filetitle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileTitle", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/* TOpenDialog.Execute() */
NCOMP_INLINE bool_t ncomp_opendialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TSaveDialog (VB6's SaveDialog, .nform savedialog): The system's dialog to choose where to save a file */

/* TSaveDialog.Title */
NCOMP_INLINE const char_t *ncomp_savedialog_get_title(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Title", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_savedialog_title(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Title", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.Filter */
NCOMP_INLINE const char_t *ncomp_savedialog_get_filter(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Filter", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_savedialog_filter(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Filter", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.FilterIndex */
NCOMP_INLINE int32_t ncomp_savedialog_get_filterindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FilterIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_savedialog_filterindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FilterIndex", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.InitialDir */
NCOMP_INLINE const char_t *ncomp_savedialog_get_initialdir(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_savedialog_initialdir(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.DefaultExt */
NCOMP_INLINE const char_t *ncomp_savedialog_get_defaultext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultExt", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_savedialog_defaultext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultExt", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.FileName */
NCOMP_INLINE const char_t *ncomp_savedialog_get_filename(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_savedialog_filename(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), &v, &e), &e);
}

/* TSaveDialog.FileTitle */
NCOMP_INLINE const char_t *ncomp_savedialog_get_filetitle(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileTitle", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/* TSaveDialog.Execute() */
NCOMP_INLINE bool_t ncomp_savedialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TSelectDirectoryDialog (VB6's FolderDialog, .nform folderdialog): The system's dialog to choose a folder */

/* TSelectDirectoryDialog.Title */
NCOMP_INLINE const char_t *ncomp_folderdialog_get_title(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Title", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_folderdialog_title(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Title", NCL_PASCAL), &v, &e), &e);
}

/* TSelectDirectoryDialog.InitialDir */
NCOMP_INLINE const char_t *ncomp_folderdialog_get_initialdir(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_folderdialog_initialdir(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "InitialDir", NCL_PASCAL), &v, &e), &e);
}

/* TSelectDirectoryDialog.FileName */
NCOMP_INLINE const char_t *ncomp_folderdialog_get_filename(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_folderdialog_filename(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FileName", NCL_PASCAL), &v, &e), &e);
}

/* TSelectDirectoryDialog.Execute() */
NCOMP_INLINE bool_t ncomp_folderdialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TColorDialog (VB6's ColorDialog, .nform colordialog): The system's dialog to choose a colour */

/* TColorDialog.Color */
NCOMP_INLINE uint32_t ncomp_colordialog_get_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_colordialog_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Color", NCL_PASCAL), &v, &e), &e);
}

/* TColorDialog.Execute() */
NCOMP_INLINE bool_t ncomp_colordialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TFontDialog (VB6's FontDialog, .nform fontdialog): The system's dialog to choose a font */

/* TFontDialog.Font.Name */
NCOMP_INLINE const char_t *ncomp_fontdialog_get_font_name(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Name", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_fontdialog_font_name(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Name", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.Size */
NCOMP_INLINE real64_t ncomp_fontdialog_get_font_size(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Size", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_fontdialog_font_size(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Size", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.Bold */
NCOMP_INLINE bool_t ncomp_fontdialog_get_font_bold(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Bold", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_fontdialog_font_bold(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Bold", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.Italic */
NCOMP_INLINE bool_t ncomp_fontdialog_get_font_italic(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Italic", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_fontdialog_font_italic(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Italic", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.Underline */
NCOMP_INLINE bool_t ncomp_fontdialog_get_font_underline(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Underline", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_fontdialog_font_underline(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Underline", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.StrikeOut */
NCOMP_INLINE bool_t ncomp_fontdialog_get_font_strikeout(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.StrikeOut", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_fontdialog_font_strikeout(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.StrikeOut", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Font.Color */
NCOMP_INLINE uint32_t ncomp_fontdialog_get_font_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Font.Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_fontdialog_font_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Font.Color", NCL_PASCAL), &v, &e), &e);
}

/* TFontDialog.Execute() */
NCOMP_INLINE bool_t ncomp_fontdialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TFindDialog (VB6's FindDialog, .nform finddialog): Asks what to find; OnFind as the user asks for the next one */

/* TFindDialog.FindText */
NCOMP_INLINE const char_t *ncomp_finddialog_get_findtext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FindText", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_finddialog_findtext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FindText", NCL_PASCAL), &v, &e), &e);
}

/* TFindDialog.MatchCase */
NCOMP_INLINE bool_t ncomp_finddialog_get_matchcase(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "MatchCase", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_finddialog_matchcase(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "MatchCase", NCL_PASCAL), &v, &e), &e);
}

/* TFindDialog.WholeWord */
NCOMP_INLINE bool_t ncomp_finddialog_get_wholeword(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "WholeWord", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_finddialog_wholeword(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "WholeWord", NCL_PASCAL), &v, &e), &e);
}

/* TFindDialog.Up */
NCOMP_INLINE bool_t ncomp_finddialog_get_up(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Up", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_finddialog_up(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Up", NCL_PASCAL), &v, &e), &e);
}

/* TFindDialog.Execute() */
NCOMP_INLINE bool_t ncomp_finddialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/* TFindDialog.CloseDialog() */
NCOMP_INLINE int ncomp_finddialog_closedialog(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "CloseDialog", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TReplaceDialog (VB6's ReplaceDialog, .nform replacedialog): Asks what to find and what to put instead; OnFind, OnReplace */

/* TReplaceDialog.FindText */
NCOMP_INLINE const char_t *ncomp_replacedialog_get_findtext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FindText", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_replacedialog_findtext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FindText", NCL_PASCAL), &v, &e), &e);
}

/* TReplaceDialog.MatchCase */
NCOMP_INLINE bool_t ncomp_replacedialog_get_matchcase(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "MatchCase", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_replacedialog_matchcase(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "MatchCase", NCL_PASCAL), &v, &e), &e);
}

/* TReplaceDialog.WholeWord */
NCOMP_INLINE bool_t ncomp_replacedialog_get_wholeword(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "WholeWord", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_replacedialog_wholeword(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "WholeWord", NCL_PASCAL), &v, &e), &e);
}

/* TReplaceDialog.Up */
NCOMP_INLINE bool_t ncomp_replacedialog_get_up(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Up", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_replacedialog_up(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Up", NCL_PASCAL), &v, &e), &e);
}

/* TReplaceDialog.Execute() */
NCOMP_INLINE bool_t ncomp_replacedialog_execute(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 0, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/* TReplaceDialog.CloseDialog() */
NCOMP_INLINE int ncomp_replacedialog_closedialog(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "CloseDialog", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/* TReplaceDialog.ReplaceText */
NCOMP_INLINE const char_t *ncomp_replacedialog_get_replacetext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ReplaceText", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_replacedialog_replacetext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ReplaceText", NCL_PASCAL), &v, &e), &e);
}

/* TReplaceDialog.ReplaceAll */
NCOMP_INLINE bool_t ncomp_replacedialog_get_replaceall(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ReplaceAll", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/*---------------------------------------------------------------------------*/
/* TImageList (VB6's ImageList, .nform imagelist): Pictures by index */

/* TImageList.Count */
NCOMP_INLINE int32_t ncomp_imagelist_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TImageList.FileNames */
NCOMP_INLINE const char_t *ncomp_imagelist_get_filenames(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "FileNames", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TImageList.Add(FileName: string) */
NCOMP_INLINE int32_t ncomp_imagelist_add(NCtl *c, const char_t *filename)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(filename);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Add", NCL_PASCAL), a, 1, &v, &e), &e);
    return r == NC_OK ? (int32_t)v.i : 0;
}

/* TImageList.Delete(Index: Integer) */
NCOMP_INLINE int ncomp_imagelist_delete(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Delete", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TImageList.Clear() */
NCOMP_INLINE int ncomp_imagelist_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TActionList (VB6's ActionList, .nform actionlist): Named actions, each enabled or not; OnExecute runs them */

/* TActionList.Count */
NCOMP_INLINE int32_t ncomp_actionlist_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TActionList.ActionNames */
NCOMP_INLINE const char_t *ncomp_actionlist_get_actionnames(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "ActionNames", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TActionList.ActionName */
NCOMP_INLINE const char_t *ncomp_actionlist_get_actionname(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ActionName", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/* TActionList.Execute(Name: string) */
NCOMP_INLINE bool_t ncomp_actionlist_execute(NCtl *c, const char_t *name)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(name);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Execute", NCL_PASCAL), a, 1, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/* TActionList.SetEnabled(Name: string; Value: Boolean) */
NCOMP_INLINE int ncomp_actionlist_setenabled(NCtl *c, const char_t *name, bool_t value)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(name);
    a[1] = ncval_bool(value);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "SetEnabled", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/* TActionList.IsEnabled(Name: string) */
NCOMP_INLINE bool_t ncomp_actionlist_isenabled(NCtl *c, const char_t *name)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(name);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "IsEnabled", NCL_PASCAL), a, 1, &v, &e), &e);
    return r == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

/* TActionList.Add(Name: string) */
NCOMP_INLINE int ncomp_actionlist_add(NCtl *c, const char_t *name)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(name);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Add", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TPopupMenu (VB6's PopupMenu, .nform popupmenu): A menu of its own items, shown where the program says (Popup); each item's Click as for the menu bar's */

/* TPopupMenu.Count */
NCOMP_INLINE int32_t ncomp_popupmenu_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TPopupMenu.Popup(X: Integer; Y: Integer) */
NCOMP_INLINE int ncomp_popupmenu_popup(NCtl *c, int32_t x, int32_t y)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(x);
    a[1] = ncval_int(y);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Popup", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/* TPopupMenu.PopupAtCursor() */
NCOMP_INLINE int ncomp_popupmenu_popupatcursor(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "PopupAtCursor", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TPanel (VB6's Panel, .nform panel): A framed area with its own layout */

/* TPanel.Enabled */
NCOMP_INLINE bool_t ncomp_panel_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_panel_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TPanel.Visible */
NCOMP_INLINE bool_t ncomp_panel_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_panel_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TPanel.Color */
NCOMP_INLINE uint32_t ncomp_panel_get_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_panel_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Color", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TGroupBox (VB6's Frame, .nform groupbox): A titled frame around its own layout (VB6's Frame) */

/* TGroupBox.Enabled */
NCOMP_INLINE bool_t ncomp_groupbox_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_groupbox_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TGroupBox.Visible */
NCOMP_INLINE bool_t ncomp_groupbox_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_groupbox_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TGroupBox.Caption */
NCOMP_INLINE const char_t *ncomp_groupbox_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_groupbox_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TScrollBox (VB6's ScrollBox, .nform scrollbox): Its own layout, larger than its place, scrolled */

/* TScrollBox.Enabled */
NCOMP_INLINE bool_t ncomp_scrollbox_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_scrollbox_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TScrollBox.Visible */
NCOMP_INLINE bool_t ncomp_scrollbox_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_scrollbox_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TToolBar (VB6's Toolbar, .nform toolbar): A row of tool buttons (speed buttons) in its own layout */

/* TToolBar.Enabled */
NCOMP_INLINE bool_t ncomp_toolbar_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_toolbar_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TToolBar.Visible */
NCOMP_INLINE bool_t ncomp_toolbar_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_toolbar_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TToolBar.Color */
NCOMP_INLINE uint32_t ncomp_toolbar_get_color(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Color", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_toolbar_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Color", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TRadioGroup (VB6's RadioGroup, .nform radiogroup): Radio buttons from its items, in a titled frame */

/* TRadioGroup.Enabled */
NCOMP_INLINE bool_t ncomp_radiogroup_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radiogroup_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TRadioGroup.Visible */
NCOMP_INLINE bool_t ncomp_radiogroup_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_radiogroup_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TRadioGroup.Caption */
NCOMP_INLINE const char_t *ncomp_radiogroup_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_radiogroup_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TRadioGroup.ItemIndex */
NCOMP_INLINE int32_t ncomp_radiogroup_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_radiogroup_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TRadioGroup.ListCount */
NCOMP_INLINE int32_t ncomp_radiogroup_get_listcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ListCount", NCL_BASIC), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TRadioGroup.List */
NCOMP_INLINE const char_t *ncomp_radiogroup_get_list(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "List", NCL_BASIC), a, 1, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TTabControl (VB6's TabControl, .nform tabcontrol): Tabs over one layout; OnChange as the user picks one */

/* TTabControl.Enabled */
NCOMP_INLINE bool_t ncomp_tabcontrol_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_tabcontrol_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TTabControl.Visible */
NCOMP_INLINE bool_t ncomp_tabcontrol_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_tabcontrol_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TTabControl.TabIndex */
NCOMP_INLINE int32_t ncomp_tabcontrol_get_tabindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "TabIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_tabcontrol_tabindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "TabIndex", NCL_PASCAL), &v, &e), &e);
}

/* TTabControl.TabCount */
NCOMP_INLINE int32_t ncomp_tabcontrol_get_tabcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "TabCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TTabControl.TabText */
NCOMP_INLINE const char_t *ncomp_tabcontrol_get_tabtext(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "TabText", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/*---------------------------------------------------------------------------*/
/* TPageControl (VB6's TabStrip, .nform pagecontrol): Pages under tabs: each column of its layout is a page */

/* TPageControl.Enabled */
NCOMP_INLINE bool_t ncomp_pagecontrol_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_pagecontrol_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TPageControl.Visible */
NCOMP_INLINE bool_t ncomp_pagecontrol_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_pagecontrol_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TPageControl.ActivePageIndex */
NCOMP_INLINE int32_t ncomp_pagecontrol_get_activepageindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ActivePageIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_pagecontrol_activepageindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ActivePageIndex", NCL_PASCAL), &v, &e), &e);
}

/* TPageControl.PageCount */
NCOMP_INLINE int32_t ncomp_pagecontrol_get_pagecount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "PageCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/*---------------------------------------------------------------------------*/
/* TSplitter (VB6's Splitter, .nform splitter): Its layout's two cells (two columns or two rows) with a bar between them the user drags; Position: the first one's size */

/* TSplitter.Enabled */
NCOMP_INLINE bool_t ncomp_splitter_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_splitter_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TSplitter.Visible */
NCOMP_INLINE bool_t ncomp_splitter_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_splitter_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TSplitter.Position */
NCOMP_INLINE int32_t ncomp_splitter_get_position(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Position", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_splitter_position(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Position", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TBevel (VB6's Bevel, .nform bevel): A sunken or raised line or box */

/* TBevel.Enabled */
NCOMP_INLINE bool_t ncomp_bevel_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_bevel_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TBevel.Visible */
NCOMP_INLINE bool_t ncomp_bevel_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_bevel_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TBevel.Shape */
NCOMP_INLINE const char_t *ncomp_bevel_get_shape(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Shape", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_bevel_shape(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Shape", NCL_PASCAL), &v, &e), &e);
}

/* TBevel.Style */
NCOMP_INLINE const char_t *ncomp_bevel_get_style(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Style", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_bevel_style(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Style", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* THeaderControl (VB6's HeaderControl, .nform headercontrol): Column titles in sections; OnClick tells which (ClickedSection) */

/* THeaderControl.Enabled */
NCOMP_INLINE bool_t ncomp_headercontrol_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_headercontrol_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* THeaderControl.Visible */
NCOMP_INLINE bool_t ncomp_headercontrol_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_headercontrol_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* THeaderControl.SectionCount */
NCOMP_INLINE int32_t ncomp_headercontrol_get_sectioncount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "SectionCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* THeaderControl.SectionText */
NCOMP_INLINE const char_t *ncomp_headercontrol_get_sectiontext(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "SectionText", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* THeaderControl.ClickedSection */
NCOMP_INLINE int32_t ncomp_headercontrol_get_clickedsection(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ClickedSection", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* THeaderControl.AddSection(Text: string) */
NCOMP_INLINE int ncomp_headercontrol_addsection(NCtl *c, const char_t *text)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(text);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddSection", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* THeaderControl.ClearSections() */
NCOMP_INLINE int ncomp_headercontrol_clearsections(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "ClearSections", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TStringGrid (VB6's StringGrid, .nform stringgrid): Rows and columns of text; a click or an arrow key chooses a cell */

/* TStringGrid.Enabled */
NCOMP_INLINE bool_t ncomp_stringgrid_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_stringgrid_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.Visible */
NCOMP_INLINE bool_t ncomp_stringgrid_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_stringgrid_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.ColCount */
NCOMP_INLINE int32_t ncomp_stringgrid_get_colcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ColCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_colcount(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ColCount", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.RowCount */
NCOMP_INLINE int32_t ncomp_stringgrid_get_rowcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "RowCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_rowcount(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "RowCount", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.FixedCols */
NCOMP_INLINE int32_t ncomp_stringgrid_get_fixedcols(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FixedCols", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_fixedcols(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FixedCols", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.FixedRows */
NCOMP_INLINE int32_t ncomp_stringgrid_get_fixedrows(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FixedRows", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_fixedrows(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FixedRows", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.Col */
NCOMP_INLINE int32_t ncomp_stringgrid_get_col(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Col", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_col(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Col", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.Row */
NCOMP_INLINE int32_t ncomp_stringgrid_get_row(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Row", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_stringgrid_row(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Row", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.DefaultColWidth */
NCOMP_INLINE real64_t ncomp_stringgrid_get_defaultcolwidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_stringgrid_defaultcolwidth(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.DefaultRowHeight */
NCOMP_INLINE real64_t ncomp_stringgrid_get_defaultrowheight(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_stringgrid_defaultrowheight(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), &v, &e), &e);
}

/* TStringGrid.Cells */
NCOMP_INLINE const char_t *ncomp_stringgrid_get_cells(NCtl *c, int32_t acol, int32_t arow)
{
    NCVal a[2], v;
    a[0] = ncval_int(acol);
    a[1] = ncval_int(arow);
    return nctl_get(c, ncomp_member(c->comp, "Cells", NCL_PASCAL), a, 2, &v) == NC_OK ? v.s : "";
}

/* TStringGrid.SetCell(ACol, ARow: Integer; Value: string) */
NCOMP_INLINE int ncomp_stringgrid_setcell(NCtl *c, int32_t acol, int32_t arow, const char_t *value)
{
    NCVal a[3], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(acol);
    a[1] = ncval_int(arow);
    a[2] = ncval_str(value);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "SetCell", NCL_PASCAL), a, 3, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TDrawGrid (VB6's DrawGrid, .nform drawgrid): Rows and columns the program draws, a cell at a time (OnDrawCell) */

/* TDrawGrid.Enabled */
NCOMP_INLINE bool_t ncomp_drawgrid_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_drawgrid_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.Visible */
NCOMP_INLINE bool_t ncomp_drawgrid_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_drawgrid_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.ColCount */
NCOMP_INLINE int32_t ncomp_drawgrid_get_colcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ColCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_colcount(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ColCount", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.RowCount */
NCOMP_INLINE int32_t ncomp_drawgrid_get_rowcount(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "RowCount", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_rowcount(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "RowCount", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.FixedCols */
NCOMP_INLINE int32_t ncomp_drawgrid_get_fixedcols(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FixedCols", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_fixedcols(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FixedCols", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.FixedRows */
NCOMP_INLINE int32_t ncomp_drawgrid_get_fixedrows(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FixedRows", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_fixedrows(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FixedRows", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.Col */
NCOMP_INLINE int32_t ncomp_drawgrid_get_col(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Col", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_col(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Col", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.Row */
NCOMP_INLINE int32_t ncomp_drawgrid_get_row(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Row", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_drawgrid_row(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Row", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.DefaultColWidth */
NCOMP_INLINE real64_t ncomp_drawgrid_get_defaultcolwidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_drawgrid_defaultcolwidth(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.DefaultRowHeight */
NCOMP_INLINE real64_t ncomp_drawgrid_get_defaultrowheight(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_drawgrid_defaultrowheight(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.DrawCol */
NCOMP_INLINE int32_t ncomp_drawgrid_get_drawcol(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DrawCol", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDrawGrid.DrawRow */
NCOMP_INLINE int32_t ncomp_drawgrid_get_drawrow(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DrawRow", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDrawGrid.CellWidth */
NCOMP_INLINE real64_t ncomp_drawgrid_get_cellwidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "CellWidth", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

/* TDrawGrid.CellHeight */
NCOMP_INLINE real64_t ncomp_drawgrid_get_cellheight(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "CellHeight", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_drawgrid_canvas_font_color(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Canvas.Font.Color", NCL_PASCAL), &v, &e), &e);
}

/* TDrawGrid.FillCell(Color: TColor) */
NCOMP_INLINE int ncomp_drawgrid_fillcell(NCtl *c, uint32_t color)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(color);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "FillCell", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TDrawGrid.TextOut(X, Y: Single; Text: string) */
NCOMP_INLINE int ncomp_drawgrid_textout(NCtl *c, real64_t x, real64_t y, const char_t *text)
{
    NCVal a[3], v;
    uint32_t e;
    int r;
    a[0] = ncval_real(x);
    a[1] = ncval_real(y);
    a[2] = ncval_str(text);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "TextOut", NCL_PASCAL), a, 3, &v, &e), &e);
    (void)v;
    return r;
}

/* TDrawGrid.Line(X1, Y1, X2, Y2: Single; Color: TColor) */
NCOMP_INLINE int ncomp_drawgrid_line(NCtl *c, real64_t x1, real64_t y1, real64_t x2, real64_t y2, uint32_t color)
{
    NCVal a[5], v;
    uint32_t e;
    int r;
    a[0] = ncval_real(x1);
    a[1] = ncval_real(y1);
    a[2] = ncval_real(x2);
    a[3] = ncval_real(y2);
    a[4] = ncval_int(color);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Line", NCL_PASCAL), a, 5, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TTreeView (VB6's TreeView, .nform treeview): Nodes under nodes, opened and closed; a click or an arrow key chooses one */

/* TTreeView.Enabled */
NCOMP_INLINE bool_t ncomp_treeview_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_treeview_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TTreeView.Visible */
NCOMP_INLINE bool_t ncomp_treeview_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_treeview_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TTreeView.Count */
NCOMP_INLINE int32_t ncomp_treeview_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TTreeView.ItemText */
NCOMP_INLINE const char_t *ncomp_treeview_get_itemtext(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "ItemText", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TTreeView.ParentIndex */
NCOMP_INLINE int32_t ncomp_treeview_get_parentindex(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "ParentIndex", NCL_PASCAL), a, 1, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TTreeView.Selected */
NCOMP_INLINE int32_t ncomp_treeview_get_selected(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Selected", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_treeview_selected(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Selected", NCL_PASCAL), &v, &e), &e);
}

/* TTreeView.SelectedPath */
NCOMP_INLINE const char_t *ncomp_treeview_get_selectedpath(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "SelectedPath", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

/* TTreeView.AddChild(Parent: Integer; Text: string) */
NCOMP_INLINE int32_t ncomp_treeview_addchild(NCtl *c, int32_t parent, const char_t *text)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(parent);
    a[1] = ncval_str(text);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddChild", NCL_PASCAL), a, 2, &v, &e), &e);
    return r == NC_OK ? (int32_t)v.i : 0;
}

/* TTreeView.Expand(Index: Integer) */
NCOMP_INLINE int ncomp_treeview_expand(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Expand", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TTreeView.Collapse(Index: Integer) */
NCOMP_INLINE int ncomp_treeview_collapse(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(index);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Collapse", NCL_PASCAL), a, 1, &v, &e), &e);
    (void)v;
    return r;
}

/* TTreeView.Clear() */
NCOMP_INLINE int ncomp_treeview_clear(NCtl *c)
{
    NCVal a[1], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(0);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "Clear", NCL_PASCAL), a, 0, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TValueListEditor (VB6's ValueList, .nform valuelisteditor): Keys and their values, a row each */

/* TValueListEditor.Enabled */
NCOMP_INLINE bool_t ncomp_valuelisteditor_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_valuelisteditor_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.Visible */
NCOMP_INLINE bool_t ncomp_valuelisteditor_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_valuelisteditor_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.Col */
NCOMP_INLINE int32_t ncomp_valuelisteditor_get_col(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Col", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_valuelisteditor_col(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Col", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.Row */
NCOMP_INLINE int32_t ncomp_valuelisteditor_get_row(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Row", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_valuelisteditor_row(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Row", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.DefaultColWidth */
NCOMP_INLINE real64_t ncomp_valuelisteditor_get_defaultcolwidth(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_valuelisteditor_defaultcolwidth(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultColWidth", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.DefaultRowHeight */
NCOMP_INLINE real64_t ncomp_valuelisteditor_get_defaultrowheight(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), a, 0, &v) == NC_OK ? (real64_t)v.r : 0;
}

NCOMP_INLINE int ncomp_valuelisteditor_defaultrowheight(NCtl *c, real64_t value)
{
    NCVal v = ncval_real(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "DefaultRowHeight", NCL_PASCAL), &v, &e), &e);
}

/* TValueListEditor.Count */
NCOMP_INLINE int32_t ncomp_valuelisteditor_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TValueListEditor.Keys */
NCOMP_INLINE const char_t *ncomp_valuelisteditor_get_keys(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "Keys", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TValueListEditor.Values */
NCOMP_INLINE const char_t *ncomp_valuelisteditor_get_values(NCtl *c, const char_t *key)
{
    NCVal a[1], v;
    a[0] = ncval_str(key);
    return nctl_get(c, ncomp_member(c->comp, "Values", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TValueListEditor.SetValue(Key, Value: string) */
NCOMP_INLINE int ncomp_valuelisteditor_setvalue(NCtl *c, const char_t *key, const char_t *value)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(key);
    a[1] = ncval_str(value);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "SetValue", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/* TValueListEditor.InsertRow(Key, Value: string) */
NCOMP_INLINE int ncomp_valuelisteditor_insertrow(NCtl *c, const char_t *key, const char_t *value)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_str(key);
    a[1] = ncval_str(value);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "InsertRow", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TMonthCalendar (VB6's MonthView, .nform monthcalendar): A month's days; a click or an arrow key chooses one */

/* TMonthCalendar.Enabled */
NCOMP_INLINE bool_t ncomp_monthcalendar_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_monthcalendar_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.Visible */
NCOMP_INLINE bool_t ncomp_monthcalendar_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_monthcalendar_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.Date */
NCOMP_INLINE const char_t *ncomp_monthcalendar_get_date(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Date", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_monthcalendar_date(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Date", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.FirstDayOfWeek */
NCOMP_INLINE const char_t *ncomp_monthcalendar_get_firstdayofweek(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "FirstDayOfWeek", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_monthcalendar_firstdayofweek(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "FirstDayOfWeek", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.Year */
NCOMP_INLINE int32_t ncomp_monthcalendar_get_year(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Year", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_monthcalendar_year(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Year", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.Month */
NCOMP_INLINE int32_t ncomp_monthcalendar_get_month(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Month", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_monthcalendar_month(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Month", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.Day */
NCOMP_INLINE int32_t ncomp_monthcalendar_get_day(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Day", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_monthcalendar_day(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Day", NCL_PASCAL), &v, &e), &e);
}

/* TMonthCalendar.DayOfWeek */
NCOMP_INLINE int32_t ncomp_monthcalendar_get_dayofweek(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DayOfWeek", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/*---------------------------------------------------------------------------*/
/* TColorBox (VB6's ColorBox, .nform colorbox): A colour chosen from a list that drops down, each with its swatch */

/* TColorBox.Enabled */
NCOMP_INLINE bool_t ncomp_colorbox_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_colorbox_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TColorBox.Visible */
NCOMP_INLINE bool_t ncomp_colorbox_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_colorbox_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TColorBox.Style */
NCOMP_INLINE const char_t *ncomp_colorbox_get_style(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Style", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_colorbox_style(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Style", NCL_PASCAL), &v, &e), &e);
}

/* TColorBox.Selected */
NCOMP_INLINE uint32_t ncomp_colorbox_get_selected(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Selected", NCL_PASCAL), a, 0, &v) == NC_OK ? (uint32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_colorbox_selected(NCtl *c, uint32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Selected", NCL_PASCAL), &v, &e), &e);
}

/* TColorBox.ItemIndex */
NCOMP_INLINE int32_t ncomp_colorbox_get_itemindex(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_colorbox_itemindex(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ItemIndex", NCL_PASCAL), &v, &e), &e);
}

/* TColorBox.Count */
NCOMP_INLINE int32_t ncomp_colorbox_get_count(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Count", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TColorBox.Colors */
NCOMP_INLINE uint32_t ncomp_colorbox_get_colors(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "Colors", NCL_PASCAL), a, 1, &v) == NC_OK ? (uint32_t)v.i : 0;
}

/* TColorBox.ColorNames */
NCOMP_INLINE const char_t *ncomp_colorbox_get_colornames(NCtl *c, int32_t index)
{
    NCVal a[1], v;
    a[0] = ncval_int(index);
    return nctl_get(c, ncomp_member(c->comp, "ColorNames", NCL_PASCAL), a, 1, &v) == NC_OK ? v.s : "";
}

/* TColorBox.AddColor(Color: TColor; Name: string) */
NCOMP_INLINE int ncomp_colorbox_addcolor(NCtl *c, uint32_t color, const char_t *name)
{
    NCVal a[2], v;
    uint32_t e;
    int r;
    a[0] = ncval_int(color);
    a[1] = ncval_str(name);
    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, "AddColor", NCL_PASCAL), a, 2, &v, &e), &e);
    (void)v;
    return r;
}

/*---------------------------------------------------------------------------*/
/* TDateTimePicker (VB6's DTPicker, .nform datetimepicker): A date (or a time) whose parts the arrow keys change; a calendar drops down */

/* TDateTimePicker.Enabled */
NCOMP_INLINE bool_t ncomp_datetimepicker_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_datetimepicker_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Visible */
NCOMP_INLINE bool_t ncomp_datetimepicker_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_datetimepicker_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Date */
NCOMP_INLINE const char_t *ncomp_datetimepicker_get_date(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Date", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_datetimepicker_date(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Date", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Time */
NCOMP_INLINE const char_t *ncomp_datetimepicker_get_time(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Time", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_datetimepicker_time(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Time", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Kind */
NCOMP_INLINE const char_t *ncomp_datetimepicker_get_kind(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Kind", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_datetimepicker_kind(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Kind", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Year */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_year(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Year", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_year(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Year", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Month */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_month(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Month", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_month(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Month", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Day */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_day(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Day", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_day(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Day", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.DayOfWeek */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_dayofweek(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "DayOfWeek", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

/* TDateTimePicker.Hour */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_hour(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Hour", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_hour(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Hour", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Minute */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_minute(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Minute", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_minute(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Minute", NCL_PASCAL), &v, &e), &e);
}

/* TDateTimePicker.Second */
NCOMP_INLINE int32_t ncomp_datetimepicker_get_second(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Second", NCL_PASCAL), a, 0, &v) == NC_OK ? (int32_t)v.i : 0;
}

NCOMP_INLINE int ncomp_datetimepicker_second(NCtl *c, int32_t value)
{
    NCVal v = ncval_int(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Second", NCL_PASCAL), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TBitBtn (VB6's BitButton, .nform bitbtn): A push button with a picture beside its caption */

/* TBitBtn.Enabled */
NCOMP_INLINE bool_t ncomp_bitbtn_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_bitbtn_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TBitBtn.Visible */
NCOMP_INLINE bool_t ncomp_bitbtn_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_bitbtn_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TBitBtn.Caption */
NCOMP_INLINE const char_t *ncomp_bitbtn_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_bitbtn_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TBitBtn.Text */
NCOMP_INLINE const char_t *ncomp_bitbtn_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_bitbtn_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/* TBitBtn.Value */
NCOMP_INLINE bool_t ncomp_bitbtn_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_bitbtn_value(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TSpeedButton (VB6's SpeedButton, .nform speedbutton): A flat button with a picture, as tool bars have */

/* TSpeedButton.Enabled */
NCOMP_INLINE bool_t ncomp_speedbutton_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_speedbutton_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TSpeedButton.Visible */
NCOMP_INLINE bool_t ncomp_speedbutton_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_speedbutton_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TSpeedButton.Value */
NCOMP_INLINE bool_t ncomp_speedbutton_get_value(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Value", NCL_BASIC), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_speedbutton_value(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Value", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TLabeledEdit (VB6's LabeledEdit, .nform labelededit): An edit with its caption beside it */

/* TLabeledEdit.Enabled */
NCOMP_INLINE bool_t ncomp_labelededit_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_labelededit_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TLabeledEdit.Visible */
NCOMP_INLINE bool_t ncomp_labelededit_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_labelededit_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TLabeledEdit.Text */
NCOMP_INLINE const char_t *ncomp_labelededit_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_labelededit_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_PASCAL), &v, &e), &e);
}

/* TLabeledEdit.EditLabel.Caption */
NCOMP_INLINE const char_t *ncomp_labelededit_get_editlabel_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "EditLabel.Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_labelededit_editlabel_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "EditLabel.Caption", NCL_PASCAL), &v, &e), &e);
}

/* TLabeledEdit.ReadOnly */
NCOMP_INLINE bool_t ncomp_labelededit_get_readonly(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_labelededit_readonly(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "ReadOnly", NCL_PASCAL), &v, &e), &e);
}

NCOMP_INLINE int ncomp_labelededit_locked(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Locked", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TStaticText (VB6's StaticText, .nform statictext): A label in a frame */

/* TStaticText.Enabled */
NCOMP_INLINE bool_t ncomp_statictext_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_statictext_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TStaticText.Visible */
NCOMP_INLINE bool_t ncomp_statictext_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_statictext_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TStaticText.Caption */
NCOMP_INLINE const char_t *ncomp_statictext_get_caption(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_statictext_caption(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Caption", NCL_PASCAL), &v, &e), &e);
}

/* TStaticText.Text */
NCOMP_INLINE const char_t *ncomp_statictext_get_text(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Text", NCL_BASIC), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_statictext_text(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Text", NCL_BASIC), &v, &e), &e);
}

/*---------------------------------------------------------------------------*/
/* TStatusBar (VB6's StatusBar, .nform statusbar): A bar with a line of text, for a form's bottom */

/* TStatusBar.Enabled */
NCOMP_INLINE bool_t ncomp_statusbar_get_enabled(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_statusbar_enabled(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Enabled", NCL_PASCAL), &v, &e), &e);
}

/* TStatusBar.Visible */
NCOMP_INLINE bool_t ncomp_statusbar_get_visible(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), a, 0, &v) == NC_OK ? (bool_t)(v.i != 0) : FALSE;
}

NCOMP_INLINE int ncomp_statusbar_visible(NCtl *c, bool_t value)
{
    NCVal v = ncval_bool(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "Visible", NCL_PASCAL), &v, &e), &e);
}

/* TStatusBar.SimpleText */
NCOMP_INLINE const char_t *ncomp_statusbar_get_simpletext(NCtl *c)
{
    NCVal a[1], v;
    a[0] = ncval_int(0);
    return nctl_get(c, ncomp_member(c->comp, "SimpleText", NCL_PASCAL), a, 0, &v) == NC_OK ? v.s : "";
}

NCOMP_INLINE int ncomp_statusbar_simpletext(NCtl *c, const char_t *value)
{
    NCVal v = ncval_str(value);
    uint32_t e;
    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, "SimpleText", NCL_PASCAL), &v, &e), &e);
}

#ifdef __cplusplus
}
#endif

#endif
