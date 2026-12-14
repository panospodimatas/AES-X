// ax_code_sci.cxx - AESXCL: TCodeEdit's Scintilla, drawn by AESXCL in the control (A7c: GemX)
//
// SPDX-License-Identifier: GPL-2.0-or-later
//
// ScintillaBase, Scintilla's editor, with what it leaves to its platform (as ScintillaGTK and ScintillaQt do
// theirs), after GemX Notepad's ScintillaOT.cxx (GemX's X22, the same author's): Scintilla paints with cairo
// (ax_code_plat.cxx's Surface) into a picture of the size of its part of the control, the part it said was to be
// drawn again, and the control's drawing (ax_code_ot.c) puts that picture on the screen; the control's mouse (a
// double click given to Scintilla as its two presses), wheel and keys; its scroll bars the control's, told what
// Scintilla says of its scrolling; the clipboard AESXCL's; the timers looked at by the loop (ax_tick_hook).  What
// Scintilla asks of the screen while it works is noted and done once its work is over (Flush).  Its
// notifications go to ax_code.c (axc_news, axc_notify), as ax_code_win.c's window gives them.  Its pop-ups -- the
// autocompletion list, the call tip -- are ax_code_plat.cxx's, drawn over the picture, within the control; the
// mouse and the wheel go to them first.  No context menu.

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <stdexcept>
#include <new>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <set>
#include <optional>
#include <algorithm>
#include <memory>
#include <chrono>

#include <cairo.h>

#include "ScintillaTypes.h"
#include "ScintillaMessages.h"
#include "ScintillaStructures.h"
#include "ILoader.h"
#include "ILexer.h"

#include "Debugging.h"
#include "Geometry.h"
#include "Platform.h"

#include "Scintilla.h"
#include "CharacterCategoryMap.h"
#include "Position.h"
#include "UniqueString.h"
#include "SplitVector.h"
#include "Partitioning.h"
#include "RunStyles.h"
#include "ContractionState.h"
#include "CellBuffer.h"
#include "CallTip.h"
#include "KeyMap.h"
#include "Indicator.h"
#include "LineMarker.h"
#include "Style.h"
#include "ViewStyle.h"
#include "CharClassify.h"
#include "Decoration.h"
#include "CaseFolder.h"
#include "Document.h"
#include "CaseConvert.h"
#include "UniConversion.h"
#include "Selection.h"
#include "PositionCache.h"
#include "EditModel.h"
#include "MarginView.h"
#include "EditView.h"
#include "Editor.h"
#include "AutoComplete.h"
#include "ScintillaBase.h"

extern "C" {
#include "ax_code_int.h"
}
#include "ax_code_ot.h"

extern "C" short evnt_dclick(short speed, short set);   /* (the AES's; <aes.h> kept apart) */

