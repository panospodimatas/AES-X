/* AESXCL for C++ (A4): the VCL's classes as C++Builder has them, over AESXCL's C API.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 *     Button1->Caption = "Greet";                        properties (__declspec(property): clang -fdeclspec)
 *     ListBox1->Items->Add("Ada");                       TStrings
 *     StringGrid1->Cells[1][2] = "x";                    indexed properties
 *     Button1->OnClick = Button1Click;  (in a form)      events: a member function, a lambda, any callable
 *     ShowMessage("Hello, " + Edit1->Text);              String (UTF-8), the VCL's functions
 *
 * A form class is C++Builder's: its components are fields, its handlers members, its look in a form file
 * (.dfm, AESBuilder's .xfm) loaded at run time, the fields and handlers bound to it by their names:
 *
 *     class TForm1 : public TForm {
 *     __published:
 *         TButton *Button1;
 *         void __fastcall Button1Click(TObject *Sender);
 *     public:
 *         __fastcall TForm1(TComponent *Owner);
 *         AX_PUBLISHED(TForm1, AX_FIELD(Button1) AX_HANDLER(Button1Click))   // what C++Builder's RTTI says
 *     };
 *     __fastcall TForm1::TForm1(TComponent *Owner) : TForm(Owner) { LoadForm(this, "Unit1.dfm"); }
 *
 * The component classes (TButton, TListBox... every one of NappBuilder's table) are generated from the
 * descriptors (aesxcl_comp.hpp, by desc/axgen.c); this header has the base classes and the run time's.
 */
#ifndef AESXCL_HPP
#define AESXCL_HPP

#include "aesxcl.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#ifndef _WIN32                              /* (FreeBSD's sys/cdefs.h has one of its own, i386's calling convention) */
#undef __fastcall
#define __fastcall
#endif
#ifndef __published
#define __published public
#endif
#ifndef PACKAGE
#define PACKAGE
#endif

/* ---- String: UTF-8 text; C++Builder's UnicodeString's calls (its index from 1) ------------------------------ */

class String : public std::string {
public:
    String() {}
    String(const char *s) : std::string(s ? s : "") {}
    String(const char *s, size_t n) : std::string(s, n) {}
    String(const std::string &s) : std::string(s) {}
    String(std::string &&s) : std::string(std::move(s)) {}
    String(char c) : std::string(1, c) {}
    String(int v) : std::string(std::to_string(v)) {}
    String(long v) : std::string(std::to_string(v)) {}
    String(long long v) : std::string(std::to_string(v)) {}
    String(unsigned v) : std::string(std::to_string(v)) {}
    String(double v);
    int Length() const { return (int)size(); }
    bool IsEmpty() const { return empty(); }
    int ToInt() const;
    int ToIntDef(int def) const;
    double ToDouble() const;
    String UpperCase() const;
    String LowerCase() const;
    String Trim() const;
    String TrimLeft() const;
    String TrimRight() const;
    int Pos(const String &sub) const { size_t p = find(sub); return p == npos ? 0 : (int)p + 1; }
    String SubString(int index, int count) const
    {
        if (index < 1)
            index = 1;
        return (size_t)index > size() ? String() : String(substr((size_t)index - 1, count < 0 ? 0 : (size_t)count));
    }
    String &Insert(const String &s, int index) { insert((size_t)(index < 1 ? 0 : index - 1), s); return *this; }
    String &Delete(int index, int count) { if (index >= 1 && (size_t)index <= size()) erase((size_t)index - 1, (size_t)count); return *this; }
    char &operator[](int i) { return std::string::operator[]((size_t)i - 1); }       /* (1 the first, as C++Builder's) */
    char operator[](int i) const { return std::string::operator[]((size_t)i - 1); }
    String &sprintf(const char *fmt, ...);
    String &cat_sprintf(const char *fmt, ...);
};

inline String operator+(const String &a, const String &b) { String r(a); r.append(b); return r; }
inline String operator+(const String &a, const char *b) { String r(a); r.append(b ? b : ""); return r; }
inline String operator+(const char *a, const String &b) { String r(a); r.append(b); return r; }
inline String operator+(const String &a, char b) { String r(a); r.push_back(b); return r; }
typedef String UnicodeString;
typedef String AnsiString;
typedef wchar_t WideChar;
typedef unsigned short Word;
typedef intptr_t NativeInt;

String IntToStr(long long v);
String FloatToStr(double v);
int StrToInt(const String &s);
int StrToIntDef(const String &s, int def);
double StrToFloat(const String &s);
String UpperCase(const String &s);
String LowerCase(const String &s);
String Trim(const String &s);
String Format(const char *fmt, ...);        /* printf's (C++Builder's Format takes an array of const) */

/* ---- sets: Delphi's "set of", C++Builder's Set<> ------------------------------------------------------------ */

template <class T> class Set {
    unsigned long long bits = 0;
public:
    Set() {}
    Set &operator<<(T v) { bits |= 1ULL << (int)v; return *this; }
    Set &operator>>(T v) { bits &= ~(1ULL << (int)v); return *this; }
    bool Contains(T v) const { return (bits >> (int)v) & 1; }
    bool Empty() const { return !bits; }
    bool operator==(const Set &o) const { return bits == o.bits; }
    bool operator!=(const Set &o) const { return bits != o.bits; }
    Set operator+(const Set &o) const { Set r; r.bits = bits | o.bits; return r; }
    Set operator*(const Set &o) const { Set r; r.bits = bits & o.bits; return r; }
    Set operator-(const Set &o) const { Set r; r.bits = bits & ~o.bits; return r; }
    unsigned long long Bits() const { return bits; }
    static Set FromBits(unsigned long long b) { Set r; r.bits = b; return r; }
};

/* ---- the VCL's types and constants (AESXCL's numbers) ------------------------------------------------------- */

enum TAlign { alNone, alTop, alBottom, alLeft, alRight, alClient };
enum TAnchorKind { akLeft, akTop, akRight, akBottom };
typedef Set<TAnchorKind> TAnchors;
enum TFormBorderStyle { bsNone, bsSingle, bsSizeable, bsDialog, bsToolWindow, bsSizeToolWin };
enum TPosition { poDesigned, poDefault, poDefaultPosOnly, poDefaultSizeOnly, poScreenCenter, poDesktopCenter,
                 poMainFormCenter, poOwnerFormCenter };
