program winuser;
// not: linux freebsd netbsd gemx web tos

{ the Windows and Messages units: a window class, messages to message methods, a timer, drawing, fonts, menus }

{$mode objfpc}{$H+}
uses Windows, Messages;

type
  TThing = class
    procedure WMUser(var M: TMessage); message WM_USER;
    procedure WMMove(var M: TWMMouse); message WM_MOUSEMOVE;
    procedure WMKey(var M: TWMKey); message WM_KEYDOWN;
    procedure DefaultHandler(var M); override;
  end;

procedure TThing.WMUser(var M: TMessage);
begin
  WriteLn('user ', M.wParam, ' ', M.lParam); M.Result := 11;
end;

procedure TThing.WMMove(var M: TWMMouse);
begin
  WriteLn('move ', M.XPos, ' ', M.YPos, ' ', M.Keys, ' ', M.Pos.x); M.Result := 12;
end;

procedure TThing.WMKey(var M: TWMKey);
begin
  WriteLn('key ', M.CharCode, ' ', M.KeyData);
end;

procedure TThing.DefaultHandler(var M);
begin
  if TMessage(M).Msg < WM_USER + 100 then WriteLn('other ', TMessage(M).Msg = WM_COMMAND, ' ', TWMCommand(M).ItemID, ' ', TWMCommand(M).NotifyCode);
end;

var
  Thing: TThing;
  Seen: Integer = 0;

function WndProc(Wnd: HWND; Msg: UINT; wp: WPARAM; lp: LPARAM): LRESULT; stdcall;
var M: TMessage; ps: PAINTSTRUCT; dc: HDC; r: TRect;
begin
  Result := 0;
  case Msg of
    WM_CREATE: WriteLn('create ', PCREATESTRUCT(lp)^.cx, ' ', PCREATESTRUCT(lp)^.lpszName, ' ', PCREATESTRUCT(lp)^.lpCreateParams = @Seen);
    WM_USER, WM_MOUSEMOVE, WM_KEYDOWN, WM_COMMAND:
      begin
        FillChar(M, SizeOf(M), 0); M.Msg := Msg; M.wParam := wp; M.lParam := lp; Thing.Dispatch(M); Result := M.Result;
      end;
    WM_PAINT: begin dc := BeginPaint(Wnd, ps); GetClientRect(Wnd, r); FillRect(dc, r, GetStockObject(BLACK_BRUSH)); EndPaint(Wnd, ps); end;
    WM_TIMER: begin KillTimer(Wnd, wp); WriteLn('timer ', wp); DestroyWindow(Wnd); end;
    WM_DESTROY: begin WriteLn('destroy'); PostQuitMessage(5); end;
  else
    Result := DefWindowProc(Wnd, Msg, wp, lp);
  end;
end;

function EnumChild(w: HWND; l: LPARAM): BOOL; stdcall;
begin
  Inc(PInteger(l)^); Result := True;
end;

function Types_Rect(a, b, c, d: LongInt): TRect;
begin
  Result.Left := a; Result.Top := b; Result.Right := c; Result.Bottom := d;
end;
function Types_Point(a, b: LongInt): TPoint;
begin
  Result.x := a; Result.y := b;
end;
procedure StrCopyL(var d: array of Char; const s: string);
begin
  Move(s[1], d[0], Length(s)); d[Length(s)] := #0;
end;

var
  wc: WNDCLASS; wx: WNDCLASSEX; w, b: HWND; m: MSG; n: Integer; r: TRect; dc, sdc: HDC; bmp, old: HBITMAP; bi: BITMAPINFO; bits: PDWORD; br: HBRUSH;
  lf: LOGFONT; f: HFONT; tm: TEXTMETRIC; sz: TSize; buf: array[0..63] of Char; p: TPoint; inp: TInput; mnu: HMENU; cr: TCreateStruct;
