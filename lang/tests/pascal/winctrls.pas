program winctrls;
// not: linux freebsd netbsd gemx web tos

{ the Windows unit: common controls, a dialog from memory, a hook, a version resource, UTF-16, blocks, atoms, ini files }

{$mode objfpc}{$H+}{$codepage utf8}
uses Windows, Messages, SysUtils;

procedure InitCommonControls; stdcall; external 'comctl32.dll' name 'InitCommonControls';

function Cmp(a, b, c: LPARAM): LongInt; stdcall;
begin
  Result := LongInt(b - a);
end;

function DlgProc(Wnd: HWND; Msg: UINT; wp: WPARAM; lp: LPARAM): INT_PTR; stdcall;
begin
  Result := 0;
  case Msg of
    WM_INITDIALOG: begin WriteLn('init ', lp); PostMessage(Wnd, WM_COMMAND, IDOK, 0); Result := 1; end;
    WM_COMMAND: begin EndDialog(Wnd, 40 + LOWORD(wp)); Result := 1; end;
  end;
end;

function Hook(nCode: LongInt; wp: WPARAM; lp: LPARAM): LRESULT; stdcall;
begin
  if nCode = HC_ACTION then WriteLn('hook ', PCWPSTRUCT(lp)^.message = WM_USER + 7);
  Result := CallNextHookEx(0, nCode, wp, lp);
end;

var
  w, lv, tv, tc: HWND; it: LV_ITEM; col: LV_COLUMN; i: Integer; buf: array[0..199] of Char; ti: TV_INSERTSTRUCT;
  root, n1: HTREEITEM; tci: TC_ITEM; tmpl: record t: DLGTEMPLATE; m, c, x: Word; end; sz, h: DWORD; vb: array of Byte; vi: PVSFixedFileInfo; vl: UINT;
  wbuf: array[0..260] of WideChar; ws: UnicodeString; hk: HHOOK; g: HGLOBAL; p: PChar; r: TRect; tk: THandle; id: Int64; tp: TOKEN_PRIVILEGES;
  k: HKEY; ini: string; lib: HMODULE; fn: function: DWORD; stdcall; cbi: CONSOLE_SCREEN_BUFFER_INFO; a: ATOM;