enum TBevelCut { bvNone, bvLowered, bvRaised, bvSpace };
enum TCheckBoxState { cbUnchecked, cbChecked, cbGrayed };
enum TFormStyle { fsNormal, fsMDIChild, fsMDIForm, fsStayOnTop };
enum TWindowState { wsNormal, wsMinimized, wsMaximized };
enum TTileMode { tbHorizontal, tbVertical };
enum TCloseAction { caNone, caHide, caFree, caMinimize };
enum TMouseButton { mbLeft, mbRight, mbMiddle };
enum TShiftStateEnum { ssShift, ssAlt, ssCtrl, ssLeft, ssRight, ssMiddle, ssDouble };
typedef Set<TShiftStateEnum> TShiftState;
enum TScrollStyle { ssNone, ssHorizontal, ssVertical, ssBoth };
enum TScrollBarKind { sbHorizontal, sbVertical };
enum TComboBoxStyle { csDropDown, csSimple, csDropDownList };
enum TBitBtnKind { bkCustom, bkOK, bkCancel, bkHelp, bkYes, bkNo, bkClose, bkAbort, bkRetry, bkIgnore, bkAll };
enum TMsgDlgType { mtWarning, mtError, mtInformation, mtConfirmation, mtCustom };
enum TMsgDlgBtn { mbYes, mbNo, mbOK, mbCancel, mbAbort, mbRetry, mbIgnore };
typedef Set<TMsgDlgBtn> TMsgDlgButtons;
enum TFontStyle { fsBold, fsItalic, fsUnderline, fsStrikeOut };
typedef Set<TFontStyle> TFontStyles;
typedef int TModalResult;
const int mrNone = 0, mrOk = 1, mrCancel = 2, mrAbort = 3, mrRetry = 4, mrIgnore = 5, mrYes = 6, mrNo = 7, mrClose = 8;
typedef int TColor;                         /* 0x00BBGGRR; the system's: 0xFF0000nn */
const TColor clBlack = 0x000000, clMaroon = 0x000080, clGreen = 0x008000, clOlive = 0x008080, clNavy = 0x800000,
             clPurple = 0x800080, clTeal = 0x808000, clGray = 0x808080, clSilver = 0xC0C0C0, clRed = 0x0000FF,
             clLime = 0x00FF00, clYellow = 0x00FFFF, clBlue = 0xFF0000, clFuchsia = 0xFF00FF, clAqua = 0xFFFF00,
             clWhite = 0xFFFFFF, clBtnFace = (TColor)0xFF00000F, clWindow = (TColor)0xFF000005,
             clWindowText = (TColor)0xFF000008, clHighlight = (TColor)0xFF00000D, clGrayText = (TColor)0xFF000011;
const TColor clBtnShadow = (TColor)0xFF000010, clBtnHighlight = (TColor)0xFF000014, clBtnText = (TColor)0xFF000012,
             clHighlightText = (TColor)0xFF00000E, clHotLight = (TColor)0xFF00001A, clNone = (TColor)0x1FFFFFFF;

