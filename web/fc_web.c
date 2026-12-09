/* fc_web.c - fontconfig's matching for a page (A10 W4, web\compat\fontconfig\fontconfig.h): a family and a weight
 * to one of the page's fonts in /System/Fonts -- Noto Sans for the sans-serif families, Fira Code for the monospace
 * ones (Notepad's text: D19), Unifont by its name; an unknown family Noto Sans's, as fontconfig's default sans
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "fontconfig/fontconfig.h"

struct _FcPattern {
    char family[64];
    char file[128];
    int weight;
};

FcPattern *FcPatternCreate(void)
{
    FcPattern *p = calloc(1, sizeof(*p));
    if (p)
        p->weight = FC_WEIGHT_REGULAR;
    return p;
}

void FcPatternDestroy(FcPattern *p)
{
    free(p);
}

FcBool FcPatternAddString(FcPattern *p, const char *object, const FcChar8 *s)
{
    if (!p || !s || strcmp(object, FC_FAMILY))
        return 0;
    strncpy(p->family, (const char *)s, sizeof(p->family) - 1);
    return 1;
}

FcBool FcPatternAddInteger(FcPattern *p, const char *object, int i)
{
    if (!p || strcmp(object, FC_WEIGHT))
        return 0;
    p->weight = i;
    return 1;
}

FcBool FcConfigSubstitute(FcConfig *config, FcPattern *p, FcMatchKind kind)
{
    (void)config, (void)p, (void)kind;
    return 1;
}

void FcDefaultSubstitute(FcPattern *p)
{
    (void)p;
}

static int any(const char *family, const char *const *names)
{
    for (; *names; names++)
        if (!strcasecmp(family, *names))
            return 1;
    return 0;
}

FcPattern *FcFontMatch(FcConfig *config, FcPattern *p, FcResult *result)
{
    static const char *const mono[] = { "Fira Code", "Fira Mono", "monospace", "mono", "DejaVu Sans Mono", "Courier",
                                        "Courier New", NULL };
    (void)config;
    FcPattern *m = p ? FcPatternCreate() : NULL;
    if (!m) {
        if (result)
            *result = FcResultNoMatch;
        return NULL;
    }
    int bold = p->weight >= FC_WEIGHT_BOLD - 20;
    const char *file = !strcasecmp(p->family, "Unifont") ? "UNIFONT.OTF"
                       : any(p->family, mono) ? (bold ? "FIRACODB.TTF" : "FIRACODE.TTF")
                       : bold ? "NOTOSANB.TTF" : "NOTOSANS.TTF";
    strcpy(m->family, p->family);
    strcpy(m->file, "/System/Fonts/");
    strcat(m->file, file);
    m->weight = p->weight;
    if (result)
        *result = FcResultMatch;
    return m;
}

FcResult FcPatternGetString(const FcPattern *p, const char *object, int n, FcChar8 **s)
{
    if (!p || n)
        return FcResultNoId;
    if (!strcmp(object, FC_FILE))
        *s = (FcChar8 *)p->file;
    else if (!strcmp(object, FC_FAMILY))
        *s = (FcChar8 *)p->family;
    else
        return FcResultNoMatch;
    return FcResultMatch;
}

FcResult FcPatternGetInteger(const FcPattern *p, const char *object, int n, int *i)
{
    if (!p || n)
        return FcResultNoId;
    if (!strcmp(object, FC_INDEX))
        *i = 0;
    else if (!strcmp(object, FC_WEIGHT))
        *i = p->weight;
    else
        return FcResultNoMatch;
    return FcResultMatch;
}
