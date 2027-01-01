/*
 * AES-X
 * ncompgen: what the components' descriptors (ncomp.h) give each language
 *
 *     ncompgen -o src/ncomp/ncompc.h          the C header: typed functions over ncomprt.h
 *     ncompgen -check src/ncomp/ncompc.h      exit 1 if that file is not what it would write
 *     ncompgen -pascal rtl                    gxPascal's: rtl/nc<unit>.inc, nc<unit>_imp.inc
 *     ncompgen -checkpascal rtl               exit 1 if those are not what it would write
 *
 * In the C header each component has, for each member programs reach (its own and
 * the common Enabled and Visible), functions by its .nform word and the member's
 * Delphi name (VB6's where Delphi has none), as NAppGUI names its own:
 *
 *     ncomp_slider_min(&form->nc_volume, 10);        a property's setter
 *     ncomp_slider_get_min(&form->nc_volume);        its getter
 *     ncomp_listbox_get_list(&form->nc_names, 2);    an indexed one
 *     ncomp_listbox_additem(&form->nc_names, "x");   a method
 *
 * Setters and methods give NC_OK or what ncomprt.h says went wrong (a member the run
 * time does not have yet: NC_NONE); getters give 0, FALSE or "" then. Name, Index and
 * SetFocus are the form's, not the component's: none here.
 *
 * gxPascal's units include, for each unit the components are in (NComp.unit), its
 * classes: TCustom<name> with the component's members by their Delphi names as
 * properties and methods (a dotted one, Font.Name, a property of a sub-object; an
 * indexed one, Cells[ACol, ARow], read only; a list's Items a TStrings) and its events;
 * T<name> = class(TCustom<name>) unless the unit says NC_OWN_T<name> and declares it
 * with more. They reach the run time through Controls' NCGet, NCSet and NCCall.
 *
 * Plain C: it links the descriptors only.
 */

#include <ncomp/ncomp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _out_t Out;
struct _out_t
{
    char *p;
    size_t n;
    size_t cap;
};

static void o_add(Out *o, const char *fmt, ...)
{
    va_list ap;
    int n;
    for (;;)
    {
        size_t room = o->cap - o->n;
        va_start(ap, fmt);
        n = vsnprintf(o->p != NULL ? o->p + o->n : NULL, o->p != NULL ? room : 0, fmt, ap);
        va_end(ap);
        if (n < 0)
            exit(3);
        if (o->p != NULL && (size_t)n < room)
        {
            o->n += (size_t)n;
            return;
        }
        o->cap = (o->cap + (size_t)n + 1) * 2;
        o->p = realloc(o->p, o->cap);
        if (o->p == NULL)
            exit(3);
    }
}

/*---------------------------------------------------------------------------*/

/* A C identifier from a name: lower case, '.' as '_' */
static void i_cname(const char *name, char *out, size_t size)
{
    size_t i = 0;
    for (; *name != '\0' && i + 1 < size; ++name)
    {
        char c = *name;
        if (c == '.')
            c = '_';
        else if (c >= 'A' && c <= 'Z')
            c = (char)(c + 32);
        out[i++] = c;
    }
    out[i] = '\0';
}

/*---------------------------------------------------------------------------*/

static const char *i_ctype(const nctype_t type)
{
    switch (type)
    {
    case NCT_BOOL:
        return "bool_t";
    case NCT_INT:
        return "int32_t";
    case NCT_REAL:
        return "real64_t";
    case NCT_COLOR:
        return "uint32_t";
    case NCT_VOID:
        return "void";
    default:
        return "const char_t *";
    }
}

/*---------------------------------------------------------------------------*/

/* The NCVal of a C value */
static const char *i_ncval(const nctype_t type)
{
    switch (type)
    {
    case NCT_BOOL:
        return "ncval_bool";
    case NCT_INT:
    case NCT_COLOR:
        return "ncval_int";
    case NCT_REAL:
        return "ncval_real";
    default:
        return "ncval_str";
    }
}

/*---------------------------------------------------------------------------*/

/* The C value of an NCVal (v), and what a getter gives when the run time has nothing */
static const char *i_cval(const nctype_t type, const char **none)
{
    switch (type)
    {
    case NCT_BOOL:
        *none = "FALSE";
        return "(bool_t)(v.i != 0)";
    case NCT_INT:
        *none = "0";
        return "(int32_t)v.i";
    case NCT_COLOR:
        *none = "0";
        return "(uint32_t)v.i";
    case NCT_REAL:
        *none = "0";
        return "(real64_t)v.r";
    default:
        *none = "\"\"";
        return "v.s";
    }
}

