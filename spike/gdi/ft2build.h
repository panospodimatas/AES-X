/* AESXCL (A1b): FreeType as vdix.c names it, with nothing behind it.  In the GDI build the fonts are
 * Windows's (gdi_text.c) and vdi_ws_face() is always NULL, so vdix.c's outline and metrics calls for
 * NVDI/SpeedoGDOS answer "none": these declarations only let it compile.  Every call fails. */
#ifndef AESXCL_FT_STUB_H
#define AESXCL_FT_STUB_H

#define FT_FREETYPE_H        <ft2build.h>
#define FT_OUTLINE_H         <ft2build.h>
#define FT_TRUETYPE_TABLES_H <ft2build.h>

typedef int FT_Error;
typedef unsigned int FT_UInt;
typedef unsigned long FT_ULong;
typedef long FT_Pos;
typedef struct { FT_Pos x, y; } FT_Vector;
typedef struct { FT_Pos xMin, yMin, xMax, yMax; } FT_BBox;
typedef struct { short n_contours, n_points; FT_Vector *points; char *tags; short *contours; int flags; } FT_Outline;
typedef enum { FT_GLYPH_FORMAT_NONE = 0, FT_GLYPH_FORMAT_OUTLINE = 0x6F75746C } FT_Glyph_Format;
typedef struct FT_GlyphSlotRec_ {
    FT_Vector advance;
    FT_Glyph_Format format;
    FT_Outline outline;
    struct { FT_Pos width, height, horiBearingX, horiBearingY, horiAdvance; } metrics;
    struct { unsigned rows, width; int pitch; unsigned char *buffer; } bitmap;
    int bitmap_left, bitmap_top;
} *FT_GlyphSlot;
typedef struct FT_FaceRec_ {
    long num_glyphs, style_flags, face_flags;
    const char *family_name, *style_name;
    unsigned short units_per_EM;
    short ascender, descender, height, underline_position, underline_thickness;
    FT_BBox bbox;
    FT_GlyphSlot glyph;
} *FT_Face;
typedef void *FT_Library;
typedef int (*FT_Outline_MoveToFunc)(const FT_Vector *to, void *user);
typedef int (*FT_Outline_LineToFunc)(const FT_Vector *to, void *user);
typedef int (*FT_Outline_ConicToFunc)(const FT_Vector *c, const FT_Vector *to, void *user);
typedef int (*FT_Outline_CubicToFunc)(const FT_Vector *c1, const FT_Vector *c2, const FT_Vector *to, void *user);
typedef struct { FT_Outline_MoveToFunc move_to; FT_Outline_LineToFunc line_to; FT_Outline_ConicToFunc conic_to;
                 FT_Outline_CubicToFunc cubic_to; int shift; FT_Pos delta; } FT_Outline_Funcs;

#define FT_LOAD_DEFAULT       0
#define FT_LOAD_NO_SCALE      1
#define FT_LOAD_RENDER        4
#define FT_LOAD_NO_BITMAP     8
#define FT_LOAD_TARGET_MONO   0x20000
#define FT_KERNING_DEFAULT    0
#define FT_STYLE_FLAG_ITALIC  1
#define FT_STYLE_FLAG_BOLD    2
#define FT_IS_SCALABLE(f)     0
#define FT_IS_FIXED_WIDTH(f)  0
#define FT_HAS_KERNING(f)     0

static inline FT_Error FT_Load_Char(FT_Face f, FT_ULong c, int flags) { (void)f; (void)c; (void)flags; return 1; }
static inline FT_UInt FT_Get_Char_Index(FT_Face f, FT_ULong c) { (void)f; (void)c; return 0; }
static inline FT_Error FT_Set_Pixel_Sizes(FT_Face f, FT_UInt w, FT_UInt h) { (void)f; (void)w; (void)h; return 1; }
static inline FT_Error FT_Get_Kerning(FT_Face f, FT_UInt l, FT_UInt r, FT_UInt m, FT_Vector *k)
{ (void)f; (void)l; (void)r; (void)m; k->x = k->y = 0; return 1; }
static inline FT_Error FT_Outline_Decompose(FT_Outline *o, const FT_Outline_Funcs *fn, void *u)
{ (void)o; (void)fn; (void)u; return 1; }

#endif
