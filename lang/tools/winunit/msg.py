# winmsg.inc: the Messages unit's constants and records (run by fin.py)
MSG="""
Size SizeType:WPARAM | Width:Word Height:Word
NoParams Unusedw:WPARAM | Unusedl:LPARAM
UIState Action:Word Flags:Word | Unused:LPARAM
Key CharCode:Word Unused:Word | KeyData:LongInt
MenuChar User:AnsiChar MenuFlag:Word | Menu:HMENU
Scroll ScrollCode:Word Pos:Word | ScrollBar:HWND
GetText TextMax:WPARAM | Text:PAnsiChar
KillFocus FocusedWnd:HWND | Unused:LPARAM
SetFocus FocusedWnd:HWND | Unused:LPARAM
SetCursor CursorWnd:HWND | HitTest:Word MouseMsg:Word
SetFont Font:HFONT | Redraw:WordBool Unused:Word
ShowWindow Show:WordBool Unused:Word | Status:LPARAM
EraseBkgnd DC:HDC | Unused:LPARAM
NCHitTest Unused:WPARAM | *
Mouse Keys:WPARAM | *
MouseWheel Keys:SmallInt WheelDelta:SmallInt | *
ContextMenu hWnd:HWND | *
Move Unused:WPARAM | *
NCHitMessage HitTest:LongInt | XCursor:SmallInt YCursor:SmallInt
Paint DC:HDC | Unused:LongInt
Command ItemID:Word NotifyCode:Word | Ctl:HWND
Notify IDCtrl:LongInt | NMHdr:PNMHdr
Print DC:HDC | Flags:LongWord
WinIniChange Unused:WPARAM | Section:PAnsiChar
SettingChange Flag:LongInt | Section:PAnsiChar
NCCalcSize CalcValidRects:BOOL | CalcSize_Params:PNCCalcSizeParams
CharToItem Key:Word CaretPos:Word | ListBox:HWND
WindowPosMsg Unused:WPARAM | WindowPos:PWindowPos
CompareItem Ctl:HWND | CompareItemStruct:PCompareItemStruct
DeleteItem Ctl:HWND | DeleteItemStruct:PDeleteItemStruct
DrawItem Ctl:HWND | DrawItemStruct:PDrawItemStruct
MeasureItem IDCtl:HWND | MeasureItemStruct:PMeasureItemStruct
NCCreate Unused:WPARAM | CreateStruct:PCreateStruct
Create Unused:WPARAM | CreateStruct:PCreateStruct
InitMenuPopup MenuPopup:HMENU | Pos:SmallInt SystemMenu:WordBool
MenuSelect IDItem:Word MenuFlag:Word | Menu:HMENU
Activate Active:Word Minimized:WordBool | ActiveWindow:HWND
ActivateApp Active:BOOL | ThreadId:LPARAM
QueryEndSession Source:LongInt | Unused:LPARAM
EndSession EndSession:BOOL | Unused:LPARAM
NextDlgCtl CtlFocus:LongInt | Handle:WordBool Unused:Word
Help Unused:WPARAM | HelpInfo:PHelpInfo
GetMinMaxInfo Unused:WPARAM | MinMaxInfo:PMinMaxInfo
CtlColor ChildDC:HDC | ChildWnd:HWND
InitDialog Focus:HWND | InitParam:LongInt
NCPaint RGN:HRGN | Unused:LPARAM
SetText Unused:WPARAM | Text:PAnsiChar
SizeClipboard Viewer:HWND | RC:HANDLE
SpoolerStatus JobStatus:WPARAM | JobsLeft:Word Unused:Word
StyleChange StyleType:LPARAM | StyleStruct:PStyleStruct
SysDeadChar CharCode:WPARAM | KeyData:LPARAM
SystemError ErrSpec:WPARAM | Unused:LPARAM
Timer TimerID:WPARAM | TimerProc:TFarProc
VScrollClipboard Viewer:HWND | ScollCode:Word ThumbPos:Word
DisplayChange BitsPerPixel:WPARAM | Width:Word Height:Word
DropFiles Drop:HANDLE | Unused:LPARAM
Enable Enabled:BOOL | Unused:LPARAM
MouseActivate TopLevel:HWND | HitTestCode:Word MouseMsg:Word
"""
AL="""NoParams: CancelMode NCDestroy Destroy Close QueryUIState Paste Cut Copy GetDlgCode FontChange GetFont SysColorChange QueryDragIcon GetTextLength TimeChange Undo
UIState: ChangeUIState UpdateUIState
Key: KeyDown KeyUp Char SysChar SysKeyDown SysKeyUp
Scroll: HScroll VScroll
Mouse: LButtonDblClk LButtonDown LButtonUp MButtonDblClk MButtonDown MButtonUp RButtonDblClk RButtonDown RButtonUp MouseMove
NCHitMessage: NCLButtonDblClk NCLButtonDown NCLButtonUp NCMButtonDblClk NCMButtonDown NCMButtonUp NCMouseMove
Print: PrintClient
CharToItem: VKeyToItem
WindowPosMsg: WindowPosChanged WindowPosChanging
CtlColor: CtlColorScrollbar CtlColorStatic CtlColorBtn CtlColorListbox CtlColorMsgbox CtlColorDlg CtlColorEdit
StyleChange: StyleChanged StyleChanging"""
Z={'Word':2,'SmallInt':2,'WordBool':2,'AnsiChar':2,'LongInt':4,'LongWord':4,'BOOL':4}
def half(fs,which,o):
    z=0
    for f in fs:
        n,t=f.split(':'); o.append('    %s: %s;'%(n,t)); z+=Z.get(t,8)
    if z==4: o.append('    %sFiller: TDWordFiller;'%which)
