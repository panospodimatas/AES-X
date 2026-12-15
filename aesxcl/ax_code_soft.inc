// ax_code_soft.inc - AESXCL: TCodeEdit's Scintilla platform on Atari TOS (A12): its Font and Surface, drawn by
// AESXCL itself into the editor's picture -- ax_code_plat.cxx's, in place of its cairo, FreeType and fontconfig
// part (it has none of them on the Atari); its Windows, pop-ups, list and Platform are ax_code_plat.cxx's as they are.
//
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A Font is the ST's own 8x16 system font (EmuTOS's, as the AES draws its text: tos\font8x16.c), whatever face
// Scintilla asks for -- below 10 points (B14a) the system's 8x8 (Line-A's, tos\ax_text_tos.c) -- monospaced, 8 pixels a character; bold is each glyph drawn twice, a pixel apart, and
// italic slanted; a character the Atari's set has not is '?' (vdi_tos.c's tos_atari_char).  A Surface draws into
// a picture of 0xAARRGGBB pixels -- the context's (tos\scicompat\cairo.h: its translation and clip), or a pixmap's
// own -- by itself: rectangles, lines, polygons and ellipses whole pixels, translucent ones mixed with what is under
// them, images (RGBA) and pixmaps copied, gradients row by row.  What is drawn here is what the control shows (the
// picture through ax_look_image: the screen's nearest pens), so every edge falls on a pixel.

extern "C" const unsigned char *tos_font8x16(void);     // 256 bytes a row, 16 rows: character c's at c
extern "C" const unsigned char *tos_font8x8(int *stride);  // Line-A's 8x8: stride bytes a row, 8 rows; NULL none
extern "C" unsigned char tos_atari_char(unsigned u);    // a character's code in the Atari's set, 0 none

namespace {

constexpr int glyphW = 8, glyphH = 16, glyphAscent = 13;

class FontSoft : public Font {
public:
	bool bold;
	bool italic;
	const unsigned char *bits;                  // the bitmap: stride bytes a row, h rows
	int stride, h, ascent;
	explicit FontSoft(const FontParameters &fp) noexcept :
		bold(fp.weight >= FontWeight::SemiBold), italic(fp.italic), bits(nullptr), stride(256), h(glyphH),
		ascent(glyphAscent) {
		if (fp.size < 10.0f && (bits = tos_font8x8(&stride)) != nullptr)
			h = 8, ascent = 6;
		else
			bits = tos_font8x16(), stride = 256;
	}
};

const FontSoft *AsFont(const Font *f) noexcept {
	return static_cast<const FontSoft *>(f);
}

// UTF-8 decoded a character at a time: its code point and its length (a byte that begins no character is one
// character, U+FFFD)
unsigned int NextChar(std::string_view text, size_t i, size_t *len) noexcept {
	const unsigned char *us = reinterpret_cast<const unsigned char *>(text.data());
	const int w = UTF8Classify(us + i, text.length() - i);
	if (w & UTF8MaskInvalid) {
		*len = 1;
		return 0xFFFD;
	}
	*len = w & UTF8MaskWidth;
	return UnicodeFromUTF8(us + i);
}

uint32_t Argb(ColourRGBA c) noexcept {
	return static_cast<uint32_t>(c.GetAlpha()) << 24 | static_cast<uint32_t>(c.GetRed()) << 16 |
	       static_cast<uint32_t>(c.GetGreen()) << 8 | c.GetBlue();
}

int Px(XYPOSITION v) noexcept {
	return static_cast<int>(std::floor(v + 0.5));
}

}

namespace Scintilla::Internal {

// ---- Font ---------------------------------------------------------------------------

std::shared_ptr<Font> Font::Allocate(const FontParameters &fp) {
	return std::make_shared<FontSoft>(fp);
}

// ---- Surface ------------------------------------------------------------------------

class SurfaceSoft : public Surface {
	cairo_surface_t *pic = nullptr;             // what it draws into
	bool owned = false;                         // a pixmap's own picture
	double tx = 0, ty = 0;                      // its origin in the picture
	int clip[4] = {0, 0, 0, 0};                 // [x0, x1) [y0, y1) in the picture
	std::vector<std::array<int, 4>> clips;      // SetClip's, PopClip's
	SurfaceMode mode;
	bool inited = false;