begin
  InitCommonControls;
  w := CreateWindowEx(0, 'STATIC', nil, WS_POPUP, 0, 0, 400, 300, 0, 0, HInstance, nil);
  lv := CreateWindowEx(0, WC_LISTVIEW, '', WS_CHILD or LVS_REPORT, 0, 0, 200, 200, w, 0, HInstance, nil);
  FillChar(col, SizeOf(col), 0); col.mask := LVCF_TEXT or LVCF_WIDTH; col.pszText := 'Name'; col.cx := 80; WriteLn(ListView_InsertColumn(lv, 0, col));
  for i := 0 to 4 do
  begin
    FillChar(it, SizeOf(it), 0); it.mask := LVIF_TEXT or LVIF_PARAM; it.iItem := i; StrPCopy(buf, 'item ' + IntToStr(i)); it.pszText := buf; it.lParam := i; Write(ListView_InsertItem(lv, it), ' ');
  end;
  ListView_SortItems(lv, @Cmp, 0); ListView_SetItemState(lv, 2, LVIS_SELECTED, LVIS_SELECTED);
  FillChar(it, SizeOf(it), 0); it.mask := LVIF_TEXT or LVIF_PARAM; it.iItem := 1; it.pszText := buf; it.cchTextMax := 200; ListView_GetItem(lv, it);
  WriteLn(ListView_GetItemCount(lv), ' ', it.pszText, ' ', it.lParam, ' ', ListView_GetNextItem(lv, -1, LVNI_SELECTED), ' ', ListView_GetColumnWidth(lv, 0));
  tv := CreateWindowEx(0, WC_TREEVIEW, '', WS_CHILD, 0, 0, 200, 200, w, 0, HInstance, nil);
  FillChar(ti, SizeOf(ti), 0); ti.hInsertAfter := TVI_LAST; ti.item.mask := TVIF_TEXT; ti.item.pszText := 'root'; root := HTREEITEM(TreeView_InsertItem(tv, @ti));
  ti.hParent := root; ti.item.pszText := 'child'; n1 := HTREEITEM(TreeView_InsertItem(tv, @ti));
  WriteLn(TreeView_GetCount(tv), HTREEITEM(TreeView_GetRoot(tv)) = root, HTREEITEM(TreeView_GetChild(tv, root)) = n1, HTREEITEM(TreeView_GetParent(tv, n1)) = root);
  tc := CreateWindowEx(0, WC_TABCONTROL, '', WS_CHILD, 0, 0, 200, 200, w, 0, HInstance, nil);
  FillChar(tci, SizeOf(tci), 0); tci.mask := TCIF_TEXT; tci.pszText := 'one'; TabCtrl_InsertItem(tc, 0, tci); TabCtrl_InsertItem(tc, 1, tci); TabCtrl_SetCurSel(tc, 1); WriteLn(TabCtrl_GetItemCount(tc), TabCtrl_GetCurSel(tc));
  FillChar(tmpl, SizeOf(tmpl), 0); tmpl.t.style := WS_POPUP; tmpl.t.cx := 50; tmpl.t.cy := 50;
  WriteLn(DialogBoxIndirectParam(HInstance, @tmpl, 0, @DlgProc, 99));
  hk := SetWindowsHookEx(WH_CALLWNDPROC, @Hook, 0, GetCurrentThreadId); SendMessage(w, WM_USER + 7, 0, 0); WriteLn(UnhookWindowsHookEx(hk));
  DestroyWindow(w);
  { a version resource }
  ExpandEnvironmentStrings('%SystemRoot%\System32\kernel32.dll', buf, 200); sz := GetFileVersionInfoSize(buf, @h); WriteLn(sz > 0); SetLength(vb, sz);
  WriteLn(GetFileVersionInfo(buf, 0, sz, @vb[0]), VerQueryValue(@vb[0], '\', vi, vl), vi^.dwSignature = $FEEF04BD, ' ', vl, HIWORD(vi^.dwFileVersionMS) >= 6);
  { UTF-16 }
  GetSystemDirectoryW(wbuf, 260); ws := wbuf; WriteLn(Pos('ystem32', ws) > 0); ws := 'Ωμέγα ' + ws; WriteLn(lstrlenW(PWideChar(ws)) = Length(wbuf) , ' ', lstrcmpiW('ΑΒΓ', 'αβγ'));
  SetEnvironmentVariableW('GXΔ', 'τιμή'); WriteLn(GetEnvironmentVariableW('GXΔ', wbuf, 200), ' ', wbuf[0] = 'τ'); ws := wbuf; WriteLn(ws);
  CharUpperW(wbuf); ws := wbuf; WriteLn(ws);
  { blocks, clipboard formats, atoms, rectangles, ini files }
  g := GlobalAlloc(GHND, 100); p := GlobalLock(g); lstrcpy(p, 'in a block'); WriteLn(GlobalSize(g) >= 100, ' ', lstrlen(p), ' ', p); GlobalUnlock(g); GlobalFree(g);
  WriteLn(RegisterClipboardFormat('gx test') >= $C000); a := GlobalAddAtom('gxatom'); WriteLn(GlobalGetAtomName(a, buf, 100), buf); GlobalDeleteAtom(a);
  SetRect(r, 1, 2, 30, 40); InflateRect(r, 2, 2); OffsetRect(r, 5, 5); WriteLn(r.Left, ' ', r.Top, ' ', r.Right, ' ', r.Bottom, ' ', IsRectEmpty(r), EqualRect(r, r));
  ini := GetTempDir + 'gxwin_x3.ini'; WritePrivateProfileString('Sec', 'Key', 'Val ue', PChar(ini)); WriteLn(GetPrivateProfileString('Sec', 'Key', '', buf, 100, PChar(ini)), buf, GetPrivateProfileInt('Sec', 'No', 7, PChar(ini))); SysUtils.DeleteFile(ini);
  WriteLn(OpenProcessToken(GetCurrentProcess, TOKEN_QUERY, tk), LookupPrivilegeValue(nil, 'SeShutdownPrivilege', id), ' ', id); CloseHandle(tk);
  lib := LoadLibrary('kernel32.dll'); Pointer(fn) := GetProcAddress(lib, 'GetCurrentProcessId'); WriteLn(fn() = GetCurrentProcessId); FreeLibrary(lib);
  WriteLn(HResultFromWin32(5), ' ', Succeeded(S_OK), Failed(E_FAIL), HResultCode(HRESULT($80070005)), ' ', MAKELANGID(LANG_GREEK, SUBLANG_DEFAULT), ' ', MAKELONG(1, 2), ' ', GetRValue(RGB(9, 8, 7)), GetBValue(RGB(9, 8, 7)));
end.