/*---------------------------------------------------------------------------*/

/* The parameters of a method or an indexed property: "Item: string; Index: Integer = -1" */
static uint32_t i_params(const NCMember *m, char names[][32], nctype_t *types, const uint32_t max)
{
    const char *p = m->params;
    uint32_t n = ncomp_params(m, types, max, NULL), k = 0;
    while (p != NULL && *p != '\0' && k < n && k < max)
    {
        size_t len = 0;
        while (*p == ' ' || *p == ',' || *p == ';')
            ++p;
        while (p[len] != '\0' && p[len] != ',' && p[len] != ':' && p[len] != ' ')
            ++len;
        if (len > 30)
            len = 30;
        {
            char word[32];
            memcpy(word, p, len);
            word[len] = '\0';
            i_cname(word, names[k], 32);
        }
        k += 1;
        p += len;
        while (*p == ' ')
            ++p;
        if (*p == ':')
        {
            /* the type, and a default: to the ';' */
            const char *end = strchr(p, ';');
            p = end != NULL ? end + 1 : p + strlen(p);
        }
    }
    return n < max ? n : max;
}

/*---------------------------------------------------------------------------*/

static int i_form_member(const NCMember *m)
{
    const char *n = m->name != NULL ? m->name : m->basic;
    return n == NULL || strcmp(n, "Name") == 0 || strcmp(n, "Index") == 0 || strcmp(n, "SetFocus") == 0;
}

/*---------------------------------------------------------------------------*/

static void i_member(Out *o, const NComp *comp, const NCMember *m, char done[][48], uint32_t *ndone)
{
    char cname[48], comp_name[32], pnames[8][32];
    nctype_t ptypes[8];
    const char *name = m->name != NULL ? m->name : m->basic;
    const char *lang = m->name != NULL ? "NCL_PASCAL" : "NCL_BASIC";
    uint32_t i, np = 0;
    if ((m->flags & (NCM_GET | NCM_SET | NCM_METHOD)) == 0 || i_form_member(m))
        return;
    i_cname(name, cname, sizeof(cname));
    i_cname(comp->nform, comp_name, sizeof(comp_name));
    /* One function by a name: the first member with it (a design property and its run-time twin) */
    for (i = 0; i < *ndone; ++i)
    {
        if (strcmp(done[i], cname) == 0)
            return;
    }
    if (*ndone < 64)
        strcpy(done[(*ndone)++], cname);
    np = i_params(m, pnames, ptypes, 8);

    if (m->flags & NCM_METHOD)
    {
        /* A method that gives a value gives it (none: 0, FALSE or ""); the others NC_OK or an error */
        const char *none = NULL, *val = m->type != NCT_VOID ? i_cval(m->type, &none) : NULL;
        const char *rtype = m->type != NCT_VOID ? i_ctype(m->type) : "int";
        o_add(o, "/* %s.%s(%s) */\n", comp->name, name, m->params != NULL ? m->params : "");
        o_add(o, "NCOMP_INLINE %s%sncomp_%s_%s(NCtl *c", rtype, strchr(rtype, '*') != NULL ? "" : " ", comp_name, cname);
        for (i = 0; i < np; ++i)
            o_add(o, ", %s%s%s", i_ctype(ptypes[i]), ptypes[i] == NCT_STR ? "" : " ", pnames[i]);
        o_add(o, ")\n{\n    NCVal a[%u], v;\n    uint32_t e;\n    int r;\n", np > 0 ? np : 1);
        for (i = 0; i < np; ++i)
            o_add(o, "    a[%u] = %s(%s);\n", i, i_ncval(ptypes[i]), pnames[i]);
        if (np == 0)
            o_add(o, "    a[0] = ncval_int(0);\n");
        o_add(o, "    r = nctl_tell(c, nctl_call(c, ncomp_member(c->comp, \"%s\", %s), a, %u, &v, &e), &e);\n", name, lang, np);
        if (val != NULL)
            o_add(o, "    return r == NC_OK ? %s : %s;\n}\n\n", val, none);
        else
            o_add(o, "    (void)v;\n    return r;\n}\n\n");
        return;
    }
    if (m->flags & NCM_GET)
    {
        const char *none = NULL, *val = i_cval(m->type, &none);
        o_add(o, "/* %s.%s */\n", comp->name, name);
        o_add(o, "NCOMP_INLINE %s%sncomp_%s_get_%s(NCtl *c", i_ctype(m->type), strchr(i_ctype(m->type), '*') != NULL ? "" : " ", comp_name, cname);
        for (i = 0; i < np; ++i)
            o_add(o, ", %s%s%s", i_ctype(ptypes[i]), ptypes[i] == NCT_STR ? "" : " ", pnames[i]);
        o_add(o, ")\n{\n    NCVal a[%u], v;\n", np > 0 ? np : 1);
        for (i = 0; i < np; ++i)
            o_add(o, "    a[%u] = %s(%s);\n", i, i_ncval(ptypes[i]), pnames[i]);
        if (np == 0)
            o_add(o, "    a[0] = ncval_int(0);\n");
        o_add(o, "    return nctl_get(c, ncomp_member(c->comp, \"%s\", %s), a, %u, &v) == NC_OK ? %s : %s;\n}\n\n", name, lang, np, val, none);
    }
    if ((m->flags & NCM_SET) && np == 0)    /* (nctl_set takes no index: SetCell, SetValue) */
    {
        o_add(o, "NCOMP_INLINE int ncomp_%s_%s(NCtl *c, %s%svalue)\n{\n", comp_name, cname, i_ctype(m->type), strchr(i_ctype(m->type), '*') != NULL ? "" : " ");
        o_add(o, "    NCVal v = %s(value);\n    uint32_t e;\n", i_ncval(m->type));
        o_add(o, "    return nctl_tell(c, nctl_set(c, ncomp_member(c->comp, \"%s\", %s), &v, &e), &e);\n}\n\n", name, lang);
    }
}