	// a pixel (the surface's own coordinates made the picture's) of a colour over what is there
	void Put(int x, int y, uint32_t c) noexcept {
		if (x < clip[0] || x >= clip[2] || y < clip[1] || y >= clip[3])
			return;
		uint32_t &p = pic->data[static_cast<size_t>(y) * static_cast<size_t>(pic->w) + static_cast<size_t>(x)];
		p = axsoft_over(p, c);
	}
	// [x0, x1) [y0, y1), the picture's, filled
	void FillPx(int x0, int y0, int x1, int y1, uint32_t c) noexcept {
		if (!pic)
			return;
		x0 = std::max(x0, clip[0]), y0 = std::max(y0, clip[1]);
		x1 = std::min(x1, clip[2]), y1 = std::min(y1, clip[3]);
		for (int y = y0; y < y1; y++) {
			uint32_t *row = pic->data + static_cast<size_t>(y) * static_cast<size_t>(pic->w);
			if ((c >> 24) == 255)
				std::fill(row + x0, row + std::max(x0, x1), c);
			else
				for (int x = x0; x < x1; x++)
					row[x] = axsoft_over(row[x], c);
		}
	}
	// a rectangle of the surface's, whole pixels in the picture
	void Edges(PRectangle rc, int &x0, int &y0, int &x1, int &y1) const noexcept {
		x0 = Px(rc.left + tx), y0 = Px(rc.top + ty), x1 = Px(rc.right + tx), y1 = Px(rc.bottom + ty);
	}
	void FillRc(PRectangle rc, uint32_t c) noexcept {
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		FillPx(x0, y0, x1, y1, c);
	}
	void FrameRc(PRectangle rc, uint32_t c) noexcept {
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		if (x1 <= x0 || y1 <= y0)
			return;
		FillPx(x0, y0, x1, y0 + 1, c);
		FillPx(x0, y1 - 1, x1, y1, c);
		FillPx(x0, y0 + 1, x0 + 1, y1 - 1, c);
		FillPx(x1 - 1, y0 + 1, x1, y1 - 1, c);
	}
	// a line from one pixel to another, the last one not drawn (as cairo's with LineDrawsFinal off)
	void Line(int x0, int y0, int x1, int y1, uint32_t c, bool last = false) noexcept {
		const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
		const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
		int err = dx + dy;
		for (;;) {
			if (x0 == x1 && y0 == y1) {
				if (last)
					Put(x0, y0, c);
				break;
			}
			Put(x0, y0, c);
			const int e2 = 2 * err;
			if (e2 >= dy)
				err += dy, x0 += sx;
			if (e2 <= dx)
				err += dx, y0 += sy;
		}
	}
	// a polygon filled, row by row (its rows' middles in it: even-odd)
	void FillPolygon(const Point *pts, size_t n, uint32_t c) {
		if (n < 3)
			return;
		double top = pts[0].y, bottom = pts[0].y;
		for (size_t i = 1; i < n; i++)
			top = std::min(top, pts[i].y), bottom = std::max(bottom, pts[i].y);
		std::vector<double> xs;
		for (int y = Px(top + ty); y < Px(bottom + ty); y++) {
			const double yc = y + 0.5 - ty;
			xs.clear();
			for (size_t i = 0; i < n; i++) {
				const Point a = pts[i], b = pts[(i + 1) % n];
				if ((a.y <= yc && b.y > yc) || (b.y <= yc && a.y > yc))
					xs.push_back(a.x + (yc - a.y) * (b.x - a.x) / (b.y - a.y));
			}
			std::sort(xs.begin(), xs.end());
			for (size_t i = 0; i + 1 < xs.size(); i += 2)
				FillPx(Px(xs[i] + tx), y, Px(xs[i + 1] + tx), y + 1, c);
		}
	}
	// an ellipse in [x0, x1) [y0, y1) filled, or its edge
	void EllipseIn(int x0, int y0, int x1, int y1, uint32_t c, bool filled) {
		const double cx = (x0 + x1) / 2.0, cy = (y0 + y1) / 2.0, rx = (x1 - x0) / 2.0, ry = (y1 - y0) / 2.0;
		if (rx <= 0 || ry <= 0)
			return;
		int prev0 = 0, prev1 = 0;
		for (int y = y0; y < y1; y++) {
			const double d = (y + 0.5 - cy) / ry;
			const double half = rx * std::sqrt(std::max(0.0, 1 - d * d));
			const int a = Px(cx - half), b = Px(cx + half);
			if (filled) {
				FillPx(a, y, b, y + 1, c);
			} else {
				const bool first = y == y0, final = y == y1 - 1;
				FillPx(a, y, first || final ? b : std::max(a + 1, std::min(prev0, b)), y + 1, c);
				FillPx(first || final ? a : std::min(b - 1, std::max(prev1, a)), y, b, y + 1, c);
			}
			prev0 = a, prev1 = b;
		}
	}
	// one character (the Atari's code) with its top left at x, y of the picture
	void Glyph(int x, int y, unsigned char ch, const FontSoft *f, uint32_t c) noexcept {
		const unsigned char *font = f ? f->bits : tos_font8x16();
		const int stride = f ? f->stride : 256, h = f ? f->h : glyphH, asc = f ? f->ascent : glyphAscent;
		for (int r = 0; r < h; r++) {
			unsigned bits = font[r * stride + ch];
			if (!bits)
				continue;
			if (f && f->bold)
				bits |= bits >> 1;
			const int slant = f && f->italic ? (asc - r) / 4 : 0;
			for (int b = 0; b < glyphW; b++)
				if (bits & (0x80u >> b))
					Put(x + b + slant, y + r, c);
		}
	}
	void Glyphs(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text, ColourRGBA fore, bool utf8) {
		if (!pic)
			return;
		const FontSoft *f = AsFont(font_);
		int x = Px(rc.left + tx);
		const int y = Px(ybase + ty) - (f ? f->ascent : glyphAscent);
		const uint32_t c = Argb(fore);
		for (size_t i = 0; i < text.length();) {
			size_t len = 1;
			unsigned u = static_cast<unsigned char>(text[i]);
			if (utf8 && u >= 0x80)
				u = NextChar(text, i, &len);
			unsigned char ch = u < 0x80 ? static_cast<unsigned char>(u) : tos_atari_char(u);
			if (!ch && u)
				ch = '?';
			Glyph(x, y, ch, f, c);
			x += glyphW;
			i += len;
		}
	}
	void Widths(std::string_view text, XYPOSITION *positions, bool utf8) noexcept {
		XYPOSITION x = 0;
		for (size_t i = 0; i < text.length();) {
			size_t len = 1;
			if (utf8 && static_cast<unsigned char>(text[i]) >= 0x80)
				NextChar(text, i, &len);
			x += glyphW;
			for (size_t k = 0; k < len && i + k < text.length(); k++)
				positions[i + k] = x;
			i += len;
		}
	}
	XYPOSITION Width(std::string_view text, bool utf8) noexcept {
		size_t n = 0;
		for (size_t i = 0; i < text.length(); n++) {
			size_t len = 1;
			if (utf8 && static_cast<unsigned char>(text[i]) >= 0x80)
				NextChar(text, i, &len);
			i += len;
		}
		return static_cast<XYPOSITION>(n * glyphW);
	}

public:
	SurfaceSoft() noexcept = default;
	SurfaceSoft(int width, int height, SurfaceMode mode_) : mode(mode_) {
		pic = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
		owned = inited = pic != nullptr;
		if (pic)
			clip[2] = pic->w, clip[3] = pic->h;
	}
	~SurfaceSoft() noexcept override {
		Release();
	}

