/* axgen: AESXCL's C++ component classes (aesxcl_comp.hpp) from NappBuilder's descriptors (ncomp/ncdesc.c) --
 * C++Builder's ncompgen -cpp.  Each component a class: its base by its kind, each of its members (Delphi's names) a
 * property (__declspec(property)), an indexed one, a part (Pen.Color: Pen->Color), a list (TStrings) or a method,
 * each reached by name through ax_member_get/set/call; the table's enumerations C++Builder's (stCircle...).
 *     axgen out.hpp
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../ncomp/ncomp.h"

static FILE *o;

/* the table's enumerations, C++Builder's names in the table's order */
static const struct { const char *values, *type, *names; } enums[] = {
    { "left|center|right", "TAlignment", "taLeftJustify, taCenter, taRightJustify" },
    { "rectangle|square|oval|circle|roundrect|roundsquare", "TShapeType",
      "stRectangle, stSquare, stEllipse, stCircle, stRoundRect, stRoundSquare" },
    { "box|frame|topline|bottomline|leftline|rightline|spacer", "TBevelShape",
      "bsBox, bsFrame, bsTopLine, bsBottomLine, bsLeftLine, bsRightLine, bsSpacer" },
    { "lowered|raised", "TBevelStyle", "bsLowered, bsRaised" },
    { "monday|tuesday|wednesday|thursday|friday|saturday|sunday", "TCalDayOfWeek",
      "dowMonday, dowTuesday, dowWednesday, dowThursday, dowFriday, dowSaturday, dowSunday" },
    { "date|time", "TDateTimeKind", "dtkDate, dtkTime" },
};

static const char *enum_type(const char *values)
{
    for (size_t i = 0; values && i < sizeof(enums) / sizeof(enums[0]); i++)
        if (!strcmp(enums[i].values, values))
            return enums[i].type;
    return NULL;
}

/* members the base classes have */
static int in_base(const char *name, const char *base)
{
    static const char *control[] = { "Name", "Enabled", "Visible", "SetFocus", "Width", "Height", "Left", "Top",
                                     "Caption", "Text", "Hint", "Tag", "Align", "Anchors", "Color", "PopupMenu",
                                     "TabOrder", "TabStop", "ClientWidth", "ClientHeight", "Font", "Canvas", NULL };
    if (!strcmp(name, "Name") || !strcmp(name, "Tag"))
        return 1;
    if (!strcmp(base, "TComponent"))
        return 0;
    for (int i = 0; control[i]; i++)
        if (!strcmp(name, control[i]))
            return 1;
    return 0;
}

static const char *ctype(nctype_t t, const char *values)
{
    switch (t) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: return "String";
    case NCT_BOOL: return "bool";
    case NCT_REAL: return "double";
    case NCT_COLOR: return "TColor";
    case NCT_ENUM: return enum_type(values) ? enum_type(values) : "int";
    case NCT_VOID: return "void";
    default: return "int";
    }
}

static const char *ptype(nctype_t t)
{
    switch (t) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: return "const String &";
    case NCT_BOOL: return "bool";
    case NCT_REAL: return "double";
    default: return "int";
    }
}

/* the getter's expression and the setter's statement for a type, args a_/na */
static void getter(char *out, size_t n, nctype_t t, const char *values, const char *m, const char *args)
{
    const char *et = t == NCT_ENUM ? enum_type(values) : NULL;
    switch (t) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: snprintf(out, n, "GetStr(\"%s\"%s)", m, args); break;
    case NCT_BOOL: snprintf(out, n, "GetBool(\"%s\"%s)", m, args); break;
    case NCT_REAL: snprintf(out, n, "GetReal(\"%s\"%s)", m, args); break;
    default: snprintf(out, n, "(%s)GetInt(\"%s\"%s)", et ? et : t == NCT_COLOR ? "TColor" : "int", m, args); break;
    }
}