namespace Scintilla::Internal {

namespace {

unsigned int Now() noexcept {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return static_cast<unsigned int>(ts.tv_sec * 1000U + ts.tv_nsec / 1000000U);
}

KeyMod KeyModOf(unsigned shift, bool ctrl = false) noexcept {
	return ModifierFlags((shift & AX_SSSHIFT) != 0, ctrl || (shift & AX_SSCTRL) != 0, (shift & AX_SSALT) != 0);
}

// GEM's keys (the PC's scan codes, as GemX's AES gives them), Scintilla's: 0 none; *ctrl the ST's own codes of
// keys with Control (gem/server/keyb.c, as TOS has them: Ctrl+Left 73h, Ctrl+Right 74h, Ctrl+End 75h, Ctrl+PgDn
// 76h, Ctrl+Home 77h, Ctrl+PgUp 84h, Ctrl+Up 8Dh, Ctrl+Down 91h)
int KeyOf(unsigned scan, unsigned shift, bool *ctrl) noexcept {
	*ctrl = false;
	switch (scan) {
	case 0x48: return static_cast<int>(Keys::Up);
	case 0x50: return static_cast<int>(Keys::Down);
	case 0x4B: return static_cast<int>(Keys::Left);
	case 0x4D: return static_cast<int>(Keys::Right);
	case 0x47: return static_cast<int>(Keys::Home);
	case 0x4F: case 0x61: return static_cast<int>(Keys::End);   // (61h: the ST's Undo, a PC's End on GemX)
	case 0x49: return static_cast<int>(Keys::Prior);
	case 0x51: return static_cast<int>(Keys::Next);
	case 0x53: return static_cast<int>(Keys::Delete);
	case 0x52: return static_cast<int>(Keys::Insert);
	case 0x01: return static_cast<int>(Keys::Escape);
	case 0x0E: return static_cast<int>(Keys::Back);
	case 0x0F: return (shift & AX_SSCTRL) ? 0 : static_cast<int>(Keys::Tab);    // (Ctrl+Tab: the menu's)
	case 0x1C: case 0x72: return static_cast<int>(Keys::Return);
	case 0x73: *ctrl = true; return static_cast<int>(Keys::Left);
	case 0x74: *ctrl = true; return static_cast<int>(Keys::Right);
	case 0x75: *ctrl = true; return static_cast<int>(Keys::End);
	case 0x76: *ctrl = true; return static_cast<int>(Keys::Next);
	case 0x77: *ctrl = true; return static_cast<int>(Keys::Home);
	case 0x84: *ctrl = true; return static_cast<int>(Keys::Prior);
	case 0x8D: *ctrl = true; return static_cast<int>(Keys::Up);
	case 0x91: *ctrl = true; return static_cast<int>(Keys::Down);
	default: return 0;
	}
}

}

class ScintillaAX : public ScintillaBase {
public:
	AxControl *ctl = nullptr;
	bool capture = false;
	int busy = 0;                           // in Scintilla's own work: nothing drawn now
	bool dueBars = false;                   // the scroll bars to be told (Flush)
	int barsMax = 0, barsPage = 1, barsWidth = 0;
	int clientW = 0, clientH = 0;           // its part of the control, as Scintilla was last told it
	cairo_surface_t *back = nullptr;        // Scintilla's picture, that size
	int backW = 0, backH = 0;
	cairo_surface_t *front = nullptr;       // the picture with the pop-ups over it, when one is shown
	bool duePopups = false;                 // a pop-up shown, hidden or changed: the control drawn again (Flush)
	bool popupPress = false;                // the mouse pressed on a pop-up: its moves and let go not the editor's
	bool ending = false;
	bool dirty = false;                     // a part of it to be drawn again
	PRectangle rcDirty;
	unsigned int deadline[static_cast<int>(TickReason::platform) + 1] = {};
	unsigned int period[static_cast<int>(TickReason::platform) + 1] = {};

	explicit ScintillaAX(AxControl *c) : ctl(c) {
		wMain = static_cast<WindowID>(this);
	}
	~ScintillaAX() override {
		if (back)
			cairo_surface_destroy(back);
		if (front)
			cairo_surface_destroy(front);
	}

	// ---- what ScintillaBase leaves to its platform ----