/* a TColor as AESXCL's colour (0xRRGGBB; the system's AX_CL*) */
inline uint32_t AxColorOf(TColor c)
{
    if ((uint32_t)c & 0xFF000000u) {
        switch (c & 0xFF) {
        case 5: case 14: return AX_CLWINDOW;
        case 8: case 18: return AX_CLWINDOWTEXT;
        case 13: return AX_CLHIGHLIGHT;
        case 16: return AX_CLBTNSHADOW;
        case 20: return AX_CLBTNHIGHLIGHT;
        case 17: return AX_CLGRAYTEXT;
        case 26: return AX_CLHOTLIGHT;
        default: return AX_CLBTNFACE;
        }
    }
    return (uint32_t)(c & 0xFF) << 16 | (uint32_t)(c & 0xFF00) | (uint32_t)((c >> 16) & 0xFF);
}
inline TColor TColorOf(uint32_t rgb) { return (TColor)(((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16)); }

/* places: TPoint and TRect (a rectangle's right and bottom outside it) */
struct TPoint {
    int x, y;
    TPoint(int ax = 0, int ay = 0) : x(ax), y(ay) {}
};
struct TRect {
    int Left, Top, Right, Bottom;
    TRect(int l = 0, int t = 0, int r = 0, int b = 0) : Left(l), Top(t), Right(r), Bottom(b) {}
    TRect(const TPoint &a, const TPoint &b) : Left(a.x), Top(a.y), Right(b.x), Bottom(b.y) {}
    int Width() const { return Right - Left; }
    int Height() const { return Bottom - Top; }
    bool Contains(const TPoint &p) const { return p.x >= Left && p.x < Right && p.y >= Top && p.y < Bottom; }
};
inline TPoint Point(int x, int y) { return TPoint(x, y); }
inline TRect Rect(int l, int t, int r, int b) { return TRect(l, t, r, b); }

enum TPenStyle { psSolid, psDash, psDot, psDashDot, psDashDotDot, psClear };
enum TPenMode { pmBlack, pmWhite, pmNop, pmNot, pmCopy, pmNotCopy, pmMergePenNot, pmMaskPenNot, pmMergeNotPen,
                pmMaskNotPen, pmMerge, pmNotMerge, pmMask, pmNotMask, pmXor, pmNotXor };
enum TBrushStyle { bsSolid, bsClear };
typedef int TCopyMode;
const TCopyMode cmSrcCopy = (TCopyMode)AX_CMSRCCOPY, cmSrcPaint = (TCopyMode)AX_CMSRCPAINT, cmSrcAnd = (TCopyMode)AX_CMSRCAND,
                cmSrcInvert = (TCopyMode)AX_CMSRCINVERT, cmDstInvert = (TCopyMode)AX_CMDSTINVERT,
                cmBlackness = (TCopyMode)AX_CMBLACKNESS, cmWhiteness = (TCopyMode)AX_CMWHITENESS;
enum TGridDrawStateEnum { gdSelected, gdFocused, gdFixed };

class TObject;
class TComponent;
class TControl;
class TWinControl;
class TForm;
class TPopupMenu;
class TMainMenu;
class TMenuItem;

typedef std::function<void(TObject *Sender)> TNotifyEvent;
typedef std::function<void(TObject *Sender, WideChar &Key)> TKeyPressEvent;
typedef std::function<void(TObject *Sender, Word &Key, TShiftState Shift)> TKeyEvent;
typedef std::function<void(TObject *Sender, TMouseButton Button, TShiftState Shift, int X, int Y)> TMouseEvent;
typedef std::function<void(TObject *Sender, TShiftState Shift, int X, int Y)> TMouseMoveEvent;
typedef std::function<void(TObject *Sender, TCloseAction &Action)> TCloseEvent;
typedef std::function<void(TObject *Sender, bool &CanClose)> TCloseQueryEvent;
typedef Set<TGridDrawStateEnum> TGridDrawState;
typedef std::function<void(TObject *Sender, int ACol, int ARow, TRect &Rect, TGridDrawState State)> TDrawCellEvent;

/* ---- the objects ----------------------------------------------------------------------------------------------- */

class TObject {
public:
    virtual ~TObject() {}
    virtual String ClassName() const { return "TObject"; }
};

class TPersistent : public TObject {};

/* ---- canvases (A6a): TCanvas, its Pen, Brush and Font, and TBitmap, on AESXCL's (ax_cv_*) ------------------------ */

class TCanvas;
class TBitmap;
class TCanvasPart {
protected:
    TCanvas *c;
public:
    explicit TCanvasPart(TCanvas *cv) : c(cv) {}
};
class TPen : public TCanvasPart {
public:
    using TCanvasPart::TCanvasPart;
    TColor GetColor() const;
    void SetColor(TColor v);
    int GetWidth() const;
    void SetWidth(int v);
    TPenStyle GetStyle() const;
    void SetStyle(TPenStyle v);
    TPenMode GetMode() const;
    void SetMode(TPenMode v);
    __declspec(property(get = GetColor, put = SetColor)) TColor Color;
    __declspec(property(get = GetWidth, put = SetWidth)) int Width;
    __declspec(property(get = GetStyle, put = SetStyle)) TPenStyle Style;
    __declspec(property(get = GetMode, put = SetMode)) TPenMode Mode;
};
class TBrush : public TCanvasPart {
public:
    using TCanvasPart::TCanvasPart;
    TColor GetColor() const;
    void SetColor(TColor v);
    TBrushStyle GetStyle() const;
    void SetStyle(TBrushStyle v);
    __declspec(property(get = GetColor, put = SetColor)) TColor Color;
    __declspec(property(get = GetStyle, put = SetStyle)) TBrushStyle Style;
};
class TCanvasFont : public TCanvasPart {
public:
    using TCanvasPart::TCanvasPart;
    String GetName() const;
    void SetName(const String &v);
    int GetSize() const;
    void SetSize(int v);
    TColor GetColor() const;
    void SetColor(TColor v);
    TFontStyles GetStyle() const;
    void SetStyle(TFontStyles v);
    __declspec(property(get = GetName, put = SetName)) String Name;
    __declspec(property(get = GetSize, put = SetSize)) int Size;
    __declspec(property(get = GetColor, put = SetColor)) TColor Color;
    __declspec(property(get = GetStyle, put = SetStyle)) TFontStyles Style;
};

class TCanvas : public TPersistent {
    friend class TPen;
    friend class TBrush;
    friend class TCanvasFont;
    AxCanvas *cv;
    TColor pc = clBlack, bc = clWhite, fc = clBlack;
    int pw = 1, fs = 0;
    TPenStyle ps = psSolid;
    TPenMode pm = pmCopy;
    TBrushStyle bs = bsSolid;
    String fn;
    TFontStyles fst;
    TCopyMode cm = cmSrcCopy;
    TPoint pos;
    TPen FPen{ this };
    TBrush FBrush{ this };
    TCanvasFont FFont{ this };
    void Sync()
    {
        ax_cv_pen(cv, AxColorOf(pc), pw, ps);
        ax_cv_pen_mode(cv, pm);
        ax_cv_brush(cv, AxColorOf(bc), bs);
        ax_cv_font(cv, fn.c_str(), fs, (int)fst.Bits(), AxColorOf(fc));
        ax_cv_copy_mode(cv, (uint32_t)cm);
    }
public:
    explicit TCanvas(AxCanvas *canvas) : cv(canvas) { Sync(); }
    AxCanvas *Handle() const { return cv; }
    TPen *GetPen() { return &FPen; }
    TBrush *GetBrush() { return &FBrush; }
    TCanvasFont *GetFont() { return &FFont; }
    TCopyMode GetCopyMode() const { return cm; }
    void SetCopyMode(TCopyMode v) { cm = v; Sync(); }
    TPoint GetPenPos() const { return pos; }
    void SetPenPos(const TPoint &p) { MoveTo(p.x, p.y); }
    TColor GetPixel(int X, int Y) { uint32_t v = ax_cv_pixel(cv, X, Y); return v == AX_CLNONE ? clNone : TColorOf(v); }
    void SetPixel(int X, int Y, TColor c) { ax_cv_set_pixel(cv, X, Y, AxColorOf(c)); }
    __declspec(property(get = GetPen)) TPen *Pen;
    __declspec(property(get = GetBrush)) TBrush *Brush;
    __declspec(property(get = GetFont)) TCanvasFont *Font;
    __declspec(property(get = GetCopyMode, put = SetCopyMode)) TCopyMode CopyMode;
    __declspec(property(get = GetPenPos, put = SetPenPos)) TPoint PenPos;
    __declspec(property(get = GetPixel, put = SetPixel)) TColor Pixels[][];

    void MoveTo(int X, int Y) { pos = TPoint(X, Y); ax_cv_move_to(cv, X, Y); }
    void LineTo(int X, int Y) { ax_cv_line_to(cv, X, Y); pos = TPoint(X, Y); }
    void Rectangle(int X1, int Y1, int X2, int Y2) { ax_cv_rectangle(cv, X1, Y1, X2, Y2); }
    void Rectangle(const TRect &r) { Rectangle(r.Left, r.Top, r.Right, r.Bottom); }
    void Ellipse(int X1, int Y1, int X2, int Y2) { ax_cv_ellipse(cv, X1, Y1, X2, Y2); }
    void Ellipse(const TRect &r) { Ellipse(r.Left, r.Top, r.Right, r.Bottom); }
    void RoundRect(int X1, int Y1, int X2, int Y2, int X3, int Y3) { ax_cv_round_rect(cv, X1, Y1, X2, Y2, X3, Y3); }
    void FillRect(const TRect &r) { ax_cv_fill_rect(cv, r.Left, r.Top, r.Right, r.Bottom); }
    void FrameRect(const TRect &r) { ax_cv_frame_rect(cv, r.Left, r.Top, r.Right, r.Bottom); }
    void DrawFocusRect(const TRect &r) { ax_cv_focus_rect(cv, r.Left, r.Top, r.Right, r.Bottom); }
    /* Polygon and Polyline: points[0..last], as C++Builder's (its last index) */
    void Polygon(const TPoint *points, int last) { Poly(points, last, true); }
    void Polyline(const TPoint *points, int last) { Poly(points, last, false); }
    void Arc(int X1, int Y1, int X2, int Y2, int X3, int Y3, int X4, int Y4) { ax_cv_arc(cv, X1, Y1, X2, Y2, X3, Y3, X4, Y4); }
    void Pie(int X1, int Y1, int X2, int Y2, int X3, int Y3, int X4, int Y4) { ax_cv_pie(cv, X1, Y1, X2, Y2, X3, Y3, X4, Y4); }
    void Chord(int X1, int Y1, int X2, int Y2, int X3, int Y3, int X4, int Y4) { ax_cv_chord(cv, X1, Y1, X2, Y2, X3, Y3, X4, Y4); }
    void TextOut(int X, int Y, const String &s) { ax_cv_text_out(cv, X, Y, s.c_str()); }
    /* TextRect(Rect, X, Y, Text): the text at X, Y, clipped to Rect */
    void TextRect(const TRect &r, int X, int Y, const String &s)
    {
        ax_cv_clip(cv, r.Left, r.Top, r.Right, r.Bottom);
        if (bs != bsClear)
            ax_cv_fill_rect(cv, r.Left, r.Top, r.Right, r.Bottom);
        ax_cv_text_out(cv, X, Y, s.c_str());
        ax_cv_unclip(cv);
    }
    /* TextRect(Rect, Text, Format): aligned, wrapped, trimmed in it (AX_TF*: tfCenter, tfWordBreak...) */
    void TextRect(TRect &r, String &s, int format) { ax_cv_text_rect(cv, r.Left, r.Top, r.Right, r.Bottom, s.c_str(), format); }
    int TextWidth(const String &s) { return ax_cv_text_width(cv, s.c_str()); }
    int TextHeight(const String &s) { return ax_cv_text_height(cv, s.c_str()); }
    TPoint TextExtent(const String &s) { int w, h; ax_cv_text_size(cv, s.c_str(), &w, &h); return TPoint(w, h); }
    void Draw(int X, int Y, TBitmap *b);
    void StretchDraw(const TRect &r, TBitmap *b);
    void CopyRect(const TRect &dest, TCanvas *src, const TRect &source)
    {
        if (src)
            ax_cv_copy_rect(cv, dest.Left, dest.Top, dest.Right, dest.Bottom, src->cv, source.Left, source.Top, source.Right,
                            source.Bottom);
    }
    /* beyond the VCL (the apps'): a picture's 0xAARRGGBB pixels blended in, an alpha rectangle, a gradient */
    void DrawPixels(const TRect &r, const uint32_t *argb, int w, int h) { ax_cv_image(cv, r.Left, r.Top, r.Right, r.Bottom, argb, w, h); }
    void FillAlpha(const TRect &r, TColor c, int alpha)
    {
        uint32_t v = AxColorOf(c);
        ax_cv_fill_alpha(cv, r.Left, r.Top, r.Right, r.Bottom, (uint32_t)(alpha & 255) << 24 | (v & 0xFFFFFF));
    }
    void GradientFill(const TRect &r, TColor from, TColor to, bool vertical)
    {
        ax_cv_gradient(cv, r.Left, r.Top, r.Right, r.Bottom, AxColorOf(from), AxColorOf(to), vertical);
    }
private:
    void Poly(const TPoint *points, int last, bool closed)
    {
        if (!points || last < 0)
            return;
        std::vector<int> xy;
        for (int i = 0; i <= last; i++)
            xy.push_back(points[i].x), xy.push_back(points[i].y);
        if (closed)
            ax_cv_polygon(cv, xy.data(), last + 1);
        else
            ax_cv_polyline(cv, xy.data(), last + 1);
    }
};

inline TColor TPen::GetColor() const { return c->pc; }
inline void TPen::SetColor(TColor v) { c->pc = v; c->Sync(); }
inline int TPen::GetWidth() const { return c->pw; }
inline void TPen::SetWidth(int v) { c->pw = v; c->Sync(); }
inline TPenStyle TPen::GetStyle() const { return c->ps; }
inline void TPen::SetStyle(TPenStyle v) { c->ps = v; c->Sync(); }
inline TPenMode TPen::GetMode() const { return c->pm; }
inline void TPen::SetMode(TPenMode v) { c->pm = v; c->Sync(); }
inline TColor TBrush::GetColor() const { return c->bc; }
inline void TBrush::SetColor(TColor v) { c->bc = v; c->Sync(); }
inline TBrushStyle TBrush::GetStyle() const { return c->bs; }
inline void TBrush::SetStyle(TBrushStyle v) { c->bs = v; c->Sync(); }
inline String TCanvasFont::GetName() const { return c->fn; }
inline void TCanvasFont::SetName(const String &v) { c->fn = v; c->Sync(); }
inline int TCanvasFont::GetSize() const { return c->fs ? c->fs : 9; }
inline void TCanvasFont::SetSize(int v) { c->fs = v; c->Sync(); }
inline TColor TCanvasFont::GetColor() const { return c->fc; }
inline void TCanvasFont::SetColor(TColor v) { c->fc = v; c->Sync(); }
inline TFontStyles TCanvasFont::GetStyle() const { return c->fst; }
inline void TCanvasFont::SetStyle(TFontStyles v) { c->fst = v; c->Sync(); }

/* a picture of its own, drawn on through its Canvas; a new one white */
class TBitmap : public TPersistent {
    AxCanvas *cv;
    TCanvas FCanvas;
public:
    TBitmap() : cv(ax_cv_new(0, 0)), FCanvas(cv) {}
    ~TBitmap() override { ax_cv_free(cv); }
    TBitmap(const TBitmap &) = delete;
    TBitmap &operator=(const TBitmap &) = delete;
    TCanvas *GetCanvas() { return &FCanvas; }
    int GetWidth() const { return ax_cv_width(cv); }
    void SetWidth(int v) { ax_cv_set_size(cv, v, ax_cv_height(cv)); }
    int GetHeight() const { return ax_cv_height(cv); }
    void SetHeight(int v) { ax_cv_set_size(cv, ax_cv_width(cv), v); }
    void SetSize(int w, int h) { ax_cv_set_size(cv, w, h); }
    bool LoadFromFile(const String &path) { return ax_cv_load(cv, path.c_str()) != 0; }
    bool SaveToFile(const String &path) const { return ax_cv_save(cv, path.c_str()) != 0; }
    void Assign(const TBitmap *src) { ax_cv_assign(cv, src ? src->cv : nullptr); }
    AxCanvas *Handle() const { return cv; }
    __declspec(property(get = GetCanvas)) TCanvas *Canvas;
    __declspec(property(get = GetWidth, put = SetWidth)) int Width;
    __declspec(property(get = GetHeight, put = SetHeight)) int Height;
};

/* the clipboard (A6c): Clipboard()->AsText, HasFormat(CF_TEXT), Assign(a bitmap), GetBitmap(into a bitmap), Clear */
#ifndef CF_TEXT
#define CF_TEXT 1
#define CF_BITMAP 2
#define CF_DIB 8
#define CF_UNICODETEXT 13
#define CF_DIBV5 17
#endif
class TClipboard : public TPersistent {
public:
    String GetAsText()
    {
        char *s = ax_clipboard_text();
        String r = s ? s : "";
        std::free(s);
        return r;
    }
    void SetAsText(const String &s) { ax_clipboard_set_text(s.c_str()); }
    __declspec(property(get = GetAsText, put = SetAsText)) String AsText;
    bool HasFormat(int format)
    {
        int f = format == CF_TEXT || format == CF_UNICODETEXT ? AX_CFTEXT
              : format == CF_BITMAP || format == CF_DIB || format == CF_DIBV5 ? AX_CFPICTURE : 0;
        return f && ax_clipboard_has(f);
    }
    void Clear() { ax_clipboard_clear(); }
    void Assign(TBitmap *b);                /* the bitmap's picture onto the clipboard */
    bool GetBitmap(TBitmap *b);             /* the clipboard's picture into the bitmap: false none */
};
inline TClipboard *Clipboard()
{
    static TClipboard c;
    return &c;
}

inline void TCanvas::Draw(int X, int Y, TBitmap *b) { if (b) ax_cv_draw(cv, X, Y, b->Handle()); }
inline void TClipboard::Assign(TBitmap *b)
{
    int w, h;
    uint32_t *px = b ? ax_cv_pixels(b->Handle(), &w, &h) : nullptr;
    if (px)
        ax_clipboard_set_picture(px, w, h);
}
inline bool TClipboard::GetBitmap(TBitmap *b)
{
    int w, h;
    uint32_t *px = b ? ax_clipboard_picture(&w, &h) : nullptr;
    if (!px)
        return false;
    b->SetSize(w, h);
    int cw, ch;
    std::memcpy(ax_cv_pixels(b->Handle(), &cw, &ch), px, sizeof(uint32_t) * (size_t)w * (size_t)h);
    std::free(px);
    ax_cv_changed(b->Handle());
    return true;
}
inline void TCanvas::StretchDraw(const TRect &r, TBitmap *b)
{
    if (b)
        ax_cv_stretch_draw(cv, r.Left, r.Top, r.Right, r.Bottom, b->Handle());
}

class TComponent;

/* a part of a component's members under a name: Font, Pen, Brush, SelAttributes, EditLabel, Canvas */
class TSubObject {
    TComponent *o;
    String pre;
public:
    TSubObject(TComponent *owner, const String &prefix) : o(owner), pre(prefix) {}
    TColor GetColor();
    void SetColor(TColor v);
    double GetSize();
    void SetSize(double v);
    bool GetFlag(const char *n);
    void SetFlag(const char *n, bool v);
    bool GetBold() { return GetFlag("Bold"); }
    void SetBold(bool v) { SetFlag("Bold", v); }
    bool GetItalic() { return GetFlag("Italic"); }
    void SetItalic(bool v) { SetFlag("Italic", v); }
    bool GetUnderline() { return GetFlag("Underline"); }
    void SetUnderline(bool v) { SetFlag("Underline", v); }
    bool GetStrikeOut() { return GetFlag("StrikeOut"); }
    void SetStrikeOut(bool v) { SetFlag("StrikeOut", v); }
    TFontStyles GetStyle();
    void SetStyle(TFontStyles s);
    String GetText(const char *n);
    void SetText(const char *n, const String &v);
    String GetName() { return GetText("Name"); }
    void SetName(const String &v) { SetText("Name", v); }
    String GetCaption() { return GetText("Caption"); }
    void SetCaption(const String &v) { SetText("Caption", v); }
    double GetWidth();
    void SetWidth(double v);
    TSubObject *GetFont();
    __declspec(property(get = GetColor, put = SetColor)) TColor Color;
    __declspec(property(get = GetSize, put = SetSize)) double Size;
    __declspec(property(get = GetBold, put = SetBold)) bool Bold;
    __declspec(property(get = GetItalic, put = SetItalic)) bool Italic;
    __declspec(property(get = GetUnderline, put = SetUnderline)) bool Underline;
    __declspec(property(get = GetStrikeOut, put = SetStrikeOut)) bool StrikeOut;
    __declspec(property(get = GetStyle, put = SetStyle)) TFontStyles Style;
    __declspec(property(get = GetName, put = SetName)) String Name;
    __declspec(property(get = GetCaption, put = SetCaption)) String Caption;
    __declspec(property(get = GetWidth, put = SetWidth)) double Width;
    __declspec(property(get = GetFont)) TSubObject *Font;
};
typedef TSubObject TFont, TTextAttributes, TBoundLabel;   /* (a canvas's: TCanvas, TPen, TBrush above) */

/* a list of strings of a component: Items, Lines, Tabs... */
class TStrings : public TPersistent {
    TComponent *o;
    String name;
    std::vector<String> all();
    void put(const std::vector<String> &v);
public:
    TStrings(TComponent *owner, const String &member) : o(owner), name(member) {}
    int Add(const String &s);
    void Insert(int i, const String &s);
    void Delete(int i);
    void Clear();
    int IndexOf(const String &s);
    int GetCount();
    String GetString(int i);
    void PutString(int i, const String &s);
    String GetText();
    void SetText(const String &s);
    void BeginUpdate() {}
    void EndUpdate() {}
    __declspec(property(get = GetCount)) int Count;
    __declspec(property(get = GetString, put = PutString)) String Strings[];
    __declspec(property(get = GetText, put = SetText)) String Text;
};
typedef TStrings TStringList;

/* an event of any of the kinds, a form's handler bound to it by name */
struct AxAnyEvent {
    int kind = 0;                           /* 0 notify, 1 key press, 2 key, 3 mouse, 4 mouse move, 5 close, 6 close query, 7 draw cell */
    TNotifyEvent notify;
    TKeyPressEvent keypress;
    TKeyEvent key;
    TMouseEvent mouse;
    TMouseMoveEvent mousemove;
    TCloseEvent close;
    TCloseQueryEvent closequery;
    TDrawCellEvent drawcell;                /* 7 */
};

#define AX_EVENT_PROP(Name, Type)                                                                     \
    Type Get##Name() { return Ev(#Name)->Type##_slot(); }                                            \
    void Set##Name(const Type &e) { SetEvent(#Name, e); }                                            \
    __declspec(property(get = Get##Name, put = Set##Name)) Type Name;

class TComponent : public TPersistent {
    friend class TStrings;
    friend class TSubObject;
    friend class TApplication;
    struct Slot {
        TComponent *self = nullptr;
        std::string name;
        AxAnyEvent e;
        TNotifyEvent TNotifyEvent_slot() { return e.notify; }
        TKeyPressEvent TKeyPressEvent_slot() { return e.keypress; }
        TKeyEvent TKeyEvent_slot() { return e.key; }
        TMouseEvent TMouseEvent_slot() { return e.mouse; }
        TMouseMoveEvent TMouseMoveEvent_slot() { return e.mousemove; }
        TCloseEvent TCloseEvent_slot() { return e.close; }
        TCloseQueryEvent TCloseQueryEvent_slot() { return e.closequery; }
        TDrawCellEvent TDrawCellEvent_slot() { return e.drawcell; }
    };
    std::map<std::string, Slot> FEvents;
    std::map<std::string, std::unique_ptr<TSubObject>> FSubs;
    std::map<std::string, std::unique_ptr<TStrings>> FLists;
    std::vector<TComponent *> FComponents;
    TComponent *FOwner = nullptr;
protected:
    AxControl *FAx = nullptr;
    static AxControl *ContainerFor(TComponent *owner);      /* where a component made in code goes first */
    void Adopt(AxControl *c);
    Slot *Ev(const char *name) { return &FEvents[name]; }
public:
    explicit TComponent(TComponent *AOwner);
    TComponent(TComponent *AOwner, const char *vclClass);   /* made by its class's name (the descriptors) */
    TComponent(TComponent *AOwner, AxControl *existing);    /* a form file's: its control given */
    virtual ~TComponent();
    String ClassName() const override { return FAx ? ax_class_name(FAx) : "TComponent"; }
    AxControl *Ax() const { return FAx; }                   /* the C API's control */
    static TComponent *Of(AxControl *c);                    /* the object of a control; NULL none */
    void AxLost();                                          /* (its control freed by the C side) */

    /* members by name (the descriptors' layer): the generated classes' properties */
    String GetStr(const char *m, const AxValue *a = nullptr, int na = 0);
    void SetStr(const char *m, const String &v, const AxValue *a = nullptr, int na = 0);
    long long GetInt(const char *m, const AxValue *a = nullptr, int na = 0);
    void SetInt(const char *m, long long v, const AxValue *a = nullptr, int na = 0);
    double GetReal(const char *m, const AxValue *a = nullptr, int na = 0);
    void SetReal(const char *m, double v, const AxValue *a = nullptr, int na = 0);
    bool GetBool(const char *m, const AxValue *a = nullptr, int na = 0) { return GetInt(m, a, na) != 0; }
    void SetBool(const char *m, bool v, const AxValue *a = nullptr, int na = 0);
    AxValue Call(const char *m, const AxValue *a = nullptr, int na = 0);
    TSubObject *Sub(const char *prefix);
    TStrings *List(const char *member);
    static AxValue V(const String &s) { AxValue v = { AXV_STR, 0, 0, s.c_str() }; return v; }
    static AxValue V(int i) { AxValue v = { AXV_INT, i, (double)i, nullptr }; return v; }
    static AxValue V(double r) { AxValue v = { AXV_REAL, (long long)r, r, nullptr }; return v; }
    static AxValue V(bool b) { AxValue v = { AXV_BOOL, b, (double)b, nullptr }; return v; }

    /* events by name: a form file's ("OnClick"), or set as properties */
    bool SetEvent(const char *name, const AxAnyEvent &e);
    void SetEvent(const char *name, const TNotifyEvent &e) { AxAnyEvent a; a.kind = 0; a.notify = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TKeyPressEvent &e) { AxAnyEvent a; a.kind = 1; a.keypress = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TKeyEvent &e) { AxAnyEvent a; a.kind = 2; a.key = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TMouseEvent &e) { AxAnyEvent a; a.kind = 3; a.mouse = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TMouseMoveEvent &e) { AxAnyEvent a; a.kind = 4; a.mousemove = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TCloseEvent &e) { AxAnyEvent a; a.kind = 5; a.close = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TCloseQueryEvent &e) { AxAnyEvent a; a.kind = 6; a.closequery = e; SetEvent(name, a); }
    void SetEvent(const char *name, const TDrawCellEvent &e) { AxAnyEvent a; a.kind = 7; a.drawcell = e; SetEvent(name, a); }
    void FireEvent(const char *name, void *args);           /* (the trampolines') */

    String GetName() { return FAx ? ax_name(FAx) : ""; }
    void SetName(const String &s) { if (FAx) ax_set_name(FAx, s.c_str()); }
    NativeInt GetTag() { return FAx ? ax_tag(FAx) : 0; }
    void SetTag(NativeInt v) { if (FAx) ax_set_tag(FAx, v); }
    TComponent *GetOwner() { return FOwner; }
    int GetComponentCount() { return (int)FComponents.size(); }
    TComponent *GetComponent(int i) { return i >= 0 && i < (int)FComponents.size() ? FComponents[(size_t)i] : nullptr; }
    TComponent *FindComponent(const String &name);
    __declspec(property(get = GetName, put = SetName)) String Name;
    __declspec(property(get = GetTag, put = SetTag)) NativeInt Tag;
    __declspec(property(get = GetOwner)) TComponent *Owner;
    __declspec(property(get = GetComponentCount)) int ComponentCount;
    __declspec(property(get = GetComponent)) TComponent *Components[];

    AX_EVENT_PROP(OnClick, TNotifyEvent)
    AX_EVENT_PROP(OnTimer, TNotifyEvent)
    AX_EVENT_PROP(OnExecute, TNotifyEvent)
    AX_EVENT_PROP(OnUpdate, TNotifyEvent)
    AX_EVENT_PROP(OnPopup, TNotifyEvent)
    AX_EVENT_PROP(OnFind, TNotifyEvent)
    AX_EVENT_PROP(OnReplace, TNotifyEvent)
};

class TControl : public TComponent {
    std::unique_ptr<TCanvas> FCanvas;
public:
    using TComponent::TComponent;
    /* its Canvas (A6a: a paint box's, an image's, a draw grid's, while it paints; an image's keeps what it draws) */
    TCanvas *GetCanvas() { if (!FCanvas && FAx) FCanvas.reset(new TCanvas(ax_canvas(FAx))); return FCanvas.get(); }
    __declspec(property(get = GetCanvas)) TCanvas *Canvas;
    int GetLeft() { return ax_left(FAx); }
    void SetLeft(int v) { ax_set_left(FAx, v); }
    int GetTop() { return ax_top(FAx); }
    void SetTop(int v) { ax_set_top(FAx, v); }
    int GetWidth() { return ax_width(FAx); }
    void SetWidth(int v) { ax_set_width(FAx, v); }
    int GetHeight() { return ax_height(FAx); }
    void SetHeight(int v) { ax_set_height(FAx, v); }
    int GetClientWidth() { return ax_client_width(FAx); }
    void SetClientWidth(int v) { ax_set_client_size(FAx, v, ax_client_height(FAx)); }
    int GetClientHeight() { return ax_client_height(FAx); }
    void SetClientHeight(int v) { ax_set_client_size(FAx, ax_client_width(FAx), v); }
    TAlign GetAlign() { return (TAlign)ax_align(FAx); }
    void SetAlign(TAlign v) { ax_set_align(FAx, v); }
    TAnchors GetAnchors() { return TAnchors::FromBits((unsigned)ax_anchors(FAx)); }
    void SetAnchors(TAnchors v) { ax_set_anchors(FAx, (int)v.Bits()); }
    bool GetVisible() { return ax_visible(FAx); }
    void SetVisible(bool v) { ax_set_visible(FAx, v); }
    bool GetEnabled() { return ax_enabled(FAx); }
    void SetEnabled(bool v) { ax_set_enabled(FAx, v); }
    String GetCaption() { return ax_caption(FAx); }
    void SetCaption(const String &s) { ax_set_caption(FAx, s.c_str()); }
    String GetText() { return ax_text(FAx); }
    void SetText(const String &s) { ax_set_text(FAx, s.c_str()); }
    String GetHint() { return GetStr("Hint"); }
    void SetHint(const String &s) { SetStr("Hint", s); }
    TColor GetColor() { return (TColor)GetInt("Color"); }
    void SetColor(TColor c) { SetInt("Color", c); }
    TWinControl *GetParent();
    void SetParent(TWinControl *p);
    TPopupMenu *GetPopupMenu();
    void SetPopupMenu(TPopupMenu *m);
    TFont *GetFont() { return Sub("Font"); }
    void SetBounds(int l, int t, int w, int h) { ax_set_bounds(FAx, l, t, w, h); }
    void Show() { ax_show(FAx); }
    void Hide() { ax_hide(FAx); }
    void Repaint() { ax_repaint(FAx); }
    void Invalidate() { ax_repaint(FAx); }
    void Refresh() { ax_repaint(FAx); }
    __declspec(property(get = GetLeft, put = SetLeft)) int Left;
    __declspec(property(get = GetTop, put = SetTop)) int Top;
    __declspec(property(get = GetWidth, put = SetWidth)) int Width;
    __declspec(property(get = GetHeight, put = SetHeight)) int Height;
    __declspec(property(get = GetClientWidth, put = SetClientWidth)) int ClientWidth;
    __declspec(property(get = GetClientHeight, put = SetClientHeight)) int ClientHeight;
    __declspec(property(get = GetAlign, put = SetAlign)) TAlign Align;
    __declspec(property(get = GetAnchors, put = SetAnchors)) TAnchors Anchors;
    __declspec(property(get = GetVisible, put = SetVisible)) bool Visible;
    __declspec(property(get = GetEnabled, put = SetEnabled)) bool Enabled;
    __declspec(property(get = GetCaption, put = SetCaption)) String Caption;
    __declspec(property(get = GetText, put = SetText)) String Text;
    __declspec(property(get = GetHint, put = SetHint)) String Hint;
    __declspec(property(get = GetColor, put = SetColor)) TColor Color;
    __declspec(property(get = GetParent, put = SetParent)) TWinControl *Parent;
    __declspec(property(get = GetPopupMenu, put = SetPopupMenu)) TPopupMenu *PopupMenu;
    __declspec(property(get = GetFont)) TFont *Font;
    AX_EVENT_PROP(OnDblClick, TNotifyEvent)
    AX_EVENT_PROP(OnChange, TNotifyEvent)
    AX_EVENT_PROP(OnResize, TNotifyEvent)
    AX_EVENT_PROP(OnPaint, TNotifyEvent)
    AX_EVENT_PROP(OnSelect, TNotifyEvent)
    AX_EVENT_PROP(OnMouseDown, TMouseEvent)
    AX_EVENT_PROP(OnMouseUp, TMouseEvent)
    AX_EVENT_PROP(OnMouseMove, TMouseMoveEvent)
    AX_EVENT_PROP(OnDrawCell, TDrawCellEvent)
};

class TGraphicControl : public TControl {
public:
    using TControl::TControl;
};

class TWinControl : public TControl {
public:
    using TControl::TControl;
    int GetTabOrder() { return ax_tab_order(FAx); }
    void SetTabOrder(int v) { ax_set_tab_order(FAx, v); }
    bool GetTabStop() { return ax_tab_stop(FAx); }
    void SetTabStop(bool v) { ax_set_tab_stop(FAx, v); }
    void SetFocus() { ax_set_focus(FAx); }
    bool Focused() { return ax_focused(FAx); }
    bool CanFocus() { return ax_can_focus(FAx); }
    int GetControlCount();
    TControl *GetControl(int i);
    __declspec(property(get = GetTabOrder, put = SetTabOrder)) int TabOrder;
    __declspec(property(get = GetTabStop, put = SetTabStop)) bool TabStop;
    __declspec(property(get = GetControlCount)) int ControlCount;
    __declspec(property(get = GetControl)) TControl *Controls[];
    AX_EVENT_PROP(OnEnter, TNotifyEvent)
    AX_EVENT_PROP(OnExit, TNotifyEvent)
    AX_EVENT_PROP(OnKeyPress, TKeyPressEvent)
    AX_EVENT_PROP(OnKeyDown, TKeyEvent)
    AX_EVENT_PROP(OnKeyUp, TKeyEvent)
};

/* what a form class says of itself (C++Builder: its RTTI) -- its fields and handlers, by name */
class AxPublisher {
public:
    std::map<std::string, std::function<void(TComponent *)>> fields;
    std::map<std::string, AxAnyEvent> handlers;
    template <class F, class C> void Field(const char *name, C *&field)
    {
        fields[name] = [&field](TComponent *c) { field = dynamic_cast<C *>(c); };
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *))
    {
        AxAnyEvent e; e.kind = 0; e.notify = [self, m](TObject *s) { (self->*m)(s); }; handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, WideChar &))
    {
        AxAnyEvent e; e.kind = 1; e.keypress = [self, m](TObject *s, WideChar &k) { (self->*m)(s, k); }; handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, Word &, TShiftState))
    {
        AxAnyEvent e; e.kind = 2; e.key = [self, m](TObject *s, Word &k, TShiftState sh) { (self->*m)(s, k, sh); }; handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, TMouseButton, TShiftState, int, int))
    {
        AxAnyEvent e; e.kind = 3; e.mouse = [self, m](TObject *s, TMouseButton b, TShiftState sh, int x, int y) { (self->*m)(s, b, sh, x, y); };
        handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, TShiftState, int, int))
    {
        AxAnyEvent e; e.kind = 4; e.mousemove = [self, m](TObject *s, TShiftState sh, int x, int y) { (self->*m)(s, sh, x, y); };
        handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, TCloseAction &))
    {
        AxAnyEvent e; e.kind = 5; e.close = [self, m](TObject *s, TCloseAction &a) { (self->*m)(s, a); }; handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, bool &))
    {
        AxAnyEvent e; e.kind = 6; e.closequery = [self, m](TObject *s, bool &c) { (self->*m)(s, c); }; handlers[name] = e;
    }
    template <class F> void Handler(const char *name, F *self, void (__fastcall F::*m)(TObject *, int, int, TRect &, TGridDrawState))
    {
        AxAnyEvent e; e.kind = 7;
        e.drawcell = [self, m](TObject *s, int c, int r, TRect &rc, TGridDrawState st) { (self->*m)(s, c, r, rc, st); };
        handlers[name] = e;
    }
};