static void setter(char *out, size_t n, nctype_t t, const char *m, const char *args)
{
    switch (t) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: snprintf(out, n, "SetStr(\"%s\", v%s)", m, args); break;
    case NCT_BOOL: snprintf(out, n, "SetBool(\"%s\", v%s)", m, args); break;
    case NCT_REAL: snprintf(out, n, "SetReal(\"%s\", v%s)", m, args); break;
    default: snprintf(out, n, "SetInt(\"%s\", (int)v%s)", m, args); break;
    }
}

/* what has been written in this class */
static char done[256][64];
static int ndone;

static int seen(const char *n)
{
    for (int i = 0; i < ndone; i++)
        if (!strcmp(done[i], n))
            return 1;
    if (ndone < 256)
        snprintf(done[ndone++], 64, "%s", n);
    return 0;
}

static void member(const NCMember *m, const char *base)
{
    const char *n = m->name;
    if (!n || !*n)
        return;
    const char *dot = strchr(n, '.');
    if (dot) {                              /* a part: Pen.Color -> Pen->Color */
        char part[64];
        snprintf(part, sizeof(part), "%.*s", (int)(dot - n), n);
        if (in_base(part, base) || seen(part))
            return;
        fprintf(o, "    TSubObject *_sub_%s() { return Sub(\"%s\"); }\n", part, part);
        fprintf(o, "    __declspec(property(get = _sub_%s)) TSubObject *%s;\n", part, part);
        return;
    }
    if (in_base(n, base) || seen(n))
        return;
    nctype_t pt[8];
    uint32_t req, np = m->params && *m->params ? ncomp_params(m, pt, 8, &req) : 0;
    char params[256] = "", args[256] = "", decl[160] = "", body[200];
    for (uint32_t i = 0; i < np; i++) {
        snprintf(params + strlen(params), sizeof(params) - strlen(params), "%s%s p%u", i ? ", " : "", ptype(pt[i]), i);
        snprintf(decl + strlen(decl), sizeof(decl) - strlen(decl), "%sV(p%u)", i ? ", " : "", i);
    }
    if (np)
        snprintf(args, sizeof(args), ", a_, %u", np);
    if (m->flags & NCM_METHOD) {
        const char *rt = ctype(m->type, m->values);
        fprintf(o, "    %s %s(%s)\n    {\n", rt, n, params);
        if (np)
            fprintf(o, "        AxValue a_[] = { %s };\n", decl);
        if (m->type == NCT_VOID)
            fprintf(o, "        Call(\"%s\"%s);\n", n, args);
        else if (m->type == NCT_BOOL || m->type == NCT_INT)
            fprintf(o, "        return (%s)Call(\"%s\"%s).i;\n", rt, n, args);
        else
            fprintf(o, "        AxValue r_ = Call(\"%s\"%s);\n        return r_.s ? String(r_.s) : String();\n", n, args);
        fprintf(o, "    }\n");
        return;
    }
    int get = (m->flags & (NCM_GET | NCM_DESIGN)) != 0, set = (m->flags & (NCM_SET | NCM_DESIGN)) != 0;
    if (np && (!strcmp(n, "Cells") || !strcmp(n, "Keys") || !strcmp(n, "Values") || !strcmp(n, "ItemText")))
        set = 1;                            /* (the member layer sets these too: Cells[c][r] = "x") */
    if (m->type == NCT_LIST) {              /* Items->Add(...) */
        fprintf(o, "    TStrings *_list_%s() { return List(\"%s\"); }\n", n, n);
        fprintf(o, "    __declspec(property(get = _list_%s)) TStrings *%s;\n", n, n);
        return;
    }
    const char *t = ctype(m->type, m->values);
    if (get) {
        getter(body, sizeof(body), m->type, m->values, n, np ? args : "");
        if (np)
            fprintf(o, "    %s _get_%s(%s) { AxValue a_[] = { %s }; return %s; }\n", t, n, params, decl, body);
        else
            fprintf(o, "    %s _get_%s() { return %s; }\n", t, n, body);
    }
    if (set) {
        setter(body, sizeof(body), m->type, n, np ? args : "");
        if (np)
            fprintf(o, "    void _set_%s(%s, %s v) { AxValue a_[] = { %s }; %s; }\n", n, params,
                    !strcmp(t, "String") ? "const String &" : t, decl, body);
        else
            fprintf(o, "    void _set_%s(%s v) { %s; }\n", n, !strcmp(t, "String") ? "const String &" : t, body);
    }
    char acc[160] = "";
    if (get)
        snprintf(acc, sizeof(acc), "get = _get_%s", n);
    if (set)
        snprintf(acc + strlen(acc), sizeof(acc) - strlen(acc), "%sput = _set_%s", get ? ", " : "", n);
    fprintf(o, "    __declspec(property(%s)) %s %s%s;\n", acc, t, n, np == 1 ? "[]" : np == 2 ? "[][]" : "");
}