	void Initialise() override {}
	void SetVerticalScrollPos() override {
		dueBars = true;
	}
	void SetHorizontalScrollPos() override {
		dueBars = true;
	}
	bool ModifyScrollBars(Sci::Line nMax, Sci::Line nPage) override {
		const int m = static_cast<int>(nMax), p = static_cast<int>(nPage);
		const int w = Wrapping() ? 0 : std::max(scrollWidth, 0);
		const bool changed = m != barsMax || p != barsPage || w != barsWidth;
		barsMax = m, barsPage = p, barsWidth = w;
		dueBars = true;
		return changed;
	}
	void Copy() override {
		if (!sel.Empty()) {
			SelectionText st;
			CopySelectionRange(&st);
			CopyToClipboard(st);
		}
	}
	void Paste() override {
		char *text = ax_clipboard_has(AX_CFTEXT) ? ax_clipboard_text() : nullptr;
		if (!text)
			return;
		std::string s(text);
		std::free(text);
		// the clipboard's line ends the document's, its bytes UTF-8
		s = Document::TransformLineEnds(s, pdoc->eolMode);
		UndoGroup ug(pdoc);
		ClearSelection(multiPasteMode == MultiPaste::Each);
		InsertPasteShape(s, PasteShape::stream);
		EnsureCaretVisible();
	}
	void ClaimSelection() override {}
	void NotifyChange() override {}
	// Scintilla's news: ax_code.c's, as ax_code_win.c's window gives them
	void NotifyParent(NotificationData scn) override {
		const SCNotification *s = reinterpret_cast<const SCNotification *>(&scn);
		switch (static_cast<unsigned>(s->nmhdr.code)) {
		case SCN_MODIFIED:
			if (s->modificationType & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT))
				axc_news(ctl, AXC_N_CHANGED);
			break;
		case SCN_UPDATEUI:
		case SCN_SAVEPOINTREACHED:
		case SCN_SAVEPOINTLEFT:
			axc_news(ctl, AXC_N_STATUS);
			break;
		case SCN_FOCUSIN:
			axc_news(ctl, AXC_N_FOCUSIN);
			break;
		case SCN_FOCUSOUT:
			axc_news(ctl, AXC_N_FOCUSOUT);
			break;
		case SCN_CHARADDED:
			axc_notify(ctl, SCN_CHARADDED, s->ch, 0);
			break;
		case SCN_DWELLSTART:
			axc_notify(ctl, SCN_DWELLSTART, s->position, static_cast<intptr_t>(s->x << 16 | (s->y & 0xFFFF)));
			break;
		case SCN_DWELLEND:
		case SCN_AUTOCCOMPLETED:
		case SCN_AUTOCCANCELLED:
		case SCN_CALLTIPCLICK:
			axc_notify(ctl, static_cast<int>(s->nmhdr.code), s->position, 0);
			break;
		case SCN_MARGINCLICK:
			axc_notify(ctl, SCN_MARGINCLICK, s->position, s->margin);
			break;
		}
	}
	void CopyToClipboard(const SelectionText &selectedText) override {
		std::string s(selectedText.Data(), selectedText.Length());
		ax_clipboard_set_text(s.c_str());
	}
	void SetMouseCapture(bool on) override {
		capture = on;
	}
	bool HaveMouseCapture() override {
		return capture;
	}
	std::string UTF8FromEncoded(std::string_view encoded) const override {
		return std::string(encoded);
	}
	std::string EncodedFromUTF8(std::string_view utf8) const override {
		return std::string(utf8);
	}
	sptr_t DefWndProc(Message, uptr_t, sptr_t) override {
		return 0;
	}
	// the call tip's window: a pop-up (ax_code_plat.cxx), drawn by PaintTip
	void CreateCallTipWindow(PRectangle) override {
		if (!ct.wCallTip.Created())
			ct.wCallTip = axpop_tip_new(wMain.GetID());
	}
	void AddToPopUp(const char *, int, bool) override {}

	// the timers: a deadline each, Tick looks
	bool FineTickerRunning(TickReason reason) override {
		return period[static_cast<int>(reason)] != 0;
	}
	void FineTickerStart(TickReason reason, int millis, int) override {
		const int r = static_cast<int>(reason);
		period[r] = millis > 0 ? static_cast<unsigned int>(millis) : 1;
		deadline[r] = Now() + period[r];
	}
	void FineTickerCancel(TickReason reason) override {
		period[static_cast<int>(reason)] = 0;
	}
	bool SetIdle(bool on) override {
		idler.state = on;
		return true;
	}

	sptr_t WndProc(Message iMessage, uptr_t wParam, sptr_t lParam) override {
		sptr_t r = 0;
		busy++;
		try {
			r = ScintillaBase::WndProc(iMessage, wParam, lParam);
		} catch (std::bad_alloc &) {
			errorStatus = Status::BadAlloc;
		} catch (...) {
			errorStatus = Status::Failure;
		}
		busy--;
		return r;
	}

	// ---- the picture: what is to be drawn again, drawn once the work is done ----

