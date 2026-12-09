/* fontconfig.h for the web (A10 W4): the part of fontconfig GemX's programs use to find a face's file by its family
 * and weight (Notepad's PlatGemX.cxx, D19), answered from the page's own fonts in /System/Fonts (web\fc_web.c).
 * A page has no fontconfig: its fonts are the few the page preloads.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AXWEB_FONTCONFIG_H
#define AXWEB_FONTCONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char FcChar8;
typedef int FcBool;
typedef struct _FcPattern FcPattern;
typedef struct _FcConfig FcConfig;

typedef enum { FcResultMatch, FcResultNoMatch, FcResultTypeMismatch, FcResultNoId, FcResultOutOfMemory } FcResult;
typedef enum { FcMatchPattern, FcMatchFont, FcMatchScan } FcMatchKind;

#define FC_FAMILY "family"
#define FC_WEIGHT "weight"
#define FC_SLANT "slant"
#define FC_FILE "file"
#define FC_INDEX "index"
#define FC_WEIGHT_REGULAR 80
#define FC_WEIGHT_MEDIUM 100
#define FC_WEIGHT_BOLD 200
#define FC_SLANT_ROMAN 0
#define FC_SLANT_ITALIC 100

FcPattern *FcPatternCreate(void);
void FcPatternDestroy(FcPattern *p);
FcBool FcPatternAddString(FcPattern *p, const char *object, const FcChar8 *s);
FcBool FcPatternAddInteger(FcPattern *p, const char *object, int i);
FcBool FcConfigSubstitute(FcConfig *config, FcPattern *p, FcMatchKind kind);
void FcDefaultSubstitute(FcPattern *p);
FcPattern *FcFontMatch(FcConfig *config, FcPattern *p, FcResult *result);
FcResult FcPatternGetString(const FcPattern *p, const char *object, int n, FcChar8 **s);
FcResult FcPatternGetInteger(const FcPattern *p, const char *object, int n, int *i);

#ifdef __cplusplus
}
#endif
#endif