/* C++Builder's common members the table leaves out, by class (type: an NCT_, a C++ enum's name in values) */
static const struct { const char *cls, *name; nctype_t type; const char *etype; } extras[] = {
    { "TButton", "Default", NCT_BOOL, NULL }, { "TButton", "Cancel", NCT_BOOL, NULL },
    { "TButton", "ModalResult", NCT_INT, NULL }, { "TBitBtn", "Default", NCT_BOOL, NULL },
    { "TBitBtn", "Cancel", NCT_BOOL, NULL }, { "TBitBtn", "ModalResult", NCT_INT, NULL },
    { "TBitBtn", "Kind", NCT_ENUM, "TBitBtnKind" }, { "TCheckBox", "State", NCT_ENUM, "TCheckBoxState" },
    { "TCheckBox", "AllowGrayed", NCT_BOOL, NULL }, { "TEdit", "MaxLength", NCT_INT, NULL },
    { "TEdit", "PasswordChar", NCT_STR, NULL }, { "TEdit", "SelStart", NCT_INT, NULL },
    { "TEdit", "SelLength", NCT_INT, NULL }, { "TEdit", "SelText", NCT_STR, NULL },
    { "TMemo", "Lines", NCT_LIST, NULL }, { "TMemo", "ScrollBars", NCT_ENUM, "TScrollStyle" },
    { "TMemo", "SelStart", NCT_INT, NULL }, { "TMemo", "SelLength", NCT_INT, NULL },
    { "TRichEdit", "Lines", NCT_LIST, NULL }, { "TComboBox", "Style", NCT_ENUM, "TComboBoxStyle" },
    { "TComboBox", "DropDownCount", NCT_INT, NULL }, { "TComboBox", "Sorted", NCT_BOOL, NULL },
    { "TListBox", "Sorted", NCT_BOOL, NULL }, { "TListBox", "ItemHeight", NCT_INT, NULL },
    { "TPanel", "BevelOuter", NCT_ENUM, "TBevelCut" }, { "TUpDown", "Min", NCT_INT, NULL },
    { "TUpDown", "Max", NCT_INT, NULL }, { "TUpDown", "Position", NCT_INT, NULL },
    { "TUpDown", "Increment", NCT_INT, NULL }, { "TUpDown", "Wrap", NCT_BOOL, NULL },
    { "TStatusBar", "SimplePanel", NCT_BOOL, NULL }, { "TListView", "RowSelect", NCT_BOOL, NULL },
    { "TListView", "GridLines", NCT_BOOL, NULL }, { "TListView", "ViewStyle", NCT_INT, NULL },
    { "TMenuItem", "ShortCut", NCT_STR, NULL }, { "TMenuItem", "RadioItem", NCT_BOOL, NULL },
    { "TSpeedButton", "Down", NCT_BOOL, NULL }, { "TSpeedButton", "GroupIndex", NCT_INT, NULL },
    { "TSpeedButton", "Flat", NCT_BOOL, NULL }, { "TSpeedButton", "AllowAllUp", NCT_BOOL, NULL },
    { "TToolBar", "ShowCaptions", NCT_BOOL, NULL }, { "TTrackBar", "Frequency", NCT_INT, NULL },
};