	void Invalidate(PRectangle rc) {
		if (!dirty) {
			rcDirty = rc;
			dirty = true;
			return;
		}
		rcDirty.left = std::min(rcDirty.left, rc.left);
		rcDirty.top = std::min(rcDirty.top, rc.top);
		rcDirty.right = std::max(rcDirty.right, rc.right);
		rcDirty.bottom = std::max(rcDirty.bottom, rc.bottom);
	}
	void InvalidateAll() {
		Invalidate(PRectangle(0, 0, static_cast<XYPOSITION>(std::max(clientW, 1)),
				      static_cast<XYPOSITION>(std::max(clientH, 1))));
	}
	void Size(int w, int h) {
		if (w == clientW && h == clientH)
			return;
		clientW = w, clientH = h;
		busy++;
		ChangeSize();
		busy--;
		InvalidateAll();
	}
	// the default style's ground, 0xAARRGGBB: where Scintilla has not painted yet
	uint32_t Ground() const {
		const ColourRGBA c = vs.styles[StyleDefault].back;
		return 0xFF000000u | (static_cast<uint32_t>(c.GetRed()) << 16) |
		       (static_cast<uint32_t>(c.GetGreen()) << 8) | c.GetBlue();
	}
	// Scintilla paints the part to be drawn again into its picture
	void PaintBack() {
		if (clientW <= 0 || clientH <= 0)
			return;
		if (!back || backW != clientW || backH != clientH) {
			if (back)
				cairo_surface_destroy(back);
			back = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, clientW, clientH);
			backW = clientW, backH = clientH;
			const uint32_t g = Ground();
			cairo_t *cr = cairo_create(back);
			cairo_set_source_rgb(cr, ((g >> 16) & 0xFF) / 255.0, ((g >> 8) & 0xFF) / 255.0, (g & 0xFF) / 255.0);
			cairo_paint(cr);
			cairo_destroy(cr);
			InvalidateAll();
		}
		for (int pass = 0; pass < 3 && dirty; pass++) {
			const PRectangle rc = rcDirty;
			dirty = false;
			busy++;
			cairo_t *cr = cairo_create(back);
			cairo_rectangle(cr, rc.left, rc.top, rc.Width(), rc.Height());
			cairo_clip(cr);
			paintState = PaintState::painting;
			rcPaint = rc;
			const PRectangle rcClient = GetClientRectangle();
			paintingAllText = rcPaint.Contains(rcClient);
			try {
				std::unique_ptr<Surface> surface(Surface::Allocate(Technology::Default));
				surface->Init(cr, wMain.GetID());
				Paint(surface.get(), rcPaint);
				surface->Release();
			} catch (...) {
				errorStatus = Status::Failure;
			}
			if (paintState == PaintState::abandoned)
				InvalidateAll();        // the styling reached past what was painted: again
			paintState = PaintState::notPainting;
			cairo_destroy(cr);
			busy--;
		}
		cairo_surface_flush(back);
	}
	// the control's drawing: the picture, up to date, its pop-ups over it
	const uint32_t *Picture(int *w, int *h) {
		if (!busy)
			PaintBack();
		*w = back ? backW : 0;
		*h = back ? backH : 0;
		if (!back)
			return nullptr;
		cairo_surface_t *shown = back;
		if (axpop_shown(wMain.GetID())) {
			if (!front || cairo_image_surface_get_width(front) != backW ||
			    cairo_image_surface_get_height(front) != backH) {
				if (front)
					cairo_surface_destroy(front);
				front = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, backW, backH);
			}
			cairo_t *cr = cairo_create(front);
			cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
			cairo_set_source_surface(cr, back, 0, 0);
			cairo_paint(cr);
			cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
			busy++;
			try {
				axpop_paint(wMain.GetID(), cr);
			} catch (...) {
				errorStatus = Status::Failure;
			}
			busy--;
			cairo_destroy(cr);
			cairo_surface_flush(front);
			shown = front;
		}
		return reinterpret_cast<const uint32_t *>(cairo_image_surface_get_data(shown));
	}
	void PaintTip(cairo_t *cr) {
		std::unique_ptr<Surface> surface(Surface::Allocate(Technology::Default));
		surface->Init(cr, ct.wCallTip.GetID());
		ct.PaintCT(surface.get());
		surface->Release();
	}
	void TipClick(double x, double y) {
		ct.MouseClick(Point(static_cast<XYPOSITION>(x), static_cast<XYPOSITION>(y)));
		CallTipClick();
	}
	void PopupsChanged() {
		if (ending)
			return;
		duePopups = true;
		Flush();
	}
	void Bars(struct axsci_bars *b) {
		b->vmax = std::max(barsMax, 0);
		b->vpage = std::max(barsPage, 1);
		b->vpos = static_cast<int>(topLine);
		b->hshown = !Wrapping();
		const PRectangle rcText = GetTextRectangle();
		const int page = std::max(static_cast<int>(rcText.Width()), 1);
		b->hpage = page;
		b->hmax = std::max(barsWidth, page) - 1;
		b->hpos = xOffset;
		b->hstep = std::max(1, static_cast<int>(vs.styles[StyleDefault].aveCharWidth));
	}
	// what the editor's work left to do: the control drawn again (its picture, its bars)
	void Flush() {
		if (busy)
			return;
		if (dueBars || duePopups) {
			dueBars = false;
			duePopups = false;
			axc_ot_redraw(ctl);         // (it draws the picture: Picture)
		} else if (dirty) {             // only the part Scintilla changed (the caret's blink: a line's height)
			const int x = static_cast<int>(std::floor(rcDirty.left)), y = static_cast<int>(std::floor(rcDirty.top));
			axc_ot_redraw_part(ctl, x, y, static_cast<int>(std::ceil(rcDirty.right)) - x,
					   static_cast<int>(std::ceil(rcDirty.bottom)) - y);
		}
	}
	long Tick(int fire) {
		const unsigned int now = Now();
		long soonest = -1;
		bool fired[static_cast<int>(TickReason::platform) + 1] = {};
		if (fire) {
			busy++;
			for (int r = 0; r <= static_cast<int>(TickReason::platform); r++) {
				if (period[r] != 0 && static_cast<int>(now - deadline[r]) >= 0) {
					deadline[r] = now + period[r];
					fired[r] = true;
					try {
						TickFor(static_cast<TickReason>(r));
					} catch (...) {
						errorStatus = Status::Failure;
					}
				}
			}
			// the work put off: QueueIdleWork's (the line after a change styled), then the idler's (wrapping and
			// styling the rest, a piece a round), off once Idle says it has none left, as GTK's IdleCallback
			// (left on, as it was once an Insert key's overtype or wrapping turned it on, each round waited 0 ms)
			try {
				if (workNeeded.items != WorkItems::none)
					IdleWork();
				if (idler.state && !Idle())
					SetIdle(false);
			} catch (...) {
				errorStatus = Status::Failure;
				SetIdle(false);
			}
			busy--;
		}
		Flush();
		// a timer that fired due again from the end of its work, its drawing's too: a drawing slower than its
		// period (the caret's 500 ms) does not leave it due at once, round after round
		if (fire) {
			const unsigned int after = Now();
			for (int r = 0; r <= static_cast<int>(TickReason::platform); r++)
				if (fired[r] && period[r] != 0)
					deadline[r] = after + period[r];
		}
		if (idler.state || workNeeded.items != WorkItems::none)
			return 0;
		for (int r = 0; r <= static_cast<int>(TickReason::platform); r++) {
			if (period[r] != 0) {
				const int left = static_cast<int>(deadline[r] - Now());
				const long t = left > 0 ? left : 0;
				if (soonest < 0 || t < soonest)
					soonest = t;
			}
		}
		return soonest;
	}

	// ---- the control's mouse, keys, bars ----

	// GEM's double click comes as one press (clicks 2, at once, the first press not told); a press of one
	// click comes once the double click's time has run out.  Scintilla counts its double and triple clicks by
	// the presses' times (within Platform::DoubleClickTime of the last, near it): a double click is given to it
	// as its two presses, and a press of one click at the time it was made.
	void Mouse(int what, int clicks, unsigned shift, int x, int y) {
		const Point pt(static_cast<XYPOSITION>(x), static_cast<XYPOSITION>(y));
		const unsigned int now = Now();
		busy++;
		try {
			if (what == 0)          // (a press on a pop-up: the list's row, the call tip's arrows)
				popupPress = axpop_mouse(wMain.GetID(), clicks, x, y) != 0;
			if (popupPress) {
				if (what == 2)
					popupPress = false;
			} else if (what == 0) {
				SetFocusState(true);
				if (clicks >= 2) {
					ButtonDownWithModifiers(pt, now - 1, KeyModOf(shift));      // (its first press)
					ButtonUpWithModifiers(pt, now - 1, KeyModOf(shift));
					ButtonDownWithModifiers(pt, now, KeyModOf(shift));
				} else {
					ButtonDownWithModifiers(pt, now - DClickMs(), KeyModOf(shift));
				}
			} else if (what == 1) {
				ButtonMoveWithModifiers(pt, now, KeyModOf(shift));
			} else {
				ButtonUpWithModifiers(pt, now, KeyModOf(shift));
			}
		} catch (...) {
			errorStatus = Status::Failure;
		}
		busy--;
		Flush();
	}
	static unsigned int DClickMs() {
		int speed = evnt_dclick(0, 0);
		if (speed < 0 || speed > 4)
			speed = 3;
		return static_cast<unsigned int>(150 + (4 - speed) * 80);
	}
	// the wheel: Scintilla's lines, 3 a notch (as its Windows platform has them by default)
	void Wheel(int lines) {
		if (!axpop_wheel(wMain.GetID(), lines))     // (the list's, when it is shown)
			WndProc(Message::LineScroll, 0, static_cast<sptr_t>(lines) * 3);
		Flush();
	}
	int Key(uint16_t key, unsigned shift) {
		bool ctrl = false;
		const int k = KeyOf(key >> 8, shift, &ctrl);
		if (k == 0)
			return 0;
		bool consumed = false;
		busy++;
		try {
			KeyDownWithModifiers(static_cast<Keys>(k), KeyModOf(shift, ctrl), &consumed);
		} catch (...) {
			errorStatus = Status::Failure;
		}
		busy--;
		Flush();
		return 1;
	}
	int Char(uint32_t ch) {
		if (ch < 0x20 || ch == 0x7F || ch > 0x10FFFF)
			return 0;
		char utf8[UTF8MaxBytes + 1];
		UTF8FromUTF32Character(static_cast<int>(ch), utf8);
		busy++;
		try {
			InsertCharacter(std::string_view(utf8, std::strlen(utf8)), CharacterSource::DirectInput);
		} catch (...) {
			errorStatus = Status::Failure;
		}
		busy--;
		Flush();
		return 1;
	}
	void Scrolled(bool vertical, int pos) {
		busy++;
		if (vertical)
			ScrollTo(pos, false);
		else
			HorizontalScrollTo(pos);
		busy--;
		Flush();
	}
	void Focus(bool on) {
		busy++;
		SetFocusState(on);
		busy--;
		Flush();
	}
	void End() {
		ending = true;
		ac.Cancel();                        // (their pop-ups gone with the editor)
		ct.CallTipCancel();
		Finalise();
	}
};

}