	void Init(WindowID) override {                  // (measuring only)
		Release();
		inited = true;
	}
	void Init(SurfaceID sid, WindowID) override {
		Release();
		if (sid) {
			pic = axsoft_target(static_cast<cairo_t *>(sid), &tx, &ty, clip);
			if (pic) {
				clip[0] = std::max(clip[0], 0), clip[1] = std::max(clip[1], 0);
				clip[2] = std::min(clip[2], pic->w), clip[3] = std::min(clip[3], pic->h);
			}
		}
		inited = true;
	}
	std::unique_ptr<Surface> AllocatePixMap(int width, int height) override {
		return std::make_unique<SurfaceSoft>(width, height, mode);
	}
	void SetMode(SurfaceMode mode_) override {
		mode = mode_;
	}
	void Release() noexcept override {
		if (owned)
			cairo_surface_destroy(pic);
		pic = nullptr, owned = false, inited = false, tx = ty = 0;
		clips.clear();
	}
	int SupportsFeature(Supports feature) noexcept override {
		return feature == Supports::PixelModification ? 1 : 0;
	}
	bool Initialised() override {
		return inited;
	}
	int LogPixelsY() override {
		return 72;
	}
	int PixelDivisions() override {
		return 1;
	}
	int DeviceHeightFont(int points) override {
		return points;
	}
	void LineDraw(Point start, Point end, Stroke stroke) override {
		Line(Px(start.x + tx - 0.5), Px(start.y + ty - 0.5), Px(end.x + tx - 0.5), Px(end.y + ty - 0.5), Argb(stroke.colour));
	}
	void PolyLine(const Point *pts, size_t npts, Stroke stroke) override {
		for (size_t i = 1; i < npts; i++)
			LineDraw(pts[i - 1], pts[i], stroke);
	}
	void Polygon(const Point *pts, size_t npts, FillStroke fillStroke) override {
		FillPolygon(pts, npts, Argb(fillStroke.fill.colour));
		for (size_t i = 0; i < npts; i++)
			Line(Px(pts[i].x + tx - 0.5), Px(pts[i].y + ty - 0.5), Px(pts[(i + 1) % npts].x + tx - 0.5),
			     Px(pts[(i + 1) % npts].y + ty - 0.5), Argb(fillStroke.stroke.colour));
	}
	void RectangleDraw(PRectangle rc, FillStroke fillStroke) override {
		FillRc(rc, Argb(fillStroke.fill.colour));
		FrameRc(rc, Argb(fillStroke.stroke.colour));
	}
	void RectangleFrame(PRectangle rc, Stroke stroke) override {
		FrameRc(rc, Argb(stroke.colour));
	}
	void FillRectangle(PRectangle rc, Fill fill) override {
		FillRc(rc, Argb(fill.colour));
	}
	void FillRectangleAligned(PRectangle rc, Fill fill) override {
		FillRc(rc, Argb(fill.colour));
	}
	// a pixmap's picture again and again over the rectangle (the fold margin's checks)
	void FillRectangle(PRectangle rc, Surface &surfacePattern) override {
		SurfaceSoft &pat = static_cast<SurfaceSoft &>(surfacePattern);
		if (!pic || !pat.pic || pat.pic->w <= 0 || pat.pic->h <= 0)
			return;
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		for (int y = std::max(y0, clip[1]); y < std::min(y1, clip[3]); y++)
			for (int x = std::max(x0, clip[0]); x < std::min(x1, clip[2]); x++)
				Put(x, y, pat.pic->data[static_cast<size_t>((y - y0) % pat.pic->h) * static_cast<size_t>(pat.pic->w) +
						     static_cast<size_t>((x - x0) % pat.pic->w)]);
	}
	void RoundedRectangle(PRectangle rc, FillStroke fillStroke) override {
		RectangleDraw(rc, fillStroke);
	}
	void AlphaRectangle(PRectangle rc, XYPOSITION, FillStroke fillStroke) override {
		RectangleDraw(rc, fillStroke);
	}
	void GradientRectangle(PRectangle rc, const std::vector<ColourStop> &stops, GradientOptions options) override {
		if (stops.empty())
			return;
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		const bool across = options == GradientOptions::leftToRight;
		const int n = across ? x1 - x0 : y1 - y0;
		for (int i = 0; i < n; i++) {
			const double at = n > 1 ? static_cast<double>(i) / (n - 1) : 0;
			size_t k = 0;
			while (k + 1 < stops.size() && stops[k + 1].position < at)
				k++;
			ColourRGBA c = stops[k].colour;
			if (k + 1 < stops.size() && stops[k + 1].position > stops[k].position) {
				const double t = std::clamp((at - stops[k].position) / (stops[k + 1].position - stops[k].position), 0.0, 1.0);
				c = stops[k].colour.MixedWith(stops[k + 1].colour, t);
			}
			if (across)
				FillPx(x0 + i, y0, x0 + i + 1, y1, Argb(c));
			else
				FillPx(x0, y0 + i, x1, y0 + i + 1, Argb(c));
		}
	}
	void DrawRGBAImage(PRectangle rc, int width, int height, const unsigned char *pixelsImage) override {
		if (!pic)
			return;
		const int x0 = Px(rc.left + tx), y0 = Px(rc.top + ty);
		for (int y = 0; y < height; y++)
			for (int x = 0; x < width; x++) {
				const unsigned char *p = pixelsImage +
					4 * (static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x));
				Put(x0 + x, y0 + y, static_cast<uint32_t>(p[3]) << 24 | static_cast<uint32_t>(p[0]) << 16 |
						    static_cast<uint32_t>(p[1]) << 8 | p[2]);
			}
	}
	void Ellipse(PRectangle rc, FillStroke fillStroke) override {
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		EllipseIn(x0, y0, x1, y1, Argb(fillStroke.fill.colour), true);
		EllipseIn(x0, y0, x1, y1, Argb(fillStroke.stroke.colour), false);
	}
	// (the round ends a half circle each, the flat and angled ones square)
	void Stadium(PRectangle rc, FillStroke fillStroke, Ends ends) override {
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		const int r = (y1 - y0) / 2;
		const bool roundLeft = (static_cast<int>(ends) & 0xF) == 0, roundRight = (static_cast<int>(ends) & 0xF0) == 0;
		const uint32_t fill = Argb(fillStroke.fill.colour);
		FillPx(x0 + (roundLeft ? r : 0), y0, x1 - (roundRight ? r : 0), y1, fill);
		if (roundLeft)
			EllipseIn(x0, y0, x0 + 2 * r, y1, fill, true);
		if (roundRight)
			EllipseIn(x1 - 2 * r, y0, x1, y1, fill, true);
	}
	void Copy(PRectangle rc, Point from, Surface &surfaceSource) override {
		SurfaceSoft &src = static_cast<SurfaceSoft &>(surfaceSource);
		if (!pic || !src.pic)
			return;
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		const int fx = Px(from.x), fy = Px(from.y);
		for (int y = std::max(y0, clip[1]); y < std::min(y1, clip[3]); y++) {
			const int sy = fy + y - y0;
			if (sy < 0 || sy >= src.pic->h)
				continue;
			for (int x = std::max(x0, clip[0]); x < std::min(x1, clip[2]); x++) {
				const int sx = fx + x - x0;
				if (sx >= 0 && sx < src.pic->w)
					pic->data[static_cast<size_t>(y) * static_cast<size_t>(pic->w) + static_cast<size_t>(x)] =
						src.pic->data[static_cast<size_t>(sy) * static_cast<size_t>(src.pic->w) + static_cast<size_t>(sx)];
			}
		}
	}
	std::unique_ptr<IScreenLineLayout> Layout(const IScreenLine *) override {
		return {};
	}