/*---------------------------------------------------------------------------*/

static void i_header(Out *o)
{
    uint32_t i, j, n = 0;
    o_add(o, "/*\n * AES-X\n * ncompc.h - the components for C programs; made by ncompgen from the descriptors (ncomp.h), do not edit\n *\n");
    o_add(o, " * A form whose controls are components (nformc gives it an NCtl, nc_<name>, for each named one)\n");
    o_add(o, " * reaches their members with these: ncomp_<component>_<member>(c, value) sets a property,\n");
    o_add(o, " * ncomp_<component>_get_<member>(c) reads it, ncomp_<component>_<method>(c, ...) calls a method.\n");
    o_add(o, " * Setters and methods give NC_OK or an error (ncomprt.h), a method that gives a value that value;\n");
    o_add(o, " * getters 0, FALSE or \"\" when the run time has nothing. What a set or a call makes happen (a\n");
    o_add(o, " * grid's Click, an action's Execute) goes to the listener nctl_listen gave. Strings it gives\n");
    o_add(o, " * are NAppGUI's, good until the control changes.\n */\n\n");
    o_add(o, "#ifndef NCOMPC_H\n#define NCOMPC_H\n\n#include \"ncomprt.h\"\n\n");
    o_add(o, "#if defined(_MSC_VER)\n#define NCOMP_INLINE static __inline\n#else\n#define NCOMP_INLINE static inline\n#endif\n\n");
    o_add(o, "#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n");
    for (i = 0; i < ncomp_count(); ++i)
    {
        const NComp *comp = ncomp_at(i);
        const NCMember *common = NULL;
        char done[64][48];
        uint32_t ndone = 0;
        if (comp == ncomp_of_kind(NC_KIND_LAYOUT))
            continue;
        o_add(o, "/*---------------------------------------------------------------------------*/\n");
        o_add(o, "/* %s (VB6's %s, .nform %s): %s */\n\n", comp->name, comp->basic, comp->nform, comp->help != NULL ? comp->help : "");
        common = ncomp_common(comp, &n);
        for (j = 0; j < n; ++j)
            i_member(o, comp, &common[j], done, &ndone);
        for (j = 0; j < comp->nmembers; ++j)
            i_member(o, comp, &comp->members[j], done, &ndone);
    }
    o_add(o, "#ifdef __cplusplus\n}\n#endif\n\n#endif\n");
}

/*===========================================================================*/
/* gxPascal's units                                                        */
/*===========================================================================*/