/* in a form class: AX_PUBLISHED(TForm1, AX_FIELD(Button1) AX_HANDLER(Button1Click)) */
#define AX_PUBLISHED(Class, list)                                                                    \
    void AxPublish(AxPublisher &p) override { typedef Class AxSelf; (void)sizeof(AxSelf *); list }
#define AX_FIELD(name) p.Field<AxSelf>(#name, name);
#define AX_HANDLER(name) p.Handler<AxSelf>(#name, this, &AxSelf::name);

class TForm : public TWinControl {
    friend class TApplication;
public:
    explicit TForm(TComponent *AOwner);
    TForm(TComponent *AOwner, AxControl *existing) : TWinControl(AOwner, existing) {}
    virtual void AxPublish(AxPublisher &) {}
    bool LoadForm(TForm *self, const String &file);     /* the form file: its components, fields and handlers */
    TPosition GetPosition() { return (TPosition)ax_form_position(FAx); }
    void SetPosition(TPosition p) { ax_set_form_position(FAx, p); }
    TFormBorderStyle GetBorderStyle() { return (TFormBorderStyle)ax_border_style(FAx); }
    void SetBorderStyle(TFormBorderStyle b) { ax_set_border_style(FAx, b); }
    bool GetKeyPreview() { return GetBool("KeyPreview"); }
    void SetKeyPreview(bool v) { ax_set_key_preview(FAx, v); SetBool("KeyPreview", v); }
    TModalResult GetModalResult() { return ax_modal_result(FAx); }
    void SetModalResult(TModalResult m) { ax_set_modal_result(FAx, m); }
    TMainMenu *GetMenu();
    void SetMenu(TMainMenu *m);
    TWinControl *GetActiveControl();
    void SetActiveControl(TWinControl *c);
    int ShowModal() { return ax_show_modal(FAx); }
    void Close() { ax_close(FAx); }
    void Release();
    void BringToFront() { ax_bring_to_front(FAx); }
    /* (A13 V7) MDI: a form's FormStyle is fsMDIForm, its children's fsMDIChild; WindowMenu has the list of them */
    TFormStyle GetFormStyle() { return (TFormStyle)ax_form_style(FAx); }
    void SetFormStyle(TFormStyle s) { ax_set_form_style(FAx, s); }
    TWindowState GetWindowState() { return (TWindowState)ax_window_state(FAx); }
    void SetWindowState(TWindowState s) { ax_set_window_state(FAx, s); }
    int GetMDIChildCount() { return ax_mdi_count(FAx); }
    TForm *GetMDIChild(int i);
    TForm *GetActiveMDIChild();
    TMenuItem *GetWindowMenu();
    void SetWindowMenu(TMenuItem *m);
    TTileMode TileMode = tbHorizontal;
    void Cascade() { ax_mdi_arrange(FAx, AX_MDCASCADE); }
    void Tile() { ax_mdi_arrange(FAx, TileMode == tbVertical ? AX_MDTILEVERT : AX_MDTILEHORZ); }
    void ArrangeIcons() { ax_mdi_arrange(FAx, AX_MDICONS); }
    void Next() { ax_mdi_next(FAx, 0); }
    void Previous() { ax_mdi_next(FAx, 1); }
    __declspec(property(get = GetFormStyle, put = SetFormStyle)) TFormStyle FormStyle;
    __declspec(property(get = GetWindowState, put = SetWindowState)) TWindowState WindowState;
    __declspec(property(get = GetMDIChildCount)) int MDIChildCount;
    __declspec(property(get = GetMDIChild)) TForm *MDIChildren[];
    __declspec(property(get = GetActiveMDIChild)) TForm *ActiveMDIChild;
    __declspec(property(get = GetWindowMenu, put = SetWindowMenu)) TMenuItem *WindowMenu;
    __declspec(property(get = GetPosition, put = SetPosition)) TPosition Position;
    __declspec(property(get = GetBorderStyle, put = SetBorderStyle)) TFormBorderStyle BorderStyle;
    __declspec(property(get = GetKeyPreview, put = SetKeyPreview)) bool KeyPreview;
    __declspec(property(get = GetModalResult, put = SetModalResult)) TModalResult ModalResult;
    __declspec(property(get = GetMenu, put = SetMenu)) TMainMenu *Menu;
    __declspec(property(get = GetActiveControl, put = SetActiveControl)) TWinControl *ActiveControl;
    AX_EVENT_PROP(OnCreate, TNotifyEvent)
    AX_EVENT_PROP(OnShow, TNotifyEvent)
    AX_EVENT_PROP(OnHide, TNotifyEvent)
    AX_EVENT_PROP(OnActivate, TNotifyEvent)
    AX_EVENT_PROP(OnDeactivate, TNotifyEvent)
    AX_EVENT_PROP(OnClose, TCloseEvent)
    AX_EVENT_PROP(OnCloseQuery, TCloseQueryEvent)
    AX_EVENT_PROP(OnLanguageChange, TNotifyEvent)  /* (A6d: the language changed; its form file's words are already) */
};
typedef TForm TCustomForm;