static void extra(const char *cls)
{
    for (size_t i = 0; i < sizeof(extras) / sizeof(extras[0]); i++) {
        if (strcmp(extras[i].cls, cls) || seen(extras[i].name))
            continue;
        const char *n = extras[i].name;
        if (extras[i].type == NCT_LIST) {
            fprintf(o, "    TStrings *_list_%s() { return List(\"%s\"); }\n", n, n);
            fprintf(o, "    __declspec(property(get = _list_%s)) TStrings *%s;\n", n, n);
            continue;
        }
        const char *t = extras[i].etype ? extras[i].etype : ctype(extras[i].type, NULL);
        char g[200], s[200];
        getter(g, sizeof(g), extras[i].type == NCT_ENUM ? NCT_INT : extras[i].type, NULL, n, "");
        if (extras[i].etype) {
            char tmp[200];                  /* "(int)GetInt" -> "(TEnum)GetInt" */
            snprintf(tmp, sizeof(tmp), "(%s)%s", t, strchr(g, ')') + 1);
            snprintf(g, sizeof(g), "%s", tmp);
        }
        setter(s, sizeof(s), extras[i].type == NCT_ENUM ? NCT_INT : extras[i].type, n, "");
        fprintf(o, "    %s _get_%s() { return %s; }\n", t, n, g);
        fprintf(o, "    void _set_%s(%s v) { %s; }\n", n, !strcmp(t, "String") ? "const String &" : t, s);
        fprintf(o, "    __declspec(property(get = _get_%s, put = _set_%s)) %s %s;\n", n, n, t, n);
    }
}

static const char *base_of(const NComp *c)
{
    static const char *graphic[] = { "TLabel", "TImage", "TShape", "TPaintBox", "TBevel", "THLine", "TVLine",
                                     "TPictureBox", "TSpeedButton", NULL };
    if (c->kind == NC_KIND_MENUITEM || c->kind == NC_KIND_TIMER || c->kind == NC_KIND_NONVISUAL)
        return "TComponent";
    for (int i = 0; graphic[i]; i++)
        if (!strcmp(c->name, graphic[i]))
            return "TGraphicControl";
    return "TWinControl";
}