static int i_ieq_ascii(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* A member of a class being written: its descriptor, and its name below the class's prefix */
typedef struct _pmem_t PMem;
struct _pmem_t
{
    const NCMember *m;
    char rest[64];
};

/* A method's or an indexed property's parameter */
typedef struct _pparam_t PParam;
struct _pparam_t
{
    char name[40]; /* as the unit spells it: A<name> */
    char type[40]; /* Pascal's, as the descriptor writes it */
    char def[24];  /* its default, "" none */
    nctype_t ctype;
};

/* Delphi's whole numbers where the descriptors (VB6's) have Double */
static int i_whole(const char *name)
{
    static const char *const names[] = {"Position", "Min", "Max", "Size", "Width", "DefaultColWidth", "DefaultRowHeight", NULL};
    const char *last = strrchr(name, '.');
    int i;
    last = last != NULL ? last + 1 : name;
    for (i = 0; names[i] != NULL; ++i)
    {
        if (strcmp(names[i], last) == 0)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static const char *i_ptype(const NCMember *m)
{
    switch (m->type)
    {
    case NCT_BOOL:
        return "Boolean";
    case NCT_INT:
        return "Integer";
    case NCT_COLOR:
        return "TColor";
    case NCT_REAL:
        return i_whole(m->name) ? "Integer" : "Double";
    case NCT_LIST:
        return "TStrings";
    case NCT_VOID:
        return NULL;
    default:
        return "string";
    }
}

/*---------------------------------------------------------------------------*/

/* A TNCVal of a Pascal value of a type */
static const char *i_parg(const nctype_t type)
{
    switch (type)
    {
    case NCT_BOOL:
        return "NCArgB";
    case NCT_INT:
    case NCT_COLOR:
        return "NCArgI";
    case NCT_REAL:
        return "NCArgR";
    default:
        return "NCArgS";
    }
}

/*---------------------------------------------------------------------------*/

/* The Pascal value of the TNCVal V */
static const char *i_pval(const NCMember *m)
{
    switch (m->type)
    {
    case NCT_BOOL:
        return "V.I <> 0";
    case NCT_INT:
        return "Integer(V.I)";
    case NCT_COLOR:
        return "TColor(V.I)";
    case NCT_REAL:
        return i_whole(m->name) ? "Round(V.R)" : "V.R";
    default:
        return "NCValStr(V)";
    }
}

/*---------------------------------------------------------------------------*/

/* "ACol, ARow: Integer; Value: string; Index: Integer = -1": its parameters, at most max */
static uint32_t i_pparams(const NCMember *m, PParam *pp, const uint32_t max)
{
    nctype_t types[8];
    uint32_t n = ncomp_params(m, types, 8, NULL), k = 0;
    const char *p = m->params;
    while (p != NULL && *p != '\0' && k < max)
    {
        /* a group: names, ':', type, [= default], up to ';' */
        const char *colon = strchr(p, ':'), *end = strchr(p, ';'), *q = p;
        uint32_t first = k;
        char type[40] = "", def[24] = "";
        if (end == NULL)
            end = p + strlen(p);
        if (colon == NULL || colon > end)
            break;
        {
            const char *t = colon + 1, *eq = NULL;
            size_t len;
            while (*t == ' ')
                ++t;
            for (eq = t; eq < end && *eq != '='; ++eq)
                ;
            len = (size_t)(eq - t);
            while (len > 0 && t[len - 1] == ' ')
                --len;
            if (len >= sizeof(type))
                len = sizeof(type) - 1;
            memcpy(type, t, len);
            type[len] = '\0';
            if (eq < end)
            {
                const char *d = eq + 1;
                while (*d == ' ')
                    ++d;
                len = (size_t)(end - d);
                while (len > 0 && d[len - 1] == ' ')
                    --len;
                if (len >= sizeof(def))
                    len = sizeof(def) - 1;
                memcpy(def, d, len);
                def[len] = '\0';
            }
        }
        while (q < colon && k < max)
        {
            size_t len = 0;
            while (*q == ' ' || *q == ',')
                ++q;
            while (q + len < colon && q[len] != ',' && q[len] != ' ')
                ++len;
            if (len == 0)
                break;
            /* Delphi's way: A<Name>, so that no parameter hides a member */
            if (len >= 2 && q[0] == 'A' && q[1] >= 'A' && q[1] <= 'Z')
                snprintf(pp[k].name, sizeof(pp[k].name), "%.*s", (int)len, q);
            else
                snprintf(pp[k].name, sizeof(pp[k].name), "A%.*s", (int)len, q);
            strcpy(pp[k].type, type);
            pp[k].def[0] = '\0';
            pp[k].ctype = k < n ? types[k] : NCT_STR;
            k += 1;
            q += len;
        }
        /* a default goes with the group's last name */
        if (k > first && def[0] != '\0')
            strcpy(pp[k - 1].def, def);
        p = *end == ';' ? end + 1 : end;
    }
    return k;
}

/*---------------------------------------------------------------------------*/

/* "(A: Integer; B: string)" */
static void i_pdecl(Out *o, const PParam *pp, const uint32_t n)
{
    uint32_t i;
    if (n == 0)
        return;
    o_add(o, "(");
    for (i = 0; i < n; ++i)
        o_add(o, "%s%s%s: %s%s%s", i > 0 ? "; " : "", strcmp(pp[i].type, "string") == 0 ? "const " : "", pp[i].name, pp[i].type, pp[i].def[0] != '\0' ? " = " : "", pp[i].def);
    o_add(o, ")");
}

/*---------------------------------------------------------------------------*/

/* The arguments' array A from the parameters */
static void i_pargs(Out *o, const PParam *pp, const uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; ++i)
        o_add(o, "  A[%u] := %s(%s);\n", i, i_parg(pp[i].ctype), pp[i].name);
}

/*---------------------------------------------------------------------------*/

/* Is the member Pascal's to reach in a class: a name, and programs get, set or call it */
static int i_pascal_member(const NCMember *m, const int with_common)
{
    if (m->name == NULL || (m->flags & (NCM_GET | NCM_SET | NCM_METHOD)) == 0)
        return 0;
    if (strcmp(m->name, "Name") == 0 || strcmp(m->name, "SetFocus") == 0)
        return 0;
    if (!with_common && (strcmp(m->name, "Enabled") == 0 || strcmp(m->name, "Visible") == 0))
        return 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Does the component's class come from TControl (a control in a cell) or from TNCComponent? */
static int i_is_control(const NComp *comp)
{
    return comp->kind != NC_KIND_MENUITEM && comp->kind != NC_KIND_TIMER && comp->kind != NC_KIND_NONVISUAL;
}

/*---------------------------------------------------------------------------*/

/* its class's parent: TWinControl (it may have the focus; TNPViewControl, ComCtrls's own: with a Canvas), TGraphicControl (it has none), TNCComponent */
static const char *i_pbase(const NComp *comp)
{
    static const char *graphic[] = {"TLabel", "TImage", "TShape", "TPaintBox", "TBevel", "THLine", "TVLine", "TLine", "TDataControl", "TSpeedButton", NULL};
    int i;
    if (!i_is_control(comp))
        return "TNCComponent";
    for (i = 0; graphic[i] != NULL; ++i)
        if (strcmp(comp->name, graphic[i]) == 0)
            return "TGraphicControl";
    if (strcmp(comp->name, "TListView") == 0 || strcmp(comp->name, "TTreeView") == 0)
        return "TNPViewControl";
    return "TWinControl";
}

/* "TCustomButton" of TButton */
static void i_custom(const char *name, char *out, size_t size)
{
    snprintf(out, size, "TCustom%s", name[0] == 'T' ? name + 1 : name);
}

/*---------------------------------------------------------------------------*/

/* The members of a class at a prefix: those under it, by their rest of name; heads: its sub-objects */
static uint32_t i_pmembers(const NComp *comp, const char *prefix, PMem *out, const uint32_t max, char heads[][40], uint32_t *nheads)
{
    const NCMember *common = NULL;
    uint32_t nc = 0, i, j, n = 0, total;
    size_t plen = strlen(prefix);
    int with_common = !i_is_control(comp);
    common = ncomp_common(comp, &nc);
    total = nc + comp->nmembers;
    *nheads = 0;
    for (i = 0; i < total && n < max; ++i)
    {
        const NCMember *m = i < nc ? &common[i] : &comp->members[i - nc];
        const char *rest = NULL, *dot = NULL;
        int seen = 0;
        if (!i_pascal_member(m, with_common))
            continue;
        if (plen > 0 && (strncmp(m->name, prefix, plen) != 0 || m->name[plen] != '.'))
            continue;
        rest = m->name + (plen > 0 ? plen + 1 : 0);
        dot = strchr(rest, '.');
        if (dot != NULL)
        {
            /* below a sub-object: the head once */
            for (j = 0; j < *nheads; ++j)
            {
                if (strlen(heads[j]) == (size_t)(dot - rest) && strncmp(heads[j], rest, (size_t)(dot - rest)) == 0)
                    seen = 1;
            }
            if (!seen && *nheads < 8)
                snprintf(heads[(*nheads)++], 40, "%.*s", (int)(dot - rest), rest);
            continue;
        }
        /* one member by a name: the first (a design property and its run-time twin) */
        for (j = 0; j < n; ++j)
        {
            if (strcmp(out[j].rest, rest) == 0)
                seen = 1;
        }
        if (seen)
            continue;
        out[n].m = m;
        snprintf(out[n].rest, sizeof(out[n].rest), "%s", rest);
        n += 1;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* A class: the component's (prefix "") or a sub-object's (cls: its class, prefix its path, "Font") */
static void i_pclass(Out *intf, Out *impl, const NComp *comp, const char *cls, const char *prefix)
{
    PMem mems[64];
    char heads[8][40], sub[8][96];
    uint32_t n, nheads = 0, i;
    int top = prefix[0] == '\0';
    /* who the members are reached through, and their names */
    const char *owner = top ? "Self" : "FOwner";
    n = i_pmembers(comp, prefix, mems, 64, heads, &nheads);
    /* sub-objects first: their classes are declared before this one */
    for (i = 0; i < nheads; ++i)
    {
        char path[96];
        snprintf(path, sizeof(path), "%s%s%s", prefix, top ? "" : ".", heads[i]);
        snprintf(sub[i], sizeof(sub[i]), "%s%s", cls, heads[i]);
        i_pclass(intf, impl, comp, sub[i], path);
    }

    /* the interface */
    if (top)
        o_add(intf, "  { %s (VB6's %s, .nform %s): %s }\n", comp->name, comp->basic, comp->nform, comp->help != NULL ? comp->help : "");
    else
        o_add(intf, "  { %s's %s }\n", comp->name, prefix);
    o_add(intf, "  %s = class(%s)\n", cls, top ? i_pbase(comp) : "TNCSub");
    o_add(intf, "  private\n");
    for (i = 0; i < nheads; ++i)
    {
        o_add(intf, "    FNC%s: %s;\n", heads[i], sub[i]);
        o_add(intf, "    function Get%s: %s;\n", heads[i], sub[i]);
    }
    for (i = 0; i < n; ++i)
    {
        const NCMember *m = mems[i].m;
        PParam pp[8];
        uint32_t np = i_pparams(m, pp, 8);
        if (m->flags & NCM_METHOD)
            continue;
        if (m->flags & NCM_GET)
        {
            o_add(intf, "    function Get%s", mems[i].rest);
            i_pdecl(intf, pp, np);
            o_add(intf, ": %s;\n", i_ptype(m));
        }
        if ((m->flags & NCM_SET) && np == 0)
            o_add(intf, "    procedure Set%s(%sValue: %s);\n", mems[i].rest, m->type == NCT_LIST || i_ptype(m)[0] == 's' ? "const " : "", i_ptype(m));
    }
    o_add(intf, "  public\n");
    if (top)
    {
        o_add(intf, "    class function NCWord: string; override;\n");
        if (nheads > 0)
            o_add(intf, "    destructor Destroy; override;\n");
    }
    else if (nheads > 0)
        o_add(intf, "    destructor Destroy; override;\n");
    for (i = 0; i < n; ++i)
    {
        const NCMember *m = mems[i].m;
        PParam pp[8];
        uint32_t np = i_pparams(m, pp, 8);
        if (m->flags & NCM_METHOD)
        {
            const char *t = i_ptype(m);
            o_add(intf, "    %s %s", t != NULL ? "function" : "procedure", mems[i].rest);
            i_pdecl(intf, pp, np);
            o_add(intf, t != NULL ? ": %s;\n" : ";\n", t);
            continue;
        }
        o_add(intf, "    property %s", mems[i].rest);
        if (np > 0)
        {
            uint32_t k;
            o_add(intf, "[");
            for (k = 0; k < np; ++k)
                o_add(intf, "%s%s: %s", k > 0 ? "; " : "", pp[k].name, pp[k].type);
            o_add(intf, "]");
        }
        o_add(intf, ": %s", i_ptype(m));
        if (m->flags & NCM_GET)
            o_add(intf, " read Get%s", mems[i].rest);
        if ((m->flags & NCM_SET) && np == 0)
            o_add(intf, " write Set%s", mems[i].rest);
        o_add(intf, ";\n");
    }
    for (i = 0; i < nheads; ++i)
        o_add(intf, "    property %s: %s read Get%s;\n", heads[i], sub[i], heads[i]);
    if (top)
    {
        for (i = 0; i < comp->nevents; ++i)
        {
            const NCEvent *e = &comp->events[i];
            const char *t = e->id == NC_EV_KEYPRESS ? "TKeyPressEvent" : (e->id == NC_EV_MOUSEDOWN || e->id == NC_EV_MOUSEUP ? "TMouseEvent" : (e->id == NC_EV_MOUSEMOVE ? "TMouseMoveEvent" : "TNotifyEvent"));
            o_add(intf, "    property %s: %s read F%s write F%s;\n", e->name, t, e->name, e->name);
        }
    }
    o_add(intf, "  end;\n\n");

    /* the implementation */
    if (top)
        o_add(impl, "{ %s }\n\nclass function %s.NCWord: string;\nbegin\n  Result := '%s';\nend;\n\n", cls, cls, comp->nform);
    else
        o_add(impl, "{ %s }\n\n", cls);
    if (nheads > 0)
    {
        o_add(impl, "destructor %s.Destroy;\nbegin\n", cls);
        for (i = 0; i < nheads; ++i)
            o_add(impl, "  FNC%s.Free;\n", heads[i]);
        o_add(impl, "  inherited Destroy;\nend;\n\n");
    }
    for (i = 0; i < nheads; ++i)
    {
        o_add(impl, "function %s.Get%s: %s;\nbegin\n", cls, heads[i], sub[i]);
        o_add(impl, "  if FNC%s = nil then\n    FNC%s := %s.Create(%s, %s'%s');\n", heads[i], heads[i], sub[i], owner, top ? "" : "FPrefix + '.' + ", heads[i]);
        o_add(impl, "  Result := FNC%s;\nend;\n\n", heads[i]);
    }
    for (i = 0; i < n; ++i)
    {
        const NCMember *m = mems[i].m;
        PParam pp[8];
        uint32_t np = i_pparams(m, pp, 8);
        char member[96];
        if (top)
            snprintf(member, sizeof(member), "'%s'", m->name);
        else
            snprintf(member, sizeof(member), "FPrefix + '.%s'", mems[i].rest);
        if (m->flags & NCM_METHOD)
        {
            const char *t = i_ptype(m);
            o_add(impl, "%s %s.%s", t != NULL ? "function" : "procedure", cls, mems[i].rest);
            i_pdecl(impl, pp, np);
            o_add(impl, t != NULL ? ": %s;\n" : ";\n", t);
            o_add(impl, "var\n  A: array[0..%u] of TNCVal;\n  V: TNCVal;\nbegin\n", np > 0 ? np - 1 : 0);
            i_pargs(impl, pp, np);
            o_add(impl, "  V := NCCall(%s, %s, @A[0], %u);\n", owner, member, np);
            if (t != NULL)
                o_add(impl, "  Result := %s;\n", i_pval(m));
            o_add(impl, "end;\n\n");
            continue;
        }
        if (m->type == NCT_LIST)
        {
            /* a list's items: its TStrings over the control's own */
            o_add(impl, "function %s.Get%s: TStrings;\nbegin\n  Result := NCItems;\nend;\n\n", cls, mems[i].rest);
            if (m->flags & NCM_SET)
                o_add(impl, "procedure %s.Set%s(const Value: TStrings);\nbegin\n  NCItems.Assign(Value);\nend;\n\n", cls, mems[i].rest);
            continue;
        }
        if (m->flags & NCM_GET)
        {
            o_add(impl, "function %s.Get%s", cls, mems[i].rest);
            i_pdecl(impl, pp, np);
            o_add(impl, ": %s;\nvar\n  A: array[0..%u] of TNCVal;\n  V: TNCVal;\nbegin\n", i_ptype(m), np > 0 ? np - 1 : 0);
            i_pargs(impl, pp, np);
            o_add(impl, "  V := NCGet(%s, %s, @A[0], %u);\n  Result := %s;\nend;\n\n", owner, member, np, i_pval(m));
        }
        if ((m->flags & NCM_SET) && np == 0)
        {
            o_add(impl, "procedure %s.Set%s(%sValue: %s);\nbegin\n", cls, mems[i].rest, i_ptype(m)[0] == 's' ? "const " : "", i_ptype(m));
            o_add(impl, "  NCSet(%s, %s, %s(Value));\nend;\n\n", owner, member, i_parg(m->type));
        }
    }
}

/*---------------------------------------------------------------------------*/

/* A unit's part: its components' classes (interface) and their code (implementation) */
static void i_punit(Out *intf, Out *impl, const char *unit)
{
    uint32_t i;
    char lower[32];
    i_cname(unit, lower, sizeof(lower));
    o_add(intf, "{ nc%s.inc - %s's components for gxPascal; made by ncompgen from the descriptors\n", lower, unit);
    o_add(intf, "  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and\n");
    o_add(intf, "  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }\n\n");
    o_add(impl, "{ nc%s_imp.inc - the code of nc%s.inc's classes; made by ncompgen, do not edit }\n\n", lower, lower);
    o_add(intf, "type\n");
    for (i = 0; i < ncomp_count(); ++i)
    {
        const NComp *comp = ncomp_at(i);
        char cls[64];
        if (comp->unit == NULL || (comp->kind == NC_KIND_LAYOUT && strcmp(comp->nform, "layout") == 0))
            continue;
        if (i_ieq_ascii(comp->unit, unit) == 0)
            continue;
        i_custom(comp->name, cls, sizeof(cls));
        i_pclass(intf, impl, comp, cls, "");
        o_add(intf, "{$IFNDEF NC_OWN_%s}\n  %s = class(%s)\n  end;\n{$ENDIF}\n\n", comp->name, comp->name, cls);
    }
}

/*---------------------------------------------------------------------------*/

static char *i_read(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    char *p = NULL;
    long n;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = malloc((size_t)n + 1);
    if (p != NULL && fread(p, 1, (size_t)n, f) != (size_t)n)
    {
        free(p);
        p = NULL;
    }
    fclose(f);
    if (p != NULL)
        p[n] = '\0';
    *size = (size_t)n;
    return p;
}

/*---------------------------------------------------------------------------*/

/* Is the file what o has? */
static int i_same(const char *path, const Out *o)
{
    size_t size = 0;
    char *old = i_read(path, &size);
    int same = old != NULL && size == o->n && memcmp(old, o->p, size) == 0;
    free(old);
    return same;
}

/*---------------------------------------------------------------------------*/

static int i_write(const char *path, const Out *o)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL || fwrite(o->p, 1, o->n, f) != o->n)
    {
        fprintf(stderr, "ncompgen: cannot write %s\n", path);
        if (f != NULL)
            fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* gxPascal's: <dir>/nc<unit>.inc and nc<unit>_imp.inc of each unit the components are in;
 * check: say which are not the descriptors' */
static int i_pascal(const char *dir, const int check)
{
    const char *units[32];
    uint32_t nunits = 0, i, j;
    int ok = 1;
    for (i = 0; i < ncomp_count(); ++i)
    {
        const NComp *comp = ncomp_at(i);
        int seen = 0;
        if (comp->unit == NULL || (comp->kind == NC_KIND_LAYOUT && strcmp(comp->nform, "layout") == 0))
            continue;
        for (j = 0; j < nunits; ++j)
            seen = seen || i_ieq_ascii(units[j], comp->unit);
        if (!seen && nunits < 32)
            units[nunits++] = comp->unit;
    }
    for (i = 0; i < nunits; ++i)
    {
        Out intf = {NULL, 0, 0}, impl = {NULL, 0, 0};
        char lower[32], path[1024];
        i_cname(units[i], lower, sizeof(lower));
        i_punit(&intf, &impl, units[i]);
        snprintf(path, sizeof(path), "%s/nc%s.inc", dir, lower);
        if (check ? !i_same(path, &intf) : !i_write(path, &intf))
        {
            if (check)
                fprintf(stderr, "ncompgen: %s is not the descriptors' (ncompgen -pascal %s)\n", path, dir);
            ok = 0;
        }
        snprintf(path, sizeof(path), "%s/nc%s_imp.inc", dir, lower);
        if (check ? !i_same(path, &impl) : !i_write(path, &impl))
        {
            if (check)
                fprintf(stderr, "ncompgen: %s is not the descriptors' (ncompgen -pascal %s)\n", path, dir);
            ok = 0;
        }
        free(intf.p);
        free(impl.p);
    }
    return ok;
}

/*---------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    Out o = {NULL, 0, 0};
    if (argc == 3 && (strcmp(argv[1], "-pascal") == 0 || strcmp(argv[1], "-checkpascal") == 0))
        return i_pascal(argv[2], strcmp(argv[1], "-checkpascal") == 0) ? 0 : 1;
    if (argc != 3 || (strcmp(argv[1], "-o") != 0 && strcmp(argv[1], "-check") != 0))
    {
        fprintf(stderr, "ncompgen -o <ncompc.h> | -check <ncompc.h> | -pascal <rtl> | -checkpascal <rtl>\n");
        return 2;
    }
    i_header(&o);
    if (strcmp(argv[1], "-check") == 0)
    {
        size_t size = 0;
        char *old = i_read(argv[2], &size);
        int same = old != NULL && size == o.n && memcmp(old, o.p, size) == 0;
        free(old);
        if (!same)
            fprintf(stderr, "ncompgen: %s is not the descriptors' (ncompgen -o %s)\n", argv[2], argv[2]);
        free(o.p);
        return same ? 0 : 1;
    }
    {
        FILE *f = fopen(argv[2], "wb");
        if (f == NULL || fwrite(o.p, 1, o.n, f) != o.n)
        {
            fprintf(stderr, "ncompgen: cannot write %s\n", argv[2]);
            return 1;
        }
        fclose(f);
    }
    free(o.p);
    return 0;
}