	void DrawTextNoClip(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text, ColourRGBA fore,
			    ColourRGBA back) override {
		FillRc(rc, Argb(back));
		Glyphs(rc, font_, ybase, text, fore, mode.codePage == SC_CP_UTF8);
	}
	void DrawTextClipped(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text, ColourRGBA fore,
			     ColourRGBA back) override {
		SetClip(rc);
		DrawTextNoClip(rc, font_, ybase, text, fore, back);
		PopClip();
	}
	void DrawTextTransparent(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text,
				 ColourRGBA fore) override {
		Glyphs(rc, font_, ybase, text, fore, mode.codePage == SC_CP_UTF8);
	}
	void MeasureWidths(const Font *, std::string_view text, XYPOSITION *positions) override {
		Widths(text, positions, mode.codePage == SC_CP_UTF8);
	}
	XYPOSITION WidthText(const Font *, std::string_view text) override {
		return Width(text, mode.codePage == SC_CP_UTF8);
	}
	void DrawTextNoClipUTF8(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text, ColourRGBA fore,
				ColourRGBA back) override {
		FillRc(rc, Argb(back));
		Glyphs(rc, font_, ybase, text, fore, true);
	}
	void DrawTextClippedUTF8(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text, ColourRGBA fore,
				 ColourRGBA back) override {
		SetClip(rc);
		DrawTextNoClipUTF8(rc, font_, ybase, text, fore, back);
		PopClip();
	}
	void DrawTextTransparentUTF8(PRectangle rc, const Font *font_, XYPOSITION ybase, std::string_view text,
				     ColourRGBA fore) override {
		Glyphs(rc, font_, ybase, text, fore, true);
	}
	void MeasureWidthsUTF8(const Font *, std::string_view text, XYPOSITION *positions) override {
		Widths(text, positions, true);
	}
	XYPOSITION WidthTextUTF8(const Font *, std::string_view text) override {
		return Width(text, true);
	}
	XYPOSITION Ascent(const Font *f) override {
		return f ? AsFont(f)->ascent : glyphAscent;
	}
	XYPOSITION Descent(const Font *f) override {
		return f ? AsFont(f)->h - AsFont(f)->ascent : glyphH - glyphAscent;
	}
	XYPOSITION InternalLeading(const Font *) override {
		return 0;
	}
	XYPOSITION Height(const Font *f) override {
		return f ? AsFont(f)->h : glyphH;
	}
	XYPOSITION AverageCharWidth(const Font *) override {
		return glyphW;
	}

	void SetClip(PRectangle rc) override {
		clips.push_back({clip[0], clip[1], clip[2], clip[3]});
		int x0, y0, x1, y1;
		Edges(rc, x0, y0, x1, y1);
		clip[0] = std::max(clip[0], x0), clip[1] = std::max(clip[1], y0);
		clip[2] = std::min(clip[2], x1), clip[3] = std::min(clip[3], y1);
	}
	void PopClip() override {
		if (!clips.empty()) {
			const std::array<int, 4> c = clips.back();
			clips.pop_back();
			clip[0] = c[0], clip[1] = c[1], clip[2] = c[2], clip[3] = c[3];
		}
	}
	void FlushCachedState() override {}
	void FlushDrawing() override {}
};

std::unique_ptr<Surface> Surface::Allocate(Technology) {
	return std::make_unique<SurfaceSoft>();
}
