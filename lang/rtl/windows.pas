unit Windows;
{ gxPascal's Windows: the Windows API for programs that run on Windows, by Free Pascal's names -- types, records,
  constants and the functions of kernel32, user32, gdi32, advapi32, shell32, comdlg32, comctl32, version, mpr ...
  The include files are made from mingw-w64's headers by lang\tools\winunit; what C has as macros is
  written here.

  Text: strings are UTF-8 here, and a program that uses this unit has UTF-8 as its ANSI code page (npacp.c, from
  Windows 10 1903; a program with a manifest of its own says there what it is), so
  the A functions, and the ones without A or W, take and give PChar text with every character: MessageBox(0,
  PChar(S), 'x', MB_OK).  The W functions take PWideChar(S), S's text as UTF-16, made for the call and kept to
  the end of the routine; for text that Windows writes give them an array of WideChar, which goes into a string
  by an assignment.

  Not here: wsprintf (Format), dial-up networking (RAS), 16-bit Windows' leftovers. }

{$IFNDEF WINDOWS}
{$FATAL The Windows unit is for programs that run on Windows}
{$ENDIF}

interface

uses Types;

{$PACKRECORDS C}

{ for a program that uses Windows alone }
type
  TPoint = Types.TPoint;
  PPoint = Types.PPoint;
  TRect = Types.TRect;
  PRect = Types.PRect;
  TSize = Types.TSize;
  PSize = Types.PSize;

{$I wintypes.inc}

{$I winconst.inc}

{$I winfunc.inc}

{ C's macros }

function GetRValue(rgb: LongInt): Byte;
function GetGValue(rgb: LongInt): Byte;
function GetBValue(rgb: LongInt): Byte;
function RGB(r, g, b: LongInt): DWORD;
function PALETTERGB(r, g, b: LongInt): DWORD;
function PALETTEINDEX(i: LongInt): DWORD;
function LOBYTE(w: Int64): Byte;
function HIBYTE(w: Int64): Byte;
function LOWORD(l: Int64): Word;
function HIWORD(l: Int64): Word;
function MAKEWORD(a, b: LongInt): Word;
function MAKELONG(a, b: LongInt): LongInt;
function MAKEWPARAM(l, h: LongInt): WPARAM;
function MAKELPARAM(l, h: LongInt): LPARAM;
function MAKELRESULT(l, h: LongInt): LRESULT;
function MAKEROP4(fore, back: LongInt): DWORD;
function MAKELANGID(p, s: LongInt): Word;
function PRIMARYLANGID(lgid: LongInt): Word;
function SUBLANGID(lgid: LongInt): Word;
function MAKELCID(lgid, srtid: LongInt): DWORD;
function MAKESORTLCID(lgid, srtid, ver: LongInt): DWORD;
function LANGIDFROMLCID(lcid: LongInt): Word;
function SORTIDFROMLCID(lcid: LongInt): Word;
function MAKEINTATOM(i: LongInt): PAnsiChar;
{ the pointer's place in a mouse message's lParam, the wheel's way in its wParam }
function GET_X_LPARAM(lp: LPARAM): LongInt;
function GET_Y_LPARAM(lp: LPARAM): LongInt;
function GET_WHEEL_DELTA_WPARAM(wp: WPARAM): SmallInt;
function GET_KEYSTATE_WPARAM(wp: WPARAM): Word;
function PointToSmallPoint(const P: TPoint): TSmallPoint;
function SmallPointToPoint(const P: TSmallPoint): TPoint;

function Succeeded(Status: HRESULT): BOOL;
function Failed(Status: HRESULT): BOOL;
function IsError(Status: HRESULT): BOOL;
function HResultCode(hr: HRESULT): LongInt;
function HResultFacility(hr: HRESULT): LongInt;
function HResultSeverity(hr: HRESULT): Byte;
function MakeResult(Severity, Facility, Code: LongInt): HRESULT;
function HResultFromWin32(x: LongInt): HRESULT;
function HResultFromNT(x: LongInt): HRESULT;

procedure MoveMemory(Destination, Source: Pointer; Length: SizeUInt);
procedure CopyMemory(Destination, Source: Pointer; Length: SizeUInt);
procedure FillMemory(Destination: Pointer; Length: SizeUInt; Fill: Byte);
procedure ZeroMemory(Destination: Pointer; Length: SizeUInt);
function GlobalDiscard(hglbMem: HGLOBAL): HGLOBAL;
function LocalDiscard(hlocMem: HLOCAL): HLOCAL;
function GlobalAllocPtr(Flags: UINT; Bytes: SizeUInt): Pointer;
function GlobalReAllocPtr(P: Pointer; Bytes: SizeUInt; Flags: UINT): Pointer;
function GlobalFreePtr(P: Pointer): Pointer;
function GlobalPtrHandle(P: Pointer): Pointer;
function GlobalLockPtr(P: Pointer): Pointer;
function GlobalUnlockPtr(P: Pointer): Pointer;
function GetEnvironmentStrings: PAnsiChar; stdcall; external 'kernel32' name 'GetEnvironmentStringsA';
function FreeModule(hLibModule: HMODULE): BOOL;
function GetCurrentTime: LongInt;

function CreateWindow(lpClassName, lpWindowName: PAnsiChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
function CreateWindowA(lpClassName, lpWindowName: PAnsiChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
function CreateWindowW(lpClassName, lpWindowName: PWideChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
function CreateDialog(hInstance: HINST; lpName: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function CreateDialogA(hInstance: HINST; lpName: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function CreateDialogW(hInstance: HINST; lpName: PWideChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function CreateDialogIndirect(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function CreateDialogIndirectA(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function CreateDialogIndirectW(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
function DialogBox(hInstance: HINST; lpTemplate: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
function DialogBoxA(hInstance: HINST; lpTemplate: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
function DialogBoxW(hInstance: HINST; lpTemplate: PWideChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
function DialogBoxIndirect(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
function DialogBoxIndirectA(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
function DialogBoxIndirectW(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;

function GetFirstChild(Wnd: HWND): HWND;
function GetNextSibling(Wnd: HWND): HWND;
function GetWindowID(Wnd: HWND): LongInt;
function SubclassWindow(Wnd: HWND; Proc: LONG_PTR): LONG_PTR;
function SNDMSG(Wnd: HWND; Msg: UINT; W: WPARAM; L: LPARAM): LRESULT;
function GET_RAWINPUT_CODE_WPARAM(W: WPARAM): LongInt;
function GET_DEVICE_CHANGE_WPARAM(W: WPARAM): Word;
function GET_DEVICE_CHANGE_LPARAM(L: LPARAM): Word;
function SORTVERSIONFROMLCID(lcid: LongInt): Word;
function INDEXTOOVERLAYMASK(i: LongInt): LongInt;
function INDEXTOSTATEIMAGEMASK(i: LongInt): LongInt;
function IMAGE_ORDINAL(Ordinal: QWord): QWord;
function IMAGE_SNAP_BY_ORDINAL(Ordinal: QWord): Boolean;
function IMAGE_FIRST_SECTION(NtHeader: PIMAGE_NT_HEADERS): PIMAGE_SECTION_HEADER;

{$I winmacro.inc}
function Animate_Create(Wnd: HWND; Id: HMENU; Style: DWORD; Instance: HINST): HWND;
function ListView_SetItemPosition32(Wnd: HWND; I, X, Y: LongInt): LRESULT;
function ListView_SetItemState(Wnd: HWND; I, Data, Mask: LongInt): LRESULT;
function ListView_SetItemText(Wnd: HWND; I, SubItem: LongInt; Text: LPSTR): LRESULT;

{ critical sections: System's TRTLCriticalSection is Windows' own }
procedure EnterCriticalSection(var CS: TRTLCriticalSection); overload;
procedure EnterCriticalSection(CS: PRTLCriticalSection); overload;
procedure LeaveCriticalSection(var CS: TRTLCriticalSection); overload;
procedure LeaveCriticalSection(CS: PRTLCriticalSection); overload;
function TryEnterCriticalSection(var CS: TRTLCriticalSection): BOOL; overload;
function TryEnterCriticalSection(CS: PRTLCriticalSection): BOOL; overload;

implementation

procedure np_utf8acp; cdecl; external name 'np_utf8acp';

function GetRValue(rgb: LongInt): Byte;
begin
  Result := rgb and $FF;
end;

function GetGValue(rgb: LongInt): Byte;
begin
  Result := (rgb shr 8) and $FF;
end;

function GetBValue(rgb: LongInt): Byte;
begin
  Result := (rgb shr 16) and $FF;
end;

function RGB(r, g, b: LongInt): DWORD;
begin
  Result := (r and $FF) or ((g and $FF) shl 8) or ((b and $FF) shl 16);
end;

function PALETTERGB(r, g, b: LongInt): DWORD;
begin
  Result := $2000000 or RGB(r, g, b);
end;

function PALETTEINDEX(i: LongInt): DWORD;
begin
  Result := $1000000 or (i and $FFFF);
end;

function LOBYTE(w: Int64): Byte;
begin
  Result := w and $FF;
end;

function HIBYTE(w: Int64): Byte;
begin
  Result := (w shr 8) and $FF;
end;

function LOWORD(l: Int64): Word;
begin
  Result := l and $FFFF;
end;

function HIWORD(l: Int64): Word;
begin
  Result := (l shr 16) and $FFFF;
end;

function MAKEWORD(a, b: LongInt): Word;
begin
  Result := (a and $FF) or ((b and $FF) shl 8);
end;

function MAKELONG(a, b: LongInt): LongInt;
begin
  Result := LongInt((a and $FFFF) or ((b and $FFFF) shl 16));
end;

function MAKEWPARAM(l, h: LongInt): WPARAM;
begin
  Result := LongWord(MAKELONG(l, h));
end;

function MAKELPARAM(l, h: LongInt): LPARAM;
begin
  Result := LongWord(MAKELONG(l, h));
end;

function MAKELRESULT(l, h: LongInt): LRESULT;
begin
  Result := LongWord(MAKELONG(l, h));
end;

function MAKEROP4(fore, back: LongInt): DWORD;
begin
  Result := LongWord(((Int64(back) shl 8) and $FF000000) or LongWord(fore));
end;

function MAKELANGID(p, s: LongInt): Word;
begin
  Result := ((s shl 10) or p) and $FFFF;
end;

function PRIMARYLANGID(lgid: LongInt): Word;
begin
  Result := lgid and $3FF;
end;

function SUBLANGID(lgid: LongInt): Word;
begin
  Result := (lgid and $FFFF) shr 10;
end;

function MAKELCID(lgid, srtid: LongInt): DWORD;
begin
  Result := LongWord(MAKELONG(lgid, srtid));
end;

function MAKESORTLCID(lgid, srtid, ver: LongInt): DWORD;
begin
  Result := MAKELCID(lgid, srtid) or LongWord(ver shl 20);
end;

function LANGIDFROMLCID(lcid: LongInt): Word;
begin
  Result := lcid and $FFFF;
end;

function SORTIDFROMLCID(lcid: LongInt): Word;
begin
  Result := (lcid shr 16) and $F;
end;

function MAKEINTATOM(i: LongInt): PAnsiChar;
begin
  Result := PAnsiChar(PtrUInt(i and $FFFF));
end;

function GET_X_LPARAM(lp: LPARAM): LongInt;
begin
  Result := SmallInt(LOWORD(lp));
end;

function GET_Y_LPARAM(lp: LPARAM): LongInt;
begin
  Result := SmallInt(HIWORD(lp));
end;

function GET_WHEEL_DELTA_WPARAM(wp: WPARAM): SmallInt;
begin
  Result := SmallInt((wp shr 16) and $FFFF);
end;

function GET_KEYSTATE_WPARAM(wp: WPARAM): Word;
begin
  Result := wp and $FFFF;
end;

function PointToSmallPoint(const P: TPoint): TSmallPoint;
begin
  Result.x := SmallInt(P.X);
  Result.y := SmallInt(P.Y);
end;

function SmallPointToPoint(const P: TSmallPoint): TPoint;
begin
  Result.X := P.x;
  Result.Y := P.y;
end;

function Succeeded(Status: HRESULT): BOOL;
begin
  Result := Status >= 0;
end;

function Failed(Status: HRESULT): BOOL;
begin
  Result := Status < 0;
end;

function IsError(Status: HRESULT): BOOL;
begin
  Result := Status < 0;
end;

function HResultCode(hr: HRESULT): LongInt;
begin
  Result := hr and $FFFF;
end;

function HResultFacility(hr: HRESULT): LongInt;
begin
  Result := (hr shr 16) and $1FFF;
end;

function HResultSeverity(hr: HRESULT): Byte;
begin
  Result := (hr shr 31) and 1;
end;

function MakeResult(Severity, Facility, Code: LongInt): HRESULT;
begin
  Result := LongInt((Severity shl 31) or (Facility shl 16) or Code);
end;

function HResultFromWin32(x: LongInt): HRESULT;
begin
  if x <= 0 then
    Result := x
  else
    Result := LongInt((x and $FFFF) or LongInt($80070000));
end;

function HResultFromNT(x: LongInt): HRESULT;
begin
  Result := x or $10000000;
end;

procedure MoveMemory(Destination, Source: Pointer; Length: SizeUInt);
begin
  Move(Source^, Destination^, Length);
end;

procedure CopyMemory(Destination, Source: Pointer; Length: SizeUInt);
begin
  Move(Source^, Destination^, Length);
end;

procedure FillMemory(Destination: Pointer; Length: SizeUInt; Fill: Byte);
begin
  FillChar(Destination^, Length, Fill);
end;

procedure ZeroMemory(Destination: Pointer; Length: SizeUInt);
begin
  FillChar(Destination^, Length, 0);
end;

function GlobalDiscard(hglbMem: HGLOBAL): HGLOBAL;
begin
  Result := GlobalReAlloc(hglbMem, 0, GMEM_MOVEABLE);
end;

function LocalDiscard(hlocMem: HLOCAL): HLOCAL;
begin
  Result := LocalReAlloc(hlocMem, 0, LMEM_MOVEABLE);
end;

function GlobalAllocPtr(Flags: UINT; Bytes: SizeUInt): Pointer;
begin
  Result := GlobalLock(GlobalAlloc(Flags, Bytes));
end;

function GlobalReAllocPtr(P: Pointer; Bytes: SizeUInt; Flags: UINT): Pointer;
begin
  GlobalUnlock(GlobalHandle(P));
  Result := GlobalLock(GlobalReAlloc(GlobalHandle(P), Bytes, Flags));
end;

function GlobalFreePtr(P: Pointer): Pointer;
begin
  GlobalUnlock(GlobalHandle(P));
  Result := Pointer(GlobalFree(GlobalHandle(P)));
end;

function GlobalPtrHandle(P: Pointer): Pointer;
begin
  Result := Pointer(GlobalHandle(P));
end;

function GlobalLockPtr(P: Pointer): Pointer;
begin
  Result := GlobalLock(GlobalHandle(P));
end;

function GlobalUnlockPtr(P: Pointer): Pointer;
begin
  Result := Pointer(PtrUInt(Ord(GlobalUnlock(GlobalHandle(P)))));
end;

function FreeModule(hLibModule: HMODULE): BOOL;
begin
  Result := FreeLibrary(hLibModule);
end;

function GetCurrentTime: LongInt;
begin
  Result := LongInt(GetTickCount);
end;

function CreateWindow(lpClassName, lpWindowName: PAnsiChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
begin
  Result := CreateWindowExA(0, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);
end;

function CreateWindowA(lpClassName, lpWindowName: PAnsiChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
begin
  Result := CreateWindowExA(0, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);
end;

function CreateWindowW(lpClassName, lpWindowName: PWideChar; dwStyle: DWORD; X, Y, nWidth, nHeight: LongInt; hWndParent: HWND;
  hMenu: HMENU; hInstance: HINST; lpParam: Pointer): HWND;
begin
  Result := CreateWindowExW(0, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);
end;

function CreateDialog(hInstance: HINST; lpName: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogParamA(hInstance, lpName, hParent, lpDialogFunc, 0);
end;

function CreateDialogA(hInstance: HINST; lpName: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogParamA(hInstance, lpName, hParent, lpDialogFunc, 0);
end;

function CreateDialogW(hInstance: HINST; lpName: PWideChar; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogParamW(hInstance, lpName, hParent, lpDialogFunc, 0);
end;

function CreateDialogIndirect(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogIndirectParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function CreateDialogIndirectA(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogIndirectParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function CreateDialogIndirectW(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): HWND;
begin
  Result := CreateDialogIndirectParamW(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBox(hInstance: HINST; lpTemplate: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBoxA(hInstance: HINST; lpTemplate: PAnsiChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBoxW(hInstance: HINST; lpTemplate: PWideChar; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxParamW(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBoxIndirect(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxIndirectParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBoxIndirectA(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxIndirectParamA(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function DialogBoxIndirectW(hInstance: HINST; lpTemplate: LPCDLGTEMPLATE; hParent: HWND; lpDialogFunc: DLGPROC): INT_PTR;
begin
  Result := DialogBoxIndirectParamW(hInstance, lpTemplate, hParent, lpDialogFunc, 0);
end;

function GetFirstChild(Wnd: HWND): HWND;
begin
  Result := GetTopWindow(Wnd);
end;

function GetNextSibling(Wnd: HWND): HWND;
begin
  Result := GetWindow(Wnd, GW_HWNDNEXT);
end;

function GetWindowID(Wnd: HWND): LongInt;
begin
  Result := GetDlgCtrlID(Wnd);
end;

function SubclassWindow(Wnd: HWND; Proc: LONG_PTR): LONG_PTR;
begin
  Result := SetWindowLongPtr(Wnd, GWLP_WNDPROC, Proc);
end;

function SNDMSG(Wnd: HWND; Msg: UINT; W: WPARAM; L: LPARAM): LRESULT;
begin
  Result := SendMessage(Wnd, Msg, W, L);
end;

function GET_RAWINPUT_CODE_WPARAM(W: WPARAM): LongInt;
begin
  Result := W and $FF;
end;

function GET_DEVICE_CHANGE_WPARAM(W: WPARAM): Word;
begin
  Result := W and $FFFF;
end;

function GET_DEVICE_CHANGE_LPARAM(L: LPARAM): Word;
begin
  Result := L and $FFFF;
end;

function SORTVERSIONFROMLCID(lcid: LongInt): Word;
begin
  Result := (lcid shr 20) and $F;
end;

function INDEXTOOVERLAYMASK(i: LongInt): LongInt;
begin
  Result := i shl 8;
end;

function INDEXTOSTATEIMAGEMASK(i: LongInt): LongInt;
begin
  Result := i shl 12;
end;

function IMAGE_ORDINAL(Ordinal: QWord): QWord;
begin
  Result := Ordinal and $FFFF;
end;

function IMAGE_SNAP_BY_ORDINAL(Ordinal: QWord): Boolean;
begin
  Result := (Ordinal shr 63) <> 0;
end;

function IMAGE_FIRST_SECTION(NtHeader: PIMAGE_NT_HEADERS): PIMAGE_SECTION_HEADER;
begin
  Result := PIMAGE_SECTION_HEADER(PtrUInt(@NtHeader^.OptionalHeader) + NtHeader^.FileHeader.SizeOfOptionalHeader);
end;

{$I winmacrb.inc}

function Animate_Create(Wnd: HWND; Id: HMENU; Style: DWORD; Instance: HINST): HWND;
begin
  Result := CreateWindow(ANIMATE_CLASS, nil, Style, 0, 0, 0, 0, Wnd, Id, Instance, nil);
end;

function ListView_SetItemPosition32(Wnd: HWND; I, X, Y: LongInt): LRESULT;
var
  P: TPoint;
begin
  P.X := X;
  P.Y := Y;
  Result := SendMessage(Wnd, LVM_SETITEMPOSITION32, WPARAM(I), LPARAM(@P));
end;

function ListView_SetItemState(Wnd: HWND; I, Data, Mask: LongInt): LRESULT;
var
  V: LV_ITEM;
begin
  FillChar(V, SizeOf(V), 0);
  V.stateMask := Mask;
  V.state := Data;
  Result := SendMessage(Wnd, LVM_SETITEMSTATE, WPARAM(I), LPARAM(@V));
end;

function ListView_SetItemText(Wnd: HWND; I, SubItem: LongInt; Text: LPSTR): LRESULT;
var
  V: LV_ITEM;
begin
  FillChar(V, SizeOf(V), 0);
  V.iSubItem := SubItem;
  V.pszText := Text;
  Result := SendMessage(Wnd, LVM_SETITEMTEXT, WPARAM(I), LPARAM(@V));
end;

procedure EnterCriticalSection(var CS: TRTLCriticalSection);
begin
  System.EnterCriticalSection(CS);
end;

procedure EnterCriticalSection(CS: PRTLCriticalSection);
begin
  System.EnterCriticalSection(CS^);
end;

procedure LeaveCriticalSection(var CS: TRTLCriticalSection);
begin
  System.LeaveCriticalSection(CS);
end;

procedure LeaveCriticalSection(CS: PRTLCriticalSection);
begin
  System.LeaveCriticalSection(CS^);
end;

function TryEnterCriticalSection(var CS: TRTLCriticalSection): BOOL;
begin
  Result := System.TryEnterCriticalSection(CS) <> 0;
end;

function TryEnterCriticalSection(CS: PRTLCriticalSection): BOOL;
begin
  Result := System.TryEnterCriticalSection(CS^) <> 0;
end;

initialization
  np_utf8acp;

end.