int main(int argc, char **argv)
{
    o = argc > 1 ? fopen(argv[1], "w") : stdout;   /* (text: the system's line ends, as the checkout's) */
    if (!o)
        return 1;
    fprintf(o, "/* AESXCL for C++: the components' classes -- written by tools/axgen.c from NappBuilder's descriptors\n"
               " * (ncomp/ncdesc.c); not to be edited.  Included by aesxcl.hpp.\n"
               " * SPDX-License-Identifier: GPL-2.0-or-later\n */\n\n");
    for (size_t i = 0; i < sizeof(enums) / sizeof(enums[0]); i++)
        fprintf(o, "enum %s { %s };\n", enums[i].type, enums[i].names);
    fprintf(o, "\n");
    for (uint32_t i = 0; i < ncomp_count(); i++) {
        const NComp *c = ncomp_at(i);
        if (!c->name || !strcmp(c->name, "TLayout"))
            continue;
        const char *base = base_of(c);
        ndone = 0;
        fprintf(o, "/* %s: %s */\nclass %s : public %s {\npublic:\n", c->title, c->help, c->name, base);
        fprintf(o, "    explicit %s(TComponent *AOwner) : %s(AOwner, \"%s\") {}\n", c->name, base, c->name);
        fprintf(o, "    %s(TComponent *AOwner, AxControl *c) : %s(AOwner, c) {}\n", c->name, base);
        for (uint32_t k = 0; k < c->nmembers; k++)
            member(&c->members[k], base);
        uint32_t nc = 0;
        const NCMember *cm = ncomp_common(c, &nc);
        for (uint32_t k = 0; k < nc; k++)
            member(&cm[k], base);
        extra(c->name);
        fprintf(o, "};\n\n");
    }
    /* the VCL's classes the table has not (a page, a main menu, a scroll bar, a tool button, an action) */
    fprintf(o,
        "class TLayout : public TWinControl {\npublic:\n    explicit TLayout(TComponent *AOwner) : TWinControl(AOwner, \"TLayout\") {}\n"
        "    TLayout(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}\n};\n\n"
        "class TTabSheet : public TWinControl {\npublic:\n    explicit TTabSheet(TComponent *AOwner) : TWinControl(AOwner, \"TTabSheet\") {}\n"
        "    TTabSheet(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}\n};\n\n"
        "class TMainMenu : public TComponent {\npublic:\n    explicit TMainMenu(TComponent *AOwner) : TComponent(AOwner, \"TMainMenu\") {}\n"
        "    TMainMenu(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}\n};\n\n"
        "class TScrollBar : public TWinControl {\npublic:\n    explicit TScrollBar(TComponent *AOwner) : TWinControl(AOwner, \"TScrollBar\") {}\n"
        "    TScrollBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}\n"
        "    int _get_Position() { return ax_position(FAx); }\n    void _set_Position(int v) { ax_set_position(FAx, v); }\n"
        "    int _get_Min() { return ax_min(FAx); }\n    void _set_Min(int v) { ax_set_min(FAx, v); }\n"
        "    int _get_Max() { return ax_max(FAx); }\n    void _set_Max(int v) { ax_set_max(FAx, v); }\n"
        "    __declspec(property(get = _get_Position, put = _set_Position)) int Position;\n"
        "    __declspec(property(get = _get_Min, put = _set_Min)) int Min;\n"
        "    __declspec(property(get = _get_Max, put = _set_Max)) int Max;\n};\n\n"
        "class TToolButton : public TGraphicControl {\npublic:\n    explicit TToolButton(TComponent *AOwner) : TGraphicControl(AOwner, \"TToolButton\") {}\n"
        "    TToolButton(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}\n"
        "    bool _get_Down() { return ax_down(FAx); }\n    void _set_Down(bool v) { ax_set_down(FAx, v); }\n"
        "    __declspec(property(get = _get_Down, put = _set_Down)) bool Down;\n};\n\n"
        "class TAction : public TComponent {\npublic:\n    explicit TAction(TComponent *AOwner) : TComponent(AOwner, \"TAction\") {}\n"
        "    TAction(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}\n"
        "    String _get_Caption() { return ax_caption(FAx); }\n    void _set_Caption(const String &s) { ax_set_caption(FAx, s.c_str()); }\n"
        "    bool _get_Enabled() { return ax_enabled(FAx); }\n    void _set_Enabled(bool v) { ax_set_enabled(FAx, v); }\n"
        "    bool _get_Checked() { return ax_checked(FAx); }\n    void _set_Checked(bool v) { ax_set_checked(FAx, v); }\n"
        "    void Execute() { ax_execute_action(FAx); }\n"
        "    __declspec(property(get = _get_Caption, put = _set_Caption)) String Caption;\n"
        "    __declspec(property(get = _get_Enabled, put = _set_Enabled)) bool Enabled;\n"
        "    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;\n};\n\n");
    /* the factory: a form file's control's object */
    fprintf(o, "inline TComponent *AxMake(const char *cls, TComponent *owner, AxControl *c)\n{\n");
    for (uint32_t i = 0; i < ncomp_count(); i++) {
        const NComp *c = ncomp_at(i);
        if (c->name)
            fprintf(o, "    if (!strcmp(cls, \"%s\")) return new %s(owner, c);\n", c->name, c->name);
    }
    fprintf(o, "    if (!strcmp(cls, \"TTabSheet\")) return new TTabSheet(owner, c);\n"
               "    if (!strcmp(cls, \"TMainMenu\")) return new TMainMenu(owner, c);\n"
               "    if (!strcmp(cls, \"TScrollBar\")) return new TScrollBar(owner, c);\n"
               "    if (!strcmp(cls, \"TToolButton\")) return new TToolButton(owner, c);\n"
               "    if (!strcmp(cls, \"TAction\")) return new TAction(owner, c);\n"
               "    if (ax_kind(c) >= AX_TIMER) return new TComponent(owner, c);\n"
               "    return new TWinControl(owner, c);\n}\n");
    if (o != stdout)
        fclose(o);
    return 0;
}