/* ---- the application --------------------------------------------------------------------------------------- */

struct AxMetaClass {
    void (*make)(TComponent *owner, void *ref);
};
template <class T> AxMetaClass AxClassOf() { return AxMetaClass{ [](TComponent *o, void *ref) { *(T **)ref = new T(o); } }; }
#define __classid(T) (AxClassOf<T>())

class Exception : public TObject {
public:
    String Message;
    explicit Exception(const String &msg) : Message(msg) {}
};

class TApplication : public TComponent {
    TForm *FMain = nullptr;
    String FTitle;
    bool FTaskBar = true;
public:
    TApplication() : TComponent(nullptr) {}
    ~TApplication();
    void Initialize();
    void CreateForm(const AxMetaClass &mc, void *ref);
    void Run();
    void Terminate() { ax_terminate(); }
    void ProcessMessages() { ax_process_messages(); }
    void ShowException(Exception *e);
    int MessageBox(const String &text, const String &caption, int flags = 0)    /* (inline: windows.h's macro) */
    {
        (void)caption, (void)flags;
        return ax_message_dlg(text.c_str(), AX_MTINFORMATION, AX_MBOK);
    }
    TForm *GetMainForm() { return FMain; }
    String GetTitle() { return FTitle; }
    void SetTitle(const String &t) { FTitle = t; }
    bool GetTaskBar() { return FTaskBar; }
    void SetTaskBar(bool v) { FTaskBar = v; }
    __declspec(property(get = GetMainForm)) TForm *MainForm;
    __declspec(property(get = GetTitle, put = SetTitle)) String Title;
    __declspec(property(get = GetTaskBar, put = SetTaskBar)) bool MainFormOnTaskBar;
};
extern TApplication *Application;

void ShowMessage(const String &msg);
int MessageDlg(const String &msg, TMsgDlgType type, TMsgDlgButtons buttons, int help = 0);
bool InputQuery(const String &caption, const String &prompt, String &value);

/* languages (A6d; aesxcl.h's ax_lang_*): a program's words by id from a pack folder (strings.msg, po\LL.po), the
 * form files' words translated as they load, the language changed while it runs (each form's OnLanguageChange) */
inline int LoadLanguagePack(const String &dir) { return ax_lang_load(dir.c_str()); }
inline String Tr(const String &id) { return String(ax_tr(id.c_str())); }
inline String GetLanguage() { return String(ax_language()); }
inline void SetLanguage(const String &lang) { ax_set_language(lang.c_str()); }  /* "": the system's */
String InputBox(const String &caption, const String &prompt, const String &def);

/* a form file's control's object, of its class (generated: the components' classes) */
inline TComponent *AxMake(const char *vclClass, TComponent *owner, AxControl *c);

/* the components: TButton, TEdit, TListBox... (generated from the descriptors) */
#include "aesxcl_comp.hpp"

#endif