o=["  { a parameter's upper half, on a 64-bit Windows }",'  TDWordFiller = record','    Filler: array[0..3] of Byte;','  end;','',
'  PMessage = ^TMessage;','  TMessage = record','    Msg: UINT;','    case Integer of','      0: (WParam: WPARAM; LParam: LPARAM; Result: LRESULT);',
'      1: (WParamLo, WParamHi: Word; WParamFiller: TDWordFiller; LParamLo, LParamHi: Word; LParamFiller: TDWordFiller;','          ResultLo, ResultHi: Word; ResultFiller: TDWordFiller);','  end;','']
al={l.split(':')[0]:l.split(':')[1].split() for l in AL.split('\n')}
for l in MSG.strip().split('\n'):
    a,b=l.split('|'); a=a.split(); n=a[0]; b=b.split()
    o+=['  TWM%s = record'%n,'    Msg: UINT;','    MsgFiller: TDWordFiller;']
    half(a[1:],'WParam',o)
    if b==['*']:
        o+=['    case Integer of','      0: (XPos: SmallInt; YPos: SmallInt);','      1: (Pos: TSmallPoint; LParamFiller: TDWordFiller; Result: LRESULT);']
    else:
        half(b,'LParam',o); o.append('    Result: LRESULT;')
    o.append('  end;')
    for x in al.get(n,[]): o.append('  TWM%s = TWM%s;'%(x,n))
    o.append('')
o.append("""  TWMParentNotify = record
    Msg: UINT;
    MsgFiller: TDWordFiller;
    case Word of
      WM_CREATE, WM_DESTROY: (Event: Word; ChildID: Word; WParamFiller: TDWordFiller; ChildWnd: HWND);
      WM_LBUTTONDOWN, WM_MBUTTONDOWN, WM_RBUTTONDOWN: (Dummy: Word; Value: Word; WParamFiller2: TDWordFiller; XPos: SmallInt; YPos: SmallInt);
      0: (Dummy2: Word; Value1: Word; WParamFiller3: TDWordFiller; Value2: LongInt; LParamFiller: TDWordFiller; Result: LRESULT);
  end;

  TWMSysCommand = record
    Msg: UINT;
    MsgFiller: TDWordFiller;
    case CmdType: WPARAM of
      SC_HOTKEY: (ActivateWnd: HWND);
      SC_KEYMENU: (Key: Word);
      SC_CLOSE, SC_HSCROLL, SC_MAXIMIZE, SC_MINIMIZE, SC_MOUSEMENU, SC_MOVE, SC_NEXTWINDOW, SC_PREVWINDOW, SC_RESTORE,
      SC_SCREENSAVE, SC_SIZE, SC_TASKLIST, SC_VSCROLL: (XPos: SmallInt; YPos: SmallInt; LParamFiller: TDWordFiller; Result: LRESULT);
  end;

  TWMMDIActivate = record
    Msg: UINT;
    MsgFiller: TDWordFiller;
    case Integer of
      0: (ChildWnd: HWND);
      1: (DeactiveWnd: HWND; ActiveWnd: HWND; Result: LRESULT);
  end;""")
mc=sorted(n for n in names if re.match(r'(wm|em|bm|cb|lb|stm|dm|bn|en|cbn|lbn|vk|sb|sc|wa)_',n))
val={l.split(' = ')[0].strip().lower():l for l in OC}
w('winmsg.inc',H%"The Messages unit: its constants, each message's parameters as a record"+'const\n'+'\n'.join(val[n] for n in mc if n in val)+'\n\ntype\n'+'\n'.join(o)+'\n')
print('messages',len(mc))