using namespace Scintilla;
using namespace Scintilla::Internal;

struct axsci {
	ScintillaAX *sci;
};

extern "C" {

AxSci *axsci_new(AxControl *c) {
	try {
		AxSci *s = new AxSci;
		s->sci = new ScintillaAX(c);
		return s;
	} catch (...) {
		return nullptr;
	}
}

void axsci_free(AxSci *s) {
	if (!s)
		return;
	s->sci->End();
	delete s->sci;
	delete s;
}

intptr_t axsci_send(AxSci *s, unsigned msg, uintptr_t wp, intptr_t lp) {
	// what it asks of the screen done at the loop's next round, once for all the program's messages
	return s->sci->WndProc(static_cast<Message>(msg), wp, lp);
}

void axsci_size(AxSci *s, int w, int h) {
	s->sci->Size(w, h);
}

const uint32_t *axsci_picture(AxSci *s, int *w, int *h) {
	return s->sci->Picture(w, h);
}

uint32_t axsci_ground(AxSci *s) {
	return s->sci->Ground();
}

void axsci_mouse(AxSci *s, int what, int clicks, unsigned shift, int x, int y) {
	s->sci->Mouse(what, clicks, shift, x, y);
}

void axsci_wheel(AxSci *s, int lines) {
	s->sci->Wheel(lines);
}

int axsci_key(AxSci *s, uint16_t key, unsigned shift) {
	return s->sci->Key(key, shift);
}

int axsci_char(AxSci *s, uint32_t ch) {
	return s->sci->Char(ch);
}

void axsci_focus(AxSci *s, int on) {
	s->sci->Focus(on != 0);
}

long axsci_tick(AxSci *s, int fire) {
	return s->sci->Tick(fire);
}

void axsci_bars(AxSci *s, struct axsci_bars *b) {
	s->sci->Bars(b);
}

void axsci_scroll_to(AxSci *s, int vertical, int pos) {
	s->sci->Scrolled(vertical != 0, pos);
}

void axsci_client_size(void *wid, double *width, double *height) {
	const ScintillaAX *s = static_cast<const ScintillaAX *>(wid);
	*width = s ? std::max(s->clientW, 0) : 0;
	*height = s ? std::max(s->clientH, 0) : 0;
}

void axsci_invalidate(void *wid) {
	if (wid)
		static_cast<ScintillaAX *>(wid)->InvalidateAll();
}

void axsci_invalidate_rect(void *wid, double left, double top, double right, double bottom) {
	if (wid)
		static_cast<ScintillaAX *>(wid)->Invalidate(PRectangle(left, top, right, bottom));
}

void axsci_popups_changed(void *wid) {
	if (wid)
		static_cast<ScintillaAX *>(wid)->PopupsChanged();
}

void axsci_paint_tip(void *wid, void *cr) {
	if (wid)
		static_cast<ScintillaAX *>(wid)->PaintTip(static_cast<cairo_t *>(cr));
}

void axsci_tip_click(void *wid, double x, double y) {
	if (wid)
		static_cast<ScintillaAX *>(wid)->TipClick(x, y);
}

}