begin
  Thing := TThing.Create;
  FillChar(wc, SizeOf(wc), 0); wc.lpfnWndProc := @WndProc; wc.hInstance := HInstance; wc.lpszClassName := 'gxWinTest'; wc.hCursor := LoadCursor(0, IDC_ARROW);
  wc.hbrBackground := COLOR_WINDOW + 1; WriteLn(RegisterClass(wc) <> 0, ' ', RegisterClass(wc), ' ', GetLastError = ERROR_CLASS_ALREADY_EXISTS);
  FillChar(wx, SizeOf(wx), 0); wx.cbSize := SizeOf(wx); WriteLn(GetClassInfoEx(HInstance, 'gxWinTest', wx), ' ', Pointer(wx.lpfnWndProc) = Pointer(@WndProc));
  w := CreateWindow('gxWinTest', 'A title', WS_OVERLAPPEDWINDOW, 10, 20, 300, 200, 0, 0, HInstance, @Seen); WriteLn(w <> 0);
  b := CreateWindowEx(0, 'BUTTON', 'OK', WS_CHILD or BS_PUSHBUTTON, 1, 1, 50, 20, w, 42, HInstance, nil); WriteLn(b <> 0, ' ', GetDlgCtrlID(b), ' ', GetDlgItem(w, 42) = b);
  n := 0; EnumChildWindows(w, @EnumChild, LPARAM(@n)); WriteLn(n);
  GetWindowRect(w, r); WriteLn(r.Left, ' ', r.Top, ' ', r.Right - r.Left, ' ', r.Bottom - r.Top);
  WriteLn(SetWindowText(w, 'New'), GetWindowText(w, buf, 64), buf, GetClassName(w, buf, 64), buf);
  WriteLn(SendMessage(w, WM_USER, 1, -2)); WriteLn(SendMessage(w, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(-5, 7)));
  SendMessage(w, WM_KEYDOWN, VK_RETURN, 1); SendMessage(b, BM_CLICK, 0, 0); SendMessage(w, WM_COMMAND, MAKEWPARAM(9, 8), 0);
  WriteLn(SetWindowLongPtr(w, GWLP_USERDATA, 77), GetWindowLongPtr(w, GWLP_USERDATA), GetWindowLong(w, GWL_STYLE) and WS_CAPTION = WS_CAPTION);
  SetTimer(w, 3, 10, nil);
  while GetMessage(m, 0, 0, 0) do begin TranslateMessage(m); DispatchMessage(m); end;
  WriteLn('quit ', m.wParam, ' ', IsWindow(w));
  { drawing into a bitmap }
  FillChar(bi, SizeOf(bi), 0); bi.bmiHeader.biSize := SizeOf(BITMAPINFOHEADER); bi.bmiHeader.biWidth := 16; bi.bmiHeader.biHeight := -16; bi.bmiHeader.biPlanes := 1; bi.bmiHeader.biBitCount := 32; bi.bmiHeader.biCompression := BI_RGB;
  sdc := GetDC(0); dc := CreateCompatibleDC(sdc); bmp := CreateDIBSection(dc, bi, DIB_RGB_COLORS, bits, 0, 0); old := SelectObject(dc, bmp);
  br := CreateSolidBrush(RGB(255, 128, 0)); r := Types_Rect(2, 2, 10, 10); FillRect(dc, r, br); SetPixel(dc, 0, 0, RGB(1, 2, 3)); GdiFlush;
  WriteLn(bits[0], ' ', bits[2 * 16 + 2], ' ', bits[15], ' ', GetPixel(dc, 3, 3) = RGB(255, 128, 0));
  FillChar(lf, SizeOf(lf), 0); lf.lfHeight := -20; lf.lfWeight := FW_BOLD; StrCopyL(lf.lfFaceName, 'Arial'); f := CreateFontIndirect(lf); SelectObject(dc, f);
  WriteLn(GetTextMetrics(dc, tm), ' ', tm.tmWeight, ' ', GetTextFace(dc, 64, buf), ' ', buf); WriteLn(GetTextExtentPoint32(dc, 'Wide', 4, sz), sz.cx > 20, sz.cy = tm.tmHeight);
  WriteLn(MoveToEx(dc, 1, 1, @p), LineTo(dc, 5, 5), Rectangle(dc, 1, 1, 4, 4), DrawText(dc, 'x', 1, r, DT_CALCRECT) > 0);
  SelectObject(dc, old); DeleteObject(bmp); DeleteObject(br); DeleteDC(dc); ReleaseDC(0, sdc);
  mnu := CreatePopupMenu; WriteLn(AppendMenu(mnu, MF_STRING, 5, '&Open'), GetMenuItemCount(mnu), GetMenuString(mnu, 5, buf, 64, MF_BYCOMMAND), buf, DestroyMenu(mnu));
  WriteLn(GetSystemMetrics(SM_CXSCREEN) > 0, ' ', SizeOf(inp), ' ', SizeOf(cr));
  WriteLn(PtInRect(r, Types_Point(2, 2)), IntersectRect(r, r, r));
  Thing.Free;
end.
