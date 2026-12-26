{ Windows' types
  Made by lang\tools\winunit\winunit.py from mingw-w64's headers (public domain, ZPL): not by hand. }

type
  POINT = TPoint;
  RECT = TRect;
  SIZE = TSize;
  LPPOINT = ^TPoint;
  LPRECT = ^TRect;
  LPSIZE = ^TSize;
  BOOL = LongBool;
  WINBOOL = LongBool;
  HANDLE = THandle;
  FARPROC = Pointer;
  TFarProc = Pointer;
  LONG = LongInt;
  ULONG = LongWord;
  UINT = LongWord;
  USHORT = Word;
  SHORT = SmallInt;
  UCHAR = Byte;
  FLOAT = Single;
  WINT = LongInt;
  HINST = HANDLE;
  PUINT = ^UINT;
  PULONG = ^ULONG;
  PLONG = ^LONG;
  LPDWORD = PDWORD;
  LPHANDLE = ^HANDLE;
  PHANDLE = ^HANDLE;
  PBOOL = ^BOOL;
  LPBOOL = ^BOOL;
  PWINBOOL = ^BOOL;
  PUSHORT = ^USHORT;
  PSHORT = ^SHORT;
  PUCHAR = ^UCHAR;
  PFLOAT = ^FLOAT;
  LPBYTE = PByte;
  LPWORD = PWord;
  LPLONG = ^LONG;
  LPINT = PLongInt;
  PINT = PLongInt;
  ULONG_PTR = QWord;
  MOUSEINPUT = record
    dx: LONG;
    dy: LONG;
    mouseData: DWORD;
    dwFlags: DWORD;
    time: DWORD;
    case Integer of
      0: (dwExtraInfo: ULONG_PTR);
      1: (ExtraInfo: ULONG_PTR);
  end;
  KEYBDINPUT = record
    wVk: Word;
    wScan: Word;
    dwFlags: DWORD;
    time: DWORD;
    case Integer of
      0: (dwExtraInfo: ULONG_PTR);
      1: (ExtraInfo: ULONG_PTR);
  end;
  HARDWAREINPUT = record
    uMsg: DWORD;
    wParamL: Word;
    wParamH: Word;
  end;
  tagINPUT = record
    _type: DWORD;
    case Integer of
      0: (
        mi: MOUSEINPUT;
      );
      1: (
        ki: KEYBDINPUT;
      );
      2: (
        hi: HARDWAREINPUT;
      );
  end;
  PInput = ^tagINPUT;
  LPINPUT = ^tagINPUT;
  TInput = tagINPUT;
  HWND = HANDLE;
  tagTRACKMOUSEEVENT = record
    cbSize: DWORD;
    dwFlags: DWORD;
    hwndTrack: HWND;
    dwHoverTime: DWORD;
  end;
  TTrackMouseEvent = tagTRACKMOUSEEVENT;
  tagINITCOMMONCONTROLSEX = record
    dwSize: DWORD;
    dwICC: DWORD;
  end;
  TInitCommonControlsEx = tagINITCOMMONCONTROLSEX;
  PInitCommonControlsEx = ^tagINITCOMMONCONTROLSEX;
  TLargeInteger = Int64;
  PLargeInteger = ^TLargeInteger;
  TULargeInteger = QWord;
  PULargeInteger = ^TULargeInteger;
  LPCSTR = PAnsiChar;
  LPSTR = PAnsiChar;
  LPCH = PAnsiChar;
  LPSECURITY_ATTRIBUTES = ^SECURITY_ATTRIBUTES;
  HMODULE = HINST;
  HRSRC = HANDLE;
  LONG_PTR = Int64;
  ENUMRESTYPEPROCA = function(p1: HMODULE; p2: LPSTR; p3: LONG_PTR): BOOL; stdcall;
  ENUMRESNAMEPROCA = function(p1: HMODULE; p2: LPCSTR; p3: LPSTR; p4: LONG_PTR): BOOL; stdcall;
  ENUMRESLANGPROCA = function(p1: HMODULE; p2: LPCSTR; p3: LPCSTR; p4: Word; p5: LONG_PTR): BOOL; stdcall;
  ATOM = Word;
  PLPSTR = ^LPSTR;
  GET_FILEEX_INFO_LEVELS = LongInt;
  LPCPINFOEXA = ^CPINFOEXA;
  CPINFOEXA = record
    MaxCharSize: UINT;
    DefaultChar: array[0..1] of Byte;
    LeadByte: array[0..11] of Byte;
    DefaultUnicode: WideChar;
    CodePage: UINT;
    CodePageName: array[0..259] of AnsiChar;
  end;
  PSID = Pointer;
  PLPCSTR = ^LPCSTR;
  PSECURITY_DESCRIPTOR = Pointer;
  PGENERIC_MAPPING = ^GENERIC_MAPPING;
  PPRIVILEGE_SET = ^PRIVILEGE_SET;
  LUID = record
    LowPart: DWORD;
    HighPart: LONG;
  end;
  LUID_AND_ATTRIBUTES = record
    Luid: LUID;
    Attributes: DWORD;
  end;
  PRIVILEGE_SET = record
    PrivilegeCount: DWORD;
    Control: DWORD;
    Privilege: array[0..0] of LUID_AND_ATTRIBUTES;
  end;
  SECURITY_INFORMATION = DWORD;
  UINT_PTR = QWord;
  SID_NAME_USE = LongInt;
  PSID_NAME_USE = ^SID_NAME_USE;
  PLUID = ^LUID;
  LPDCB = ^DCB;
  DCB = record
    DCBlength: DWORD;
    BaudRate: DWORD;
    flags: LongWord;
    wReserved: Word;
    XonLim: Word;
    XoffLim: Word;
    ByteSize: Byte;
    Parity: Byte;
    StopBits: Byte;
    XonChar: AnsiChar;
    XoffChar: AnsiChar;
    ErrorChar: AnsiChar;
    EofChar: AnsiChar;
    EvtChar: AnsiChar;
    wReserved1: Word;
  end;
  LPCOMMTIMEOUTS = ^COMMTIMEOUTS;
  COMMTIMEOUTS = record
    ReadIntervalTimeout: DWORD;
    ReadTotalTimeoutMultiplier: DWORD;
    ReadTotalTimeoutConstant: DWORD;
    WriteTotalTimeoutMultiplier: DWORD;
    WriteTotalTimeoutConstant: DWORD;
  end;
  LPCOMMCONFIG = ^COMMCONFIG;
  COMMCONFIG = record
    dwSize: DWORD;
    wVersion: Word;
    wReserved: Word;
    dcb: DCB;
    dwProviderSubType: DWORD;
    dwProviderOffset: DWORD;
    dwProviderSize: DWORD;
    wcProviderData: array[0..0] of WideChar;
  end;
  __builtin_va_list = PAnsiChar;
  va_list = __builtin_va_list;
  HKL = HANDLE;
  LPDEVMODEA = ^DEVMODEA;
  ACCESS_MASK = DWORD;
  HDESK = HANDLE;
  HWINSTA = HANDLE;
  NAMEENUMPROCA = FARPROC;
  DESKTOPENUMPROCA = NAMEENUMPROCA;
  LPARAM = LONG_PTR;
  WINSTAENUMPROCA = NAMEENUMPROCA;
  LPMSG = ^MSG;
  WPARAM = UINT_PTR;
  MSG = record
    hwnd: HWND;
    message: UINT;
    wParam: WPARAM;
    lParam: LPARAM;
    time: DWORD;
    pt: TPoint;
  end;
  PMSG = ^MSG;
  LRESULT = LONG_PTR;
  PDWORD_PTR = ^ULONG_PTR;
  SENDASYNCPROC = procedure(p1: HWND; p2: UINT; p3: ULONG_PTR; p4: LRESULT); stdcall;
  WNDPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): LRESULT; stdcall;
  PWNDCLASSA = ^WNDCLASSA;
  HICON = HANDLE;
  HCURSOR = HICON;
  HBRUSH = HANDLE;
  WNDCLASSA = record
    style: UINT;
    lpfnWndProc: WNDPROC;
    cbClsExtra: LongInt;
    cbWndExtra: LongInt;
    hInstance: HINST;
    hIcon: HICON;
    hCursor: HCURSOR;
    hbrBackground: HBRUSH;
    lpszMenuName: LPCSTR;
    lpszClassName: LPCSTR;
  end;
  LPWNDCLASSA = ^WNDCLASSA;
  PWNDCLASSEXA = ^WNDCLASSEXA;
  WNDCLASSEXA = record
    cbSize: UINT;
    style: UINT;
    lpfnWndProc: WNDPROC;
    cbClsExtra: LongInt;
    cbWndExtra: LongInt;
    hInstance: HINST;
    hIcon: HICON;
    hCursor: HCURSOR;
    hbrBackground: HBRUSH;
    lpszMenuName: LPCSTR;
    lpszClassName: LPCSTR;
    hIconSm: HICON;
  end;
  LPWNDCLASSEXA = ^WNDCLASSEXA;
  HMENU = HANDLE;
  INT_PTR = Int64;
  DLGPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): INT_PTR; stdcall;
  LPCDLGTEMPLATEA = ^DLGTEMPLATE;
  {$PACKRECORDS 1}
  DLGTEMPLATE = record
    style: DWORD;
    dwExtendedStyle: DWORD;
    cdit: Word;
    x: SmallInt;
    y: SmallInt;
    cx: SmallInt;
    cy: SmallInt;
  end;
  {$PACKRECORDS C}
  HACCEL = HANDLE;
  LPACCEL = ^ACCEL;
  LPCMENUITEMINFOA = ^MENUITEMINFOA;
  HBITMAP = HANDLE;
  MENUITEMINFOA = record
    cbSize: UINT;
    fMask: UINT;
    fType: UINT;
    fState: UINT;
    wID: UINT;
    hSubMenu: HMENU;
    hbmpChecked: HBITMAP;
    hbmpUnchecked: HBITMAP;
    dwItemData: ULONG_PTR;
    dwTypeData: LPSTR;
    cch: UINT;
    hbmpItem: HBITMAP;
  end;
  LPMENUITEMINFOA = ^MENUITEMINFOA;
  HDC = HANDLE;
  LPDRAWTEXTPARAMS = ^DRAWTEXTPARAMS;
  GRAYSTRINGPROC = FARPROC;
  DRAWSTATEPROC = function(p1: HDC; p2: LPARAM; p3: WPARAM; p4: LongInt; p5: LongInt): BOOL; stdcall;
  PROPENUMPROCEXA = function(p1: HWND; p2: LPSTR; p3: HANDLE; p4: ULONG_PTR): BOOL; stdcall;
  PROPENUMPROCA = function(p1: HWND; p2: LPCSTR; p3: HANDLE): BOOL; stdcall;
  PMSGBOXPARAMSA = ^MSGBOXPARAMSA;
  DWORD_PTR = ULONG_PTR;
  LPHELPINFO = ^HELPINFO;
  MSGBOXCALLBACK = procedure(p1: LPHELPINFO); stdcall;
  MSGBOXPARAMSA = record
    cbSize: UINT;
    hwndOwner: HWND;
    hInstance: HINST;
    lpszText: LPCSTR;
    lpszCaption: LPCSTR;
    dwStyle: DWORD;
    lpszIcon: LPCSTR;
    dwContextHelpId: DWORD_PTR;
    lpfnMsgBoxCallback: MSGBOXCALLBACK;
    dwLanguageId: DWORD;
  end;
  HOOKPROC = function(p1: LongInt; p2: WPARAM; p3: LPARAM): LRESULT; stdcall;
  HHOOK = HANDLE;
  DEVMODEA = record
    dmDeviceName: array[0..31] of Byte;
    dmSpecVersion: Word;
    dmDriverVersion: Word;
    dmSize: Word;
    dmDriverExtra: Word;
    dmFields: DWORD;
    case Integer of
      0: (
        dmOrientation: SmallInt;
        dmPaperSize: SmallInt;
        dmPaperLength: SmallInt;
        dmPaperWidth: SmallInt;
        dmScale: SmallInt;
        dmCopies: SmallInt;
        dmDefaultSource: SmallInt;
        dmPrintQuality: SmallInt;
        dmColor: SmallInt;
        dmDuplex: SmallInt;
        dmYResolution: SmallInt;
        dmTTOption: SmallInt;
        dmCollate: SmallInt;
        dmFormName: array[0..31] of Byte;
        dmLogPixels: Word;
        dmBitsPerPel: DWORD;
        dmPelsWidth: DWORD;
        dmPelsHeight: DWORD;
        case Integer of
          0: (
            dmDisplayFlags: DWORD;
            dmDisplayFrequency: DWORD;
            dmICMMethod: DWORD;
            dmICMIntent: DWORD;
            dmMediaType: DWORD;
            dmDitherType: DWORD;
            dmReserved1: DWORD;
            dmReserved2: DWORD;
            dmPanningWidth: DWORD;
            dmPanningHeight: DWORD;
          );
          1: (
            dmNup: DWORD;
          );
      );
      1: (
        dmPosition: TPoint;
        dmDisplayOrientation: DWORD;
        dmDisplayFixedOutput: DWORD;
      );
  end;
  HMETAFILE = HANDLE;
  HFONT = HANDLE;
  PLOGFONTA = ^LOGFONTA;
  LOGFONTA = record
    lfHeight: LONG;
    lfWidth: LONG;
    lfEscapement: LONG;
    lfOrientation: LONG;
    lfWeight: LONG;
    lfItalic: Byte;
    lfUnderline: Byte;
    lfStrikeOut: Byte;
    lfCharSet: Byte;
    lfOutPrecision: Byte;
    lfClipPrecision: Byte;
    lfQuality: Byte;
    lfPitchAndFamily: Byte;
    lfFaceName: array[0..31] of AnsiChar;
  end;
  PDEVMODEA = ^DEVMODEA;
  LPLOGFONTA = ^LOGFONTA;
  OLDFONTENUMPROCA = FARPROC;
  FONTENUMPROCA = OLDFONTENUMPROCA;
  LPABC = ^ABC;
  LPABCFLOAT = ^ABCFLOAT;
  LPGLYPHMETRICS = ^GLYPHMETRICS;
  PMAT2 = ^MAT2;
  GLYPHMETRICS = record
    gmBlackBoxX: UINT;
    gmBlackBoxY: UINT;
    gmptGlyphOrigin: TPoint;
    gmCellIncX: SmallInt;
    gmCellIncY: SmallInt;
  end;
  FIXED = record
    fract: Word;
    value: SmallInt;
  end;
  MAT2 = record
    eM11: FIXED;
    eM12: FIXED;
    eM21: FIXED;
    eM22: FIXED;
  end;
  LPOUTLINETEXTMETRICA = ^OUTLINETEXTMETRICA;
  LPGCP_RESULTSA = ^GCP_RESULTSA;
  LPWSTR = PWideChar;
  GCP_RESULTSA = record
    lStructSize: DWORD;
    lpOutString: LPSTR;
    lpOrder: PUINT;
    lpDx: PLongInt;
    lpCaretPos: PLongInt;
    lpClass: LPSTR;
    lpGlyphs: LPWSTR;
    nGlyphs: UINT;
    nMaxFit: LongInt;
  end;
  HENHMETAFILE = HANDLE;
  LPTEXTMETRICA = ^TEXTMETRICA;
  PDOCINFOA = ^DOCINFOA;
  DOCINFOA = record
    cbSize: LongInt;
    lpszDocName: LPCSTR;
    lpszOutput: LPCSTR;
    lpszDatatype: LPCSTR;
    fwType: DWORD;
  end;
  PPOLYTEXTA = ^POLYTEXTA;
  LPKERNINGPAIR = ^KERNINGPAIR;
  LPLOGCOLORSPACEA = ^LOGCOLORSPACEA;
  HCOLORSPACE = HANDLE;
  LCSCSTYPE = LONG;
  LCSGAMUTMATCH = LONG;
  FXPT2DOT30 = LongInt;
  CIEXYZ = record
    ciexyzX: FXPT2DOT30;
    ciexyzY: FXPT2DOT30;
    ciexyzZ: FXPT2DOT30;
  end;
  CIEXYZTRIPLE = record
    ciexyzRed: CIEXYZ;
    ciexyzGreen: CIEXYZ;
    ciexyzBlue: CIEXYZ;
  end;
  LOGCOLORSPACEA = record
    lcsSignature: DWORD;
    lcsVersion: DWORD;
    lcsSize: DWORD;
    lcsCSType: LCSCSTYPE;
    lcsIntent: LCSGAMUTMATCH;
    lcsEndpoints: CIEXYZTRIPLE;
    lcsGammaRed: DWORD;
    lcsGammaGreen: DWORD;
    lcsGammaBlue: DWORD;
    lcsFilename: array[0..259] of AnsiChar;
  end;
  ICMENUMPROCA = function(p1: LPSTR; p2: LPARAM): LongInt; stdcall;
  LPSTARTUPINFOA = ^STARTUPINFOA;
  LPPROCESS_INFORMATION = ^PROCESS_INFORMATION;
  STARTUPINFOA = record
    cb: DWORD;
    lpReserved: LPSTR;
    lpDesktop: LPSTR;
    lpTitle: LPSTR;
    dwX: DWORD;
    dwY: DWORD;
    dwXSize: DWORD;
    dwYSize: DWORD;
    dwXCountChars: DWORD;
    dwYCountChars: DWORD;
    dwFillAttribute: DWORD;
    dwFlags: DWORD;
    wShowWindow: Word;
    cbReserved2: Word;
    lpReserved2: LPBYTE;
    hStdInput: HANDLE;
    hStdOutput: HANDLE;
    hStdError: HANDLE;
  end;
  PROCESS_INFORMATION = record
    hProcess: HANDLE;
    hThread: HANDLE;
    dwProcessId: DWORD;
    dwThreadId: DWORD;
  end;
  LPWIN32_FIND_DATAA = ^WIN32_FIND_DATAA;
  FILETIME = record
    dwLowDateTime: DWORD;
    dwHighDateTime: DWORD;
  end;
  WIN32_FIND_DATAA = record
    dwFileAttributes: DWORD;
    ftCreationTime: FILETIME;
    ftLastAccessTime: FILETIME;
    ftLastWriteTime: FILETIME;
    nFileSizeHigh: DWORD;
    nFileSizeLow: DWORD;
    dwReserved0: DWORD;
    dwReserved1: DWORD;
    cFileName: array[0..259] of AnsiChar;
    cAlternateFileName: array[0..13] of AnsiChar;
  end;
  LPOSVERSIONINFOA = ^OSVERSIONINFOA;
  OSVERSIONINFOA = record
    dwOSVersionInfoSize: DWORD;
    dwMajorVersion: DWORD;
    dwMinorVersion: DWORD;
    dwBuildNumber: DWORD;
    dwPlatformId: DWORD;
    szCSDVersion: array[0..127] of AnsiChar;
  end;
  HKEY = HANDLE;
  PHKEY = ^HKEY;
  REGSAM = ACCESS_MASK;
  PFILETIME = ^FILETIME;
  PVALENTA = ^VALENTA;
  LCID = DWORD;
  PCNZCH = PAnsiChar;
  LCTYPE = DWORD;
  PSYSTEMTIME = ^SYSTEMTIME;
  PNUMBERFMTA = ^NUMBERFMTA;
  PCURRENCYFMTA = ^CURRENCYFMTA;
  CALINFO_ENUMPROCA = function(p1: LPSTR): BOOL; stdcall;
  CALID = DWORD;
  CALTYPE = DWORD;
  TIMEFMT_ENUMPROCA = function(p1: LPSTR): BOOL; stdcall;
  DATEFMT_ENUMPROCA = function(p1: LPSTR): BOOL; stdcall;
  LOCALE_ENUMPROCA = function(p1: LPSTR): BOOL; stdcall;
  CODEPAGE_ENUMPROCA = function(p1: LPSTR): BOOL; stdcall;
  PINPUT_RECORD = ^INPUT_RECORD;
  KEY_EVENT_RECORD = record
    bKeyDown: BOOL;
    wRepeatCount: Word;
    wVirtualKeyCode: Word;
    wVirtualScanCode: Word;
    uChar: record
      case Integer of
        0: (
          UnicodeChar: WideChar;
        );
        1: (
          AsciiChar: AnsiChar;
        );
    end;
    dwControlKeyState: DWORD;
  end;
  COORD = record
    X: SHORT;
    Y: SHORT;
  end;
  MOUSE_EVENT_RECORD = record
    dwMousePosition: COORD;
    dwButtonState: DWORD;
    dwControlKeyState: DWORD;
    dwEventFlags: DWORD;
  end;
  WINDOW_BUFFER_SIZE_RECORD = record
    dwSize: COORD;
  end;
  MENU_EVENT_RECORD = record
    dwCommandId: UINT;
  end;
  FOCUS_EVENT_RECORD = record
    bSetFocus: BOOL;
  end;
  INPUT_RECORD = record
    EventType: Word;
    Event: record
      case Integer of
        0: (
          KeyEvent: KEY_EVENT_RECORD;
        );
        1: (
          MouseEvent: MOUSE_EVENT_RECORD;
        );
        2: (
          WindowBufferSizeEvent: WINDOW_BUFFER_SIZE_RECORD;
        );
        3: (
          MenuEvent: MENU_EVENT_RECORD;
        );
        4: (
          FocusEvent: FOCUS_EVENT_RECORD;
        );
    end;
  end;
  PCHAR_INFO = ^CHAR_INFO;
  PSMALL_RECT = ^SMALL_RECT;
  SMALL_RECT = record
    Left: SHORT;
    Top: SHORT;
    Right: SHORT;
    Bottom: SHORT;
  end;
  CHAR_INFO = record
    Char: record
      case Integer of
        0: (
          UnicodeChar: WideChar;
        );
        1: (
          AsciiChar: AnsiChar;
        );
    end;
    Attributes: Word;
  end;
  PCONSOLE_READCONSOLE_CONTROL = ^CONSOLE_READCONSOLE_CONTROL;
  LPNETRESOURCEA = ^NETRESOURCEA;
  NETRESOURCEA = record
    dwScope: DWORD;
    dwType: DWORD;
    dwDisplayType: DWORD;
    dwUsage: DWORD;
    lpLocalName: LPSTR;
    lpRemoteName: LPSTR;
    lpComment: LPSTR;
    lpProvider: LPSTR;
  end;
  LPCONNECTDLGSTRUCTA = ^CONNECTDLGSTRUCTA;
  CONNECTDLGSTRUCTA = record
    cbStructure: DWORD;
    hwndOwner: HWND;
    lpConnRes: LPNETRESOURCEA;
    dwFlags: DWORD;
    dwDevNum: DWORD;
  end;
  LPDISCDLGSTRUCTA = ^DISCDLGSTRUCTA;
  DISCDLGSTRUCTA = record
    cbStructure: DWORD;
    hwndOwner: HWND;
    lpLocalName: LPSTR;
    lpRemoteName: LPSTR;
    dwFlags: DWORD;
  end;
  LPNETINFOSTRUCT = ^NETINFOSTRUCT;
  NETINFOSTRUCT = record
    cbStructure: DWORD;
    dwProviderVersion: DWORD;
    dwStatus: DWORD;
    dwCharacteristics: DWORD;
    dwHandle: ULONG_PTR;
    wNetType: Word;
    dwPrinters: DWORD;
    dwDrives: DWORD;
  end;
  LPNETCONNECTINFOSTRUCT = ^NETCONNECTINFOSTRUCT;
  SC_HANDLE = HANDLE;
  LPENUM_SERVICE_STATUSA = ^ENUM_SERVICE_STATUSA;
  LPQUERY_SERVICE_CONFIGA = ^QUERY_SERVICE_CONFIGA;
  LPQUERY_SERVICE_LOCK_STATUSA = ^QUERY_SERVICE_LOCK_STATUSA;
  LPHANDLER_FUNCTION = procedure(p1: DWORD); stdcall;
  SERVICE_STATUS_HANDLE = HANDLE;
  PSERVICE_TABLE_ENTRYA = ^SERVICE_TABLE_ENTRYA;
  HDROP = HANDLE;
  PNOTIFYICONDATAA = ^NOTIFYICONDATAA;
  HSZ = HANDLE;
  HCONV = HANDLE;
  HDDEDATA = HANDLE;
  PFNCALLBACK = function(p1: UINT; p2: UINT; p3: HCONV; p4: HSZ; p5: HSZ; p6: HDDEDATA; p7: ULONG_PTR; p8: ULONG_PTR): HDDEDATA; stdcall;
  FINDEX_INFO_LEVELS = LongInt;
  FINDEX_SEARCH_OPS = LongInt;
  COMPUTER_NAME_FORMAT = LongInt;
  LPCWSTR = PWideChar;
  LPWCH = PWideChar;
  ENUMRESTYPEPROCW = function(p1: HMODULE; p2: LPWSTR; p3: LONG_PTR): BOOL; stdcall;
  ENUMRESNAMEPROCW = function(p1: HMODULE; p2: LPCWSTR; p3: LPWSTR; p4: LONG_PTR): BOOL; stdcall;
  ENUMRESLANGPROCW = function(p1: HMODULE; p2: LPCWSTR; p3: LPCWSTR; p4: Word; p5: LONG_PTR): BOOL; stdcall;
  PLPWSTR = ^LPWSTR;
  PLPCWSTR = ^LPCWSTR;
  LPDEVMODEW = ^DEVMODEW;
  NAMEENUMPROCW = FARPROC;
  DESKTOPENUMPROCW = NAMEENUMPROCW;
  WINSTAENUMPROCW = NAMEENUMPROCW;
  PWNDCLASSW = ^WNDCLASSW;
  WNDCLASSW = record
    style: UINT;
    lpfnWndProc: WNDPROC;
    cbClsExtra: LongInt;
    cbWndExtra: LongInt;
    hInstance: HINST;
    hIcon: HICON;
    hCursor: HCURSOR;
    hbrBackground: HBRUSH;
    lpszMenuName: LPCWSTR;
    lpszClassName: LPCWSTR;
  end;
  LPWNDCLASSW = ^WNDCLASSW;
  PWNDCLASSEXW = ^WNDCLASSEXW;
  WNDCLASSEXW = record
    cbSize: UINT;
    style: UINT;
    lpfnWndProc: WNDPROC;
    cbClsExtra: LongInt;
    cbWndExtra: LongInt;
    hInstance: HINST;
    hIcon: HICON;
    hCursor: HCURSOR;
    hbrBackground: HBRUSH;
    lpszMenuName: LPCWSTR;
    lpszClassName: LPCWSTR;
    hIconSm: HICON;
  end;
  LPWNDCLASSEXW = ^WNDCLASSEXW;
  LPCDLGTEMPLATEW = ^DLGTEMPLATE;
  LPCMENUITEMINFOW = ^MENUITEMINFOW;
  LPMENUITEMINFOW = ^MENUITEMINFOW;
  PROPENUMPROCEXW = function(p1: HWND; p2: LPWSTR; p3: HANDLE; p4: ULONG_PTR): BOOL; stdcall;
  PROPENUMPROCW = function(p1: HWND; p2: LPCWSTR; p3: HANDLE): BOOL; stdcall;
  PMSGBOXPARAMSW = ^MSGBOXPARAMSW;
  DEVMODEW = record
    dmDeviceName: array[0..31] of WideChar;
    dmSpecVersion: Word;
    dmDriverVersion: Word;
    dmSize: Word;
    dmDriverExtra: Word;
    dmFields: DWORD;
    case Integer of
      0: (
        dmOrientation: SmallInt;
        dmPaperSize: SmallInt;
        dmPaperLength: SmallInt;
        dmPaperWidth: SmallInt;
        dmScale: SmallInt;
        dmCopies: SmallInt;
        dmDefaultSource: SmallInt;
        dmPrintQuality: SmallInt;
        dmColor: SmallInt;
        dmDuplex: SmallInt;
        dmYResolution: SmallInt;
        dmTTOption: SmallInt;
        dmCollate: SmallInt;
        dmFormName: array[0..31] of WideChar;
        dmLogPixels: Word;
        dmBitsPerPel: DWORD;
        dmPelsWidth: DWORD;
        dmPelsHeight: DWORD;
        case Integer of
          0: (
            dmDisplayFlags: DWORD;
            dmDisplayFrequency: DWORD;
            dmICMMethod: DWORD;
            dmICMIntent: DWORD;
            dmMediaType: DWORD;
            dmDitherType: DWORD;
            dmReserved1: DWORD;
            dmReserved2: DWORD;
            dmPanningWidth: DWORD;
            dmPanningHeight: DWORD;
          );
          1: (
            dmNup: DWORD;
          );
      );
      1: (
        dmPosition: TPoint;
        dmDisplayOrientation: DWORD;
        dmDisplayFixedOutput: DWORD;
      );
  end;
  PLOGFONTW = ^LOGFONTW;
  LOGFONTW = record
    lfHeight: LONG;
    lfWidth: LONG;
    lfEscapement: LONG;
    lfOrientation: LONG;
    lfWeight: LONG;
    lfItalic: Byte;
    lfUnderline: Byte;
    lfStrikeOut: Byte;
    lfCharSet: Byte;
    lfOutPrecision: Byte;
    lfClipPrecision: Byte;
    lfQuality: Byte;
    lfPitchAndFamily: Byte;
    lfFaceName: array[0..31] of WideChar;
  end;
  PDEVMODEW = ^DEVMODEW;
  LPLOGFONTW = ^LOGFONTW;
  OLDFONTENUMPROCW = FARPROC;
  FONTENUMPROCW = OLDFONTENUMPROCW;
  LPOUTLINETEXTMETRICW = ^OUTLINETEXTMETRICW;
  LPGCP_RESULTSW = ^GCP_RESULTSW;
  GCP_RESULTSW = record
    lStructSize: DWORD;
    lpOutString: LPWSTR;
    lpOrder: PUINT;
    lpDx: PLongInt;
    lpCaretPos: PLongInt;
    lpClass: LPSTR;
    lpGlyphs: LPWSTR;
    nGlyphs: UINT;
    nMaxFit: LongInt;
  end;
  LPTEXTMETRICW = ^TEXTMETRICW;
  PDOCINFOW = ^DOCINFOW;
  PPOLYTEXTW = ^POLYTEXTW;
  LPLOGCOLORSPACEW = ^LOGCOLORSPACEW;
  ICMENUMPROCW = function(p1: LPWSTR; p2: LPARAM): LongInt; stdcall;
  LPSTARTUPINFOW = ^STARTUPINFOW;
  STARTUPINFOW = record
    cb: DWORD;
    lpReserved: LPWSTR;
    lpDesktop: LPWSTR;
    lpTitle: LPWSTR;
    dwX: DWORD;
    dwY: DWORD;
    dwXSize: DWORD;
    dwYSize: DWORD;
    dwXCountChars: DWORD;
    dwYCountChars: DWORD;
    dwFillAttribute: DWORD;
    dwFlags: DWORD;
    wShowWindow: Word;
    cbReserved2: Word;
    lpReserved2: LPBYTE;
    hStdInput: HANDLE;
    hStdOutput: HANDLE;
    hStdError: HANDLE;
  end;
  LPWIN32_FIND_DATAW = ^WIN32_FIND_DATAW;
  WIN32_FIND_DATAW = record
    dwFileAttributes: DWORD;
    ftCreationTime: FILETIME;
    ftLastAccessTime: FILETIME;
    ftLastWriteTime: FILETIME;
    nFileSizeHigh: DWORD;
    nFileSizeLow: DWORD;
    dwReserved0: DWORD;
    dwReserved1: DWORD;
    cFileName: array[0..259] of WideChar;
    cAlternateFileName: array[0..13] of WideChar;
  end;
  LPOSVERSIONINFOW = ^OSVERSIONINFOW;
  OSVERSIONINFOW = record
    dwOSVersionInfoSize: DWORD;
    dwMajorVersion: DWORD;
    dwMinorVersion: DWORD;
    dwBuildNumber: DWORD;
    dwPlatformId: DWORD;
    szCSDVersion: array[0..127] of WideChar;
  end;
  PVALENTW = ^VALENTW;
  PCNZWCH = PWideChar;
  PNUMBERFMTW = ^NUMBERFMTW;
  PCURRENCYFMTW = ^CURRENCYFMTW;
  CALINFO_ENUMPROCW = function(p1: LPWSTR): BOOL; stdcall;
  TIMEFMT_ENUMPROCW = function(p1: LPWSTR): BOOL; stdcall;
  DATEFMT_ENUMPROCW = function(p1: LPWSTR): BOOL; stdcall;
  LPCWCH = PWideChar;
  LOCALE_ENUMPROCW = function(p1: LPWSTR): BOOL; stdcall;
  CODEPAGE_ENUMPROCW = function(p1: LPWSTR): BOOL; stdcall;
  LPCPINFOEXW = ^CPINFOEXW;
  CPINFOEXW = record
    MaxCharSize: UINT;
    DefaultChar: array[0..1] of Byte;
    LeadByte: array[0..11] of Byte;
    DefaultUnicode: WideChar;
    CodePage: UINT;
    CodePageName: array[0..259] of WideChar;
  end;
  LPNETRESOURCEW = ^NETRESOURCEW;
  LPCONNECTDLGSTRUCTW = ^CONNECTDLGSTRUCTW;
  LPDISCDLGSTRUCTW = ^DISCDLGSTRUCTW;
  LPENUM_SERVICE_STATUSW = ^ENUM_SERVICE_STATUSW;
  LPQUERY_SERVICE_CONFIGW = ^QUERY_SERVICE_CONFIGW;
  LPQUERY_SERVICE_LOCK_STATUSW = ^QUERY_SERVICE_LOCK_STATUSW;
  PSERVICE_TABLE_ENTRYW = ^SERVICE_TABLE_ENTRYW;
  PNOTIFYICONDATAW = ^NOTIFYICONDATAW;
  LARGE_INTEGER = record
    case Integer of
      0: (
        LowPart: DWORD;
        HighPart: LONG;
      );
      1: (
        u: record
          LowPart: DWORD;
          HighPart: LONG;
        end;
      );
      2: (
        QuadPart: Int64;
      );
  end;
  LPPROGRESS_ROUTINE = function(p1: LARGE_INTEGER; p2: LARGE_INTEGER; p3: LARGE_INTEGER; p4: LARGE_INTEGER; p5: DWORD; p6: DWORD; p7: HANDLE; p8: HANDLE; p9: Pointer): DWORD; stdcall;
  TEXTMETRICA = record
    tmHeight: LONG;
    tmAscent: LONG;
    tmDescent: LONG;
    tmInternalLeading: LONG;
    tmExternalLeading: LONG;
    tmAveCharWidth: LONG;
    tmMaxCharWidth: LONG;
    tmWeight: LONG;
    tmOverhang: LONG;
    tmDigitizedAspectX: LONG;
    tmDigitizedAspectY: LONG;
    tmFirstChar: Byte;
    tmLastChar: Byte;
    tmDefaultChar: Byte;
    tmBreakChar: Byte;
    tmItalic: Byte;
    tmUnderlined: Byte;
    tmStruckOut: Byte;
    tmPitchAndFamily: Byte;
    tmCharSet: Byte;
  end;
  HRGN = HANDLE;
  HGLOBAL = HANDLE;
  SIZE_T = ULONG_PTR;
  LPMEMORYSTATUS = ^MEMORYSTATUS;
  MEMORYSTATUS = record
    dwLength: DWORD;
    dwMemoryLoad: DWORD;
    dwTotalPhys: SIZE_T;
    dwAvailPhys: SIZE_T;
    dwTotalPageFile: SIZE_T;
    dwAvailPageFile: SIZE_T;
    dwTotalVirtual: SIZE_T;
    dwAvailVirtual: SIZE_T;
  end;
  HLOCAL = HANDLE;
  PMEMORY_BASIC_INFORMATION = ^MEMORY_BASIC_INFORMATION;
  MEMORY_BASIC_INFORMATION = record
    BaseAddress: Pointer;
    AllocationBase: Pointer;
    AllocationProtect: DWORD;
    PartitionId: Word;
    RegionSize: SIZE_T;
    State: DWORD;
    Protect: DWORD;
    _Type: DWORD;
  end;
  LPPROCESS_HEAP_ENTRY = ^PROCESS_HEAP_ENTRY;
  PROCESS_HEAP_ENTRY = record
    lpData: Pointer;
    cbData: DWORD;
    cbOverhead: Byte;
    iRegionIndex: Byte;
    wFlags: Word;
    case Integer of
      0: (
        Block: record
          hMem: HANDLE;
          dwReserved: array[0..2] of DWORD;
        end;
      );
      1: (
        Region: record
          dwCommittedSize: DWORD;
          dwUnCommittedSize: DWORD;
          lpFirstBlock: Pointer;
          lpLastBlock: Pointer;
        end;
      );
  end;
  LPFILETIME = ^FILETIME;
  PSIZE_T = ^ULONG_PTR;
  PULONG_PTR = ^ULONG_PTR;
  PEXCEPTION_RECORD = ^EXCEPTION_RECORD;
  PCONTEXT = ^CONTEXT;
  EXCEPTION_POINTERS = record
    ExceptionRecord: PEXCEPTION_RECORD;
    ContextRecord: PCONTEXT;
  end;
  PTHREAD_START_ROUTINE = FARPROC;
  LPTHREAD_START_ROUTINE = PTHREAD_START_ROUTINE;
  LPLDT_ENTRY = Pointer;
  LPCONTEXT = PCONTEXT;
  M128A = record
    Low: QWord;
    High: Int64;
  end;
  XMM_SAVE_AREA32 = record
    ControlWord: Word;
    StatusWord: Word;
    TagWord: Byte;
    Reserved1: Byte;
    ErrorOpcode: Word;
    ErrorOffset: DWORD;
    ErrorSelector: Word;
    Reserved2: Word;
    DataOffset: DWORD;
    DataSelector: Word;
    Reserved3: Word;
    MxCsr: DWORD;
    MxCsr_Mask: DWORD;
    FloatRegisters: array[0..7] of M128A;
    XmmRegisters: array[0..15] of M128A;
    Reserved4: array[0..95] of Byte;
  end;
  CONTEXT = record
    P1Home: QWord;
    P2Home: QWord;
    P3Home: QWord;
    P4Home: QWord;
    P5Home: QWord;
    P6Home: QWord;
    ContextFlags: DWORD;
    MxCsr: DWORD;
    SegCs: Word;
    SegDs: Word;
    SegEs: Word;
    SegFs: Word;
    SegGs: Word;
    SegSs: Word;
    EFlags: DWORD;
    Dr0: QWord;
    Dr1: QWord;
    Dr2: QWord;
    Dr3: QWord;
    Dr6: QWord;
    Dr7: QWord;
    Rax: QWord;
    Rcx: QWord;
    Rdx: QWord;
    Rbx: QWord;
    Rsp: QWord;
    Rbp: QWord;
    Rsi: QWord;
    Rdi: QWord;
    R8: QWord;
    R9: QWord;
    R10: QWord;
    R11: QWord;
    R12: QWord;
    R13: QWord;
    R14: QWord;
    R15: QWord;
    Rip: QWord;
    case Integer of
      0: (
        FltSave: XMM_SAVE_AREA32;
        VectorRegister: array[0..25] of M128A;
        VectorControl: QWord;
        DebugControl: QWord;
        LastBranchToRip: QWord;
        LastBranchFromRip: QWord;
        LastExceptionToRip: QWord;
        LastExceptionFromRip: QWord;
      );
      1: (
        FloatSave: XMM_SAVE_AREA32;
      );
      2: (
        Header: array[0..1] of M128A;
        Legacy: array[0..7] of M128A;
        Xmm0: M128A;
        Xmm1: M128A;
        Xmm2: M128A;
        Xmm3: M128A;
        Xmm4: M128A;
        Xmm5: M128A;
        Xmm6: M128A;
        Xmm7: M128A;
        Xmm8: M128A;
        Xmm9: M128A;
        Xmm10: M128A;
        Xmm11: M128A;
        Xmm12: M128A;
        Xmm13: M128A;
        Xmm14: M128A;
        Xmm15: M128A;
      );
  end;
  LPDEBUG_EVENT = ^DEBUG_EVENT;
  EXCEPTION_RECORD = record
    ExceptionCode: DWORD;
    ExceptionFlags: DWORD;
    ExceptionRecord: PEXCEPTION_RECORD;
    ExceptionAddress: Pointer;
    NumberParameters: DWORD;
    ExceptionInformation: array[0..14] of ULONG_PTR;
  end;
  EXCEPTION_DEBUG_INFO = record
    ExceptionRecord: EXCEPTION_RECORD;
    dwFirstChance: DWORD;
  end;
  CREATE_THREAD_DEBUG_INFO = record
    hThread: HANDLE;
    lpThreadLocalBase: Pointer;
    lpStartAddress: LPTHREAD_START_ROUTINE;
  end;
  CREATE_PROCESS_DEBUG_INFO = record
    hFile: HANDLE;
    hProcess: HANDLE;
    hThread: HANDLE;
    lpBaseOfImage: Pointer;
    dwDebugInfoFileOffset: DWORD;
    nDebugInfoSize: DWORD;
    lpThreadLocalBase: Pointer;
    lpStartAddress: LPTHREAD_START_ROUTINE;
    lpImageName: Pointer;
    fUnicode: Word;
  end;
  EXIT_THREAD_DEBUG_INFO = record
    dwExitCode: DWORD;
  end;
  EXIT_PROCESS_DEBUG_INFO = record
    dwExitCode: DWORD;
  end;
  LOAD_DLL_DEBUG_INFO = record
    hFile: HANDLE;
    lpBaseOfDll: Pointer;
    dwDebugInfoFileOffset: DWORD;
    nDebugInfoSize: DWORD;
    lpImageName: Pointer;
    fUnicode: Word;
  end;
  UNLOAD_DLL_DEBUG_INFO = record
    lpBaseOfDll: Pointer;
  end;
  OUTPUT_DEBUG_STRING_INFO = record
    lpDebugStringData: LPSTR;
    fUnicode: Word;
    nDebugStringLength: Word;
  end;
  RIP_INFO = record
    dwError: DWORD;
    dwType: DWORD;
  end;
  DEBUG_EVENT = record
    dwDebugEventCode: DWORD;
    dwProcessId: DWORD;
    dwThreadId: DWORD;
    u: record
      case Integer of
        0: (
          Exception: EXCEPTION_DEBUG_INFO;
        );
        1: (
          CreateThread: CREATE_THREAD_DEBUG_INFO;
        );
        2: (
          CreateProcessInfo: CREATE_PROCESS_DEBUG_INFO;
        );
        3: (
          ExitThread: EXIT_THREAD_DEBUG_INFO;
        );
        4: (
          ExitProcess: EXIT_PROCESS_DEBUG_INFO;
        );
        5: (
          LoadDll: LOAD_DLL_DEBUG_INFO;
        );
        6: (
          UnloadDll: UNLOAD_DLL_DEBUG_INFO;
        );
        7: (
          DebugString: OUTPUT_DEBUG_STRING_INFO;
        );
        8: (
          RipInfo: RIP_INFO;
        );
    end;
  end;
  PRTL_CRITICAL_SECTION = PRTLCriticalSection;
  LPCRITICAL_SECTION = PRTL_CRITICAL_SECTION;
  LPOVERLAPPED = ^OVERLAPPED;
  OVERLAPPED = record
    Internal: ULONG_PTR;
    InternalHigh: ULONG_PTR;
    case Integer of
      0: (
        Offset: DWORD;
        OffsetHigh: DWORD;
        hEvent: HANDLE;
      );
      1: (
        Pointer: Pointer;
      );
  end;
  LPBY_HANDLE_FILE_INFORMATION = ^BY_HANDLE_FILE_INFORMATION;
  BY_HANDLE_FILE_INFORMATION = record
    dwFileAttributes: DWORD;
    ftCreationTime: FILETIME;
    ftLastAccessTime: FILETIME;
    ftLastWriteTime: FILETIME;
    dwVolumeSerialNumber: DWORD;
    nFileSizeHigh: DWORD;
    nFileSizeLow: DWORD;
    nNumberOfLinks: DWORD;
    nFileIndexHigh: DWORD;
    nFileIndexLow: DWORD;
  end;
  LPCOMSTAT = ^COMSTAT;
  LPCOMMPROP = ^COMMPROP;
  COMMPROP = record
    wPacketLength: Word;
    wPacketVersion: Word;
    dwServiceMask: DWORD;
    dwReserved1: DWORD;
    dwMaxTxQueue: DWORD;
    dwMaxRxQueue: DWORD;
    dwMaxBaud: DWORD;
    dwProvSubType: DWORD;
    dwProvCapabilities: DWORD;
    dwSettableParams: DWORD;
    dwSettableBaud: DWORD;
    wSettableData: Word;
    wSettableStopParity: Word;
    dwCurrentTxQueue: DWORD;
    dwCurrentRxQueue: DWORD;
    dwProvSpec1: DWORD;
    dwProvSpec2: DWORD;
    wcProvChar: array[0..0] of WideChar;
  end;
  LPSYSTEMTIME = ^SYSTEMTIME;
  SYSTEMTIME = record
    case Integer of
      0: (wYear: Word; wMonth: Word; wDayOfWeek: Word; wDay: Word; wHour: Word; wMinute: Word; wSecond: Word; wMilliseconds: Word);
      1: (Year: Word; Month: Word; DayOfWeek: Word; Day: Word; Hour: Word; Minute: Word; Second: Word; Millisecond: Word);
  end;
  LPSYSTEM_INFO = ^SYSTEM_INFO;
  SYSTEM_INFO = record
    case Integer of
      0: (
        dwOemId: DWORD;
        dwPageSize: DWORD;
        lpMinimumApplicationAddress: Pointer;
        lpMaximumApplicationAddress: Pointer;
        dwActiveProcessorMask: DWORD_PTR;
        dwNumberOfProcessors: DWORD;
        dwProcessorType: DWORD;
        dwAllocationGranularity: DWORD;
        wProcessorLevel: Word;
        wProcessorRevision: Word;
      );
      1: (
        wProcessorArchitecture: Word;
        wReserved: Word;
      );
  end;
  PTIME_ZONE_INFORMATION = ^TIME_ZONE_INFORMATION;
  LPTIME_ZONE_INFORMATION = ^TIME_ZONE_INFORMATION;
  TIME_ZONE_INFORMATION = record
    Bias: LONG;
    StandardName: array[0..31] of WideChar;
    StandardDate: SYSTEMTIME;
    StandardBias: LONG;
    DaylightName: array[0..31] of WideChar;
    DaylightDate: SYSTEMTIME;
    DaylightBias: LONG;
  end;
  LPOFSTRUCT = ^OFSTRUCT;
  HFILE = LongInt;
  OFSTRUCT = record
    cBytes: Byte;
    fFixedDisk: Byte;
    nErrCode: Word;
    Reserved1: Word;
    Reserved2: Word;
    szPathName: array[0..127] of AnsiChar;
  end;
  LPCCH = PAnsiChar;
  LPOVERLAPPED_COMPLETION_ROUTINE = procedure(p1: DWORD; p2: DWORD; p3: LPOVERLAPPED); stdcall;
  SECURITY_IMPERSONATION_LEVEL = LongInt;
  TOKEN_INFORMATION_CLASS = LongInt;
  PTOKEN_PRIVILEGES = ^TOKEN_PRIVILEGES;
  TOKEN_PRIVILEGES = record
    PrivilegeCount: DWORD;
    Privileges: array[0..0] of LUID_AND_ATTRIBUTES;
  end;
  PTOKEN_GROUPS = ^TOKEN_GROUPS;
  PSID_IDENTIFIER_AUTHORITY = ^SID_IDENTIFIER_AUTHORITY;
  SID_IDENTIFIER_AUTHORITY = record
    Value: array[0..5] of Byte;
  end;
  PACL = ^ACL;
  ACL = record
    AclRevision: Byte;
    Sbz1: Byte;
    AclSize: Word;
    AceCount: Word;
    Sbz2: Word;
  end;
  ACL_INFORMATION_CLASS = LongInt;
  PSECURITY_DESCRIPTOR_CONTROL = PWord;
  PPSECURITY_DESCRIPTOR = ^PSECURITY_DESCRIPTOR;
  PLARGE_INTEGER = ^LARGE_INTEGER;
  WNDENUMPROC = FARPROC;
  PSECURITY_INFORMATION = PDWORD;
  WINDOWPLACEMENT = record
    length: UINT;
    flags: UINT;
    showCmd: UINT;
    ptMinPosition: TPoint;
    ptMaxPosition: TPoint;
    rcNormalPosition: TRect;
  end;
  PWINDOWPLACEMENT = ^WINDOWPLACEMENT;
  HDWP = HANDLE;
  TIMERPROC = procedure(p1: HWND; p2: UINT; p3: UINT_PTR; p4: DWORD); stdcall;
  LPPAINTSTRUCT = ^PAINTSTRUCT;
  PAINTSTRUCT = record
    hdc: HDC;
    fErase: BOOL;
    rcPaint: TRect;
    fRestore: BOOL;
    fIncUpdate: BOOL;
    rgbReserved: array[0..31] of Byte;
  end;
  PPAINTSTRUCT = ^PAINTSTRUCT;
  COLORREF = DWORD;
  PICONINFO = ^ICONINFO;
  ICONINFO = record
    fIcon: BOOL;
    xHotspot: DWORD;
    yHotspot: DWORD;
    hbmMask: HBITMAP;
    hbmColor: HBITMAP;
  end;
  LPCSCROLLINFO = ^SCROLLINFO;
  SCROLLINFO = record
    cbSize: UINT;
    fMask: UINT;
    nMin: LongInt;
    nMax: LongInt;
    nPage: UINT;
    nPos: LongInt;
    nTrackPos: LongInt;
  end;
  LPSCROLLINFO = ^SCROLLINFO;
  LPTPMPARAMS = ^TPMPARAMS;
  PWINDOWINFO = ^WINDOWINFO;
  WINDOWINFO = record
    cbSize: DWORD;
    rcWindow: TRect;
    rcClient: TRect;
    dwStyle: DWORD;
    dwExStyle: DWORD;
    dwWindowStatus: DWORD;
    cxWindowBorders: UINT;
    cyWindowBorders: UINT;
    atomWindowType: ATOM;
    wCreatorVersion: Word;
  end;
  HRAWINPUT = HANDLE;
  PRAWINPUT = ^RAWINPUT;
  PCRAWINPUTDEVICE = ^RAWINPUTDEVICE;
  PRAWINPUTDEVICE = ^RAWINPUTDEVICE;
  PRAWINPUTDEVICELIST = ^RAWINPUTDEVICELIST;
  PPRAWINPUT = ^PRAWINPUT;
  HPALETTE = HANDLE;
  PALETTEENTRY = record
    peRed: Byte;
    peGreen: Byte;
    peBlue: Byte;
    peFlags: Byte;
  end;
  BITMAP = record
    bmType: LONG;
    bmWidth: LONG;
    bmHeight: LONG;
    bmWidthBytes: LONG;
    bmPlanes: Word;
    bmBitsPixel: Word;
    bmBits: Pointer;
  end;
  LOGBRUSH = record
    lbStyle: UINT;
    lbColor: COLORREF;
    lbHatch: ULONG_PTR;
  end;
  BITMAPINFOHEADER = record
    biSize: DWORD;
    biWidth: LONG;
    biHeight: LONG;
    biPlanes: Word;
    biBitCount: Word;
    biCompression: DWORD;
    biSizeImage: DWORD;
    biXPelsPerMeter: LONG;
    biYPelsPerMeter: LONG;
    biClrUsed: DWORD;
    biClrImportant: DWORD;
  end;
  RGBQUAD = record
    rgbBlue: Byte;
    rgbGreen: Byte;
    rgbRed: Byte;
    rgbReserved: Byte;
  end;
  BITMAPINFO = record
    bmiHeader: BITMAPINFOHEADER;
    bmiColors: array[0..0] of RGBQUAD;
  end;
  LOGPALETTE = record
    palVersion: Word;
    palNumEntries: Word;
    palPalEntry: array[0..0] of PALETTEENTRY;
  end;
  HPEN = HANDLE;
  LOGPEN = record
    lopnStyle: UINT;
    lopnWidth: TPoint;
    lopnColor: COLORREF;
  end;
  HGDIOBJ = HANDLE;
  GOBJENUMPROC = FARPROC;
  XFORM = record
    eM11: FLOAT;
    eM12: FLOAT;
    eM21: FLOAT;
    eM22: FLOAT;
    eDx: FLOAT;
    eDy: FLOAT;
  end;
  RGNDATAHEADER = record
    dwSize: DWORD;
    iType: DWORD;
    nCount: DWORD;
    nRgnSize: DWORD;
    rcBound: TRect;
  end;
  RGNDATA = record
    rdh: RGNDATAHEADER;
    Buffer: array[0..0] of AnsiChar;
  end;
  PXFORM = ^XFORM;
  LPBITMAPINFO = ^BITMAPINFO;
  LPPALETTEENTRY = ^PALETTEENTRY;
  LPRASTERIZER_STATUS = ^RASTERIZER_STATUS;
  RASTERIZER_STATUS = record
    nSize: SmallInt;
    wFlags: SmallInt;
    nLanguageID: SmallInt;
  end;
  LPRGNDATA = ^RGNDATA;
  LPFONTSIGNATURE = ^FONTSIGNATURE;
  LPCHARSETINFO = ^CHARSETINFO;
  FONTSIGNATURE = record
    fsUsb: array[0..3] of DWORD;
    fsCsb: array[0..1] of DWORD;
  end;
  CHARSETINFO = record
    ciCharset: UINT;
    ciACP: UINT;
    fs: FONTSIGNATURE;
  end;
  LINEDDAPROC = procedure(p1: LongInt; p2: LongInt; p3: LPARAM); stdcall;
  PBITMAPINFO = ^BITMAPINFO;
  LPHANDLETABLE = ^HANDLETABLE;
  LPMETARECORD = ^METARECORD;
  HANDLETABLE = record
    objectHandle: array[0..0] of HGDIOBJ;
  end;
  METARECORD = record
    rdSize: DWORD;
    rdFunction: Word;
    rdParm: array[0..0] of Word;
  end;
  MFENUMPROC = FARPROC;
  ENHMFENUMPROC = FARPROC;
  LPENHMETAHEADER = ^ENHMETAHEADER;
  ENHMETARECORD = record
    iType: DWORD;
    nSize: DWORD;
    dParm: array[0..0] of DWORD;
  end;
  METAFILEPICT = record
    mm: LONG;
    xExt: LONG;
    yExt: LONG;
    hMF: HMETAFILE;
  end;
  LPXFORM = ^XFORM;
  COLORADJUSTMENT = record
    caSize: Word;
    caFlags: Word;
    caIlluminantIndex: Word;
    caRedGamma: Word;
    caGreenGamma: Word;
    caBlueGamma: Word;
    caReferenceBlack: Word;
    caReferenceWhite: Word;
    caContrast: SHORT;
    caBrightness: SHORT;
    caColorfulness: SHORT;
    caRedGreenTint: SHORT;
  end;
  LPCOLORADJUSTMENT = ^COLORADJUSTMENT;
  ABORTPROC = FARPROC;
  LPCPINFO = ^CPINFO;
  CPINFO = record
    MaxCharSize: UINT;
    DefaultChar: array[0..1] of Byte;
    LeadByte: array[0..11] of Byte;
  end;
  LANGID = Word;
  PCONSOLE_SCREEN_BUFFER_INFO = ^CONSOLE_SCREEN_BUFFER_INFO;
  CONSOLE_SCREEN_BUFFER_INFO = record
    dwSize: COORD;
    dwCursorPosition: COORD;
    wAttributes: Word;
    srWindow: SMALL_RECT;
    dwMaximumWindowSize: COORD;
  end;
  PCONSOLE_CURSOR_INFO = ^CONSOLE_CURSOR_INFO;
  CONSOLE_CURSOR_INFO = record
    dwSize: DWORD;
    bVisible: BOOL;
  end;
  PHANDLER_ROUTINE = function(p1: DWORD): BOOL; stdcall;
  SECURITY_ATTRIBUTES = record
    nLength: DWORD;
    lpSecurityDescriptor: Pointer;
    bInheritHandle: BOOL;
  end;
  LPSERVICE_STATUS = ^SERVICE_STATUS;
  SERVICE_STATUS = record
    dwServiceType: DWORD;
    dwCurrentState: DWORD;
    dwControlsAccepted: DWORD;
    dwWin32ExitCode: DWORD;
    dwServiceSpecificExitCode: DWORD;
    dwCheckPoint: DWORD;
    dwWaitHint: DWORD;
  end;
  SC_LOCK = Pointer;
  PPIXELFORMATDESCRIPTOR = ^PIXELFORMATDESCRIPTOR;
  PIXELFORMATDESCRIPTOR = record
    nSize: Word;
    nVersion: Word;
    dwFlags: DWORD;
    iPixelType: Byte;
    cColorBits: Byte;
    cRedBits: Byte;
    cRedShift: Byte;
    cGreenBits: Byte;
    cGreenShift: Byte;
    cBlueBits: Byte;
    cBlueShift: Byte;
    cAlphaBits: Byte;
    cAlphaShift: Byte;
    cAccumBits: Byte;
    cAccumRedBits: Byte;
    cAccumGreenBits: Byte;
    cAccumBlueBits: Byte;
    cAccumAlphaBits: Byte;
    cDepthBits: Byte;
    cStencilBits: Byte;
    cAuxBuffers: Byte;
    iLayerType: Byte;
    bReserved: Byte;
    dwLayerMask: DWORD;
    dwVisibleMask: DWORD;
    dwDamageMask: DWORD;
  end;
  LPPIXELFORMATDESCRIPTOR = ^PIXELFORMATDESCRIPTOR;
  PCONVCONTEXT = ^CONVCONTEXT;
  SECURITY_CONTEXT_TRACKING_MODE = Boolean;
  SECURITY_QUALITY_OF_SERVICE = record
    Length: DWORD;
    ImpersonationLevel: SECURITY_IMPERSONATION_LEVEL;
    ContextTrackingMode: SECURITY_CONTEXT_TRACKING_MODE;
    EffectiveOnly: Boolean;
  end;
  CONVCONTEXT = record
    cb: UINT;
    wFlags: UINT;
    wCountryID: UINT;
    iCodePage: LongInt;
    dwLangID: DWORD;
    dwSecurity: DWORD;
    qos: SECURITY_QUALITY_OF_SERVICE;
  end;
  HCONVLIST = HANDLE;
  PCONVINFO = ^CONVINFO;
  PLPBYTE = ^LPBYTE;
  LPBROWSEINFOA = ^BROWSEINFOA;
  LPITEMIDLIST = ^ITEMIDLIST;
  LPSHFILEOPSTRUCTA = ^SHFILEOPSTRUCTA;
  FILEOP_FLAGS = Word;
  PCSTR = PAnsiChar;
  SHFILEOPSTRUCTA = record
    hwnd: HWND;
    wFunc: UINT;
    pFrom: LPCSTR;
    pTo: LPCSTR;
    fFlags: FILEOP_FLAGS;
    fAnyOperationsAborted: BOOL;
    hNameMappings: Pointer;
    lpszProgressTitle: PCSTR;
  end;
  SHFILEINFOA = record
    hIcon: HICON;
    iIcon: LongInt;
    dwAttributes: DWORD;
    szDisplayName: array[0..259] of AnsiChar;
    szTypeName: array[0..79] of AnsiChar;
  end;
  LPCITEMIDLIST = ^ITEMIDLIST;
  PFLASHWINFO = Pointer;
  TIMEFMT_ENUMPROCEX = function(p1: LPWSTR; p2: LPARAM): BOOL; stdcall;
  HGLRC = HANDLE;
  LPGLYPHMETRICSFLOAT = ^GLYPHMETRICSFLOAT;
  LPLAYERPLANEDESCRIPTOR = ^LAYERPLANEDESCRIPTOR;
  LAYERPLANEDESCRIPTOR = record
    nSize: Word;
    nVersion: Word;
    dwFlags: DWORD;
    iPixelType: Byte;
    cColorBits: Byte;
    cRedBits: Byte;
    cRedShift: Byte;
    cGreenBits: Byte;
    cGreenShift: Byte;
    cBlueBits: Byte;
    cBlueShift: Byte;
    cAlphaBits: Byte;
    cAlphaShift: Byte;
    cAccumBits: Byte;
    cAccumRedBits: Byte;
    cAccumGreenBits: Byte;
    cAccumBlueBits: Byte;
    cAccumAlphaBits: Byte;
    cDepthBits: Byte;
    cStencilBits: Byte;
    cAuxBuffers: Byte;
    iLayerPlane: Byte;
    bReserved: Byte;
    crTransparent: COLORREF;
  end;
  PCOMBOBOXINFO = ^COMBOBOXINFO;
  LPMENUINFO = ^MENUINFO;
  LPCMENUINFO = ^MENUINFO;
  PMENUBARINFO = ^MENUBARINFO;
  PCONSOLE_SCREEN_BUFFER_INFOEX = ^CONSOLE_SCREEN_BUFFER_INFOEX;
  PCONSOLE_FONT_INFO = ^CONSOLE_FONT_INFO;
  PCONSOLE_FONT_INFOEX = ^CONSOLE_FONT_INFOEX;
  PCONSOLE_HISTORY_INFO = ^CONSOLE_HISTORY_INFO;
  PCONSOLE_SELECTION_INFO = ^CONSOLE_SELECTION_INFO;
  PCOORD = ^COORD;
  PULONGLONG = PQWord;
  PSECURITY_QUALITY_OF_SERVICE = ^SECURITY_QUALITY_OF_SERVICE;
  CURSORINFO = record
    cbSize: DWORD;
    flags: DWORD;
    hCursor: HCURSOR;
    ptScreenPos: TPoint;
  end;
  SYSTEM_POWER_STATUS = record
    ACLineStatus: Byte;
    BatteryFlag: Byte;
    BatteryLifePercent: Byte;
    SystemStatusFlag: Byte;
    BatteryLifeTime: DWORD;
    BatteryFullLifeTime: DWORD;
  end;
  PTIMERAPCROUTINE = FARPROC;
  LPTRACKMOUSEEVENT = ^tagTRACKMOUSEEVENT;
  PHMODULE = ^HMODULE;
  PLASTINPUTINFO = ^LASTINPUTINFO;
  LASTINPUTINFO = record
    cbSize: UINT;
    dwTime: DWORD;
  end;
  PSRWLOCK = ^RTL_SRWLOCK;
  PCONDITION_VARIABLE = ^RTL_CONDITION_VARIABLE;
  PCRITICAL_SECTION = PRTL_CRITICAL_SECTION;
  PRTL_RUN_ONCE = ^RTL_RUN_ONCE;
  PINIT_ONCE = PRTL_RUN_ONCE;
  PINIT_ONCE_FN = FARPROC;
  PCWSTR = PWideChar;
  DLL_DIRECTORY_COOKIE = Pointer;
  JOBOBJECTINFOCLASS = LongInt;
  LPNLSVERSIONINFO = ^NLSVERSIONINFO;
  LOCALE_ENUMPROCEX = FARPROC;
  PZZWSTR = PWideChar;
  PCZZWSTR = PWideChar;
  NLS_FUNCTION = DWORD;
  LPCREATEFILE2_EXTENDED_PARAMETERS = ^CREATEFILE2_EXTENDED_PARAMETERS;
  PCOPYFILE2_EXTENDED_PARAMETERS = ^COPYFILE2_EXTENDED_PARAMETERS;
  WAITORTIMERCALLBACKFUNC = FARPROC;
  WAITORTIMERCALLBACK = WAITORTIMERCALLBACKFUNC;
  PTP_WORK_CALLBACK = FARPROC;
  PTP_CALLBACK_ENVIRON = ^TP_CALLBACK_ENVIRON_V3;
  PTP_WORK = Pointer;
  PTP_TIMER_CALLBACK = FARPROC;
  PTP_TIMER = Pointer;
  PTP_SIMPLE_CALLBACK = FARPROC;
  STREAM_INFO_LEVELS = LongInt;
  PWSTR = PWideChar;
  PFLS_CALLBACK_FUNCTION = FARPROC;
  LPCTSTR = LPCSTR;
  FILE_INFO_BY_HANDLE_CLASS = LongInt;
  LPFILE_ID_DESCRIPTOR = ^FILE_ID_DESCRIPTOR;
  PSYSTEM_LOGICAL_PROCESSOR_INFORMATION = ^SYSTEM_LOGICAL_PROCESSOR_INFORMATION;
  LOGICAL_PROCESSOR_RELATIONSHIP = LongInt;
  PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX = ^SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX;
  PIO_COUNTERS = ^IO_COUNTERS;
  PPWSTR = ^PWSTR;
  LPOSVERSIONINFOEXA = ^OSVERSIONINFOEXA;
  LPOSVERSIONINFOEXW = ^OSVERSIONINFOEXW;
  PDYNAMIC_TIME_ZONE_INFORMATION = ^DYNAMIC_TIME_ZONE_INFORMATION;
  LPMEMORYSTATUSEX = ^MEMORYSTATUSEX;
  MEMORYSTATUSEX = record
    dwLength: DWORD;
    dwMemoryLoad: DWORD;
    ullTotalPhys: QWord;
    ullAvailPhys: QWord;
    ullTotalPageFile: QWord;
    ullAvailPageFile: QWord;
    ullTotalVirtual: QWord;
    ullAvailVirtual: QWord;
    ullAvailExtendedVirtual: QWord;
  end;
  HEAP_INFORMATION_CLASS = LongInt;
  LPPROC_THREAD_ATTRIBUTE_LIST = Pointer;
  PULONG64 = PQWord;
  PGROUP_AFFINITY = ^GROUP_AFFINITY;
  LPOVERLAPPED_ENTRY = ^OVERLAPPED_ENTRY;
  PREASON_CONTEXT = ^REASON_CONTEXT;
  POWER_REQUEST_TYPE = LongInt;
  EXECUTION_STATE = DWORD;
  PVECTORED_EXCEPTION_HANDLER = FARPROC;
  PCACTCTXA = ^ACTCTXA;
  PCACTCTXW = ^ACTCTXW;
  WELL_KNOWN_SID_TYPE = LongInt;
  TOKEN_TYPE = LongInt;
  PSID_AND_ATTRIBUTES = ^SID_AND_ATTRIBUTES;
  PLUID_AND_ATTRIBUTES = ^LUID_AND_ATTRIBUTES;
  SC_ENUM_TYPE = LongInt;
  SC_STATUS_TYPE = LongInt;
  PSERVICE_NOTIFYA = ^SERVICE_NOTIFYA;
  PSERVICE_NOTIFYW = ^SERVICE_NOTIFYW;
  LPHANDLER_FUNCTION_EX = FARPROC;
  HCRYPTPROV = ULONG_PTR;
  PHCRYPTPROV = ^HCRYPTPROV;
  ALG_ID = LongWord;
  HCRYPTKEY = ULONG_PTR;
  HCRYPTHASH = ULONG_PTR;
  PHCRYPTHASH = ^HCRYPTHASH;
  PCHANGEFILTERSTRUCT = ^CHANGEFILTERSTRUCT;
  PDISPLAYCONFIG_DEVICE_INFO_HEADER = ^DISPLAYCONFIG_DEVICE_INFO_HEADER;
  PDISPLAY_DEVICEA = ^DISPLAY_DEVICEA;
  PDISPLAY_DEVICEW = ^DISPLAY_DEVICEW;
  LPCRECT = PRect;
  MONITORENUMPROC = FARPROC;
  DPI_AWARENESS_CONTEXT = HANDLE;
  PALTTABINFO = ^ALTTABINFO;
  PGUITHREADINFO = ^GUITHREADINFO;
  GUITHREADINFO = record
    cbSize: DWORD;
    flags: DWORD;
    hwndActive: HWND;
    hwndFocus: HWND;
    hwndCapture: HWND;
    hwndMenuOwner: HWND;
    hwndMoveSize: HWND;
    hwndCaret: HWND;
    rcCaret: TRect;
  end;
  HGESTUREINFO = HANDLE;
  PGESTUREINFO = ^GESTUREINFO;
  PGESTURECONFIG = ^GESTURECONFIG;
  PCOLORREF = ^COLORREF;
  PBLENDFUNCTION = ^BLENDFUNCTION;
  PUPDATELAYEREDWINDOWINFO = ^UPDATELAYEREDWINDOWINFO;
  HMONITOR = HANDLE;
  LPMONITORINFO = ^MONITORINFO;
  MONITORINFO = record
    cbSize: DWORD;
    rcMonitor: TRect;
    rcWork: TRect;
    dwFlags: DWORD;
  end;
  LPMOUSEMOVEPOINT = ^MOUSEMOVEPOINT;
  PPOINTER_INFO = ^POINTER_INFO;
  PPOINTER_PEN_INFO = ^POINTER_PEN_INFO;
  PPOINTER_TOUCH_INFO = ^POINTER_TOUCH_INFO;
  POINTER_INPUT_TYPE = DWORD;
  PPOINTER_INPUT_TYPE = ^POINTER_INPUT_TYPE;
  PSCROLLBARINFO = ^SCROLLBARINFO;
  PTITLEBARINFO = ^TITLEBARINFO;
  HTOUCHINPUT = HANDLE;
  PTOUCHINPUT = ^TOUCHINPUT;
  WINEVENTPROC = FARPROC;
  HWINEVENTHOOK = HANDLE;
  PHICON = ^HICON;
  PDISPLAYCONFIG_PATH_INFO = ^DISPLAYCONFIG_PATH_INFO;
  PDISPLAYCONFIG_MODE_INFO = ^DISPLAYCONFIG_MODE_INFO;
  DISPLAYCONFIG_TOPOLOGY_ID = LongInt;
  PDISPLAYCONFIG_TOPOLOGY_ID = ^DISPLAYCONFIG_TOPOLOGY_ID;
  HDEVNOTIFY = Pointer;
  LPCGUID = PGUID;
  HPOWERNOTIFY = HANDLE;
  BLENDFUNCTION = record
    BlendOp: Byte;
    BlendFlags: Byte;
    SourceConstantAlpha: Byte;
    AlphaFormat: Byte;
  end;
  PTRIVERTEX = ^TRIVERTEX;
  PENUMLOGFONTEXDVA = ^ENUMLOGFONTEXDVA;
  PENUMLOGFONTEXDVW = ^ENUMLOGFONTEXDVW;
  LPGLYPHSET = ^GLYPHSET;
  PLPITEMIDLIST = ^LPITEMIDLIST;
  KNOWNFOLDERID = TGUID;
  PKNOWNFOLDERID = ^KNOWNFOLDERID;
  PSECURITY_ATTRIBUTES = ^SECURITY_ATTRIBUTES;
  LPSHQUERYRBINFO = ^SHQUERYRBINFO;
  SHSTOCKICONID = LongInt;
  PSHSTOCKICONINFO = ^SHSTOCKICONINFO;
  PLPCITEMIDLIST = ^LPCITEMIDLIST;
  PIBindCtx = ^IBindCtx;
  SFGAOF = ULONG;
  PSFGAOF = ^SFGAOF;
  POPENASINFO = ^OPENASINFO;
  PNOTIFYICONIDENTIFIER = ^NOTIFYICONIDENTIFIER;
  PSHChangeNotifyEntry = ^SHChangeNotifyEntry;
  PtagINITCOMMONCONTROLSEX = ^tagINITCOMMONCONTROLSEX;
  SUBCLASSPROC = FARPROC;
  TASKDIALOG_COMMON_BUTTON_FLAGS = LongInt;
  PTASKDIALOGCONFIG = ^TASKDIALOGCONFIG;
  PIMAGELISTDRAWPARAMS = ^IMAGELISTDRAWPARAMS;
  HIMAGELIST = Pointer;
  LPSTREAM = ^IStream;
  GENERIC_MAPPING = record
    GenericRead: ACCESS_MASK;
    GenericWrite: ACCESS_MASK;
    GenericExecute: ACCESS_MASK;
    GenericAll: ACCESS_MASK;
  end;
  ACCEL = record
    fVirt: Byte;
    key: Word;
    cmd: Word;
  end;
  DRAWTEXTPARAMS = record
    cbSize: UINT;
    iTabLength: LongInt;
    iLeftMargin: LongInt;
    iRightMargin: LongInt;
    uiLengthDrawn: UINT;
  end;
  HELPINFO = record
    cbSize: UINT;
    iContextType: LongInt;
    iCtrlId: LongInt;
    hItemHandle: HANDLE;
    dwContextId: DWORD_PTR;
    MousePos: TPoint;
  end;
  ABC = record
    abcA: LongInt;
    abcB: UINT;
    abcC: LongInt;
  end;
  ABCFLOAT = record
    abcfA: FLOAT;
    abcfB: FLOAT;
    abcfC: FLOAT;
  end;
  PANOSE = record
    bFamilyType: Byte;
    bSerifStyle: Byte;
    bWeight: Byte;
    bProportion: Byte;
    bContrast: Byte;
    bStrokeVariation: Byte;
    bArmStyle: Byte;
    bLetterform: Byte;
    bMidline: Byte;
    bXHeight: Byte;
  end;
  OUTLINETEXTMETRICA = record
    otmSize: UINT;
    otmTextMetrics: TEXTMETRICA;
    otmFiller: Byte;
    otmPanoseNumber: PANOSE;
    otmfsSelection: UINT;
    otmfsType: UINT;
    otmsCharSlopeRise: LongInt;
    otmsCharSlopeRun: LongInt;
    otmItalicAngle: LongInt;
    otmEMSquare: UINT;
    otmAscent: LongInt;
    otmDescent: LongInt;
    otmLineGap: UINT;
    otmsCapEmHeight: UINT;
    otmsXHeight: UINT;
    otmrcFontBox: TRect;
    otmMacAscent: LongInt;
    otmMacDescent: LongInt;
    otmMacLineGap: UINT;
    otmusMinimumPPEM: UINT;
    otmptSubscriptSize: TPoint;
    otmptSubscriptOffset: TPoint;
    otmptSuperscriptSize: TPoint;
    otmptSuperscriptOffset: TPoint;
    otmsStrikeoutSize: UINT;
    otmsStrikeoutPosition: LongInt;
    otmsUnderscoreSize: LongInt;
    otmsUnderscorePosition: LongInt;
    otmpFamilyName: PAnsiChar;
    otmpFaceName: PAnsiChar;
    otmpStyleName: PAnsiChar;
    otmpFullName: PAnsiChar;
  end;
  POLYTEXTA = record
    x: LongInt;
    y: LongInt;
    n: UINT;
    lpstr: LPCSTR;
    uiFlags: UINT;
    rcl: TRect;
    pdx: PLongInt;
  end;
  KERNINGPAIR = record
    wFirst: Word;
    wSecond: Word;
    iKernAmount: LongInt;
  end;
  VALENTA = record
    ve_valuename: LPSTR;
    ve_valuelen: DWORD;
    ve_valueptr: DWORD_PTR;
    ve_type: DWORD;
  end;
  NUMBERFMTA = record
    NumDigits: UINT;
    LeadingZero: UINT;
    Grouping: UINT;
    lpDecimalSep: LPSTR;
    lpThousandSep: LPSTR;
    NegativeOrder: UINT;
  end;
  CURRENCYFMTA = record
    NumDigits: UINT;
    LeadingZero: UINT;
    Grouping: UINT;
    lpDecimalSep: LPSTR;
    lpThousandSep: LPSTR;
    NegativeOrder: UINT;
    PositiveOrder: UINT;
    lpCurrencySymbol: LPSTR;
  end;
  CONSOLE_READCONSOLE_CONTROL = record
    nLength: ULONG;
    nInitialChars: ULONG;
    dwCtrlWakeupMask: ULONG;
    dwControlKeyState: ULONG;
  end;
  NETCONNECTINFOSTRUCT = record
    cbStructure: DWORD;
    dwFlags: DWORD;
    dwSpeed: DWORD;
    dwDelay: DWORD;
    dwOptDataSize: DWORD;
  end;
  ENUM_SERVICE_STATUSA = record
    lpServiceName: LPSTR;
    lpDisplayName: LPSTR;
    ServiceStatus: SERVICE_STATUS;
  end;
  QUERY_SERVICE_CONFIGA = record
    dwServiceType: DWORD;
    dwStartType: DWORD;
    dwErrorControl: DWORD;
    lpBinaryPathName: LPSTR;
    lpLoadOrderGroup: LPSTR;
    dwTagId: DWORD;
    lpDependencies: LPSTR;
    lpServiceStartName: LPSTR;
    lpDisplayName: LPSTR;
  end;
  QUERY_SERVICE_LOCK_STATUSA = record
    fIsLocked: DWORD;
    lpLockOwner: LPSTR;
    dwLockDuration: DWORD;
  end;
  LPSERVICE_MAIN_FUNCTIONA = procedure(p1: DWORD; p2: PLPSTR); stdcall;
  SERVICE_TABLE_ENTRYA = record
    lpServiceName: LPSTR;
    lpServiceProc: LPSERVICE_MAIN_FUNCTIONA;
  end;
  NOTIFYICONDATAA = record
    cbSize: DWORD;
    Wnd: HWND;
    uID: UINT;
    uFlags: UINT;
    uCallbackMessage: UINT;
    hIcon: HICON;
    szTip: array[0..127] of AnsiChar;
    dwState: DWORD;
    dwStateMask: DWORD;
    szInfo: array[0..255] of AnsiChar;
    case Integer of
      0: (
        uTimeout: UINT;
        szInfoTitle: array[0..63] of AnsiChar;
        dwInfoFlags: DWORD;
        guidItem: TGUID;
        hBalloonIcon: HICON;
      );
      1: (
        uVersion: UINT;
      );
  end;
  MENUITEMINFOW = record
    cbSize: UINT;
    fMask: UINT;
    fType: UINT;
    fState: UINT;
    wID: UINT;
    hSubMenu: HMENU;
    hbmpChecked: HBITMAP;
    hbmpUnchecked: HBITMAP;
    dwItemData: ULONG_PTR;
    dwTypeData: LPWSTR;
    cch: UINT;
    hbmpItem: HBITMAP;
  end;
  MSGBOXPARAMSW = record
    cbSize: UINT;
    hwndOwner: HWND;
    hInstance: HINST;
    lpszText: LPCWSTR;
    lpszCaption: LPCWSTR;
    dwStyle: DWORD;
    lpszIcon: LPCWSTR;
    dwContextHelpId: DWORD_PTR;
    lpfnMsgBoxCallback: MSGBOXCALLBACK;
    dwLanguageId: DWORD;
  end;
  TEXTMETRICW = record
    tmHeight: LONG;
    tmAscent: LONG;
    tmDescent: LONG;
    tmInternalLeading: LONG;
    tmExternalLeading: LONG;
    tmAveCharWidth: LONG;
    tmMaxCharWidth: LONG;
    tmWeight: LONG;
    tmOverhang: LONG;
    tmDigitizedAspectX: LONG;
    tmDigitizedAspectY: LONG;
    tmFirstChar: WideChar;
    tmLastChar: WideChar;
    tmDefaultChar: WideChar;
    tmBreakChar: WideChar;
    tmItalic: Byte;
    tmUnderlined: Byte;
    tmStruckOut: Byte;
    tmPitchAndFamily: Byte;
    tmCharSet: Byte;
  end;
  OUTLINETEXTMETRICW = record
    otmSize: UINT;
    otmTextMetrics: TEXTMETRICW;
    otmFiller: Byte;
    otmPanoseNumber: PANOSE;
    otmfsSelection: UINT;
    otmfsType: UINT;
    otmsCharSlopeRise: LongInt;
    otmsCharSlopeRun: LongInt;
    otmItalicAngle: LongInt;
    otmEMSquare: UINT;
    otmAscent: LongInt;
    otmDescent: LongInt;
    otmLineGap: UINT;
    otmsCapEmHeight: UINT;
    otmsXHeight: UINT;
    otmrcFontBox: TRect;
    otmMacAscent: LongInt;
    otmMacDescent: LongInt;
    otmMacLineGap: UINT;
    otmusMinimumPPEM: UINT;
    otmptSubscriptSize: TPoint;
    otmptSubscriptOffset: TPoint;
    otmptSuperscriptSize: TPoint;
    otmptSuperscriptOffset: TPoint;
    otmsStrikeoutSize: UINT;
    otmsStrikeoutPosition: LongInt;
    otmsUnderscoreSize: LongInt;
    otmsUnderscorePosition: LongInt;
    otmpFamilyName: PAnsiChar;
    otmpFaceName: PAnsiChar;
    otmpStyleName: PAnsiChar;
    otmpFullName: PAnsiChar;
  end;
  DOCINFOW = record
    cbSize: LongInt;
    lpszDocName: LPCWSTR;
    lpszOutput: LPCWSTR;
    lpszDatatype: LPCWSTR;
    fwType: DWORD;
  end;
  POLYTEXTW = record
    x: LongInt;
    y: LongInt;
    n: UINT;
    lpstr: LPCWSTR;
    uiFlags: UINT;
    rcl: TRect;
    pdx: PLongInt;
  end;
  LOGCOLORSPACEW = record
    lcsSignature: DWORD;
    lcsVersion: DWORD;
    lcsSize: DWORD;
    lcsCSType: LCSCSTYPE;
    lcsIntent: LCSGAMUTMATCH;
    lcsEndpoints: CIEXYZTRIPLE;
    lcsGammaRed: DWORD;
    lcsGammaGreen: DWORD;
    lcsGammaBlue: DWORD;
    lcsFilename: array[0..259] of WideChar;
  end;
  VALENTW = record
    ve_valuename: LPWSTR;
    ve_valuelen: DWORD;
    ve_valueptr: DWORD_PTR;
    ve_type: DWORD;
  end;
  NUMBERFMTW = record
    NumDigits: UINT;
    LeadingZero: UINT;
    Grouping: UINT;
    lpDecimalSep: LPWSTR;
    lpThousandSep: LPWSTR;
    NegativeOrder: UINT;
  end;
  CURRENCYFMTW = record
    NumDigits: UINT;
    LeadingZero: UINT;
    Grouping: UINT;
    lpDecimalSep: LPWSTR;
    lpThousandSep: LPWSTR;
    NegativeOrder: UINT;
    PositiveOrder: UINT;
    lpCurrencySymbol: LPWSTR;
  end;
  NETRESOURCEW = record
    dwScope: DWORD;
    dwType: DWORD;
    dwDisplayType: DWORD;
    dwUsage: DWORD;
    lpLocalName: LPWSTR;
    lpRemoteName: LPWSTR;
    lpComment: LPWSTR;
    lpProvider: LPWSTR;
  end;
  CONNECTDLGSTRUCTW = record
    cbStructure: DWORD;
    hwndOwner: HWND;
    lpConnRes: LPNETRESOURCEW;
    dwFlags: DWORD;
    dwDevNum: DWORD;
  end;
  DISCDLGSTRUCTW = record
    cbStructure: DWORD;
    hwndOwner: HWND;
    lpLocalName: LPWSTR;
    lpRemoteName: LPWSTR;
    dwFlags: DWORD;
  end;
  ENUM_SERVICE_STATUSW = record
    lpServiceName: LPWSTR;
    lpDisplayName: LPWSTR;
    ServiceStatus: SERVICE_STATUS;
  end;
  QUERY_SERVICE_CONFIGW = record
    dwServiceType: DWORD;
    dwStartType: DWORD;
    dwErrorControl: DWORD;
    lpBinaryPathName: LPWSTR;
    lpLoadOrderGroup: LPWSTR;
    dwTagId: DWORD;
    lpDependencies: LPWSTR;
    lpServiceStartName: LPWSTR;
    lpDisplayName: LPWSTR;
  end;
  QUERY_SERVICE_LOCK_STATUSW = record
    fIsLocked: DWORD;
    lpLockOwner: LPWSTR;
    dwLockDuration: DWORD;
  end;
  LPSERVICE_MAIN_FUNCTIONW = procedure(p1: DWORD; p2: PLPWSTR); stdcall;
  SERVICE_TABLE_ENTRYW = record
    lpServiceName: LPWSTR;
    lpServiceProc: LPSERVICE_MAIN_FUNCTIONW;
  end;
  NOTIFYICONDATAW = record
    cbSize: DWORD;
    Wnd: HWND;
    uID: UINT;
    uFlags: UINT;
    uCallbackMessage: UINT;
    hIcon: HICON;
    szTip: array[0..127] of WideChar;
    dwState: DWORD;
    dwStateMask: DWORD;
    szInfo: array[0..255] of WideChar;
    case Integer of
      0: (
        uTimeout: UINT;
        szInfoTitle: array[0..63] of WideChar;
        dwInfoFlags: DWORD;
        guidItem: TGUID;
        hBalloonIcon: HICON;
      );
      1: (
        uVersion: UINT;
      );
  end;
  COMSTAT = record
    flag0: LongWord;
    cbInQue: DWORD;
    cbOutQue: DWORD;
  end;
  SID_AND_ATTRIBUTES = record
    Sid: PSID;
    Attributes: DWORD;
  end;
  TOKEN_GROUPS = record
    GroupCount: DWORD;
    Groups: array[0..0] of SID_AND_ATTRIBUTES;
  end;
  TPMPARAMS = record
    cbSize: UINT;
    rcExclude: TRect;
  end;
  RAWINPUTHEADER = record
    dwType: DWORD;
    dwSize: DWORD;
    hDevice: HANDLE;
    wParam: WPARAM;
  end;
  RAWMOUSE = record
    usFlags: USHORT;
    case Integer of
      0: (
        ulButtons: ULONG;
        ulRawButtons: ULONG;
        lLastX: LONG;
        lLastY: LONG;
        ulExtraInformation: ULONG;
      );
      1: (
        usButtonFlags: USHORT;
        usButtonData: USHORT;
      );
  end;
  RAWKEYBOARD = record
    MakeCode: USHORT;
    Flags: USHORT;
    Reserved: USHORT;
    VKey: USHORT;
    Message: UINT;
    ExtraInformation: ULONG;
  end;
  RAWHID = record
    dwSizeHid: DWORD;
    dwCount: DWORD;
    bRawData: array[0..0] of Byte;
  end;
  RAWINPUT = record
    header: RAWINPUTHEADER;
    data: record
      case Integer of
        0: (
          mouse: RAWMOUSE;
        );
        1: (
          keyboard: RAWKEYBOARD;
        );
        2: (
          hid: RAWHID;
        );
    end;
  end;
  RAWINPUTDEVICE = record
    usUsagePage: USHORT;
    usUsage: USHORT;
    dwFlags: DWORD;
    hwndTarget: HWND;
  end;
  RAWINPUTDEVICELIST = record
    hDevice: HANDLE;
    dwType: DWORD;
  end;
  ENHMETAHEADER = record
    iType: DWORD;
    nSize: DWORD;
    rclBounds: TRect;
    rclFrame: TRect;
    dSignature: DWORD;
    nVersion: DWORD;
    nBytes: DWORD;
    nRecords: DWORD;
    nHandles: Word;
    sReserved: Word;
    nDescription: DWORD;
    offDescription: DWORD;
    nPalEntries: DWORD;
    szlDevice: TSize;
    szlMillimeters: TSize;
    cbPixelFormat: DWORD;
    offPixelFormat: DWORD;
    bOpenGL: DWORD;
    szlMicrometers: TSize;
  end;
  CONVINFO = record
    cb: DWORD;
    hUser: DWORD_PTR;
    hConvPartner: HCONV;
    hszSvcPartner: HSZ;
    hszServiceReq: HSZ;
    hszTopic: HSZ;
    hszItem: HSZ;
    wFmt: UINT;
    wType: UINT;
    wStatus: UINT;
    wConvst: UINT;
    wLastError: UINT;
    hConvList: HCONVLIST;
    ConvCtxt: CONVCONTEXT;
    _hwnd: HWND;
    hwndPartner: HWND;
  end;
  BFFCALLBACK = function(p1: HWND; p2: UINT; p3: LPARAM; p4: LPARAM): LongInt; stdcall;
  BROWSEINFOA = record
    hwndOwner: HWND;
    pidlRoot: LPCITEMIDLIST;
    pszDisplayName: LPSTR;
    lpszTitle: LPCSTR;
    ulFlags: UINT;
    lpfn: BFFCALLBACK;
    lParam: LPARAM;
    iImage: LongInt;
  end;
  {$PACKRECORDS 1}
  SHITEMID = record
    cb: USHORT;
    abID: array[0..0] of Byte;
  end;
  {$PACKRECORDS C}
  {$PACKRECORDS 1}
  ITEMIDLIST = record
    mkid: SHITEMID;
  end;
  {$PACKRECORDS C}
  POINTFLOAT = record
    x: FLOAT;
    y: FLOAT;
  end;
  GLYPHMETRICSFLOAT = record
    gmfBlackBoxX: FLOAT;
    gmfBlackBoxY: FLOAT;
    gmfptGlyphOrigin: POINTFLOAT;
    gmfCellIncX: FLOAT;
    gmfCellIncY: FLOAT;
  end;
  COMBOBOXINFO = record
    cbSize: DWORD;
    rcItem: TRect;
    rcButton: TRect;
    stateButton: DWORD;
    hwndCombo: HWND;
    hwndItem: HWND;
    hwndList: HWND;
  end;
  MENUINFO = record
    cbSize: DWORD;
    fMask: DWORD;
    dwStyle: DWORD;
    cyMax: UINT;
    hbrBack: HBRUSH;
    dwContextHelpID: DWORD;
    dwMenuData: ULONG_PTR;
  end;
  MENUBARINFO = record
    cbSize: DWORD;
    rcBar: TRect;
    _hmenu: HMENU;
    hwndMenu: HWND;
    flags: LongWord;
  end;
  CONSOLE_SCREEN_BUFFER_INFOEX = record
    cbSize: ULONG;
    dwSize: COORD;
    dwCursorPosition: COORD;
    wAttributes: Word;
    srWindow: SMALL_RECT;
    dwMaximumWindowSize: COORD;
    wPopupAttributes: Word;
    bFullscreenSupported: BOOL;
    ColorTable: array[0..15] of COLORREF;
  end;
  CONSOLE_FONT_INFO = record
    nFont: DWORD;
    dwFontSize: COORD;
  end;
  CONSOLE_FONT_INFOEX = record
    cbSize: ULONG;
    nFont: DWORD;
    dwFontSize: COORD;
    FontFamily: UINT;
    FontWeight: UINT;
    FaceName: array[0..31] of WideChar;
  end;
  CONSOLE_HISTORY_INFO = record
    cbSize: UINT;
    HistoryBufferSize: UINT;
    NumberOfHistoryBuffers: UINT;
    dwFlags: DWORD;
  end;
  CONSOLE_SELECTION_INFO = record
    dwFlags: DWORD;
    dwSelectionAnchor: COORD;
    srSelection: SMALL_RECT;
  end;
  RTL_SRWLOCK = record
    Ptr: Pointer;
  end;
  RTL_CONDITION_VARIABLE = record
    Ptr: Pointer;
  end;
  RTL_RUN_ONCE = record
    Ptr: Pointer;
  end;
  NLSVERSIONINFO = record
    dwNLSVersionInfoSize: DWORD;
    dwNLSVersion: DWORD;
    dwDefinedVersion: DWORD;
    dwEffectiveId: DWORD;
    guidCustomVersion: TGUID;
  end;
  CREATEFILE2_EXTENDED_PARAMETERS = record
    dwSize: DWORD;
    dwFileAttributes: DWORD;
    dwFileFlags: DWORD;
    dwSecurityQosFlags: DWORD;
    lpSecurityAttributes: LPSECURITY_ATTRIBUTES;
    hTemplateFile: HANDLE;
  end;
  PCOPYFILE2_PROGRESS_ROUTINE = FARPROC;
  COPYFILE2_EXTENDED_PARAMETERS = record
    dwSize: DWORD;
    dwCopyFlags: DWORD;
    pfCancel: PBOOL;
    pProgressRoutine: PCOPYFILE2_PROGRESS_ROUTINE;
    pvCallbackContext: Pointer;
  end;
  TP_VERSION = DWORD;
  PTP_POOL = Pointer;
  PTP_CLEANUP_GROUP = Pointer;
  PTP_CLEANUP_GROUP_CANCEL_CALLBACK = FARPROC;
  TP_CALLBACK_PRIORITY = LongInt;
  TP_CALLBACK_ENVIRON_V3 = record
    Version: TP_VERSION;
    Pool: PTP_POOL;
    CleanupGroup: PTP_CLEANUP_GROUP;
    CleanupGroupCancelCallback: PTP_CLEANUP_GROUP_CANCEL_CALLBACK;
    RaceDll: Pointer;
    ActivationContext: Pointer;
    FinalizationCallback: PTP_SIMPLE_CALLBACK;
    u: record
      case Integer of
        0: (
          Flags: DWORD;
        );
        1: (
          s: record
            flags: LongWord;
          end;
        );
    end;
    CallbackPriority: TP_CALLBACK_PRIORITY;
    Size: DWORD;
  end;
  FILE_ID_TYPE = LongInt;
  FILE_ID_128 = record
    Identifier: array[0..15] of Byte;
  end;
  FILE_ID_DESCRIPTOR = record
    dwSize: DWORD;
    _Type: FILE_ID_TYPE;
    case Integer of
      0: (
        FileId: LARGE_INTEGER;
      );
      1: (
        ObjectId: TGUID;
      );
      2: (
        ExtendedFileId: FILE_ID_128;
      );
  end;
  PROCESSOR_CACHE_TYPE = LongInt;
  CACHE_DESCRIPTOR = record
    Level: Byte;
    Associativity: Byte;
    LineSize: Word;
    Size: DWORD;
    _Type: PROCESSOR_CACHE_TYPE;
  end;
  SYSTEM_LOGICAL_PROCESSOR_INFORMATION = record
    ProcessorMask: ULONG_PTR;
    Relationship: LOGICAL_PROCESSOR_RELATIONSHIP;
    case Integer of
      0: (
        ProcessorCore: record
          Flags: Byte;
        end;
      );
      1: (
        NumaNode: record
          NodeNumber: DWORD;
        end;
      );
      2: (
        Cache: CACHE_DESCRIPTOR;
      );
      3: (
        Reserved: array[0..1] of QWord;
      );
  end;
  KAFFINITY = ULONG_PTR;
  GROUP_AFFINITY = record
    Mask: KAFFINITY;
    Group: Word;
    Reserved: array[0..2] of Word;
  end;
  PROCESSOR_RELATIONSHIP = record
    Flags: Byte;
    EfficiencyClass: Byte;
    Reserved: array[0..19] of Byte;
    GroupCount: Word;
    GroupMask: array[0..0] of GROUP_AFFINITY;
  end;
  NUMA_NODE_RELATIONSHIP = record
    NodeNumber: DWORD;
    Reserved: array[0..17] of Byte;
    GroupCount: Word;
    case Integer of
      0: (
        GroupMask: GROUP_AFFINITY;
      );
      1: (
        GroupMasks: array[0..0] of GROUP_AFFINITY;
      );
  end;
  CACHE_RELATIONSHIP = record
    Level: Byte;
    Associativity: Byte;
    LineSize: Word;
    CacheSize: DWORD;
    _Type: PROCESSOR_CACHE_TYPE;
    Reserved: array[0..17] of Byte;
    GroupCount: Word;
    case Integer of
      0: (
        GroupMask: GROUP_AFFINITY;
      );
      1: (
        GroupMasks: array[0..0] of GROUP_AFFINITY;
      );
  end;
  PROCESSOR_GROUP_INFO = record
    MaximumProcessorCount: Byte;
    ActiveProcessorCount: Byte;
    Reserved: array[0..37] of Byte;
    ActiveProcessorMask: KAFFINITY;
  end;
  GROUP_RELATIONSHIP = record
    MaximumGroupCount: Word;
    ActiveGroupCount: Word;
    Reserved: array[0..19] of Byte;
    GroupInfo: array[0..0] of PROCESSOR_GROUP_INFO;
  end;
  SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX = record
    Relationship: LOGICAL_PROCESSOR_RELATIONSHIP;
    Size: DWORD;
    case Integer of
      0: (
        Processor: PROCESSOR_RELATIONSHIP;
      );
      1: (
        NumaNode: NUMA_NODE_RELATIONSHIP;
      );
      2: (
        Cache: CACHE_RELATIONSHIP;
      );
      3: (
        Group: GROUP_RELATIONSHIP;
      );
  end;
  IO_COUNTERS = record
    ReadOperationCount: QWord;
    WriteOperationCount: QWord;
    OtherOperationCount: QWord;
    ReadTransferCount: QWord;
    WriteTransferCount: QWord;
    OtherTransferCount: QWord;
  end;
  OSVERSIONINFOEXA = record
    dwOSVersionInfoSize: DWORD;
    dwMajorVersion: DWORD;
    dwMinorVersion: DWORD;
    dwBuildNumber: DWORD;
    dwPlatformId: DWORD;
    szCSDVersion: array[0..127] of AnsiChar;
    wServicePackMajor: Word;
    wServicePackMinor: Word;
    wSuiteMask: Word;
    wProductType: Byte;
    wReserved: Byte;
  end;
  OSVERSIONINFOEXW = record
    dwOSVersionInfoSize: DWORD;
    dwMajorVersion: DWORD;
    dwMinorVersion: DWORD;
    dwBuildNumber: DWORD;
    dwPlatformId: DWORD;
    szCSDVersion: array[0..127] of WideChar;
    wServicePackMajor: Word;
    wServicePackMinor: Word;
    wSuiteMask: Word;
    wProductType: Byte;
    wReserved: Byte;
  end;
  DYNAMIC_TIME_ZONE_INFORMATION = record
    Bias: LONG;
    StandardName: array[0..31] of WideChar;
    StandardDate: SYSTEMTIME;
    StandardBias: LONG;
    DaylightName: array[0..31] of WideChar;
    DaylightDate: SYSTEMTIME;
    DaylightBias: LONG;
    TimeZoneKeyName: array[0..127] of WideChar;
    DynamicDaylightTimeDisabled: Boolean;
  end;
  OVERLAPPED_ENTRY = record
    lpCompletionKey: ULONG_PTR;
    lpOverlapped: LPOVERLAPPED;
    Internal: ULONG_PTR;
    dwNumberOfBytesTransferred: DWORD;
  end;
  REASON_CONTEXT = record
    Version: ULONG;
    Flags: DWORD;
    Reason: record
      case Integer of
        0: (
          Detailed: record
            LocalizedReasonModule: HMODULE;
            LocalizedReasonId: ULONG;
            ReasonStringCount: ULONG;
            ReasonStrings: PLPWSTR;
          end;
        );
        1: (
          SimpleReasonString: LPWSTR;
        );
    end;
  end;
  ACTCTXA = record
    cbSize: ULONG;
    dwFlags: DWORD;
    lpSource: LPCSTR;
    wProcessorArchitecture: USHORT;
    wLangId: LANGID;
    lpAssemblyDirectory: LPCSTR;
    lpResourceName: LPCSTR;
    lpApplicationName: LPCSTR;
    hModule: HMODULE;
  end;
  ACTCTXW = record
    cbSize: ULONG;
    dwFlags: DWORD;
    lpSource: LPCWSTR;
    wProcessorArchitecture: USHORT;
    wLangId: LANGID;
    lpAssemblyDirectory: LPCWSTR;
    lpResourceName: LPCWSTR;
    lpApplicationName: LPCWSTR;
    hModule: HMODULE;
  end;
  PFN_SC_NOTIFY_CALLBACK = FARPROC;
  SERVICE_STATUS_PROCESS = record
    dwServiceType: DWORD;
    dwCurrentState: DWORD;
    dwControlsAccepted: DWORD;
    dwWin32ExitCode: DWORD;
    dwServiceSpecificExitCode: DWORD;
    dwCheckPoint: DWORD;
    dwWaitHint: DWORD;
    dwProcessId: DWORD;
    dwServiceFlags: DWORD;
  end;
  SERVICE_NOTIFYA = record
    dwVersion: DWORD;
    pfnNotifyCallback: PFN_SC_NOTIFY_CALLBACK;
    pContext: Pointer;
    dwNotificationStatus: DWORD;
    ServiceStatus: SERVICE_STATUS_PROCESS;
    dwNotificationTriggered: DWORD;
    pszServiceNames: LPSTR;
  end;
  SERVICE_NOTIFYW = record
    dwVersion: DWORD;
    pfnNotifyCallback: PFN_SC_NOTIFY_CALLBACK;
    pContext: Pointer;
    dwNotificationStatus: DWORD;
    ServiceStatus: SERVICE_STATUS_PROCESS;
    dwNotificationTriggered: DWORD;
    pszServiceNames: LPWSTR;
  end;
  CHANGEFILTERSTRUCT = record
    cbSize: DWORD;
    ExtStatus: DWORD;
  end;
  DISPLAYCONFIG_DEVICE_INFO_TYPE = LongInt;
  DISPLAYCONFIG_DEVICE_INFO_HEADER = record
    _type: DISPLAYCONFIG_DEVICE_INFO_TYPE;
    size: LongWord;
    adapterId: LUID;
    id: LongWord;
  end;
  DISPLAY_DEVICEA = record
    cb: DWORD;
    DeviceName: array[0..31] of AnsiChar;
    DeviceString: array[0..127] of AnsiChar;
    StateFlags: DWORD;
    DeviceID: array[0..127] of AnsiChar;
    DeviceKey: array[0..127] of AnsiChar;
  end;
  DISPLAY_DEVICEW = record
    cb: DWORD;
    DeviceName: array[0..31] of WideChar;
    DeviceString: array[0..127] of WideChar;
    StateFlags: DWORD;
    DeviceID: array[0..127] of WideChar;
    DeviceKey: array[0..127] of WideChar;
  end;
  ALTTABINFO = record
    cbSize: DWORD;
    cItems: LongInt;
    cColumns: LongInt;
    cRows: LongInt;
    iColFocus: LongInt;
    iRowFocus: LongInt;
    cxItem: LongInt;
    cyItem: LongInt;
    ptStart: TPoint;
  end;
  POINTS = record
    x: SHORT;
    y: SHORT;
  end;
  GESTUREINFO = record
    cbSize: UINT;
    dwFlags: DWORD;
    dwID: DWORD;
    hwndTarget: HWND;
    ptsLocation: POINTS;
    dwInstanceID: DWORD;
    dwSequenceID: DWORD;
    ullArguments: QWord;
    cbExtraArgs: UINT;
  end;
  GESTURECONFIG = record
    dwID: DWORD;
    dwWant: DWORD;
    dwBlock: DWORD;
  end;
  UPDATELAYEREDWINDOWINFO = record
    cbSize: DWORD;
    hdcDst: HDC;
    pptDst: PPoint;
    psize: PSize;
    hdcSrc: HDC;
    pptSrc: PPoint;
    crKey: COLORREF;
    pblend: PBLENDFUNCTION;
    dwFlags: DWORD;
    prcDirty: PRect;
  end;
  MOUSEMOVEPOINT = record
    x: LongInt;
    y: LongInt;
    time: DWORD;
    dwExtraInfo: ULONG_PTR;
  end;
  POINTER_FLAGS = LongWord;
  POINTER_BUTTON_CHANGE_TYPE = LongInt;
  POINTER_INFO = record
    pointerType: POINTER_INPUT_TYPE;
    pointerId: LongWord;
    frameId: LongWord;
    pointerFlags: POINTER_FLAGS;
    sourceDevice: HANDLE;
    hwndTarget: HWND;
    ptPixelLocation: TPoint;
    ptHimetricLocation: TPoint;
    ptPixelLocationRaw: TPoint;
    ptHimetricLocationRaw: TPoint;
    dwTime: DWORD;
    historyCount: LongWord;
    InputData: LongInt;
    dwKeyStates: DWORD;
    PerformanceCount: QWord;
    ButtonChangeType: POINTER_BUTTON_CHANGE_TYPE;
  end;
  PEN_FLAGS = LongWord;
  PEN_MASK = LongWord;
  POINTER_PEN_INFO = record
    pointerInfo: POINTER_INFO;
    penFlags: PEN_FLAGS;
    penMask: PEN_MASK;
    pressure: LongWord;
    rotation: LongWord;
    tiltX: LongInt;
    tiltY: LongInt;
  end;
  TOUCH_FLAGS = LongWord;
  TOUCH_MASK = LongWord;
  POINTER_TOUCH_INFO = record
    pointerInfo: POINTER_INFO;
    touchFlags: TOUCH_FLAGS;
    touchMask: TOUCH_MASK;
    rcContact: TRect;
    rcContactRaw: TRect;
    orientation: LongWord;
    pressure: LongWord;
  end;
  SCROLLBARINFO = record
    cbSize: DWORD;
    rcScrollBar: TRect;
    dxyLineButton: LongInt;
    xyThumbTop: LongInt;
    xyThumbBottom: LongInt;
    reserved: LongInt;
    rgstate: array[0..5] of DWORD;
  end;
  TITLEBARINFO = record
    cbSize: DWORD;
    rcTitleBar: TRect;
    rgstate: array[0..5] of DWORD;
  end;
  TOUCHINPUT = record
    x: LONG;
    y: LONG;
    hSource: HANDLE;
    dwID: DWORD;
    dwFlags: DWORD;
    dwMask: DWORD;
    dwTime: DWORD;
    dwExtraInfo: ULONG_PTR;
    cxContact: DWORD;
    cyContact: DWORD;
  end;
  DISPLAYCONFIG_PATH_SOURCE_INFO = record
    adapterId: LUID;
    id: LongWord;
    case Integer of
      1: (
        flags: LongWord;
        statusFlags: LongWord;
      );
      0: (
        modeInfoIdx: LongWord;
      );
  end;
  DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY = LongInt;
  DISPLAYCONFIG_ROTATION = LongInt;
  DISPLAYCONFIG_SCALING = LongInt;
  DISPLAYCONFIG_RATIONAL = record
    Numerator: LongWord;
    Denominator: LongWord;
  end;
  DISPLAYCONFIG_SCANLINE_ORDERING = LongInt;
  DISPLAYCONFIG_PATH_TARGET_INFO = record
    adapterId: LUID;
    id: LongWord;
    case Integer of
      1: (
        flags: LongWord;
        outputTechnology: DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY;
        rotation: DISPLAYCONFIG_ROTATION;
        scaling: DISPLAYCONFIG_SCALING;
        refreshRate: DISPLAYCONFIG_RATIONAL;
        scanLineOrdering: DISPLAYCONFIG_SCANLINE_ORDERING;
        targetAvailable: BOOL;
        statusFlags: LongWord;
      );
      0: (
        modeInfoIdx: LongWord;
      );
  end;
  DISPLAYCONFIG_PATH_INFO = record
    sourceInfo: DISPLAYCONFIG_PATH_SOURCE_INFO;
    targetInfo: DISPLAYCONFIG_PATH_TARGET_INFO;
    flags: LongWord;
  end;
  DISPLAYCONFIG_MODE_INFO_TYPE = LongInt;
  DISPLAYCONFIG_2DREGION = record
    cx: LongWord;
    cy: LongWord;
  end;
  DISPLAYCONFIG_VIDEO_SIGNAL_INFO = record
    pixelRate: QWord;
    hSyncFreq: DISPLAYCONFIG_RATIONAL;
    vSyncFreq: DISPLAYCONFIG_RATIONAL;
    activeSize: DISPLAYCONFIG_2DREGION;
    totalSize: DISPLAYCONFIG_2DREGION;
    case Integer of
      0: (
        AdditionalSignalInfo: record
          flags: LongWord;
        end;
        scanLineOrdering: DISPLAYCONFIG_SCANLINE_ORDERING;
      );
      1: (
        videoStandard: LongWord;
      );
  end;
  DISPLAYCONFIG_TARGET_MODE = record
    targetVideoSignalInfo: DISPLAYCONFIG_VIDEO_SIGNAL_INFO;
  end;
  DISPLAYCONFIG_PIXELFORMAT = LongInt;
  DISPLAYCONFIG_SOURCE_MODE = record
    width: LongWord;
    height: LongWord;
    pixelFormat: DISPLAYCONFIG_PIXELFORMAT;
    position: TPoint;
  end;
  DISPLAYCONFIG_MODE_INFO = record
    infoType: DISPLAYCONFIG_MODE_INFO_TYPE;
    id: LongWord;
    adapterId: LUID;
    case Integer of
      0: (
        targetMode: DISPLAYCONFIG_TARGET_MODE;
      );
      1: (
        sourceMode: DISPLAYCONFIG_SOURCE_MODE;
      );
  end;
  COLOR16 = USHORT;
  TRIVERTEX = record
    x: LONG;
    y: LONG;
    Red: COLOR16;
    Green: COLOR16;
    Blue: COLOR16;
    Alpha: COLOR16;
  end;
  ENUMLOGFONTEXA = record
    elfLogFont: LOGFONTA;
    elfFullName: array[0..63] of Byte;
    elfStyle: array[0..31] of Byte;
    elfScript: array[0..31] of Byte;
  end;
  DESIGNVECTOR = record
    dvReserved: DWORD;
    dvNumAxes: DWORD;
    dvValues: array[0..15] of LONG;
  end;
  ENUMLOGFONTEXDVA = record
    elfEnumLogfontEx: ENUMLOGFONTEXA;
    elfDesignVector: DESIGNVECTOR;
  end;
  ENUMLOGFONTEXW = record
    elfLogFont: LOGFONTW;
    elfFullName: array[0..63] of WideChar;
    elfStyle: array[0..31] of WideChar;
    elfScript: array[0..31] of WideChar;
  end;
  ENUMLOGFONTEXDVW = record
    elfEnumLogfontEx: ENUMLOGFONTEXW;
    elfDesignVector: DESIGNVECTOR;
  end;
  WCRANGE = record
    wcLow: WideChar;
    cGlyphs: USHORT;
  end;
  GLYPHSET = record
    cbThis: DWORD;
    flAccel: DWORD;
    cGlyphsSupported: DWORD;
    cRanges: DWORD;
    ranges: array[0..0] of WCRANGE;
  end;
  SHQUERYRBINFO = record
    cbSize: DWORD;
    i64Size: Int64;
    i64NumItems: Int64;
  end;
  SHSTOCKICONINFO = record
    cbSize: DWORD;
    hIcon: HICON;
    iSysImageIndex: LongInt;
    iIcon: LongInt;
    szPath: array[0..259] of WideChar;
  end;
  PIBindCtxVtbl = ^IBindCtxVtbl;
  IBindCtx = record
    lpVtbl: PIBindCtxVtbl;
  end;
  OPEN_AS_INFO_FLAGS = LongInt;
  OPENASINFO = record
    pcszFile: LPCWSTR;
    pcszClass: LPCWSTR;
    oaifInFlags: OPEN_AS_INFO_FLAGS;
  end;
  NOTIFYICONIDENTIFIER = record
    cbSize: DWORD;
    hWnd: HWND;
    uID: UINT;
    guidItem: TGUID;
  end;
  {$PACKRECORDS 1}
  SHChangeNotifyEntry = record
    pidl: LPCITEMIDLIST;
    fRecursive: BOOL;
  end;
  {$PACKRECORDS C}
  TASKDIALOG_FLAGS = LongInt;
  PTASKDIALOG_BUTTON = ^TASKDIALOG_BUTTON;
  PFTASKDIALOGCALLBACK = FARPROC;
  {$PACKRECORDS 1}
  TASKDIALOGCONFIG = record
    cbSize: UINT;
    hwndParent: HWND;
    hInstance: HINST;
    dwFlags: TASKDIALOG_FLAGS;
    dwCommonButtons: TASKDIALOG_COMMON_BUTTON_FLAGS;
    pszWindowTitle: PCWSTR;
    case Integer of
      1: (
        pszMainIcon: PCWSTR;
        pszMainInstruction: PCWSTR;
        pszContent: PCWSTR;
        cButtons: UINT;
        pButtons: PTASKDIALOG_BUTTON;
        nDefaultButton: LongInt;
        cRadioButtons: UINT;
        pRadioButtons: PTASKDIALOG_BUTTON;
        nDefaultRadioButton: LongInt;
        pszVerificationText: PCWSTR;
        pszExpandedInformation: PCWSTR;
        pszExpandedControlText: PCWSTR;
        pszCollapsedControlText: PCWSTR;
        case Integer of
          1: (
            pszFooterIcon: PCWSTR;
            pszFooter: PCWSTR;
            pfCallback: PFTASKDIALOGCALLBACK;
            lpCallbackData: LONG_PTR;
            cxWidth: UINT;
          );
          0: (
            hFooterIcon: HICON;
          );
      );
      0: (
        hMainIcon: HICON;
      );
  end;
  {$PACKRECORDS C}
  IMAGELISTDRAWPARAMS = record
    cbSize: DWORD;
    himl: HIMAGELIST;
    i: LongInt;
    hdcDst: HDC;
    x: LongInt;
    y: LongInt;
    cx: LongInt;
    cy: LongInt;
    xBitmap: LongInt;
    yBitmap: LongInt;
    rgbBk: COLORREF;
    rgbFg: COLORREF;
    fStyle: UINT;
    dwRop: DWORD;
    fState: DWORD;
    Frame: DWORD;
    crEffect: COLORREF;
  end;
  PIStreamVtbl = ^IStreamVtbl;
  IStream = record
    lpVtbl: PIStreamVtbl;
  end;
  IBindCtxVtbl = record
    QueryInterface: Pointer;
    AddRef: Pointer;
    Release: Pointer;
    RegisterObjectBound: Pointer;
    RevokeObjectBound: Pointer;
    ReleaseBoundObjects: Pointer;
    SetBindOptions: Pointer;
    GetBindOptions: Pointer;
    GetRunningObjectTable: Pointer;
    RegisterObjectParam: Pointer;
    GetObjectParam: Pointer;
    EnumObjectParam: Pointer;
    RevokeObjectParam: Pointer;
  end;
  {$PACKRECORDS 1}
  TASKDIALOG_BUTTON = record
    nButtonID: LongInt;
    pszButtonText: PCWSTR;
  end;
  {$PACKRECORDS C}
  IStreamVtbl = record
    QueryInterface: Pointer;
    AddRef: Pointer;
    Release: Pointer;
    Read: Pointer;
    Write: Pointer;
    Seek: Pointer;
    SetSize: Pointer;
    CopyTo: Pointer;
    Commit: Pointer;
    Revert: Pointer;
    LockRegion: Pointer;
    UnlockRegion: Pointer;
    Stat: Pointer;
    Clone: Pointer;
  end;
  ACCESSTIMEOUT = record
    cbSize: UINT;
    dwFlags: DWORD;
    iTimeOutMSec: DWORD;
  end;
  ACE_HEADER = record
    AceType: Byte;
    AceFlags: Byte;
    AceSize: Word;
  end;
  ACCESS_ALLOWED_ACE = record
    Header: ACE_HEADER;
    Mask: ACCESS_MASK;
    SidStart: DWORD;
  end;
  ACCESS_DENIED_ACE = record
    Header: ACE_HEADER;
    Mask: ACCESS_MASK;
    SidStart: DWORD;
  end;
  ACL_REVISION_INFORMATION = record
    AclRevision: DWORD;
  end;
  ACL_SIZE_INFORMATION = record
    AceCount: DWORD;
    AclBytesInUse: DWORD;
    AclBytesFree: DWORD;
  end;
  ACTION_HEADER = record
    transport_id: ULONG;
    action_code: USHORT;
    reserved: USHORT;
  end;
  ADAPTER_STATUS = record
    adapter_address: array[0..5] of UCHAR;
    rev_major: UCHAR;
    reserved0: UCHAR;
    adapter_type: UCHAR;
    rev_minor: UCHAR;
    duration: Word;
    frmr_recv: Word;
    frmr_xmit: Word;
    iframe_recv_err: Word;
    xmit_aborts: Word;
    xmit_success: DWORD;
    recv_success: DWORD;
    iframe_xmit_err: Word;
    recv_buff_unavail: Word;
    t1_timeouts: Word;
    ti_timeouts: Word;
    reserved1: DWORD;
    free_ncbs: Word;
    max_cfg_ncbs: Word;
    max_ncbs: Word;
    xmit_buf_unavail: Word;
    max_dgram_size: Word;
    pending_sess: Word;
    max_cfg_sess: Word;
    max_sess: Word;
    max_sess_pkt_size: Word;
    name_count: Word;
  end;
  ADDJOB_INFO_1A = record
    Path: LPSTR;
    JobId: DWORD;
  end;
  ADDJOB_INFO_1 = ADDJOB_INFO_1A;
  ANIMATIONINFO = record
    cbSize: UINT;
    iMinAnimate: LongInt;
  end;
  APPBARDATA = record
    cbSize: DWORD;
    hWnd: HWND;
    uCallbackMessage: UINT;
    uEdge: UINT;
    rc: TRect;
    lParam: LPARAM;
  end;
  AUDIT_EVENT_TYPE = LongInt;
  BCHAR = Byte;
  BITMAPCOREHEADER = record
    bcSize: DWORD;
    bcWidth: Word;
    bcHeight: Word;
    bcPlanes: Word;
    bcBitCount: Word;
  end;
  RGBTRIPLE = record
    rgbtBlue: Byte;
    rgbtGreen: Byte;
    rgbtRed: Byte;
  end;
  BITMAPCOREINFO = record
    bmciHeader: BITMAPCOREHEADER;
    bmciColors: array[0..0] of RGBTRIPLE;
  end;
  {$PACKRECORDS 1}
  BITMAPFILEHEADER = record
    bfType: Word;
    bfSize: DWORD;
    bfReserved1: Word;
    bfReserved2: Word;
    bfOffBits: DWORD;
  end;
  {$PACKRECORDS C}
  BITMAPV4HEADER = record
    bV4Size: DWORD;
    bV4Width: LONG;
    bV4Height: LONG;
    bV4Planes: Word;
    bV4BitCount: Word;
    bV4V4Compression: DWORD;
    bV4SizeImage: DWORD;
    bV4XPelsPerMeter: LONG;
    bV4YPelsPerMeter: LONG;
    bV4ClrUsed: DWORD;
    bV4ClrImportant: DWORD;
    bV4RedMask: DWORD;
    bV4GreenMask: DWORD;
    bV4BlueMask: DWORD;
    bV4AlphaMask: DWORD;
    bV4CSType: DWORD;
    bV4Endpoints: CIEXYZTRIPLE;
    bV4GammaRed: DWORD;
    bV4GammaGreen: DWORD;
    bV4GammaBlue: DWORD;
  end;
  BLOB = record
    cbSize: ULONG;
    pBlobData: PByte;
  end;
  BROWSEINFO = BROWSEINFOA;
  BSTRBLOB = record
    cbSize: ULONG;
    pData: PByte;
  end;
  CALINFO_ENUMPROC = CALINFO_ENUMPROCA;
  CANDIDATEFORM = record
    dwIndex: DWORD;
    dwStyle: DWORD;
    ptCurrentPos: TPoint;
    rcArea: TRect;
  end;
  CANDIDATELIST = record
    dwSize: DWORD;
    dwStyle: DWORD;
    dwCount: DWORD;
    dwSelection: DWORD;
    dwPageStart: DWORD;
    dwPageSize: DWORD;
    dwOffset: array[0..0] of DWORD;
  end;
  CBTACTIVATESTRUCT = record
    fMouse: BOOL;
    hWndActive: HWND;
  end;
  PCREATESTRUCTA = ^CREATESTRUCTA;
  CBT_CREATEWNDA = record
    lpcs: PCREATESTRUCTA;
    hwndInsertAfter: HWND;
  end;
  CBT_CREATEWND = CBT_CREATEWNDA;
  CREATESTRUCTA = record
    lpCreateParams: Pointer;
    hInstance: HINST;
    hMenu: HMENU;
    hwndParent: HWND;
    cy: LongInt;
    cx: LongInt;
    y: LongInt;
    x: LongInt;
    style: LONG;
    lpszName: LPCSTR;
    lpszClass: LPCSTR;
    dwExStyle: DWORD;
  end;
  CCHAR = AnsiChar;
  CHARFORMATA = record
    cbSize: UINT;
    dwMask: DWORD;
    dwEffects: DWORD;
    yHeight: LONG;
    yOffset: LONG;
    crTextColor: COLORREF;
    bCharSet: Byte;
    bPitchAndFamily: Byte;
    szFaceName: array[0..31] of AnsiChar;
  end;
  CHARFORMAT = CHARFORMATA;
  CHARFORMATW = record
    cbSize: UINT;
    dwMask: DWORD;
    dwEffects: DWORD;
    yHeight: LONG;
    yOffset: LONG;
    crTextColor: COLORREF;
    bCharSet: Byte;
    bPitchAndFamily: Byte;
    szFaceName: array[0..31] of WideChar;
  end;
  CHARRANGE = record
    cpMin: LONG;
    cpMax: LONG;
  end;
  CIDA = record
    cidl: UINT;
    aoffset: array[0..0] of UINT;
  end;
  CLIENTCREATESTRUCT = record
    hWindowMenu: HANDLE;
    idFirstChild: UINT;
  end;
  CLIPDATA = record
    cbSize: ULONG;
    ulClipFmt: LONG;
    pClipData: PByte;
  end;
  CLSID = TGUID;
  CMINVOKECOMMANDINFO = record
    cbSize: DWORD;
    fMask: DWORD;
    hwnd: HWND;
    lpVerb: LPCSTR;
    lpParameters: LPCSTR;
    lpDirectory: LPCSTR;
    nShow: LongInt;
    dwHotKey: DWORD;
    hIcon: HANDLE;
  end;
  CODEPAGE_ENUMPROC = CODEPAGE_ENUMPROCA;
  COLORMAP = record
    from: COLORREF;
    _to: COLORREF;
  end;
  COMPAREITEMSTRUCT = record
    CtlType: UINT;
    CtlID: UINT;
    hwndItem: HWND;
    itemID1: UINT;
    itemData1: ULONG_PTR;
    itemID2: UINT;
    itemData2: ULONG_PTR;
    dwLocaleId: DWORD;
  end;
  COMPCOLOR = record
    crText: COLORREF;
    crBackground: COLORREF;
    dwEffects: DWORD;
  end;
  COMPOSITIONFORM = record
    dwStyle: DWORD;
    ptCurrentPos: TPoint;
    rcArea: TRect;
  end;
  CONNECTDLGSTRUCT = CONNECTDLGSTRUCTA;
  COPYDATASTRUCT = record
    dwData: ULONG_PTR;
    cbData: DWORD;
    lpData: Pointer;
  end;
  CPINFOEX = CPINFOEXA;
  {$PACKRECORDS 1}
  CPLINFO = record
    idIcon: LongInt;
    idName: LongInt;
    idInfo: LongInt;
    lData: LONG_PTR;
  end;
  {$PACKRECORDS C}
  CREATESTRUCT = CREATESTRUCTA;
  PARTITION_STYLE = LongInt;
  CREATE_DISK_MBR = record
    Signature: DWORD;
  end;
  CREATE_DISK_GPT = record
    DiskId: TGUID;
    MaxPartitionCount: DWORD;
  end;
  CREATE_DISK = record
    PartitionStyle: PARTITION_STYLE;
    case Integer of
      0: (
        Mbr: CREATE_DISK_MBR;
      );
      1: (
        Gpt: CREATE_DISK_GPT;
      );
  end;
  CRITICAL_SECTION = TRTLCriticalSection;
  PLIST_ENTRY = ^LIST_ENTRY;
  LIST_ENTRY = record
    Flink: PLIST_ENTRY;
    Blink: PLIST_ENTRY;
  end;
  RTL_CRITICAL_SECTION_DEBUG = record
    _Type: Word;
    CreatorBackTraceIndex: Word;
    CriticalSection: PRTLCriticalSection;
    ProcessLocksList: LIST_ENTRY;
    EntryCount: DWORD;
    ContentionCount: DWORD;
    Flags: DWORD;
    CreatorBackTraceIndexHigh: Word;
    SpareWORD: Word;
  end;
  CRITICAL_SECTION_DEBUG = RTL_CRITICAL_SECTION_DEBUG;
  CURRENCYFMT = CURRENCYFMTA;
  CURSORSHAPE = record
    xHotSpot: LongInt;
    yHotSpot: LongInt;
    cx: LongInt;
    cy: LongInt;
    cbWidth: LongInt;
    Planes: Byte;
    BitsPixel: Byte;
  end;
  CWPRETSTRUCT = record
    lResult: LRESULT;
    lParam: LPARAM;
    wParam: WPARAM;
    message: UINT;
    hwnd: HWND;
  end;
  CWPSTRUCT = record
    lParam: LPARAM;
    wParam: WPARAM;
    message: UINT;
    hwnd: HWND;
  end;
  DATATYPES_INFO_1A = record
    pName: LPSTR;
  end;
  DATATYPES_INFO_1 = DATATYPES_INFO_1A;
  DATEFMT_ENUMPROC = DATEFMT_ENUMPROCA;
  DDEACK = record
    flag0: Word;
  end;
  DDEADVISE = record
    flag0: Word;
    cfFormat: SmallInt;
  end;
  DDEDATA = record
    flag0: Word;
    cfFormat: SmallInt;
    Value: array[0..0] of Byte;
  end;
  DDELN = record
    flag0: Word;
    cfFormat: SmallInt;
  end;
  DDEML_MSG_HOOK_DATA = record
    uiLo: UINT_PTR;
    uiHi: UINT_PTR;
    cbData: DWORD;
    Data: array[0..7] of DWORD;
  end;
  DDEPOKE = record
    flag0: Word;
    cfFormat: SmallInt;
    Value: array[0..0] of Byte;
  end;
  DDEUP = record
    flag0: Word;
    cfFormat: SmallInt;
    rgb: array[0..0] of Byte;
  end;
  DEBUGHOOKINFO = record
    idThread: DWORD;
    idThreadInstaller: DWORD;
    lParam: LPARAM;
    wParam: WPARAM;
    code: LongInt;
  end;
  DELETEITEMSTRUCT = record
    CtlType: UINT;
    CtlID: UINT;
    itemID: UINT;
    hwndItem: HWND;
    itemData: ULONG_PTR;
  end;
  DESKTOPENUMPROC = DESKTOPENUMPROCA;
  DEVMODE = DEVMODEA;
  DEVNAMES = record
    wDriverOffset: Word;
    wDeviceOffset: Word;
    wOutputOffset: Word;
    wDefault: Word;
  end;
  DEV_BROADCAST_HDR = record
    dbch_size: DWORD;
    dbch_devicetype: DWORD;
    dbch_reserved: DWORD;
  end;
  DEV_BROADCAST_OEM = record
    dbco_size: DWORD;
    dbco_devicetype: DWORD;
    dbco_reserved: DWORD;
    dbco_identifier: DWORD;
    dbco_suppfunc: DWORD;
  end;
  DEV_BROADCAST_PORT_A = record
    dbcp_size: DWORD;
    dbcp_devicetype: DWORD;
    dbcp_reserved: DWORD;
    dbcp_name: array[0..0] of AnsiChar;
  end;
  DEV_BROADCAST_PORT = DEV_BROADCAST_PORT_A;
  DEV_BROADCAST_VOLUME = record
    dbcv_size: DWORD;
    dbcv_devicetype: DWORD;
    dbcv_reserved: DWORD;
    dbcv_unitmask: DWORD;
    dbcv_flags: Word;
  end;
  DIBSECTION = record
    dsBm: BITMAP;
    dsBmih: BITMAPINFOHEADER;
    dsBitfields: array[0..2] of DWORD;
    dshSection: HANDLE;
    dsOffset: DWORD;
  end;
  DISCDLGSTRUCT = DISCDLGSTRUCTA;
  MEDIA_TYPE = LongInt;
  DISK_GEOMETRY = record
    Cylinders: LARGE_INTEGER;
    MediaType: MEDIA_TYPE;
    TracksPerCylinder: DWORD;
    SectorsPerTrack: DWORD;
    BytesPerSector: DWORD;
  end;
  DISK_PERFORMANCE = record
    BytesRead: LARGE_INTEGER;
    BytesWritten: LARGE_INTEGER;
    ReadTime: LARGE_INTEGER;
    WriteTime: LARGE_INTEGER;
    IdleTime: LARGE_INTEGER;
    ReadCount: DWORD;
    WriteCount: DWORD;
    QueueDepth: DWORD;
    SplitCount: DWORD;
    QueryTime: LARGE_INTEGER;
    StorageDeviceNumber: DWORD;
    StorageManagerName: array[0..7] of WideChar;
  end;
  {$PACKRECORDS 1}
  DLGITEMTEMPLATE = record
    style: DWORD;
    dwExtendedStyle: DWORD;
    x: SmallInt;
    y: SmallInt;
    cx: SmallInt;
    cy: SmallInt;
    id: Word;
  end;
  {$PACKRECORDS C}
  DOCINFO = DOCINFOA;
  DOC_INFO_1A = record
    pDocName: LPSTR;
    pOutputFile: LPSTR;
    pDatatype: LPSTR;
  end;
  DOC_INFO_1 = DOC_INFO_1A;
  DOC_INFO_2A = record
    pDocName: LPSTR;
    pOutputFile: LPSTR;
    pDatatype: LPSTR;
    dwMode: DWORD;
    JobId: DWORD;
  end;
  DOC_INFO_2 = DOC_INFO_2A;
  DRAGLISTINFO = record
    uNotification: UINT;
    hWnd: HWND;
    ptCursor: TPoint;
  end;
  DRAWITEMSTRUCT = record
    CtlType: UINT;
    CtlID: UINT;
    itemID: UINT;
    itemAction: UINT;
    itemState: UINT;
    hwndItem: HWND;
    hDC: HDC;
    rcItem: TRect;
    itemData: ULONG_PTR;
  end;
  DRIVER_INFO_1A = record
    pName: LPSTR;
  end;
  DRIVER_INFO_1 = DRIVER_INFO_1A;
  DRIVER_INFO_2A = record
    cVersion: DWORD;
    pName: LPSTR;
    pEnvironment: LPSTR;
    pDriverPath: LPSTR;
    pDataFile: LPSTR;
    pConfigFile: LPSTR;
  end;
  DRIVER_INFO_2 = DRIVER_INFO_2A;
  DRIVER_INFO_3A = record
    cVersion: DWORD;
    pName: LPSTR;
    pEnvironment: LPSTR;
    pDriverPath: LPSTR;
    pDataFile: LPSTR;
    pConfigFile: LPSTR;
    pHelpFile: LPSTR;
    pDependentFiles: LPSTR;
    pMonitorName: LPSTR;
    pDefaultDataType: LPSTR;
  end;
  DRIVER_INFO_3 = DRIVER_INFO_3A;
  PARTITION_INFORMATION = record
    StartingOffset: LARGE_INTEGER;
    PartitionLength: LARGE_INTEGER;
    HiddenSectors: DWORD;
    PartitionNumber: DWORD;
    PartitionType: Byte;
    BootIndicator: Boolean;
    RecognizedPartition: Boolean;
    RewritePartition: Boolean;
  end;
  DRIVE_LAYOUT_INFORMATION = record
    PartitionCount: DWORD;
    Signature: DWORD;
    PartitionEntry: array[0..0] of PARTITION_INFORMATION;
  end;
  DWORD64 = QWord;
  DWORDLONG = QWord;
  EDITSTREAMCALLBACK = function(p1: DWORD_PTR; p2: LPBYTE; p3: LONG; p4: PLONG): DWORD; stdcall;
  {$PACKRECORDS 1}
  EDITSTREAM = record
    dwCookie: DWORD_PTR;
    dwError: DWORD;
    pfnCallback: EDITSTREAMCALLBACK;
  end;
  {$PACKRECORDS C}
  EDITWORDBREAKPROCEX = function(p1: PAnsiChar; p2: LONG; p3: Byte; p4: LongInt): LONG; stdcall;
  EMR = record
    iType: DWORD;
    nSize: DWORD;
  end;
  EMRABORTPATH = record
    emr: EMR;
  end;
  EMRANGLEARC = record
    emr: EMR;
    ptlCenter: TPoint;
    nRadius: DWORD;
    eStartAngle: FLOAT;
    eSweepAngle: FLOAT;
  end;
  EMRARC = record
    emr: EMR;
    rclBox: TRect;
    ptlStart: TPoint;
    ptlEnd: TPoint;
  end;
  EMRARCTO = EMRARC;
  EMRBEGINPATH = EMRABORTPATH;
  EMRBITBLT = record
    emr: EMR;
    rclBounds: TRect;
    xDest: LONG;
    yDest: LONG;
    cxDest: LONG;
    cyDest: LONG;
    dwRop: DWORD;
    xSrc: LONG;
    ySrc: LONG;
    xformSrc: XFORM;
    crBkColorSrc: COLORREF;
    iUsageSrc: DWORD;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
  end;
  EMRCHORD = EMRARC;
  EMRCLOSEFIGURE = EMRABORTPATH;
  LOGBRUSH32 = record
    lbStyle: UINT;
    lbColor: COLORREF;
    lbHatch: ULONG;
  end;
  EMRCREATEBRUSHINDIRECT = record
    emr: EMR;
    ihBrush: DWORD;
    lb: LOGBRUSH32;
  end;
  EMRCREATECOLORSPACE = record
    emr: EMR;
    ihCS: DWORD;
    lcs: LOGCOLORSPACEA;
  end;
  EMRCREATEDIBPATTERNBRUSHPT = record
    emr: EMR;
    ihBrush: DWORD;
    iUsage: DWORD;
    offBmi: DWORD;
    cbBmi: DWORD;
    offBits: DWORD;
    cbBits: DWORD;
  end;
  EMRCREATEMONOBRUSH = record
    emr: EMR;
    ihBrush: DWORD;
    iUsage: DWORD;
    offBmi: DWORD;
    cbBmi: DWORD;
    offBits: DWORD;
    cbBits: DWORD;
  end;
  EMRCREATEPALETTE = record
    emr: EMR;
    ihPal: DWORD;
    lgpl: LOGPALETTE;
  end;
  EMRCREATEPEN = record
    emr: EMR;
    ihPen: DWORD;
    lopn: LOGPEN;
  end;
  EMRSETCOLORSPACE = record
    emr: EMR;
    ihCS: DWORD;
  end;
  EMRDELETECOLORSPACE = EMRSETCOLORSPACE;
  EMRSELECTOBJECT = record
    emr: EMR;
    ihObject: DWORD;
  end;
  EMRDELETEOBJECT = EMRSELECTOBJECT;
  EMRELLIPSE = record
    emr: EMR;
    rclBox: TRect;
  end;
  EMRENDPATH = EMRABORTPATH;
  EMREOF = record
    emr: EMR;
    nPalEntries: DWORD;
    offPalEntries: DWORD;
    nSizeLast: DWORD;
  end;
  EMREXCLUDECLIPRECT = record
    emr: EMR;
    rclClip: TRect;
  end;
  EXTLOGFONTW = record
    elfLogFont: LOGFONTW;
    elfFullName: array[0..63] of WideChar;
    elfStyle: array[0..31] of WideChar;
    elfVersion: DWORD;
    elfStyleSize: DWORD;
    elfMatch: DWORD;
    elfReserved: DWORD;
    elfVendorId: array[0..3] of Byte;
    elfCulture: DWORD;
    elfPanose: PANOSE;
  end;
  EMREXTCREATEFONTINDIRECTW = record
    emr: EMR;
    ihFont: DWORD;
    elfw: EXTLOGFONTW;
  end;
  EXTLOGPEN = record
    elpPenStyle: DWORD;
    elpWidth: DWORD;
    elpBrushStyle: UINT;
    elpColor: COLORREF;
    elpHatch: ULONG_PTR;
    elpNumEntries: DWORD;
    elpStyleEntry: array[0..0] of DWORD;
  end;
  EMREXTCREATEPEN = record
    emr: EMR;
    ihPen: DWORD;
    offBmi: DWORD;
    cbBmi: DWORD;
    offBits: DWORD;
    cbBits: DWORD;
    elp: EXTLOGPEN;
  end;
  EMREXTFLOODFILL = record
    emr: EMR;
    ptlStart: TPoint;
    crColor: COLORREF;
    iMode: DWORD;
  end;
  EMREXTSELECTCLIPRGN = record
    emr: EMR;
    cbRgnData: DWORD;
    iMode: DWORD;
    RgnData: array[0..0] of Byte;
  end;
  EMRTEXT = record
    ptlReference: TPoint;
    nChars: DWORD;
    offString: DWORD;
    fOptions: DWORD;
    rcl: TRect;
    offDx: DWORD;
  end;
  EMREXTTEXTOUTA = record
    emr: EMR;
    rclBounds: TRect;
    iGraphicsMode: DWORD;
    exScale: FLOAT;
    eyScale: FLOAT;
    emrtext: EMRTEXT;
  end;
  EMREXTTEXTOUTW = EMREXTTEXTOUTA;
  EMRFILLPATH = record
    emr: EMR;
    rclBounds: TRect;
  end;
  EMRFILLRGN = record
    emr: EMR;
    rclBounds: TRect;
    cbRgnData: DWORD;
    ihBrush: DWORD;
    RgnData: array[0..0] of Byte;
  end;
  EMRFLATTENPATH = EMRABORTPATH;
  EMRFORMAT = record
    dSignature: DWORD;
    nVersion: DWORD;
    cbData: DWORD;
    offData: DWORD;
  end;
  EMRFRAMERGN = record
    emr: EMR;
    rclBounds: TRect;
    cbRgnData: DWORD;
    ihBrush: DWORD;
    szlStroke: TSize;
    RgnData: array[0..0] of Byte;
  end;
  EMRGDICOMMENT = record
    emr: EMR;
    cbData: DWORD;
    Data: array[0..0] of Byte;
  end;
  EMRINTERSECTCLIPRECT = EMREXCLUDECLIPRECT;
  EMRINVERTRGN = record
    emr: EMR;
    rclBounds: TRect;
    cbRgnData: DWORD;
    RgnData: array[0..0] of Byte;
  end;
  EMRLINETO = record
    emr: EMR;
    ptl: TPoint;
  end;
  EMRMASKBLT = record
    emr: EMR;
    rclBounds: TRect;
    xDest: LONG;
    yDest: LONG;
    cxDest: LONG;
    cyDest: LONG;
    dwRop: DWORD;
    xSrc: LONG;
    ySrc: LONG;
    xformSrc: XFORM;
    crBkColorSrc: COLORREF;
    iUsageSrc: DWORD;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
    xMask: LONG;
    yMask: LONG;
    iUsageMask: DWORD;
    offBmiMask: DWORD;
    cbBmiMask: DWORD;
    offBitsMask: DWORD;
    cbBitsMask: DWORD;
  end;
  EMRMODIFYWORLDTRANSFORM = record
    emr: EMR;
    xform: XFORM;
    iMode: DWORD;
  end;
  EMRMOVETOEX = EMRLINETO;
  EMROFFSETCLIPRGN = record
    emr: EMR;
    ptlOffset: TPoint;
  end;
  EMRPAINTRGN = EMRINVERTRGN;
  EMRPIE = EMRARC;
  EMRPLGBLT = record
    emr: EMR;
    rclBounds: TRect;
    aptlDest: array[0..2] of TPoint;
    xSrc: LONG;
    ySrc: LONG;
    cxSrc: LONG;
    cySrc: LONG;
    xformSrc: XFORM;
    crBkColorSrc: COLORREF;
    iUsageSrc: DWORD;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
    xMask: LONG;
    yMask: LONG;
    iUsageMask: DWORD;
    offBmiMask: DWORD;
    cbBmiMask: DWORD;
    offBitsMask: DWORD;
    cbBitsMask: DWORD;
  end;
  EMRPOLYLINE = record
    emr: EMR;
    rclBounds: TRect;
    cptl: DWORD;
    aptl: array[0..0] of TPoint;
  end;
  EMRPOLYBEZIER = EMRPOLYLINE;
  EMRPOLYLINE16 = record
    emr: EMR;
    rclBounds: TRect;
    cpts: DWORD;
    apts: array[0..0] of POINTS;
  end;
  EMRPOLYBEZIER16 = EMRPOLYLINE16;
  EMRPOLYBEZIERTO = EMRPOLYLINE;
  EMRPOLYBEZIERTO16 = EMRPOLYLINE16;
  EMRPOLYDRAW = record
    emr: EMR;
    rclBounds: TRect;
    cptl: DWORD;
    aptl: array[0..0] of TPoint;
    abTypes: array[0..0] of Byte;
  end;
  EMRPOLYDRAW16 = record
    emr: EMR;
    rclBounds: TRect;
    cpts: DWORD;
    apts: array[0..0] of POINTS;
    abTypes: array[0..0] of Byte;
  end;
  EMRPOLYGON = EMRPOLYLINE;
  EMRPOLYGON16 = EMRPOLYLINE16;
  EMRPOLYLINETO = EMRPOLYLINE;
  EMRPOLYLINETO16 = EMRPOLYLINE16;
  EMRPOLYPOLYLINE = record
    emr: EMR;
    rclBounds: TRect;
    nPolys: DWORD;
    cptl: DWORD;
    aPolyCounts: array[0..0] of DWORD;
    aptl: array[0..0] of TPoint;
  end;
  EMRPOLYPOLYGON = EMRPOLYPOLYLINE;
  EMRPOLYPOLYLINE16 = record
    emr: EMR;
    rclBounds: TRect;
    nPolys: DWORD;
    cpts: DWORD;
    aPolyCounts: array[0..0] of DWORD;
    apts: array[0..0] of POINTS;
  end;
  EMRPOLYPOLYGON16 = EMRPOLYPOLYLINE16;
  EMRPOLYTEXTOUTA = record
    emr: EMR;
    rclBounds: TRect;
    iGraphicsMode: DWORD;
    exScale: FLOAT;
    eyScale: FLOAT;
    cStrings: LONG;
    aemrtext: array[0..0] of EMRTEXT;
  end;
  EMRPOLYTEXTOUTW = EMRPOLYTEXTOUTA;
  EMRREALIZEPALETTE = EMRABORTPATH;
  EMRRECTANGLE = EMRELLIPSE;
  EMRRESIZEPALETTE = record
    emr: EMR;
    ihPal: DWORD;
    cEntries: DWORD;
  end;
  EMRRESTOREDC = record
    emr: EMR;
    iRelative: LONG;
  end;
  EMRROUNDRECT = record
    emr: EMR;
    rclBox: TRect;
    szlCorner: TSize;
  end;
  EMRSAVEDC = EMRABORTPATH;
  EMRSCALEVIEWPORTEXTEX = record
    emr: EMR;
    xNum: LONG;
    xDenom: LONG;
    yNum: LONG;
    yDenom: LONG;
  end;
  EMRSCALEWINDOWEXTEX = EMRSCALEVIEWPORTEXTEX;
  EMRSELECTCLIPPATH = record
    emr: EMR;
    iMode: DWORD;
  end;
  EMRSELECTCOLORSPACE = EMRSETCOLORSPACE;
  EMRSELECTPALETTE = record
    emr: EMR;
    ihPal: DWORD;
  end;
  EMRSETARCDIRECTION = record
    emr: EMR;
    iArcDirection: DWORD;
  end;
  EMRSETBKCOLOR = record
    emr: EMR;
    crColor: COLORREF;
  end;
  EMRSETBKMODE = EMRSELECTCLIPPATH;
  EMRSETVIEWPORTORGEX = record
    emr: EMR;
    ptlOrigin: TPoint;
  end;
  EMRSETBRUSHORGEX = EMRSETVIEWPORTORGEX;
  EMRSETCOLORADJUSTMENT = record
    emr: EMR;
    ColorAdjustment: COLORADJUSTMENT;
  end;
  EMRSETDIBITSTODEVICE = record
    emr: EMR;
    rclBounds: TRect;
    xDest: LONG;
    yDest: LONG;
    xSrc: LONG;
    ySrc: LONG;
    cxSrc: LONG;
    cySrc: LONG;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
    iUsageSrc: DWORD;
    iStartScan: DWORD;
    cScans: DWORD;
  end;
  EMRSETMAPMODE = EMRSELECTCLIPPATH;
  EMRSETMAPPERFLAGS = record
    emr: EMR;
    dwFlags: DWORD;
  end;
  EMRSETMETARGN = EMRABORTPATH;
  EMRSETMITERLIMIT = record
    emr: EMR;
    eMiterLimit: FLOAT;
  end;
  EMRSETPALETTEENTRIES = record
    emr: EMR;
    ihPal: DWORD;
    iStart: DWORD;
    cEntries: DWORD;
    aPalEntries: array[0..0] of PALETTEENTRY;
  end;
  EMRSETPIXELV = record
    emr: EMR;
    ptlPixel: TPoint;
    crColor: COLORREF;
  end;
  EMRSETPOLYFILLMODE = EMRSELECTCLIPPATH;
  EMRSETROP2 = EMRSELECTCLIPPATH;
  EMRSETSTRETCHBLTMODE = EMRSELECTCLIPPATH;
  EMRSETTEXTALIGN = EMRSELECTCLIPPATH;
  EMRSETTEXTCOLOR = EMRSETBKCOLOR;
  EMRSETVIEWPORTEXTEX = record
    emr: EMR;
    szlExtent: TSize;
  end;
  EMRSETWINDOWEXTEX = EMRSETVIEWPORTEXTEX;
  EMRSETWINDOWORGEX = EMRSETVIEWPORTORGEX;
  EMRSETWORLDTRANSFORM = record
    emr: EMR;
    xform: XFORM;
  end;
  EMRSTRETCHBLT = record
    emr: EMR;
    rclBounds: TRect;
    xDest: LONG;
    yDest: LONG;
    cxDest: LONG;
    cyDest: LONG;
    dwRop: DWORD;
    xSrc: LONG;
    ySrc: LONG;
    xformSrc: XFORM;
    crBkColorSrc: COLORREF;
    iUsageSrc: DWORD;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
    cxSrc: LONG;
    cySrc: LONG;
  end;
  EMRSTRETCHDIBITS = record
    emr: EMR;
    rclBounds: TRect;
    xDest: LONG;
    yDest: LONG;
    xSrc: LONG;
    ySrc: LONG;
    cxSrc: LONG;
    cySrc: LONG;
    offBmiSrc: DWORD;
    cbBmiSrc: DWORD;
    offBitsSrc: DWORD;
    cbBitsSrc: DWORD;
    iUsageSrc: DWORD;
    dwRop: DWORD;
    cxDest: LONG;
    cyDest: LONG;
  end;
  EMRSTROKEANDFILLPATH = EMRFILLPATH;
  EMRSTROKEPATH = EMRFILLPATH;
  EMRWIDENPATH = EMRABORTPATH;
  NMHDR = record
    hwndFrom: HWND;
    idFrom: UINT_PTR;
    code: UINT;
  end;
  {$PACKRECORDS 4}
  ENCORRECTTEXT = record
    nmhdr: NMHDR;
    chrg: CHARRANGE;
    seltyp: Word;
  end;
  {$PACKRECORDS C}
  ENDROPFILES = record
    nmhdr: NMHDR;
    hDrop: HANDLE;
    cp: LONG;
    fProtected: BOOL;
  end;
  {$PACKRECORDS 1}
  ENOLEOPFAILED = record
    nmhdr: NMHDR;
    iob: LONG;
    lOper: LONG;
    hr: HRESULT;
  end;
  {$PACKRECORDS C}
  {$PACKRECORDS 1}
  ENPROTECTED = record
    nmhdr: NMHDR;
    msg: UINT;
    wParam: WPARAM;
    lParam: LPARAM;
    chrg: CHARRANGE;
  end;
  {$PACKRECORDS C}
  ENSAVECLIPBOARD = record
    nmhdr: NMHDR;
    cObjectCount: LONG;
    cch: LONG;
  end;
  ENUMLOGFONTA = record
    elfLogFont: LOGFONTA;
    elfFullName: array[0..63] of Byte;
    elfStyle: array[0..31] of Byte;
  end;
  ENUMLOGFONT = ENUMLOGFONTA;
  ENUMLOGFONTEX = ENUMLOGFONTEXA;
  ENUMLOGFONTW = record
    elfLogFont: LOGFONTW;
    elfFullName: array[0..63] of WideChar;
    elfStyle: array[0..31] of WideChar;
  end;
  ENUMRESLANGPROC = ENUMRESLANGPROCA;
  ENUMRESNAMEPROC = ENUMRESNAMEPROCA;
  ENUMRESTYPEPROC = ENUMRESTYPEPROCA;
  EVENTLOGRECORD = record
    Length: DWORD;
    Reserved: DWORD;
    RecordNumber: DWORD;
    TimeGenerated: DWORD;
    TimeWritten: DWORD;
    EventID: DWORD;
    EventType: Word;
    NumStrings: Word;
    EventCategory: Word;
    ReservedFlags: Word;
    ClosingRecordNumber: DWORD;
    StringOffset: DWORD;
    UserSidLength: DWORD;
    UserSidOffset: DWORD;
    DataLength: DWORD;
    DataOffset: DWORD;
  end;
  EVENTMSG = record
    message: UINT;
    paramL: UINT;
    paramH: UINT;
    time: DWORD;
    hwnd: HWND;
  end;
  EXCEPTION_RECORD32 = record
    ExceptionCode: DWORD;
    ExceptionFlags: DWORD;
    ExceptionRecord: DWORD;
    ExceptionAddress: DWORD;
    NumberParameters: DWORD;
    ExceptionInformation: array[0..14] of DWORD;
  end;
  EXCEPTION_RECORD64 = record
    ExceptionCode: DWORD;
    ExceptionFlags: DWORD;
    ExceptionRecord: QWord;
    ExceptionAddress: QWord;
    NumberParameters: DWORD;
    __unusedAlignment: DWORD;
    ExceptionInformation: array[0..14] of QWord;
  end;
  EXTLOGFONTA = record
    elfLogFont: LOGFONTA;
    elfFullName: array[0..63] of Byte;
    elfStyle: array[0..31] of Byte;
    elfVersion: DWORD;
    elfStyleSize: DWORD;
    elfMatch: DWORD;
    elfReserved: DWORD;
    elfVendorId: array[0..3] of Byte;
    elfCulture: DWORD;
    elfPanose: PANOSE;
  end;
  EXTLOGFONT = EXTLOGFONTA;
  FILTERKEYS = record
    cbSize: UINT;
    dwFlags: DWORD;
    iWaitMSec: DWORD;
    iDelayMSec: DWORD;
    iRepeatMSec: DWORD;
    iBounceMSec: DWORD;
  end;
  LPFRHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  FINDREPLACEA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hInstance: HINST;
    Flags: DWORD;
    lpstrFindWhat: LPSTR;
    lpstrReplaceWith: LPSTR;
    wFindWhatLen: Word;
    wReplaceWithLen: Word;
    lCustData: LPARAM;
    lpfnHook: LPFRHOOKPROC;
    lpTemplateName: LPCSTR;
  end;
  FINDREPLACE = FINDREPLACEA;
  FINDTEXTEXA = record
    chrg: CHARRANGE;
    lpstrText: LPCSTR;
    chrgText: CHARRANGE;
  end;
  FINDTEXTEX = FINDTEXTEXA;
  FIND_NAME_BUFFER = record
    length: UCHAR;
    access_control: UCHAR;
    frame_control: UCHAR;
    destination_addr: array[0..5] of UCHAR;
    source_addr: array[0..5] of UCHAR;
    routing_info: array[0..17] of UCHAR;
  end;
  FIND_NAME_HEADER = record
    node_count: Word;
    reserved: UCHAR;
    unique_group: UCHAR;
  end;
  FLASHWINFO = record
    cbSize: UINT;
    hwnd: HWND;
    dwFlags: DWORD;
    uCount: UINT;
    dwTimeout: DWORD;
  end;
  FONTENUMPROC = FONTENUMPROCA;
  FORMATRANGE = record
    _hdc: HDC;
    hdcTarget: HDC;
    rc: TRect;
    rcPage: TRect;
    chrg: CHARRANGE;
  end;
  FORMAT_PARAMETERS = record
    MediaType: MEDIA_TYPE;
    StartCylinderNumber: DWORD;
    EndCylinderNumber: DWORD;
    StartHeadNumber: DWORD;
    EndHeadNumber: DWORD;
  end;
  FORM_INFO_1A = record
    Flags: DWORD;
    pName: LPSTR;
    Size: TSize;
    ImageableArea: TRect;
  end;
  FORM_INFO_1 = FORM_INFO_1A;
  FPO_DATA = record
    ulOffStart: DWORD;
    cbProcSize: DWORD;
    cdwLocals: DWORD;
    cdwParams: Word;
    flags: Word;
  end;
  FXPT16DOT16 = LongInt;
  GET_LENGTH_INFORMATION = record
    Length: LARGE_INTEGER;
  end;
  GRADIENT_RECT = record
    UpperLeft: ULONG;
    LowerRight: ULONG;
  end;
  GRADIENT_TRIANGLE = record
    Vertex1: ULONG;
    Vertex2: ULONG;
    Vertex3: ULONG;
  end;
  GROUP_INFO_2 = record
    grpi2_name: LPWSTR;
    grpi2_comment: LPWSTR;
    grpi2_group_id: DWORD;
    grpi2_attributes: DWORD;
  end;
  GUID = TGUID;
  HDHITTESTINFO = record
    pt: TPoint;
    flags: UINT;
    iItem: LongInt;
  end;
  HD_HITTESTINFO = HDHITTESTINFO;
  PWINDOWPOS = ^WINDOWPOS;
  HDLAYOUT = record
    prc: PRect;
    pwpos: PWINDOWPOS;
  end;
  HD_LAYOUT = HDLAYOUT;
  WINDOWPOS = record
    _hwnd: HWND;
    hwndInsertAfter: HWND;
    x: LongInt;
    y: LongInt;
    cx: LongInt;
    cy: LongInt;
    flags: UINT;
  end;
  HELPWININFOA = record
    wStructSize: LongInt;
    x: LongInt;
    y: LongInt;
    dx: LongInt;
    dy: LongInt;
    wMax: LongInt;
    rgchMember: array[0..1] of AnsiChar;
  end;
  HELPWININFO = HELPWININFOA;
  HELPWININFOW = record
    wStructSize: LongInt;
    x: LongInt;
    y: LongInt;
    dx: LongInt;
    dy: LongInt;
    wMax: LongInt;
    rgchMember: array[0..1] of WideChar;
  end;
  HIGHCONTRASTA = record
    cbSize: UINT;
    dwFlags: DWORD;
    lpszDefaultScheme: LPSTR;
  end;
  HIGHCONTRAST = HIGHCONTRASTA;
  HPROPSHEETPAGE = Pointer;
  HRASCONN = HANDLE;
  HSTR = HANDLE;
  HSZPAIR = record
    hszSvc: HSZ;
    hszTopic: HSZ;
  end;
  HTASK = HANDLE;
  HTREEITEM = Pointer;
  ICMENUMPROC = ICMENUMPROCA;
  ICONMETRICSA = record
    cbSize: UINT;
    iHorzSpacing: LongInt;
    iVertSpacing: LongInt;
    iTitleWrap: LongInt;
    lfFont: LOGFONTA;
  end;
  ICONMETRICS = ICONMETRICSA;
  IMAGEINFO = record
    hbmImage: HBITMAP;
    hbmMask: HBITMAP;
    Unused1: LongInt;
    Unused2: LongInt;
    rcImage: TRect;
  end;
  IMAGE_BOUND_FORWARDER_REF = record
    TimeDateStamp: DWORD;
    OffsetModuleName: Word;
    Reserved: Word;
  end;
  IMAGE_BOUND_IMPORT_DESCRIPTOR = record
    TimeDateStamp: DWORD;
    OffsetModuleName: Word;
    NumberOfModuleForwarderRefs: Word;
  end;
  IMAGE_COFF_SYMBOLS_HEADER = record
    NumberOfSymbols: DWORD;
    LvaToFirstSymbol: DWORD;
    NumberOfLinenumbers: DWORD;
    LvaToFirstLinenumber: DWORD;
    RvaToFirstByteOfCode: DWORD;
    RvaToLastByteOfCode: DWORD;
    RvaToFirstByteOfData: DWORD;
    RvaToLastByteOfData: DWORD;
  end;
  IMAGE_DATA_DIRECTORY = record
    VirtualAddress: DWORD;
    Size: DWORD;
  end;
  IMAGE_DEBUG_DIRECTORY = record
    Characteristics: DWORD;
    TimeDateStamp: DWORD;
    MajorVersion: Word;
    MinorVersion: Word;
    Type_: DWORD;
    SizeOfData: DWORD;
    AddressOfRawData: DWORD;
    PointerToRawData: DWORD;
  end;
  IMAGE_DELAYLOAD_DESCRIPTOR = record
    Attributes: record
      case Integer of
        0: (
          AllAttributes: DWORD;
        );
        1: (
          flags: LongWord;
        );
    end;
    DllNameRVA: DWORD;
    ModuleHandleRVA: DWORD;
    ImportAddressTableRVA: DWORD;
    ImportNameTableRVA: DWORD;
    BoundImportAddressTableRVA: DWORD;
    UnloadInformationTableRVA: DWORD;
    TimeDateStamp: DWORD;
  end;
  IMAGE_DOS_HEADER = record
    e_magic: Word;
    e_cblp: Word;
    e_cp: Word;
    e_crlc: Word;
    e_cparhdr: Word;
    e_minalloc: Word;
    e_maxalloc: Word;
    e_ss: Word;
    e_sp: Word;
    e_csum: Word;
    e_ip: Word;
    e_cs: Word;
    e_lfarlc: Word;
    e_ovno: Word;
    e_res: array[0..3] of Word;
    e_oemid: Word;
    e_oeminfo: Word;
    e_res2: array[0..9] of Word;
    case Integer of
      0: (e_lfanew: LONG);
      1: (_lfanew: LONG);
  end;
  IMAGE_EXPORT_DIRECTORY = record
    Characteristics: DWORD;
    TimeDateStamp: DWORD;
    MajorVersion: Word;
    MinorVersion: Word;
    Name: DWORD;
    Base: DWORD;
    NumberOfFunctions: DWORD;
    NumberOfNames: DWORD;
    AddressOfFunctions: DWORD;
    AddressOfNames: DWORD;
    AddressOfNameOrdinals: DWORD;
  end;
  IMAGE_FILE_HEADER = record
    Machine: Word;
    NumberOfSections: Word;
    TimeDateStamp: DWORD;
    PointerToSymbolTable: DWORD;
    NumberOfSymbols: DWORD;
    SizeOfOptionalHeader: Word;
    Characteristics: Word;
  end;
  IMAGE_FUNCTION_ENTRY = record
    StartingAddress: DWORD;
    EndingAddress: DWORD;
    EndOfPrologue: DWORD;
  end;
  IMAGE_FUNCTION_ENTRY64 = record
    StartingAddress: QWord;
    EndingAddress: QWord;
    case Integer of
      0: (
        EndOfPrologue: QWord;
      );
      1: (
        UnwindInfoAddress: QWord;
      );
  end;
  IMAGE_IMPORT_BY_NAME = record
    Hint: Word;
    Name: array[0..0] of AnsiChar;
  end;
  IMAGE_IMPORT_DESCRIPTOR = record
    case Integer of
      0: (
        Characteristics: DWORD;
        TimeDateStamp: DWORD;
        ForwarderChain: DWORD;
        Name: DWORD;
        FirstThunk: DWORD;
      );
      1: (
        OriginalFirstThunk: DWORD;
      );
  end;
  IMAGE_LOAD_CONFIG_CODE_INTEGRITY = record
    Flags: Word;
    Catalog: Word;
    CatalogOffset: DWORD;
    Reserved: DWORD;
  end;
  IMAGE_LOAD_CONFIG_DIRECTORY64 = record
    Size: DWORD;
    TimeDateStamp: DWORD;
    MajorVersion: Word;
    MinorVersion: Word;
    GlobalFlagsClear: DWORD;
    GlobalFlagsSet: DWORD;
    CriticalSectionDefaultTimeout: DWORD;
    DeCommitFreeBlockThreshold: QWord;
    DeCommitTotalFreeThreshold: QWord;
    LockPrefixTable: QWord;
    MaximumAllocationSize: QWord;
    VirtualMemoryThreshold: QWord;
    ProcessAffinityMask: QWord;
    ProcessHeapFlags: DWORD;
    CSDVersion: Word;
    DependentLoadFlags: Word;
    EditList: QWord;
    SecurityCookie: QWord;
    SEHandlerTable: QWord;
    SEHandlerCount: QWord;
    GuardCFCheckFunctionPointer: QWord;
    GuardCFDispatchFunctionPointer: QWord;
    GuardCFFunctionTable: QWord;
    GuardCFFunctionCount: QWord;
    GuardFlags: DWORD;
    CodeIntegrity: IMAGE_LOAD_CONFIG_CODE_INTEGRITY;
    GuardAddressTakenIatEntryTable: QWord;
    GuardAddressTakenIatEntryCount: QWord;
    GuardLongJumpTargetTable: QWord;
    GuardLongJumpTargetCount: QWord;
    DynamicValueRelocTable: QWord;
    CHPEMetadataPointer: QWord;
    GuardRFFailureRoutine: QWord;
    GuardRFFailureRoutineFunctionPointer: QWord;
    DynamicValueRelocTableOffset: DWORD;
    DynamicValueRelocTableSection: Word;
    Reserved2: Word;
    GuardRFVerifyStackPointerFunctionPointer: QWord;
    HotPatchTableOffset: DWORD;
    Reserved3: DWORD;
    EnclaveConfigurationPointer: QWord;
    VolatileMetadataPointer: QWord;
    GuardEHContinuationTable: QWord;
    GuardEHContinuationCount: QWord;
    GuardXFGCheckFunctionPointer: QWord;
    GuardXFGDispatchFunctionPointer: QWord;
    GuardXFGTableDispatchFunctionPointer: QWord;
    CastGuardOsDeterminedFailureMode: QWord;
    GuardMemcpyFunctionPointer: QWord;
  end;
  IMAGE_LOAD_CONFIG_DIRECTORY = IMAGE_LOAD_CONFIG_DIRECTORY64;
  IMAGE_LOAD_CONFIG_DIRECTORY32 = record
    Size: DWORD;
    TimeDateStamp: DWORD;
    MajorVersion: Word;
    MinorVersion: Word;
    GlobalFlagsClear: DWORD;
    GlobalFlagsSet: DWORD;
    CriticalSectionDefaultTimeout: DWORD;
    DeCommitFreeBlockThreshold: DWORD;
    DeCommitTotalFreeThreshold: DWORD;
    LockPrefixTable: DWORD;
    MaximumAllocationSize: DWORD;
    VirtualMemoryThreshold: DWORD;
    ProcessHeapFlags: DWORD;
    ProcessAffinityMask: DWORD;
    CSDVersion: Word;
    DependentLoadFlags: Word;
    EditList: DWORD;
    SecurityCookie: DWORD;
    SEHandlerTable: DWORD;
    SEHandlerCount: DWORD;
    GuardCFCheckFunctionPointer: DWORD;
    GuardCFDispatchFunctionPointer: DWORD;
    GuardCFFunctionTable: DWORD;
    GuardCFFunctionCount: DWORD;
    GuardFlags: DWORD;
    CodeIntegrity: IMAGE_LOAD_CONFIG_CODE_INTEGRITY;
    GuardAddressTakenIatEntryTable: DWORD;
    GuardAddressTakenIatEntryCount: DWORD;
    GuardLongJumpTargetTable: DWORD;
    GuardLongJumpTargetCount: DWORD;
    DynamicValueRelocTable: DWORD;
    CHPEMetadataPointer: DWORD;
    GuardRFFailureRoutine: DWORD;
    GuardRFFailureRoutineFunctionPointer: DWORD;
    DynamicValueRelocTableOffset: DWORD;
    DynamicValueRelocTableSection: Word;
    Reserved2: Word;
    GuardRFVerifyStackPointerFunctionPointer: DWORD;
    HotPatchTableOffset: DWORD;
    Reserved3: DWORD;
    EnclaveConfigurationPointer: DWORD;
    VolatileMetadataPointer: DWORD;
    GuardEHContinuationTable: DWORD;
    GuardEHContinuationCount: DWORD;
    GuardXFGCheckFunctionPointer: DWORD;
    GuardXFGDispatchFunctionPointer: DWORD;
    GuardXFGTableDispatchFunctionPointer: DWORD;
    CastGuardOsDeterminedFailureMode: DWORD;
    GuardMemcpyFunctionPointer: DWORD;
  end;
  IMAGE_OPTIONAL_HEADER64 = record
    Magic: Word;
    MajorLinkerVersion: Byte;
    MinorLinkerVersion: Byte;
    SizeOfCode: DWORD;
    SizeOfInitializedData: DWORD;
    SizeOfUninitializedData: DWORD;
    AddressOfEntryPoint: DWORD;
    BaseOfCode: DWORD;
    ImageBase: QWord;
    SectionAlignment: DWORD;
    FileAlignment: DWORD;
    MajorOperatingSystemVersion: Word;
    MinorOperatingSystemVersion: Word;
    MajorImageVersion: Word;
    MinorImageVersion: Word;
    MajorSubsystemVersion: Word;
    MinorSubsystemVersion: Word;
    Win32VersionValue: DWORD;
    SizeOfImage: DWORD;
    SizeOfHeaders: DWORD;
    CheckSum: DWORD;
    Subsystem: Word;
    DllCharacteristics: Word;
    SizeOfStackReserve: QWord;
    SizeOfStackCommit: QWord;
    SizeOfHeapReserve: QWord;
    SizeOfHeapCommit: QWord;
    LoaderFlags: DWORD;
    NumberOfRvaAndSizes: DWORD;
    DataDirectory: array[0..15] of IMAGE_DATA_DIRECTORY;
  end;
  IMAGE_NT_HEADERS64 = record
    Signature: DWORD;
    FileHeader: IMAGE_FILE_HEADER;
    OptionalHeader: IMAGE_OPTIONAL_HEADER64;
  end;
  IMAGE_NT_HEADERS = IMAGE_NT_HEADERS64;
  IMAGE_OPTIONAL_HEADER32 = record
    Magic: Word;
    MajorLinkerVersion: Byte;
    MinorLinkerVersion: Byte;
    SizeOfCode: DWORD;
    SizeOfInitializedData: DWORD;
    SizeOfUninitializedData: DWORD;
    AddressOfEntryPoint: DWORD;
    BaseOfCode: DWORD;
    BaseOfData: DWORD;
    ImageBase: DWORD;
    SectionAlignment: DWORD;
    FileAlignment: DWORD;
    MajorOperatingSystemVersion: Word;
    MinorOperatingSystemVersion: Word;
    MajorImageVersion: Word;
    MinorImageVersion: Word;
    MajorSubsystemVersion: Word;
    MinorSubsystemVersion: Word;
    Win32VersionValue: DWORD;
    SizeOfImage: DWORD;
    SizeOfHeaders: DWORD;
    CheckSum: DWORD;
    Subsystem: Word;
    DllCharacteristics: Word;
    SizeOfStackReserve: DWORD;
    SizeOfStackCommit: DWORD;
    SizeOfHeapReserve: DWORD;
    SizeOfHeapCommit: DWORD;
    LoaderFlags: DWORD;
    NumberOfRvaAndSizes: DWORD;
    DataDirectory: array[0..15] of IMAGE_DATA_DIRECTORY;
  end;
  IMAGE_NT_HEADERS32 = record
    Signature: DWORD;
    FileHeader: IMAGE_FILE_HEADER;
    OptionalHeader: IMAGE_OPTIONAL_HEADER32;
  end;
  IMAGE_OPTIONAL_HEADER = IMAGE_OPTIONAL_HEADER64;
  IMAGE_ROM_OPTIONAL_HEADER = record
    Magic: Word;
    MajorLinkerVersion: Byte;
    MinorLinkerVersion: Byte;
    SizeOfCode: DWORD;
    SizeOfInitializedData: DWORD;
    SizeOfUninitializedData: DWORD;
    AddressOfEntryPoint: DWORD;
    BaseOfCode: DWORD;
    BaseOfData: DWORD;
    BaseOfBss: DWORD;
    GprMask: DWORD;
    CprMask: array[0..3] of DWORD;
    GpValue: DWORD;
  end;
  IMAGE_ROM_HEADERS = record
    FileHeader: IMAGE_FILE_HEADER;
    OptionalHeader: IMAGE_ROM_OPTIONAL_HEADER;
  end;
  IMAGE_SECTION_HEADER = record
    Name: array[0..7] of Byte;
    Misc: record
      case Integer of
        0: (
          PhysicalAddress: DWORD;
        );
        1: (
          VirtualSize: DWORD;
        );
    end;
    VirtualAddress: DWORD;
    SizeOfRawData: DWORD;
    PointerToRawData: DWORD;
    PointerToRelocations: DWORD;
    PointerToLinenumbers: DWORD;
    NumberOfRelocations: Word;
    NumberOfLinenumbers: Word;
    Characteristics: DWORD;
  end;
  IMAGE_THUNK_DATA64 = record
    u1: record
      case Integer of
        0: (
          ForwarderString: QWord;
        );
        1: (
          _Function: QWord;
        );
        2: (
          Ordinal: QWord;
        );
        3: (
          AddressOfData: QWord;
        );
    end;
  end;
  IMAGE_THUNK_DATA = IMAGE_THUNK_DATA64;
  IMAGE_THUNK_DATA32 = record
    u1: record
      case Integer of
        0: (
          ForwarderString: DWORD;
        );
        1: (
          _Function: DWORD;
        );
        2: (
          Ordinal: DWORD;
        );
        3: (
          AddressOfData: DWORD;
        );
    end;
  end;
  IMAGE_TLS_DIRECTORY64 = record
    StartAddressOfRawData: QWord;
    EndAddressOfRawData: QWord;
    AddressOfIndex: QWord;
    AddressOfCallBacks: QWord;
    SizeOfZeroFill: DWORD;
    Characteristics: DWORD;
  end;
  IMAGE_TLS_DIRECTORY = IMAGE_TLS_DIRECTORY64;
  IMAGE_TLS_DIRECTORY32 = record
    StartAddressOfRawData: DWORD;
    EndAddressOfRawData: DWORD;
    AddressOfIndex: DWORD;
    AddressOfCallBacks: DWORD;
    SizeOfZeroFill: DWORD;
    Characteristics: DWORD;
  end;
  JOB_INFO_1A = record
    JobId: DWORD;
    pPrinterName: LPSTR;
    pMachineName: LPSTR;
    pUserName: LPSTR;
    pDocument: LPSTR;
    pDatatype: LPSTR;
    pStatus: LPSTR;
    Status: DWORD;
    Priority: DWORD;
    Position: DWORD;
    TotalPages: DWORD;
    PagesPrinted: DWORD;
    Submitted: SYSTEMTIME;
  end;
  JOB_INFO_1 = JOB_INFO_1A;
  JOB_INFO_2A = record
    JobId: DWORD;
    pPrinterName: LPSTR;
    pMachineName: LPSTR;
    pUserName: LPSTR;
    pDocument: LPSTR;
    pNotifyName: LPSTR;
    pDatatype: LPSTR;
    pPrintProcessor: LPSTR;
    pParameters: LPSTR;
    pDriverName: LPSTR;
    pDevMode: LPDEVMODEA;
    pStatus: LPSTR;
    pSecurityDescriptor: PSECURITY_DESCRIPTOR;
    Status: DWORD;
    Priority: DWORD;
    Position: DWORD;
    StartTime: DWORD;
    UntilTime: DWORD;
    TotalPages: DWORD;
    Size: DWORD;
    Submitted: SYSTEMTIME;
    Time: DWORD;
    PagesPrinted: DWORD;
  end;
  JOB_INFO_2 = JOB_INFO_2A;
  LANA_ENUM = record
    length: UCHAR;
    lana: array[0..254] of UCHAR;
  end;
  LDT_ENTRY = record
    LimitLow: Word;
    BaseLow: Word;
    HighWord: record
      case Integer of
        0: (
          Bytes: record
            BaseMid: Byte;
            Flags1: Byte;
            Flags2: Byte;
            BaseHi: Byte;
          end;
        );
        1: (
          Bits: record
            flag0: LongWord;
          end;
        );
    end;
  end;
  LOCALESIGNATURE = record
    lsUsb: array[0..3] of DWORD;
    lsCsbDefault: array[0..1] of DWORD;
    lsCsbSupported: array[0..1] of DWORD;
  end;
  LOCALE_ENUMPROC = LOCALE_ENUMPROCA;
  LOCALGROUP_INFO_0 = record
    lgrpi0_name: LPWSTR;
  end;
  LOCALGROUP_MEMBERS_INFO_0 = record
    lgrmi0_sid: PSID;
  end;
  LOCALGROUP_MEMBERS_INFO_3 = record
    lgrmi3_domainandname: LPWSTR;
  end;
  LOGCOLORSPACE = LOGCOLORSPACEA;
  LOGFONT = LOGFONTA;
  LONG64 = Int64;
  LONGLONG = Int64;
  LPANIMATIONINFO = ^ANIMATIONINFO;
  LPBITMAP = ^BITMAP;
  LPBITMAPCOREINFO = ^BITMAPCOREINFO;
  LPBITMAPINFOHEADER = ^BITMAPINFOHEADER;
  LPBITMAPV4HEADER = Pointer;
  LPBROWSEINFO = LPBROWSEINFOA;
  LPCANDIDATEFORM = ^CANDIDATEFORM;
  LPCANDIDATELIST = ^CANDIDATELIST;
  LPCCHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  LPCDLGTEMPLATE = LPCDLGTEMPLATEA;
  LPCFHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  LPCHOOSECOLORA = ^CHOOSECOLORA;
  LPCHOOSECOLOR = LPCHOOSECOLORA;
  CHOOSECOLORA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hInstance: HWND;
    rgbResult: COLORREF;
    lpCustColors: PCOLORREF;
    Flags: DWORD;
    lCustData: LPARAM;
    lpfnHook: LPCCHOOKPROC;
    lpTemplateName: LPCSTR;
  end;
  LPCHOOSEFONTA = ^CHOOSEFONTA;
  LPCHOOSEFONT = LPCHOOSEFONTA;
  CHOOSEFONTA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hDC: HDC;
    lpLogFont: LPLOGFONTA;
    iPointSize: LongInt;
    Flags: DWORD;
    rgbColors: COLORREF;
    lCustData: LPARAM;
    lpfnHook: LPCFHOOKPROC;
    lpTemplateName: LPCSTR;
    hInstance: HINST;
    lpszStyle: LPSTR;
    nFontType: Word;
    ___MISSING_ALIGNMENT__: Word;
    nSizeMin: LongInt;
    nSizeMax: LongInt;
  end;
  LPCIEXYZ = ^CIEXYZ;
  LPCIEXYZTRIPLE = ^CIEXYZTRIPLE;
  LPCLIENTCREATESTRUCT = ^CLIENTCREATESTRUCT;
  LPCLSID = PGUID;
  LPCMENUITEMINFO = LPCMENUITEMINFOA;
  LPCMINVOKECOMMANDINFO = ^CMINVOKECOMMANDINFO;
  LPCOLORMAP = ^COLORMAP;
  LPCOLORREF = PDWORD;
  LPCOMPOSITIONFORM = ^COMPOSITIONFORM;
  LPCONNECTDLGSTRUCT = LPCONNECTDLGSTRUCTA;
  LPCPINFOEX = LPCPINFOEXA;
  LPCPROPSHEETHEADERA = ^PROPSHEETHEADERA;
  LPCPROPSHEETHEADER = LPCPROPSHEETHEADERA;
  LPCPROPSHEETPAGEA_V3 = ^PROPSHEETPAGEA_V3;
  LPCPROPSHEETPAGEA = LPCPROPSHEETPAGEA_V3;
  PFNPROPSHEETCALLBACK = function(p1: HWND; p2: UINT; p3: LPARAM): LongInt; stdcall;
  PHPROPSHEETPAGE = ^HPROPSHEETPAGE;
  PROPSHEETHEADERA = record
    dwSize: DWORD;
    dwFlags: DWORD;
    hwndParent: HWND;
    hInstance: HINST;
    case Integer of
      1: (
        pszIcon: LPCSTR;
        pszCaption: LPCSTR;
        nPages: UINT;
        case Integer of
          1: (
            pStartPage: LPCSTR;
            case Integer of
              0: (
                ppsp: LPCPROPSHEETPAGEA;
                pfnCallback: PFNPROPSHEETCALLBACK;
                case Integer of
                  1: (
                    pszbmWatermark: LPCSTR;
                    hplWatermark: HPALETTE;
                    case Integer of
                      0: (
                        hbmHeader: HBITMAP;
                      );
                      1: (
                        pszbmHeader: LPCSTR;
                      );
                  );
                  0: (
                    hbmWatermark: HBITMAP;
                  );
              );
              1: (
                phpage: PHPROPSHEETPAGE;
              );
          );
          0: (
            nStartPage: UINT;
          );
      );
      0: (
        hIcon: HICON;
      );
  end;
  LPFNPSPCALLBACKA = FARPROC;
  PROPSHEETPAGE_RESOURCE = LPCDLGTEMPLATE;
  PROPSHEETPAGEA_V3 = record
    dwSize: DWORD;
    dwFlags: DWORD;
    hInstance: HINST;
    case Integer of
      0: (
        pszTemplate: LPCSTR;
        case Integer of
          1: (
            pszIcon: LPCSTR;
            pszTitle: LPCSTR;
            pfnDlgProc: DLGPROC;
            lParam: LPARAM;
            pfnCallback: LPFNPSPCALLBACKA;
            pcRefParent: PUINT;
            pszHeaderTitle: LPCSTR;
            pszHeaderSubTitle: LPCSTR;
            hActCtx: HANDLE;
          );
          0: (
            hIcon: HICON;
          );
      );
      1: (
        pResource: PROPSHEETPAGE_RESOURCE;
      );
  end;
  LPCPROPSHEETHEADERW = ^PROPSHEETHEADERW;
  LPCPROPSHEETPAGEW_V3 = ^PROPSHEETPAGEW_V3;
  LPCPROPSHEETPAGEW = LPCPROPSHEETPAGEW_V3;
  PROPSHEETHEADERW = record
    dwSize: DWORD;
    dwFlags: DWORD;
    hwndParent: HWND;
    hInstance: HINST;
    case Integer of
      1: (
        pszIcon: LPCWSTR;
        pszCaption: LPCWSTR;
        nPages: UINT;
        case Integer of
          1: (
            pStartPage: LPCWSTR;
            case Integer of
              0: (
                ppsp: LPCPROPSHEETPAGEW;
                pfnCallback: PFNPROPSHEETCALLBACK;
                case Integer of
                  1: (
                    pszbmWatermark: LPCWSTR;
                    hplWatermark: HPALETTE;
                    case Integer of
                      0: (
                        hbmHeader: HBITMAP;
                      );
                      1: (
                        pszbmHeader: LPCWSTR;
                      );
                  );
                  0: (
                    hbmWatermark: HBITMAP;
                  );
              );
              1: (
                phpage: PHPROPSHEETPAGE;
              );
          );
          0: (
            nStartPage: UINT;
          );
      );
      0: (
        hIcon: HICON;
      );
  end;
  LPFNPSPCALLBACKW = FARPROC;
  PROPSHEETPAGEW_V3 = record
    dwSize: DWORD;
    dwFlags: DWORD;
    hInstance: HINST;
    case Integer of
      0: (
        pszTemplate: LPCWSTR;
        case Integer of
          1: (
            pszIcon: LPCWSTR;
            pszTitle: LPCWSTR;
            pfnDlgProc: DLGPROC;
            lParam: LPARAM;
            pfnCallback: LPFNPSPCALLBACKW;
            pcRefParent: PUINT;
            pszHeaderTitle: LPCWSTR;
            pszHeaderSubTitle: LPCWSTR;
            hActCtx: HANDLE;
          );
          0: (
            hIcon: HICON;
          );
      );
      1: (
        pResource: PROPSHEETPAGE_RESOURCE;
      );
  end;
  LPCPROPSHEETPAGE = LPCPROPSHEETPAGEA;
  LPCREATESTRUCTA = ^CREATESTRUCTA;
  LPCREATESTRUCT = LPCREATESTRUCTA;
  PRTL_CRITICAL_SECTION_DEBUG = ^RTL_CRITICAL_SECTION_DEBUG;
  LPCRITICAL_SECTION_DEBUG = PRTL_CRITICAL_SECTION_DEBUG;
  LPCSHITEMID = ^SHITEMID;
  LPCTBBUTTON = ^TBBUTTON;
  TBBUTTON = record
    iBitmap: LongInt;
    idCommand: LongInt;
    fsState: Byte;
    fsStyle: Byte;
    bReserved: array[0..5] of Byte;
    dwData: DWORD_PTR;
    iString: INT_PTR;
  end;
  LPCURSORSHAPE = ^CURSORSHAPE;
  LPCVOID = Pointer;
  LPCOMBOBOXINFO = ^COMBOBOXINFO;
  LPDEVMODE = LPDEVMODEA;
  LPDEVNAMES = ^DEVNAMES;
  LPDISCDLGSTRUCT = LPDISCDLGSTRUCTA;
  LPDLGITEMTEMPLATEA = ^DLGITEMTEMPLATE;
  LPDLGITEMTEMPLATE = LPDLGITEMTEMPLATEA;
  LPDLGTEMPLATEA = ^DLGTEMPLATE;
  LPDLGTEMPLATE = LPDLGTEMPLATEA;
  LPDRAGLISTINFO = ^DRAGLISTINFO;
  LPDRAWITEMSTRUCT = ^DRAWITEMSTRUCT;
  LPENHMETARECORD = ^ENHMETARECORD;
  LPENUM_SERVICE_STATUS = LPENUM_SERVICE_STATUSA;
  PEXCEPTION_POINTERS = ^EXCEPTION_POINTERS;
  LPEXCEPTION_POINTERS = PEXCEPTION_POINTERS;
  LPEXTLOGFONTA = ^EXTLOGFONTA;
  LPEXTLOGFONT = LPEXTLOGFONTA;
  LPEXTLOGFONTW = ^EXTLOGFONTW;
  LPFINDREPLACEA = ^FINDREPLACEA;
  LPFINDREPLACE = LPFINDREPLACEA;
  LPFNADDPROPSHEETPAGE = function(p1: HPROPSHEETPAGE; p2: LPARAM): BOOL; stdcall;
  LPFNADDPROPSHEETPAGES = function(p1: Pointer; p2: LPFNADDPROPSHEETPAGE; p3: LPARAM): BOOL; stdcall;
  LPFNPSPCALLBACK = LPFNPSPCALLBACKA;
  LPFXPT16DOT16 = PLongInt;
  LPFXPT2DOT30 = PLongInt;
  LPGCP_RESULTS = LPGCP_RESULTSA;
  LPGRADIENT_RECT = ^GRADIENT_RECT;
  LPGRADIENT_TRIANGLE = ^GRADIENT_TRIANGLE;
  LPGUID = PGUID;
  LPHARDWAREINPUT = ^HARDWAREINPUT;
  LPHIGHCONTRASTA = ^HIGHCONTRASTA;
  LPHIGHCONTRAST = LPHIGHCONTRASTA;
  LPICONMETRICSA = ^ICONMETRICSA;
  LPICONMETRICS = LPICONMETRICSA;
  LPIDA = ^CIDA;
  LPKEYBDINPUT = ^KEYBDINPUT;
  LPLOCALGROUP_INFO_0 = ^LOCALGROUP_INFO_0;
  LPLOGCOLORSPACE = LPLOGCOLORSPACEA;
  LPLOGFONT = LPLOGFONTA;
  LPLOGPALETTE = ^LOGPALETTE;
  LPMDICREATESTRUCTA = ^MDICREATESTRUCTA;
  LPMDICREATESTRUCT = LPMDICREATESTRUCTA;
  MDICREATESTRUCTA = record
    szClass: LPCSTR;
    szTitle: LPCSTR;
    hOwner: HANDLE;
    x: LongInt;
    y: LongInt;
    cx: LongInt;
    cy: LongInt;
    style: DWORD;
    lParam: LPARAM;
  end;
  LPMEASUREITEMSTRUCT = ^MEASUREITEMSTRUCT;
  MEASUREITEMSTRUCT = record
    CtlType: UINT;
    CtlID: UINT;
    itemID: UINT;
    itemWidth: UINT;
    itemHeight: UINT;
    itemData: ULONG_PTR;
  end;
  LPMENUBARINFO = ^MENUBARINFO;
  LPMENUITEMINFO = LPMENUITEMINFOA;
  LPMENUTEMPLATEA = Pointer;
  LPMENUTEMPLATE = LPMENUTEMPLATEA;
  LPMETAFILEPICT = ^METAFILEPICT;
  LPMINIMIZEDMETRICS = ^MINIMIZEDMETRICS;
  MINIMIZEDMETRICS = record
    cbSize: UINT;
    iWidth: LongInt;
    iHorzGap: LongInt;
    iVertGap: LongInt;
    iArrange: LongInt;
  end;
  LPMODEMDEVCAPS = ^MODEMDEVCAPS;
  MODEMDEVCAPS = record
    dwActualSize: DWORD;
    dwRequiredSize: DWORD;
    dwDevSpecificOffset: DWORD;
    dwDevSpecificSize: DWORD;
    dwModemProviderVersion: DWORD;
    dwModemManufacturerOffset: DWORD;
    dwModemManufacturerSize: DWORD;
    dwModemModelOffset: DWORD;
    dwModemModelSize: DWORD;
    dwModemVersionOffset: DWORD;
    dwModemVersionSize: DWORD;
    dwDialOptions: DWORD;
    dwCallSetupFailTimer: DWORD;
    dwInactivityTimeout: DWORD;
    dwSpeakerVolume: DWORD;
    dwSpeakerMode: DWORD;
    dwModemOptions: DWORD;
    dwMaxDTERate: DWORD;
    dwMaxDCERate: DWORD;
    abVariablePortion: array[0..0] of Byte;
  end;
  LPMODEMSETTINGS = ^MODEMSETTINGS;
  MODEMSETTINGS = record
    dwActualSize: DWORD;
    dwRequiredSize: DWORD;
    dwDevSpecificOffset: DWORD;
    dwDevSpecificSize: DWORD;
    dwCallSetupFailTimer: DWORD;
    dwInactivityTimeout: DWORD;
    dwSpeakerVolume: DWORD;
    dwSpeakerMode: DWORD;
    dwPreferredModemOptions: DWORD;
    dwNegotiatedModemOptions: DWORD;
    dwNegotiatedDCERate: DWORD;
    abVariablePortion: array[0..0] of Byte;
  end;
  LPMOUSEHOOKSTRUCT = ^MOUSEHOOKSTRUCT;
  MOUSEHOOKSTRUCT = record
    pt: TPoint;
    hwnd: HWND;
    wHitTestCode: UINT;
    dwExtraInfo: ULONG_PTR;
  end;
  LPMOUSEINPUT = ^MOUSEINPUT;
  LPMSGBOXPARAMSA = ^MSGBOXPARAMSA;
  LPMSGBOXPARAMS = LPMSGBOXPARAMSA;
  LPMSGBOXPARAMSW = ^MSGBOXPARAMSW;
  LPNETRESOURCE = LPNETRESOURCEA;
  LPNEWTEXTMETRICA = ^NEWTEXTMETRICA;
  LPNEWTEXTMETRIC = LPNEWTEXTMETRICA;
  NEWTEXTMETRICA = record
    tmHeight: LONG;
    tmAscent: LONG;
    tmDescent: LONG;
    tmInternalLeading: LONG;
    tmExternalLeading: LONG;
    tmAveCharWidth: LONG;
    tmMaxCharWidth: LONG;
    tmWeight: LONG;
    tmOverhang: LONG;
    tmDigitizedAspectX: LONG;
    tmDigitizedAspectY: LONG;
    tmFirstChar: Byte;
    tmLastChar: Byte;
    tmDefaultChar: Byte;
    tmBreakChar: Byte;
    tmItalic: Byte;
    tmUnderlined: Byte;
    tmStruckOut: Byte;
    tmPitchAndFamily: Byte;
    tmCharSet: Byte;
    ntmFlags: DWORD;
    ntmSizeEM: UINT;
    ntmCellHeight: UINT;
    ntmAvgWidth: UINT;
  end;
  LPNEWTEXTMETRICW = ^NEWTEXTMETRICW;
  NEWTEXTMETRICW = record
    tmHeight: LONG;
    tmAscent: LONG;
    tmDescent: LONG;
    tmInternalLeading: LONG;
    tmExternalLeading: LONG;
    tmAveCharWidth: LONG;
    tmMaxCharWidth: LONG;
    tmWeight: LONG;
    tmOverhang: LONG;
    tmDigitizedAspectX: LONG;
    tmDigitizedAspectY: LONG;
    tmFirstChar: WideChar;
    tmLastChar: WideChar;
    tmDefaultChar: WideChar;
    tmBreakChar: WideChar;
    tmItalic: Byte;
    tmUnderlined: Byte;
    tmStruckOut: Byte;
    tmPitchAndFamily: Byte;
    tmCharSet: Byte;
    ntmFlags: DWORD;
    ntmSizeEM: UINT;
    ntmCellHeight: UINT;
    ntmAvgWidth: UINT;
  end;
  LPNONCLIENTMETRICSA = ^NONCLIENTMETRICSA;
  LPNONCLIENTMETRICS = LPNONCLIENTMETRICSA;
  NONCLIENTMETRICSA = record
    cbSize: UINT;
    iBorderWidth: LongInt;
    iScrollWidth: LongInt;
    iScrollHeight: LongInt;
    iCaptionWidth: LongInt;
    iCaptionHeight: LongInt;
    lfCaptionFont: LOGFONTA;
    iSmCaptionWidth: LongInt;
    iSmCaptionHeight: LongInt;
    lfSmCaptionFont: LOGFONTA;
    iMenuWidth: LongInt;
    iMenuHeight: LongInt;
    lfMenuFont: LOGFONTA;
    lfStatusFont: LOGFONTA;
    lfMessageFont: LOGFONTA;
    iPaddedBorderWidth: LongInt;
  end;
  LPOFNHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  LPOFNOTIFYA = ^OFNOTIFYA;
  LPOFNOTIFY = LPOFNOTIFYA;
  LPOPENFILENAMEA = ^OPENFILENAMEA;
  OFNOTIFYA = record
    hdr: NMHDR;
    lpOFN: LPOPENFILENAMEA;
    pszFile: LPSTR;
  end;
  OPENFILENAMEA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hInstance: HINST;
    lpstrFilter: LPCSTR;
    lpstrCustomFilter: LPSTR;
    nMaxCustFilter: DWORD;
    nFilterIndex: DWORD;
    lpstrFile: LPSTR;
    nMaxFile: DWORD;
    lpstrFileTitle: LPSTR;
    nMaxFileTitle: DWORD;
    lpstrInitialDir: LPCSTR;
    lpstrTitle: LPCSTR;
    Flags: DWORD;
    nFileOffset: Word;
    nFileExtension: Word;
    lpstrDefExt: LPCSTR;
    lCustData: LPARAM;
    lpfnHook: LPOFNHOOKPROC;
    lpTemplateName: LPCSTR;
    pvReserved: Pointer;
    dwReserved: DWORD;
    FlagsEx: DWORD;
  end;
  LPOPENFILENAME = LPOPENFILENAMEA;
  LPOPENFILENAME_NT4A = ^OPENFILENAME_NT4A;
  LPOPENFILENAME_NT4 = LPOPENFILENAME_NT4A;
  OPENFILENAME_NT4A = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hInstance: HINST;
    lpstrFilter: LPCSTR;
    lpstrCustomFilter: LPSTR;
    nMaxCustFilter: DWORD;
    nFilterIndex: DWORD;
    lpstrFile: LPSTR;
    nMaxFile: DWORD;
    lpstrFileTitle: LPSTR;
    nMaxFileTitle: DWORD;
    lpstrInitialDir: LPCSTR;
    lpstrTitle: LPCSTR;
    Flags: DWORD;
    nFileOffset: Word;
    nFileExtension: Word;
    lpstrDefExt: LPCSTR;
    lCustData: LPARAM;
    lpfnHook: LPOFNHOOKPROC;
    lpTemplateName: LPCSTR;
  end;
  LPOSVERSIONINFO = LPOSVERSIONINFOA;
  LPOUTLINETEXTMETRIC = LPOUTLINETEXTMETRICA;
  LPPAGEPAINTHOOK = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  LPPAGESETUPDLGA = ^PAGESETUPDLGA;
  LPPAGESETUPDLG = LPPAGESETUPDLGA;
  LPPAGESETUPHOOK = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  PAGESETUPDLGA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hDevMode: HGLOBAL;
    hDevNames: HGLOBAL;
    Flags: DWORD;
    ptPaperSize: TPoint;
    rtMinMargin: TRect;
    rtMargin: TRect;
    hInstance: HINST;
    lCustData: LPARAM;
    lpfnPageSetupHook: LPPAGESETUPHOOK;
    lpfnPagePaintHook: LPPAGEPAINTHOOK;
    lpPageSetupTemplateName: LPCSTR;
    hPageSetupTemplate: HGLOBAL;
  end;
  LPPRINTDLGA = ^PRINTDLGA;
  LPPRINTDLG = LPPRINTDLGA;
  LPPRINTHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  LPSETUPHOOKPROC = function(p1: HWND; p2: UINT; p3: WPARAM; p4: LPARAM): UINT_PTR; stdcall;
  PRINTDLGA = record
    lStructSize: DWORD;
    hwndOwner: HWND;
    hDevMode: HGLOBAL;
    hDevNames: HGLOBAL;
    hDC: HDC;
    Flags: DWORD;
    nFromPage: Word;
    nToPage: Word;
    nMinPage: Word;
    nMaxPage: Word;
    nCopies: Word;
    hInstance: HINST;
    lCustData: LPARAM;
    lpfnPrintHook: LPPRINTHOOKPROC;
    lpfnSetupHook: LPSETUPHOOKPROC;
    lpPrintTemplateName: LPCSTR;
    lpSetupTemplateName: LPCSTR;
    hPrintTemplate: HGLOBAL;
    hSetupTemplate: HGLOBAL;
  end;
  LPPRINTER_INFO_1A = ^PRINTER_INFO_1A;
  LPPRINTER_INFO_1 = LPPRINTER_INFO_1A;
  PRINTER_INFO_1A = record
    Flags: DWORD;
    pDescription: LPSTR;
    pName: LPSTR;
    pComment: LPSTR;
  end;
  LPPROPSHEETHEADERA = ^PROPSHEETHEADERA;
  LPPROPSHEETHEADER = LPPROPSHEETHEADERA;
  LPPROPSHEETHEADERW = ^PROPSHEETHEADERW;
  LPPROPSHEETPAGEA_V3 = ^PROPSHEETPAGEA_V3;
  LPPROPSHEETPAGEA = LPPROPSHEETPAGEA_V3;
  LPPROPSHEETPAGE = LPPROPSHEETPAGEA;
  LPPSHNOTIFY = ^PSHNOTIFY;
  PSHNOTIFY = record
    hdr: NMHDR;
    lParam: LPARAM;
  end;
  LPQUERY_SERVICE_CONFIG = LPQUERY_SERVICE_CONFIGA;
  LPQUERY_SERVICE_LOCK_STATUS = LPQUERY_SERVICE_LOCK_STATUSA;
  LPRAWHID = ^RAWHID;
  LPRAWINPUT = ^RAWINPUT;
  LPRAWINPUTDEVICE = ^RAWINPUTDEVICE;
  LPRAWINPUTHEADER = ^RAWINPUTHEADER;
  LPRAWKEYBOARD = ^RAWKEYBOARD;
  LPRAWMOUSE = ^RAWMOUSE;
  LPRID_DEVICE_INFO = ^RID_DEVICE_INFO;
  RID_DEVICE_INFO_MOUSE = record
    dwId: DWORD;
    dwNumberOfButtons: DWORD;
    dwSampleRate: DWORD;
    fHasHorizontalWheel: BOOL;
  end;
  RID_DEVICE_INFO_KEYBOARD = record
    dwType: DWORD;
    dwSubType: DWORD;
    dwKeyboardMode: DWORD;
    dwNumberOfFunctionKeys: DWORD;
    dwNumberOfIndicators: DWORD;
    dwNumberOfKeysTotal: DWORD;
  end;
  RID_DEVICE_INFO_HID = record
    dwVendorId: DWORD;
    dwProductId: DWORD;
    dwVersionNumber: DWORD;
    usUsagePage: USHORT;
    usUsage: USHORT;
  end;
  RID_DEVICE_INFO = record
    cbSize: DWORD;
    dwType: DWORD;
    case Integer of
      0: (
        mouse: RID_DEVICE_INFO_MOUSE;
      );
      1: (
        keyboard: RID_DEVICE_INFO_KEYBOARD;
      );
      2: (
        hid: RID_DEVICE_INFO_HID;
      );
  end;
  LPSC_HANDLE = ^SC_HANDLE;
  LPSERIALKEYSA = ^SERIALKEYSA;
  LPSERIALKEYS = LPSERIALKEYSA;
  SERIALKEYSA = record
    cbSize: UINT;
    dwFlags: DWORD;
    lpszActivePort: LPSTR;
    lpszPort: LPSTR;
    iBaudRate: UINT;
    iPortState: UINT;
    iActive: UINT;
  end;
  LPSERVICE_MAIN_FUNCTION = LPSERVICE_MAIN_FUNCTIONA;
  LPSERVICE_TABLE_ENTRYA = ^SERVICE_TABLE_ENTRYA;
  LPSERVICE_TABLE_ENTRY = LPSERVICE_TABLE_ENTRYA;
  LPSERVICE_TABLE_ENTRYW = ^SERVICE_TABLE_ENTRYW;
  LPSHFILEOPSTRUCT = LPSHFILEOPSTRUCTA;
  LPSHITEMID = ^SHITEMID;
  LPSHNAMEMAPPINGA = ^SHNAMEMAPPINGA;
  LPSHNAMEMAPPING = LPSHNAMEMAPPINGA;
  SHNAMEMAPPINGA = record
    pszOldPath: LPSTR;
    pszNewPath: LPSTR;
    cchOldPath: LongInt;
    cchNewPath: LongInt;
  end;
  LPSIZEL = PSize;
  LPSOUNDSENTRYA = ^SOUNDSENTRYA;
  LPSOUNDSENTRY = LPSOUNDSENTRYA;
  SOUNDSENTRYA = record
    cbSize: UINT;
    dwFlags: DWORD;
    iFSTextEffect: DWORD;
    iFSTextEffectMSec: DWORD;
    iFSTextEffectColorBits: DWORD;
    iFSGrafEffect: DWORD;
    iFSGrafEffectMSec: DWORD;
    iFSGrafEffectColor: DWORD;
    iWindowsEffect: DWORD;
    iWindowsEffectMSec: DWORD;
    lpszWindowsEffectDLL: LPSTR;
    iWindowsEffectOrdinal: DWORD;
  end;
  LPSTARTUPINFO = LPSTARTUPINFOA;
  LPSTICKYKEYS = ^STICKYKEYS;
  STICKYKEYS = record
    cbSize: UINT;
    dwFlags: DWORD;
  end;
  LPSTRRET = ^STRRET;
  STRRET = record
    uType: UINT;
    case Integer of
      0: (
        pOleStr: LPWSTR;
      );
      1: (
        uOffset: UINT;
      );
      2: (
        cStr: array[0..259] of AnsiChar;
      );
  end;
  LPSTYLEBUFA = ^STYLEBUFA;
  LPSTYLEBUF = LPSTYLEBUFA;
  STYLEBUFA = record
    dwStyle: DWORD;
    szDescription: array[0..31] of AnsiChar;
  end;
  LPSTYLESTRUCT = ^STYLESTRUCT;
  STYLESTRUCT = record
    styleOld: DWORD;
    styleNew: DWORD;
  end;
  LPSYSTEM_POWER_STATUS = ^SYSTEM_POWER_STATUS;
  LPTBADDBITMAP = ^TBADDBITMAP;
  TBADDBITMAP = record
    hInst: HINST;
    nID: UINT_PTR;
  end;
  LPTBBUTTON = ^TBBUTTON;
  LPTCH = LPSTR;
  LPTEXTMETRIC = LPTEXTMETRICA;
  LPNMTTDISPINFOA = ^NMTTDISPINFOA;
  LPTOOLTIPTEXTA = LPNMTTDISPINFOA;
  NMTTDISPINFOA = record
    hdr: NMHDR;
    lpszText: LPSTR;
    szText: array[0..79] of AnsiChar;
    hinst: HINST;
    uFlags: UINT;
    lParam: LPARAM;
  end;
  LPNMTTDISPINFOW = ^NMTTDISPINFOW;
  LPTOOLTIPTEXTW = LPNMTTDISPINFOW;
  NMTTDISPINFOW = record
    hdr: NMHDR;
    lpszText: LPWSTR;
    szText: array[0..79] of WideChar;
    hinst: HINST;
    uFlags: UINT;
    lParam: LPARAM;
  end;
  LPTRIVERTEX = ^TRIVERTEX;
  LPTSTR = LPSTR;
  LPTTPOLYCURVE = ^TTPOLYCURVE;
  POINTFX = record
    x: FIXED;
    y: FIXED;
  end;
  TTPOLYCURVE = record
    wType: Word;
    cpfx: Word;
    apfx: array[0..0] of POINTFX;
  end;
  LPTTPOLYGONHEADER = ^TTPOLYGONHEADER;
  TTPOLYGONHEADER = record
    cb: DWORD;
    dwType: DWORD;
    pfxStart: POINTFX;
  end;
  LPTVHITTESTINFO = ^TVHITTESTINFO;
  LPTV_HITTESTINFO = LPTVHITTESTINFO;
  TVHITTESTINFO = record
    pt: TPoint;
    flags: UINT;
    hItem: HTREEITEM;
  end;
  LPTVSORTCB = ^TVSORTCB;
  LPTV_SORTCB = LPTVSORTCB;
  PFNTVCOMPARE = function(p1: LPARAM; p2: LPARAM; p3: LPARAM): LongInt; stdcall;
  TVSORTCB = record
    hParent: HTREEITEM;
    lpfnCompare: PFNTVCOMPARE;
    lParam: LPARAM;
  end;
  LPUSER_INFO_0 = ^USER_INFO_0;
  USER_INFO_0 = record
    usri0_name: LPWSTR;
  end;
  LPUSER_INFO_2 = ^USER_INFO_2;
  USER_INFO_2 = record
    usri2_name: LPWSTR;
    usri2_password: LPWSTR;
    usri2_password_age: DWORD;
    usri2_priv: DWORD;
    usri2_home_dir: LPWSTR;
    usri2_comment: LPWSTR;
    usri2_flags: DWORD;
    usri2_script_path: LPWSTR;
    usri2_auth_flags: DWORD;
    usri2_full_name: LPWSTR;
    usri2_usr_comment: LPWSTR;
    usri2_parms: LPWSTR;
    usri2_workstations: LPWSTR;
    usri2_last_logon: DWORD;
    usri2_last_logoff: DWORD;
    usri2_acct_expires: DWORD;
    usri2_max_storage: DWORD;
    usri2_units_per_week: DWORD;
    usri2_logon_hours: PByte;
    usri2_bad_pw_count: DWORD;
    usri2_num_logons: DWORD;
    usri2_logon_server: LPWSTR;
    usri2_country_code: DWORD;
    usri2_code_page: DWORD;
  end;
  LPUSER_INFO_3 = ^USER_INFO_3;
  USER_INFO_3 = record
    usri3_name: LPWSTR;
    usri3_password: LPWSTR;
    usri3_password_age: DWORD;
    usri3_priv: DWORD;
    usri3_home_dir: LPWSTR;
    usri3_comment: LPWSTR;
    usri3_flags: DWORD;
    usri3_script_path: LPWSTR;
    usri3_auth_flags: DWORD;
    usri3_full_name: LPWSTR;
    usri3_usr_comment: LPWSTR;
    usri3_parms: LPWSTR;
    usri3_workstations: LPWSTR;
    usri3_last_logon: DWORD;
    usri3_last_logoff: DWORD;
    usri3_acct_expires: DWORD;
    usri3_max_storage: DWORD;
    usri3_units_per_week: DWORD;
    usri3_logon_hours: PByte;
    usri3_bad_pw_count: DWORD;
    usri3_num_logons: DWORD;
    usri3_logon_server: LPWSTR;
    usri3_country_code: DWORD;
    usri3_code_page: DWORD;
    usri3_user_id: DWORD;
    usri3_primary_group_id: DWORD;
    usri3_profile: LPWSTR;
    usri3_home_dir_drive: LPWSTR;
    usri3_password_expired: DWORD;
  end;
  LPVOID = Pointer;
  LPWIN32_FILE_ATTRIBUTE_DATA = ^WIN32_FILE_ATTRIBUTE_DATA;
  WIN32_FILE_ATTRIBUTE_DATA = record
    dwFileAttributes: DWORD;
    ftCreationTime: FILETIME;
    ftLastAccessTime: FILETIME;
    ftLastWriteTime: FILETIME;
    nFileSizeHigh: DWORD;
    nFileSizeLow: DWORD;
  end;
  LPWIN32_FIND_DATA = LPWIN32_FIND_DATAA;
  LPWINDOWPOS = ^WINDOWPOS;
  LPWNDCLASS = LPWNDCLASSA;
  LPWNDCLASSEX = LPWNDCLASSEXA;
  LPWINDOWINFO = ^WINDOWINFO;
  LUID_AND_ATTRIBUTES_ARRAY = array[0..0] of LUID_AND_ATTRIBUTES;
  LVHITTESTINFO = record
    pt: TPoint;
    flags: UINT;
    iItem: LongInt;
    iSubItem: LongInt;
    iGroup: LongInt;
  end;
  LV_HITTESTINFO = LVHITTESTINFO;
  {$PACKRECORDS 1}
  NMLVKEYDOWN = record
    hdr: NMHDR;
    wVKey: Word;
    flags: UINT;
  end;
  {$PACKRECORDS C}
  LV_KEYDOWN = NMLVKEYDOWN;
  MDICREATESTRUCT = MDICREATESTRUCTA;
  MENUGETOBJECTINFO = record
    dwFlags: DWORD;
    uPos: UINT;
    _hmenu: HMENU;
    riid: Pointer;
    pvObj: Pointer;
  end;
  MENUITEMINFO = MENUITEMINFOA;
  MENUITEMTEMPLATE = record
    mtOption: Word;
    mtID: Word;
    mtString: array[0..0] of WideChar;
  end;
  MENUITEMTEMPLATEHEADER = record
    versionNumber: Word;
    offset: Word;
  end;
  {$PACKRECORDS 1}
  METAHEADER = record
    mtType: Word;
    mtHeaderSize: Word;
    mtVersion: Word;
    mtSize: DWORD;
    mtNoObjects: Word;
    mtMaxRecord: DWORD;
    mtNoParameters: Word;
  end;
  {$PACKRECORDS C}
  MINMAXINFO = record
    ptReserved: TPoint;
    ptMaxSize: TPoint;
    ptMaxPosition: TPoint;
    ptMinTrackSize: TPoint;
    ptMaxTrackSize: TPoint;
  end;
  MMRESULT = UINT;
  MONCBSTRUCT = record
    cb: UINT;
    dwTime: DWORD;
    hTask: HANDLE;
    dwRet: DWORD;
    wType: UINT;
    wFmt: UINT;
    hConv: HCONV;
    hsz1: HSZ;
    hsz2: HSZ;
    hData: HDDEDATA;
    dwData1: ULONG_PTR;
    dwData2: ULONG_PTR;
    cc: CONVCONTEXT;
    cbData: DWORD;
    Data: array[0..7] of DWORD;
  end;
  MONCONVSTRUCT = record
    cb: UINT;
    fConnect: BOOL;
    dwTime: DWORD;
    hTask: HANDLE;
    hszSvc: HSZ;
    hszTopic: HSZ;
    hConvClient: HCONV;
    hConvServer: HCONV;
  end;
  MONERRSTRUCT = record
    cb: UINT;
    wLastError: UINT;
    dwTime: DWORD;
    hTask: HANDLE;
  end;
  MONHSZSTRUCTA = record
    cb: UINT;
    fsAction: BOOL;
    dwTime: DWORD;
    hsz: HSZ;
    hTask: HANDLE;
    str: array[0..0] of AnsiChar;
  end;
  MONHSZSTRUCT = MONHSZSTRUCTA;
  MONHSZSTRUCTW = record
    cb: UINT;
    fsAction: BOOL;
    dwTime: DWORD;
    hsz: HSZ;
    hTask: HANDLE;
    str: array[0..0] of WideChar;
  end;
  MONITOR_INFO_1A = record
    pName: LPSTR;
  end;
  MONITOR_INFO_1 = MONITOR_INFO_1A;
  MONITOR_INFO_2A = record
    pName: LPSTR;
    pEnvironment: LPSTR;
    pDLLName: LPSTR;
  end;
  MONITOR_INFO_2 = MONITOR_INFO_2A;
  MONLINKSTRUCT = record
    cb: UINT;
    dwTime: DWORD;
    hTask: HANDLE;
    fEstablished: BOOL;
    fNoData: BOOL;
    hszSvc: HSZ;
    hszTopic: HSZ;
    hszItem: HSZ;
    wFmt: UINT;
    fServer: BOOL;
    hConvServer: HCONV;
    hConvClient: HCONV;
  end;
  MONMSGSTRUCT = record
    cb: UINT;
    hwndTo: HWND;
    dwTime: DWORD;
    hTask: HANDLE;
    wMsg: UINT;
    wParam: WPARAM;
    lParam: LPARAM;
    dmhd: DDEML_MSG_HOOK_DATA;
  end;
  MOUSEKEYS = record
    cbSize: UINT;
    dwFlags: DWORD;
    iMaxSpeed: DWORD;
    iTimeToMaxSpeed: DWORD;
    iCtrlSpeed: DWORD;
    dwReserved1: DWORD;
    dwReserved2: DWORD;
  end;
  MSGBOXPARAMS = MSGBOXPARAMSA;
  {$PACKRECORDS 1}
  MSGFILTER = record
    nmhdr: NMHDR;
    msg: UINT;
    wParam: WPARAM;
    lParam: LPARAM;
  end;
  {$PACKRECORDS C}
  MULTIKEYHELPA = record
    mkSize: DWORD;
    mkKeylist: AnsiChar;
    szKeyphrase: array[0..0] of AnsiChar;
  end;
  MULTIKEYHELP = MULTIKEYHELPA;
  MULTIKEYHELPW = record
    mkSize: DWORD;
    mkKeylist: WideChar;
    szKeyphrase: array[0..0] of WideChar;
  end;
  NAME_BUFFER = record
    name: array[0..15] of UCHAR;
    name_num: UCHAR;
    name_flags: UCHAR;
  end;
  NCB = record
    ncb_command: UCHAR;
    ncb_retcode: UCHAR;
    ncb_lsn: UCHAR;
    ncb_num: UCHAR;
    ncb_buffer: PUCHAR;
    ncb_length: Word;
    ncb_callname: array[0..15] of UCHAR;
    ncb_name: array[0..15] of UCHAR;
    ncb_rto: UCHAR;
    ncb_sto: UCHAR;
    ncb_post: Pointer;
    ncb_lana_num: UCHAR;
    ncb_cmd_cplt: UCHAR;
    ncb_reserve: array[0..17] of UCHAR;
    ncb_event: HANDLE;
  end;
  NCCALCSIZE_PARAMS = record
    rgrc: array[0..2] of TRect;
    lppos: PWINDOWPOS;
  end;
  NETRESOURCE = NETRESOURCEA;
  {$PACKRECORDS 1}
  NEWCPLINFOA = record
    dwSize: DWORD;
    dwFlags: DWORD;
    dwHelpContext: DWORD;
    lData: LONG_PTR;
    hIcon: HICON;
    szName: array[0..31] of AnsiChar;
    szInfo: array[0..63] of AnsiChar;
    szHelpFile: array[0..127] of AnsiChar;
  end;
  {$PACKRECORDS C}
  NEWCPLINFO = NEWCPLINFOA;
  {$PACKRECORDS 1}
  NEWCPLINFOW = record
    dwSize: DWORD;
    dwFlags: DWORD;
    dwHelpContext: DWORD;
    lData: LONG_PTR;
    hIcon: HICON;
    szName: array[0..31] of WideChar;
    szInfo: array[0..63] of WideChar;
    szHelpFile: array[0..127] of WideChar;
  end;
  {$PACKRECORDS C}
  NEWTEXTMETRIC = NEWTEXTMETRICA;
  NEWTEXTMETRICEXA = record
    ntmentm: NEWTEXTMETRICA;
    ntmeFontSignature: FONTSIGNATURE;
  end;
  NEWTEXTMETRICEX = NEWTEXTMETRICEXA;
  NEWTEXTMETRICEXW = record
    ntmentm: NEWTEXTMETRICW;
    ntmeFontSignature: FONTSIGNATURE;
  end;
  NMLISTVIEW = record
    hdr: NMHDR;
    iItem: LongInt;
    iSubItem: LongInt;
    uNewState: UINT;
    uOldState: UINT;
    uChanged: UINT;
    ptAction: TPoint;
    lParam: LPARAM;
  end;
  NM_LISTVIEW = NMLISTVIEW;
  NONCLIENTMETRICS = NONCLIENTMETRICSA;
  NOTIFYICONDATA = NOTIFYICONDATAA;
  NPBITMAP = ^BITMAP;
  NPLOGFONTW = ^LOGFONTW;
  NUMBERFMT = NUMBERFMTA;
  NWPSTR = PWideChar;
  OBJECT_TYPE_LIST = record
    Level: Word;
    Sbz: Word;
    ObjectType: PGUID;
  end;
  OFNOTIFY = OFNOTIFYA;
  OPENFILENAME = OPENFILENAMEA;
  OPENFILENAME_NT4 = OPENFILENAME_NT4A;
  OSVERSIONINFO = OSVERSIONINFOA;
  OUTLINETEXTMETRIC = OUTLINETEXTMETRICA;
  PABC = ^ABC;
  PABCFLOAT = ^ABCFLOAT;
  PACCESS_ALLOWED_ACE = ^ACCESS_ALLOWED_ACE;
  PACE_HEADER = ^ACE_HEADER;
  PADDJOB_INFO_1A = ^ADDJOB_INFO_1A;
  PADDJOB_INFO_1 = PADDJOB_INFO_1A;
  {$PACKRECORDS 1}
  PARAFORMAT = record
    cbSize: UINT;
    dwMask: DWORD;
    wNumbering: Word;
    case Integer of
      0: (
        wReserved: Word;
        dxStartIndent: LONG;
        dxRightIndent: LONG;
        dxOffset: LONG;
        wAlignment: Word;
        cTabCount: SHORT;
        rgxTabs: array[0..31] of LONG;
      );
      1: (
        wEffects: Word;
      );
  end;
  {$PACKRECORDS C}
  PARTITION_INFORMATION_MBR = record
    PartitionType: Byte;
    BootIndicator: Boolean;
    RecognizedPartition: Boolean;
    HiddenSectors: DWORD;
    PartitionId: TGUID;
  end;
  PARTITION_INFORMATION_GPT = record
    PartitionType: TGUID;
    PartitionId: TGUID;
    Attributes: QWord;
    Name: array[0..35] of WideChar;
  end;
  PARTITION_INFORMATION_EX = record
    PartitionStyle: PARTITION_STYLE;
    StartingOffset: LARGE_INTEGER;
    PartitionLength: LARGE_INTEGER;
    PartitionNumber: DWORD;
    RewritePartition: Boolean;
    case Integer of
      0: (
        Mbr: PARTITION_INFORMATION_MBR;
      );
      1: (
        Gpt: PARTITION_INFORMATION_GPT;
      );
  end;
  PAPPBARDATA = ^APPBARDATA;
  PBITMAP = ^BITMAP;
  PBITMAPCOREHEADER = ^BITMAPCOREHEADER;
  PBITMAPCOREINFO = ^BITMAPCOREINFO;
  PBITMAPINFOHEADER = ^BITMAPINFOHEADER;
  PBITMAPV4HEADER = Pointer;
  PBROWSEINFOA = ^BROWSEINFOA;
  PBROWSEINFO = PBROWSEINFOA;
  PBITMAPFILEHEADER = ^BITMAPFILEHEADER;
  PCANDIDATEFORM = ^CANDIDATEFORM;
  PCANDIDATELIST = ^CANDIDATELIST;
  PCCH = PAnsiChar;
  PCH = PAnsiChar;
  PCHARSETINFO = ^CHARSETINFO;
  PCIMAGE_DELAYLOAD_DESCRIPTOR = ^IMAGE_DELAYLOAD_DESCRIPTOR;
  PCOLORADJUSTMENT = ^COLORADJUSTMENT;
  PCOMPAREITEMSTRUCT = ^COMPAREITEMSTRUCT;
  PCOMPOSITIONFORM = ^COMPOSITIONFORM;
  PCOPYDATASTRUCT = ^COPYDATASTRUCT;
  PCREATE_DISK = ^CREATE_DISK;
  PCREATE_DISK_GPT = ^CREATE_DISK_GPT;
  PCREATE_DISK_MBR = ^CREATE_DISK_MBR;
  PCRITICAL_SECTION_DEBUG = PRTL_CRITICAL_SECTION_DEBUG;
  PCURSORINFO = ^CURSORINFO;
  PCWCH = PWideChar;
  PCWPRETSTRUCT = ^CWPRETSTRUCT;
  PCWPSTRUCT = ^CWPSTRUCT;
  PDEBUGHOOKINFO = ^DEBUGHOOKINFO;
  PDELETEITEMSTRUCT = ^DELETEITEMSTRUCT;
  PDEVMODE = PDEVMODEA;
  PDEV_BROADCAST_HDR = ^DEV_BROADCAST_HDR;
  PDEV_BROADCAST_OEM = ^DEV_BROADCAST_OEM;
  PDEV_BROADCAST_PORT_A = ^DEV_BROADCAST_PORT_A;
  PDEV_BROADCAST_PORT = PDEV_BROADCAST_PORT_A;
  PDEV_BROADCAST_VOLUME = ^DEV_BROADCAST_VOLUME;
  PDIBSECTION = ^DIBSECTION;
  PDLGITEMTEMPLATEA = ^DLGITEMTEMPLATE;
  PDLGITEMTEMPLATE = PDLGITEMTEMPLATEA;
  PDRAWITEMSTRUCT = ^DRAWITEMSTRUCT;
  PDWORD64 = PQWord;
  PDWORDLONG = PQWord;
  PEMR = ^EMR;
  PEMRABORTPATH = ^EMRABORTPATH;
  PEMRANGLEARC = ^EMRANGLEARC;
  PEMRARC = ^EMRARC;
  PEMRARCTO = ^EMRARC;
  PEMRBEGINPATH = ^EMRABORTPATH;
  PEMRBITBLT = ^EMRBITBLT;
  PEMRCHORD = ^EMRARC;
  PEMRCLOSEFIGURE = ^EMRABORTPATH;
  PEMRCREATEBRUSHINDIRECT = ^EMRCREATEBRUSHINDIRECT;
  PEMRCREATECOLORSPACE = ^EMRCREATECOLORSPACE;
  PEMRCREATEDIBPATTERNBRUSHPT = ^EMRCREATEDIBPATTERNBRUSHPT;
  PEMRCREATEMONOBRUSH = ^EMRCREATEMONOBRUSH;
  PEMRCREATEPALETTE = ^EMRCREATEPALETTE;
  PEMRCREATEPEN = ^EMRCREATEPEN;
  PEMRDELETECOLORSPACE = ^EMRSETCOLORSPACE;
  PEMRDELETEOBJECT = ^EMRSELECTOBJECT;
  PEMRELLIPSE = ^EMRELLIPSE;
  PEMRENDPATH = ^EMRABORTPATH;
  PEMREOF = ^EMREOF;
  PEMREXCLUDECLIPRECT = ^EMREXCLUDECLIPRECT;
  PEMREXTCREATEFONTINDIRECTW = ^EMREXTCREATEFONTINDIRECTW;
  PEMREXTCREATEPEN = ^EMREXTCREATEPEN;
  PEMREXTFLOODFILL = ^EMREXTFLOODFILL;
  PEMREXTSELECTCLIPRGN = ^EMREXTSELECTCLIPRGN;
  PEMREXTTEXTOUTA = ^EMREXTTEXTOUTA;
  PEMREXTTEXTOUTW = ^EMREXTTEXTOUTA;
  PEMRFILLPATH = ^EMRFILLPATH;
  PEMRFILLRGN = ^EMRFILLRGN;
  PEMRFLATTENPATH = ^EMRABORTPATH;
  PEMRFORMAT = ^EMRFORMAT;
  PEMRFRAMERGN = ^EMRFRAMERGN;
  PEMRGDICOMMENT = ^EMRGDICOMMENT;
  PEMRINTERSECTCLIPRECT = ^EMREXCLUDECLIPRECT;
  PEMRINVERTRGN = ^EMRINVERTRGN;
  PEMRLINETO = ^EMRLINETO;
  PEMRMASKBLT = ^EMRMASKBLT;
  PEMRMODIFYWORLDTRANSFORM = ^EMRMODIFYWORLDTRANSFORM;
  PEMRMOVETOEX = ^EMRLINETO;
  PEMROFFSETCLIPRGN = ^EMROFFSETCLIPRGN;
  PEMRPAINTRGN = ^EMRINVERTRGN;
  PEMRPIE = ^EMRARC;
  PEMRPLGBLT = ^EMRPLGBLT;
  PEMRPOLYBEZIER = ^EMRPOLYLINE;
  PEMRPOLYBEZIER16 = ^EMRPOLYLINE16;
  PEMRPOLYBEZIERTO = ^EMRPOLYLINE;
  PEMRPOLYBEZIERTO16 = ^EMRPOLYLINE16;
  PEMRPOLYDRAW = ^EMRPOLYDRAW;
  PEMRPOLYDRAW16 = ^EMRPOLYDRAW16;
  PEMRPOLYGON = ^EMRPOLYLINE;
  PEMRPOLYGON16 = ^EMRPOLYLINE16;
  PEMRPOLYLINE = ^EMRPOLYLINE;
  PEMRPOLYLINE16 = ^EMRPOLYLINE16;
  PEMRPOLYLINETO = ^EMRPOLYLINE;
  PEMRPOLYLINETO16 = ^EMRPOLYLINE16;
  PEMRPOLYPOLYGON = ^EMRPOLYPOLYLINE;
  PEMRPOLYPOLYGON16 = ^EMRPOLYPOLYLINE16;
  PEMRPOLYPOLYLINE = ^EMRPOLYPOLYLINE;
  PEMRPOLYPOLYLINE16 = ^EMRPOLYPOLYLINE16;
  PEMRPOLYTEXTOUTA = ^EMRPOLYTEXTOUTA;
  PEMRPOLYTEXTOUTW = ^EMRPOLYTEXTOUTA;
  PEMRREALIZEPALETTE = ^EMRABORTPATH;
  PEMRRECTANGLE = ^EMRELLIPSE;
  PEMRRESIZEPALETTE = ^EMRRESIZEPALETTE;
  PEMRRESTOREDC = ^EMRRESTOREDC;
  PEMRROUNDRECT = ^EMRROUNDRECT;
  PEMRSAVEDC = ^EMRABORTPATH;
  PEMRSCALEVIEWPORTEXTEX = ^EMRSCALEVIEWPORTEXTEX;
  PEMRSCALEWINDOWEXTEX = ^EMRSCALEVIEWPORTEXTEX;
  PEMRSELECTCLIPPATH = ^EMRSELECTCLIPPATH;
  PEMRSELECTCOLORSPACE = ^EMRSETCOLORSPACE;
  PEMRSELECTOBJECT = ^EMRSELECTOBJECT;
  PEMRSELECTPALETTE = ^EMRSELECTPALETTE;
  PEMRSETARCDIRECTION = ^EMRSETARCDIRECTION;
  PEMRSETBKCOLOR = ^EMRSETBKCOLOR;
  PEMRSETBKMODE = ^EMRSELECTCLIPPATH;
  PEMRSETBRUSHORGEX = ^EMRSETVIEWPORTORGEX;
  PEMRSETCOLORADJUSTMENT = ^EMRSETCOLORADJUSTMENT;
  PEMRSETDIBITSTODEVICE = ^EMRSETDIBITSTODEVICE;
  PEMRSETMAPMODE = ^EMRSELECTCLIPPATH;
  PEMRSETMAPPERFLAGS = ^EMRSETMAPPERFLAGS;
  PEMRSETMETARGN = ^EMRABORTPATH;
  PEMRSETMITERLIMIT = ^EMRSETMITERLIMIT;
  PEMRSETPALETTEENTRIES = ^EMRSETPALETTEENTRIES;
  PEMRSETPIXELV = ^EMRSETPIXELV;
  PEMRSETPOLYFILLMODE = ^EMRSELECTCLIPPATH;
  PEMRSETROP2 = ^EMRSELECTCLIPPATH;
  PEMRSETSTRETCHBLTMODE = ^EMRSELECTCLIPPATH;
  PEMRSETTEXTALIGN = ^EMRSELECTCLIPPATH;
  PEMRSETTEXTCOLOR = ^EMRSETBKCOLOR;
  PEMRSETVIEWPORTEXTEX = ^EMRSETVIEWPORTEXTEX;
  PEMRSETVIEWPORTORGEX = ^EMRSETVIEWPORTORGEX;
  PEMRSETWINDOWEXTEX = ^EMRSETVIEWPORTEXTEX;
  PEMRSETWINDOWORGEX = ^EMRSETVIEWPORTORGEX;
  PEMRSETWORLDTRANSFORM = ^EMRSETWORLDTRANSFORM;
  PEMRSTRETCHBLT = ^EMRSTRETCHBLT;
  PEMRSTRETCHDIBITS = ^EMRSTRETCHDIBITS;
  PEMRSTROKEANDFILLPATH = ^EMRFILLPATH;
  PEMRSTROKEPATH = ^EMRFILLPATH;
  PEMRTEXT = ^EMRTEXT;
  PEMRWIDENPATH = ^EMRABORTPATH;
  PENHMETAHEADER = ^ENHMETAHEADER;
  PENHMETARECORD = ^ENHMETARECORD;
  PERF_COUNTER_BLOCK = record
    ByteLength: DWORD;
  end;
  PERF_COUNTER_DEFINITION = record
    ByteLength: DWORD;
    CounterNameTitleIndex: DWORD;
    CounterNameTitle: DWORD;
    CounterHelpTitleIndex: DWORD;
    CounterHelpTitle: DWORD;
    DefaultScale: LONG;
    DetailLevel: DWORD;
    CounterType: DWORD;
    CounterSize: DWORD;
    CounterOffset: DWORD;
  end;
  PERF_DATA_BLOCK = record
    Signature: array[0..3] of WideChar;
    LittleEndian: DWORD;
    Version: DWORD;
    Revision: DWORD;
    TotalByteLength: DWORD;
    HeaderLength: DWORD;
    NumObjectTypes: DWORD;
    DefaultObject: LONG;
    SystemTime: SYSTEMTIME;
    PerfTime: LARGE_INTEGER;
    PerfFreq: LARGE_INTEGER;
    PerfTime100nSec: LARGE_INTEGER;
    SystemNameLength: DWORD;
    SystemNameOffset: DWORD;
  end;
  PERF_INSTANCE_DEFINITION = record
    ByteLength: DWORD;
    ParentObjectTitleIndex: DWORD;
    ParentObjectInstance: DWORD;
    UniqueID: LONG;
    NameOffset: DWORD;
    NameLength: DWORD;
  end;
  PERF_OBJECT_TYPE = record
    TotalByteLength: DWORD;
    DefinitionLength: DWORD;
    HeaderLength: DWORD;
    ObjectNameTitleIndex: DWORD;
    ObjectNameTitle: DWORD;
    ObjectHelpTitleIndex: DWORD;
    ObjectHelpTitle: DWORD;
    DetailLevel: DWORD;
    NumCounters: DWORD;
    DefaultCounter: LONG;
    NumInstances: LONG;
    CodePage: DWORD;
    PerfTime: LARGE_INTEGER;
    PerfFreq: LARGE_INTEGER;
  end;
  PEVENTLOGRECORD = ^EVENTLOGRECORD;
  PEVENTMSG = ^EVENTMSG;
  PEXCEPTION_RECORD32 = ^EXCEPTION_RECORD32;
  PEXCEPTION_RECORD64 = ^EXCEPTION_RECORD64;
  PEXTLOGFONTA = ^EXTLOGFONTA;
  PEXTLOGFONT = PEXTLOGFONTA;
  PEXTLOGFONTW = ^EXTLOGFONTW;
  PEXTLOGPEN = ^EXTLOGPEN;
  PFNGETPROFILEPATHA = function(p1: LPCSTR; p2: LPSTR; p3: UINT): UINT; stdcall;
  PFNGETPROFILEPATH = PFNGETPROFILEPATHA;
  PFNGETPROFILEPATHW = function(p1: LPCWSTR; p2: LPWSTR; p3: UINT): UINT; stdcall;
  PFNLVCOMPARE = function(p1: LPARAM; p2: LPARAM; p3: LPARAM): LongInt; stdcall;
  PFNPROCESSPOLICIESA = function(p1: HWND; p2: LPCSTR; p3: LPCSTR; p4: LPCSTR; p5: DWORD): BOOL; stdcall;
  PFNPROCESSPOLICIES = PFNPROCESSPOLICIESA;
  PFNPROCESSPOLICIESW = function(p1: HWND; p2: LPCWSTR; p3: LPCWSTR; p4: LPCWSTR; p5: DWORD): BOOL; stdcall;
  PFNRECONCILEPROFILEA = function(p1: LPCSTR; p2: LPCSTR; p3: DWORD): UINT; stdcall;
  PFNRECONCILEPROFILE = PFNRECONCILEPROFILEA;
  PFNRECONCILEPROFILEW = function(p1: LPCWSTR; p2: LPCWSTR; p3: DWORD): UINT; stdcall;
  PFONTSIGNATURE = ^FONTSIGNATURE;
  PFPO_DATA = ^FPO_DATA;
  PGET_LENGTH_INFORMATION = ^GET_LENGTH_INFORMATION;
  PGLYPHMETRICSFLOAT = ^GLYPHMETRICSFLOAT;
  PGRADIENT_RECT = ^GRADIENT_RECT;
  PGRADIENT_TRIANGLE = ^GRADIENT_TRIANGLE;
  PGROUP_INFO_2 = ^GROUP_INFO_2;
  PHARDWAREINPUT = ^HARDWAREINPUT;
  PHELPWININFOA = ^HELPWININFOA;
  PHELPWININFO = PHELPWININFOA;
  PHELPWININFOW = ^HELPWININFOW;
  PHSZPAIR = ^HSZPAIR;
  PICONMETRICSA = ^ICONMETRICSA;
  PICONMETRICS = PICONMETRICSA;
  PIMAGE_BOUND_FORWARDER_REF = ^IMAGE_BOUND_FORWARDER_REF;
  PIMAGE_BOUND_IMPORT_DESCRIPTOR = ^IMAGE_BOUND_IMPORT_DESCRIPTOR;
  PIMAGE_COFF_SYMBOLS_HEADER = ^IMAGE_COFF_SYMBOLS_HEADER;
  PIMAGE_DATA_DIRECTORY = ^IMAGE_DATA_DIRECTORY;
  PIMAGE_DEBUG_DIRECTORY = ^IMAGE_DEBUG_DIRECTORY;
  PIMAGE_DELAYLOAD_DESCRIPTOR = ^IMAGE_DELAYLOAD_DESCRIPTOR;
  PIMAGE_DOS_HEADER = ^IMAGE_DOS_HEADER;
  PIMAGE_EXPORT_DIRECTORY = ^IMAGE_EXPORT_DIRECTORY;
  PIMAGE_FILE_HEADER = ^IMAGE_FILE_HEADER;
  PIMAGE_FUNCTION_ENTRY = ^IMAGE_FUNCTION_ENTRY;
  PIMAGE_FUNCTION_ENTRY64 = ^IMAGE_FUNCTION_ENTRY64;
  PIMAGE_IMPORT_BY_NAME = ^IMAGE_IMPORT_BY_NAME;
  PIMAGE_IMPORT_DESCRIPTOR = ^IMAGE_IMPORT_DESCRIPTOR;
  PIMAGE_LOAD_CONFIG_DIRECTORY64 = Pointer;
  PIMAGE_LOAD_CONFIG_DIRECTORY = PIMAGE_LOAD_CONFIG_DIRECTORY64;
  PIMAGE_LOAD_CONFIG_DIRECTORY32 = Pointer;
  PIMAGE_NT_HEADERS64 = ^IMAGE_NT_HEADERS64;
  PIMAGE_NT_HEADERS = PIMAGE_NT_HEADERS64;
  PIMAGE_NT_HEADERS32 = ^IMAGE_NT_HEADERS32;
  PIMAGE_OPTIONAL_HEADER64 = ^IMAGE_OPTIONAL_HEADER64;
  PIMAGE_OPTIONAL_HEADER = PIMAGE_OPTIONAL_HEADER64;
  PIMAGE_OPTIONAL_HEADER32 = ^IMAGE_OPTIONAL_HEADER32;
  PIMAGE_ROM_HEADERS = ^IMAGE_ROM_HEADERS;
  PIMAGE_ROM_OPTIONAL_HEADER = ^IMAGE_ROM_OPTIONAL_HEADER;
  PIMAGE_SECTION_HEADER = ^IMAGE_SECTION_HEADER;
  PIMAGE_THUNK_DATA64 = ^IMAGE_THUNK_DATA64;
  PIMAGE_THUNK_DATA = PIMAGE_THUNK_DATA64;
  PIMAGE_THUNK_DATA32 = ^IMAGE_THUNK_DATA32;
  PIMAGE_TLS_CALLBACK = procedure(p1: Pointer; p2: DWORD; p3: Pointer); stdcall;
  PIMAGE_TLS_DIRECTORY64 = ^IMAGE_TLS_DIRECTORY64;
  PIMAGE_TLS_DIRECTORY = PIMAGE_TLS_DIRECTORY64;
  PIMAGE_TLS_DIRECTORY32 = ^IMAGE_TLS_DIRECTORY32;
  PINT_PTR = PInt64;
  PKEYBDINPUT = ^KEYBDINPUT;
  PLAYERPLANEDESCRIPTOR = ^LAYERPLANEDESCRIPTOR;
  PLDT_ENTRY = ^LDT_ENTRY;
  PLOCALESIGNATURE = ^LOCALESIGNATURE;
  PLOCALGROUP_INFO_0 = ^LOCALGROUP_INFO_0;
  PLOGBRUSH = ^LOGBRUSH;
  PLOGFONT = PLOGFONTA;
  PLOGPALETTE = ^LOGPALETTE;
  PLOGPEN = ^LOGPEN;
  PLONG64 = PInt64;
  PLONGLONG = PInt64;
  PLUID_AND_ATTRIBUTES_ARRAY = ^LUID_AND_ATTRIBUTES_ARRAY;
  PM128A = ^M128A;
  PMEASUREITEMSTRUCT = ^MEASUREITEMSTRUCT;
  PMENUGETOBJECTINFO = ^MENUGETOBJECTINFO;
  PMENUITEMTEMPLATE = Pointer;
  PMENUITEMTEMPLATEHEADER = Pointer;
  PMENU_EVENT_RECORD = ^MENU_EVENT_RECORD;
  PMETAHEADER = ^METAHEADER;
  PMETARECORD = ^METARECORD;
  PMINIMIZEDMETRICS = ^MINIMIZEDMETRICS;
  PMINMAXINFO = ^MINMAXINFO;
  PMODEMDEVCAPS = ^MODEMDEVCAPS;
  PMODEMSETTINGS = ^MODEMSETTINGS;
  PMONCBSTRUCT = ^MONCBSTRUCT;
  PMONCONVSTRUCT = ^MONCONVSTRUCT;
  PMONERRSTRUCT = ^MONERRSTRUCT;
  PMONHSZSTRUCTA = ^MONHSZSTRUCTA;
  PMONHSZSTRUCT = PMONHSZSTRUCTA;
  PMONHSZSTRUCTW = ^MONHSZSTRUCTW;
  PMONLINKSTRUCT = ^MONLINKSTRUCT;
  PMONMSGSTRUCT = ^MONMSGSTRUCT;
  PMOUSEHOOKSTRUCT = ^MOUSEHOOKSTRUCT;
  PMOUSEINPUT = ^MOUSEINPUT;
  PMSGBOXPARAMS = PMSGBOXPARAMSA;
  PMULTIKEYHELPA = ^MULTIKEYHELPA;
  PMULTIKEYHELP = PMULTIKEYHELPA;
  PMULTIKEYHELPW = ^MULTIKEYHELPW;
  PNCB = ^NCB;
  PNEWTEXTMETRICA = ^NEWTEXTMETRICA;
  PNEWTEXTMETRIC = PNEWTEXTMETRICA;
  PNEWTEXTMETRICW = ^NEWTEXTMETRICW;
  PNONCLIENTMETRICSA = ^NONCLIENTMETRICSA;
  PNONCLIENTMETRICS = PNONCLIENTMETRICSA;
  PNOTIFYICONDATA = PNOTIFYICONDATAA;
  POFSTRUCT = ^OFSTRUCT;
  POINTL = TPoint;
  POLYTEXT = POLYTEXTA;
  PORT_INFO_1A = record
    pName: LPSTR;
  end;
  PORT_INFO_1 = PORT_INFO_1A;
  PORT_INFO_2A = record
    pPortName: LPSTR;
    pMonitorName: LPSTR;
    pDescription: LPSTR;
    fPortType: DWORD;
    Reserved: DWORD;
  end;
  PORT_INFO_2 = PORT_INFO_2A;
  POSVERSIONINFOA = ^OSVERSIONINFOA;
  POSVERSIONINFO = POSVERSIONINFOA;
  POSVERSIONINFOW = ^OSVERSIONINFOW;
  POUTLINETEXTMETRICA = ^OUTLINETEXTMETRICA;
  POUTLINETEXTMETRIC = POUTLINETEXTMETRICA;
  POUTLINETEXTMETRICW = ^OUTLINETEXTMETRICW;
  PPALETTEENTRY = ^PALETTEENTRY;
  PPARTITION_INFORMATION_GPT = ^PARTITION_INFORMATION_GPT;
  PPARTITION_INFORMATION_MBR = ^PARTITION_INFORMATION_MBR;
  PPOINTFLOAT = ^POINTFLOAT;
  PPOINTL = PPoint;
  PPOINTS = ^POINTS;
  PPOLYTEXT = PPOLYTEXTA;
  PPRINTER_INFO_1A = ^PRINTER_INFO_1A;
  PPRINTER_INFO_1 = PPRINTER_INFO_1A;
  PPRINTER_NOTIFY_OPTIONS_TYPE = ^PRINTER_NOTIFY_OPTIONS_TYPE;
  PRINTER_NOTIFY_OPTIONS_TYPE = record
    _Type: Word;
    Reserved0: Word;
    Reserved1: DWORD;
    Reserved2: DWORD;
    Count: DWORD;
    pFields: PWord;
  end;
  PRAWHID = ^RAWHID;
  PRAWINPUTHEADER = ^RAWINPUTHEADER;
  PRAWKEYBOARD = ^RAWKEYBOARD;
  PRAWMOUSE = ^RAWMOUSE;
  PRECTL = PRect;
  PREVENT_MEDIA_REMOVAL = record
    PreventMediaRemoval: Boolean;
  end;
  PRGBTRIPLE = ^RGBTRIPLE;
  PRGNDATA = ^RGNDATA;
  PRGNDATAHEADER = ^RGNDATAHEADER;
  PRID_DEVICE_INFO = ^RID_DEVICE_INFO;
  PRID_DEVICE_INFO_HID = ^RID_DEVICE_INFO_HID;
  PRID_DEVICE_INFO_KEYBOARD = ^RID_DEVICE_INFO_KEYBOARD;
  PRID_DEVICE_INFO_MOUSE = ^RID_DEVICE_INFO_MOUSE;
  PRINTER_DEFAULTSA = record
    pDatatype: LPSTR;
    pDevMode: LPDEVMODEA;
    DesiredAccess: ACCESS_MASK;
  end;
  PRINTER_DEFAULTS = PRINTER_DEFAULTSA;
  PRINTER_INFO_1 = PRINTER_INFO_1A;
  PRINTER_INFO_2A = record
    pServerName: LPSTR;
    pPrinterName: LPSTR;
    pShareName: LPSTR;
    pPortName: LPSTR;
    pDriverName: LPSTR;
    pComment: LPSTR;
    pLocation: LPSTR;
    pDevMode: LPDEVMODEA;
    pSepFile: LPSTR;
    pPrintProcessor: LPSTR;
    pDatatype: LPSTR;
    pParameters: LPSTR;
    pSecurityDescriptor: PSECURITY_DESCRIPTOR;
    Attributes: DWORD;
    Priority: DWORD;
    DefaultPriority: DWORD;
    StartTime: DWORD;
    UntilTime: DWORD;
    Status: DWORD;
    cJobs: DWORD;
    AveragePPM: DWORD;
  end;
  PRINTER_INFO_2 = PRINTER_INFO_2A;
  PRINTER_INFO_3 = record
    pSecurityDescriptor: PSECURITY_DESCRIPTOR;
  end;
  PRINTER_INFO_4A = record
    pPrinterName: LPSTR;
    pServerName: LPSTR;
    Attributes: DWORD;
  end;
  PRINTER_INFO_4 = PRINTER_INFO_4A;
  PRINTER_INFO_5A = record
    pPrinterName: LPSTR;
    pPortName: LPSTR;
    Attributes: DWORD;
    DeviceNotSelectedTimeout: DWORD;
    TransmissionRetryTimeout: DWORD;
  end;
  PRINTER_INFO_5 = PRINTER_INFO_5A;
  PRINTER_NOTIFY_INFO_DATA = record
    _Type: Word;
    Field: Word;
    Reserved: DWORD;
    Id: DWORD;
    NotifyData: record
      case Integer of
        0: (
          adwData: array[0..1] of DWORD;
        );
        1: (
          Data: record
            cbBuf: DWORD;
            pBuf: Pointer;
          end;
        );
    end;
  end;
  PRINTER_NOTIFY_INFO = record
    Version: DWORD;
    Flags: DWORD;
    Count: DWORD;
    aData: array[0..0] of PRINTER_NOTIFY_INFO_DATA;
  end;
  PRINTER_NOTIFY_OPTIONS = record
    Version: DWORD;
    Flags: DWORD;
    Count: DWORD;
    pTypes: PPRINTER_NOTIFY_OPTIONS_TYPE;
  end;
  PRINTPROCESSOR_INFO_1A = record
    pName: LPSTR;
  end;
  PRINTPROCESSOR_INFO_1 = PRINTPROCESSOR_INFO_1A;
  PROC = FARPROC;
  PROPENUMPROC = PROPENUMPROCA;
  PROPENUMPROCEX = PROPENUMPROCEXA;
  PROPSHEETHEADER = PROPSHEETHEADERA;
  PROPSHEETPAGEA = PROPSHEETPAGEA_V3;
  PROPSHEETPAGE = PROPSHEETPAGEA;
  PROVIDOR_INFO_1A = record
    pName: LPSTR;
    pEnvironment: LPSTR;
    pDLLName: LPSTR;
  end;
  PROVIDOR_INFO_1 = PROVIDOR_INFO_1A;
  PSET_PARTITION_INFORMATION_EX = ^SET_PARTITION_INFORMATION_EX;
  SET_PARTITION_INFORMATION = record
    PartitionType: Byte;
  end;
  SET_PARTITION_INFORMATION_MBR = SET_PARTITION_INFORMATION;
  SET_PARTITION_INFORMATION_GPT = PARTITION_INFORMATION_GPT;
  SET_PARTITION_INFORMATION_EX = record
    PartitionStyle: PARTITION_STYLE;
    case Integer of
      0: (
        Mbr: SET_PARTITION_INFORMATION_MBR;
      );
      1: (
        Gpt: SET_PARTITION_INFORMATION_GPT;
      );
  end;
  SID_AND_ATTRIBUTES_ARRAY = array[0..0] of SID_AND_ATTRIBUTES;
  PSID_AND_ATTRIBUTES_ARRAY = ^SID_AND_ATTRIBUTES_ARRAY;
  PSIZEL = PSize;
  PSTR = PAnsiChar;
  PSTYLEBUFA = ^STYLEBUFA;
  PSTYLEBUF = PSTYLEBUFA;
  PSZ = PAnsiChar;
  PTBBUTTON = ^TBBUTTON;
  PTBYTE = PByte;
  PTCH = LPSTR;
  PTCHAR = PAnsiChar;
  PTEXTMETRICA = ^TEXTMETRICA;
  PTEXTMETRIC = PTEXTMETRICA;
  PTEXTMETRICW = ^TEXTMETRICW;
  PTOOLINFOA = ^TTTOOLINFOA;
  PTOOLINFO = PTOOLINFOA;
  TTTOOLINFOA = record
    cbSize: UINT;
    uFlags: UINT;
    hwnd: HWND;
    uId: UINT_PTR;
    rect: TRect;
    hinst: HINST;
    lpszText: LPSTR;
    lParam: LPARAM;
    lpReserved: Pointer;
  end;
  PTSTR = LPSTR;
  PUINT_PTR = PQWord;
  PULARGE_INTEGER = ^ULARGE_INTEGER;
  ULARGE_INTEGER = record
    case Integer of
      0: (
        LowPart: DWORD;
        HighPart: DWORD;
      );
      1: (
        u: record
          LowPart: DWORD;
          HighPart: DWORD;
        end;
      );
      2: (
        QuadPart: QWord;
      );
  end;
  PULONG32 = PLongWord;
  {$PACKRECORDS 1}
  PUNCTUATION = record
    iSize: UINT;
    szPunctuation: LPSTR;
  end;
  {$PACKRECORDS C}
  PUSEROBJECTFLAGS = ^USEROBJECTFLAGS;
  USEROBJECTFLAGS = record
    fInherit: BOOL;
    fReserved: BOOL;
    dwFlags: DWORD;
  end;
  PUSER_INFO_0 = ^USER_INFO_0;
  PUSER_INFO_2 = ^USER_INFO_2;
  PUSER_INFO_3 = ^USER_INFO_3;
  PVALENT = PVALENTA;
  PVOID = Pointer;
  PWCH = PWideChar;
  PWCHAR = PWideChar;
  PWIN32_FIND_DATAA = ^WIN32_FIND_DATAA;
  PWIN32_FIND_DATA = PWIN32_FIND_DATAA;
  PWIN32_FIND_DATAW = ^WIN32_FIND_DATAW;
  PWNDCLASS = PWNDCLASSA;
  PWNDCLASSEX = PWNDCLASSEXA;
  PWAVEFORMATEX = ^WAVEFORMATEX;
  {$PACKRECORDS 1}
  WAVEFORMATEX = record
    wFormatTag: Word;
    nChannels: Word;
    nSamplesPerSec: DWORD;
    nAvgBytesPerSec: DWORD;
    nBlockAlign: Word;
    wBitsPerSample: Word;
    cbSize: Word;
  end;
  {$PACKRECORDS C}
  QUERY_SERVICE_CONFIG = QUERY_SERVICE_CONFIGA;
  QUERY_SERVICE_LOCK_STATUS = QUERY_SERVICE_LOCK_STATUSA;
  u_char = Byte;
  u_short = Word;
  u_long = LongWord;
  IN_ADDR = record
    S_un: record
      case Integer of
        0: (
          S_un_b: record
            s_b1: u_char;
            s_b2: u_char;
            s_b3: u_char;
            s_b4: u_char;
          end;
        );
        1: (
          S_un_w: record
            s_w1: u_short;
            s_w2: u_short;
          end;
        );
        2: (
          S_addr: u_long;
        );
    end;
  end;
  RASIPV4ADDR = IN_ADDR;
  IN6_ADDR = record
    u: record
      case Integer of
        0: (
          Byte: array[0..15] of u_char;
        );
        1: (
          Word: array[0..7] of u_short;
        );
    end;
  end;
  RASIPV6ADDR = IN6_ADDR;
  RASTUNNELENDPOINT = record
    dwType: DWORD;
    case Integer of
      0: (
        ipv4: RASIPV4ADDR;
      );
      1: (
        ipv6: RASIPV6ADDR;
      );
  end;
  REASSIGN_BLOCKS = record
    Reserved: Word;
    Count: Word;
    BlockNumber: array[0..0] of DWORD;
  end;
  RECTL = TRect;
  REMOTE_NAME_INFOA = record
    lpUniversalName: LPSTR;
    lpConnectionName: LPSTR;
    lpRemainingPath: LPSTR;
  end;
  REMOTE_NAME_INFO = REMOTE_NAME_INFOA;
  REMOTE_NAME_INFOW = record
    lpUniversalName: LPWSTR;
    lpConnectionName: LPWSTR;
    lpRemainingPath: LPWSTR;
  end;
  {$PACKRECORDS 1}
  REPASTESPECIAL = record
    dwAspect: DWORD;
    dwParam: DWORD_PTR;
  end;
  {$PACKRECORDS C}
  REQRESIZE = record
    nmhdr: NMHDR;
    rc: TRect;
  end;
  SECURITY_DESCRIPTOR_CONTROL = Word;
  SECURITY_DESCRIPTOR = record
    Revision: Byte;
    Sbz1: Byte;
    Control: SECURITY_DESCRIPTOR_CONTROL;
    Owner: PSID;
    Group: PSID;
    Sacl: PACL;
    Dacl: PACL;
  end;
  {$PACKRECORDS 4}
  SELCHANGE = record
    nmhdr: NMHDR;
    chrg: CHARRANGE;
    seltyp: Word;
  end;
  {$PACKRECORDS C}
  SERIALKEYS = SERIALKEYSA;
  SERVICE_TABLE_ENTRY = SERVICE_TABLE_ENTRYA;
  SESSION_BUFFER = record
    lsn: UCHAR;
    state: UCHAR;
    local_name: array[0..15] of UCHAR;
    remote_name: array[0..15] of UCHAR;
    rcvs_outstanding: UCHAR;
    sends_outstanding: UCHAR;
  end;
  SESSION_HEADER = record
    sess_name: UCHAR;
    num_sess: UCHAR;
    rcv_dg_outstanding: UCHAR;
    rcv_any_outstanding: UCHAR;
  end;
  SHCONTF = DWORD;
  SHFILEINFO = SHFILEINFOA;
  SHFILEOPSTRUCT = SHFILEOPSTRUCTA;
  SHNAMEMAPPING = SHNAMEMAPPINGA;
  SID = record
    Revision: Byte;
    SubAuthorityCount: Byte;
    IdentifierAuthority: SID_IDENTIFIER_AUTHORITY;
    SubAuthority: array[0..0] of DWORD;
  end;
  PSINGLE_LIST_ENTRY = ^SINGLE_LIST_ENTRY;
  SINGLE_LIST_ENTRY = record
    Next: PSINGLE_LIST_ENTRY;
  end;
  SIZEL = TSize;
  SOUNDSENTRY = SOUNDSENTRYA;
  STARTUPINFO = STARTUPINFOA;
  STYLEBUF = STYLEBUFA;
  SYSTEM_AUDIT_ACE = record
    Header: ACE_HEADER;
    Mask: ACCESS_MASK;
    SidStart: DWORD;
  end;
  TAPE_ERASE = record
    _Type: DWORD;
    Immediate: Boolean;
  end;
  TAPE_GET_DRIVE_PARAMETERS = record
    ECC: Boolean;
    Compression: Boolean;
    DataPadding: Boolean;
    ReportSetmarks: Boolean;
    DefaultBlockSize: DWORD;
    MaximumBlockSize: DWORD;
    MinimumBlockSize: DWORD;
    MaximumPartitionCount: DWORD;
    FeaturesLow: DWORD;
    FeaturesHigh: DWORD;
    EOTWarningZoneSize: DWORD;
  end;
  TAPE_GET_MEDIA_PARAMETERS = record
    Capacity: LARGE_INTEGER;
    Remaining: LARGE_INTEGER;
    BlockSize: DWORD;
    PartitionCount: DWORD;
    WriteProtected: Boolean;
  end;
  TAPE_GET_POSITION = record
    _Type: DWORD;
    Partition: DWORD;
    Offset: LARGE_INTEGER;
  end;
  TAPE_PREPARE = record
    Operation: DWORD;
    Immediate: Boolean;
  end;
  TAPE_SET_DRIVE_PARAMETERS = record
    ECC: Boolean;
    Compression: Boolean;
    DataPadding: Boolean;
    ReportSetmarks: Boolean;
    EOTWarningZoneSize: DWORD;
  end;
  TAPE_SET_MEDIA_PARAMETERS = record
    BlockSize: DWORD;
  end;
  TAPE_SET_POSITION = record
    Method: DWORD;
    Partition: DWORD;
    Offset: LARGE_INTEGER;
    Immediate: Boolean;
  end;
  TAPE_WRITE_MARKS = record
    _Type: DWORD;
    Count: DWORD;
    Immediate: Boolean;
  end;
  TBSAVEPARAMSA = record
    hkr: HKEY;
    pszSubKey: LPCSTR;
    pszValueName: LPCSTR;
  end;
  TBSAVEPARAMS = TBSAVEPARAMSA;
  TBYTE = Byte;
  TCHAR = AnsiChar;
  TCHITTESTINFO = record
    pt: TPoint;
    flags: UINT;
  end;
  TC_HITTESTINFO = TCHITTESTINFO;
  {$PACKRECORDS 1}
  NMTCKEYDOWN = record
    hdr: NMHDR;
    wVKey: Word;
    flags: UINT;
  end;
  {$PACKRECORDS C}
  TC_KEYDOWN = NMTCKEYDOWN;
  TEXTMETRIC = TEXTMETRICA;
  TEXTRANGEA = record
    chrg: CHARRANGE;
    lpstrText: LPSTR;
  end;
  TEXTRANGE = TEXTRANGEA;
  TIMEFMT_ENUMPROC = TIMEFMT_ENUMPROCA;
  TOGGLEKEYS = record
    cbSize: UINT;
    dwFlags: DWORD;
  end;
  TOKEN_SOURCE = record
    SourceName: array[0..7] of AnsiChar;
    SourceIdentifier: LUID;
  end;
  TOKEN_CONTROL = record
    TokenId: LUID;
    AuthenticationId: LUID;
    ModifiedId: LUID;
    TokenSource: TOKEN_SOURCE;
  end;
  TOKEN_DEFAULT_DACL = record
    DefaultDacl: PACL;
  end;
  TOKEN_ELEVATION = record
    TokenIsElevated: DWORD;
  end;
  TOKEN_ELEVATION_TYPE = LongInt;
  TOKEN_OWNER = record
    Owner: PSID;
  end;
  TOKEN_PRIMARY_GROUP = record
    PrimaryGroup: PSID;
  end;
  TOKEN_STATISTICS = record
    TokenId: LUID;
    AuthenticationId: LUID;
    ExpirationTime: LARGE_INTEGER;
    TokenType: TOKEN_TYPE;
    ImpersonationLevel: SECURITY_IMPERSONATION_LEVEL;
    DynamicCharged: DWORD;
    DynamicAvailable: DWORD;
    GroupCount: DWORD;
    PrivilegeCount: DWORD;
    ModifiedId: LUID;
  end;
  TOKEN_USER = record
    User: SID_AND_ATTRIBUTES;
  end;
  TOOLTIPTEXTA = NMTTDISPINFOA;
  TOOLTIPTEXTW = NMTTDISPINFOW;
  TRANSMIT_FILE_BUFFERS = record
    Head: Pointer;
    HeadLength: DWORD;
    Tail: Pointer;
    TailLength: DWORD;
  end;
  TTHITTESTINFOA = record
    hwnd: HWND;
    pt: TPoint;
    ti: TTTOOLINFOA;
  end;
  TTHITTESTINFO = TTHITTESTINFOA;
  TVITEMEXA = record
    mask: UINT;
    hItem: HTREEITEM;
    state: UINT;
    stateMask: UINT;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iImage: LongInt;
    iSelectedImage: LongInt;
    cChildren: LongInt;
    lParam: LPARAM;
    iIntegral: LongInt;
    uStateEx: UINT;
    hwnd: HWND;
    iExpandedImage: LongInt;
    iReserved: LongInt;
  end;
  TVITEMEX = TVITEMEXA;
  TV_HITTESTINFO = TVHITTESTINFO;
  {$PACKRECORDS 1}
  NMTVKEYDOWN = record
    hdr: NMHDR;
    wVKey: Word;
    flags: UINT;
  end;
  {$PACKRECORDS C}
  TV_KEYDOWN = NMTVKEYDOWN;
  TV_SORTCB = TVSORTCB;
  TWaveFormatEx = WAVEFORMATEX;
  UDACCEL = record
    nSec: UINT;
    nInc: UINT;
  end;
  ULONG32 = LongWord;
  ULONG64 = QWord;
  ULONGLONG = QWord;
  UNIVERSAL_NAME_INFOA = record
    lpUniversalName: LPSTR;
  end;
  UNIVERSAL_NAME_INFO = UNIVERSAL_NAME_INFOA;
  VALENT = VALENTA;
  VERIFY_INFORMATION = record
    StartingOffset: LARGE_INTEGER;
    Length: DWORD;
  end;
  VS_FIXEDFILEINFO = record
    dwSignature: DWORD;
    dwStrucVersion: DWORD;
    dwFileVersionMS: DWORD;
    dwFileVersionLS: DWORD;
    dwProductVersionMS: DWORD;
    dwProductVersionLS: DWORD;
    dwFileFlagsMask: DWORD;
    dwFileFlags: DWORD;
    dwFileOS: DWORD;
    dwFileType: DWORD;
    dwFileSubtype: DWORD;
    dwFileDateMS: DWORD;
    dwFileDateLS: DWORD;
  end;
  WCHAR = WideChar;
  WIN32_FIND_DATA = WIN32_FIND_DATAA;
  WIN32_STREAM_ID = record
    dwStreamId: DWORD;
    dwStreamAttributes: DWORD;
    Size: LARGE_INTEGER;
    dwStreamNameSize: DWORD;
    cStreamName: array[0..0] of WideChar;
  end;
  WNDCLASS = WNDCLASSA;
  WNDCLASSEX = WNDCLASSEXA;
  _ABC = ABC;
  _ABCFLOAT = ABCFLOAT;
  _ACCESS_ALLOWED_ACE = ACCESS_ALLOWED_ACE;
  _ACCESS_DENIED_ACE = ACCESS_DENIED_ACE;
  _ACE_HEADER = ACE_HEADER;
  _ACL = ACL;
  _ACL_INFORMATION_CLASS = ACL_INFORMATION_CLASS;
  _ACL_REVISION_INFORMATION = ACL_REVISION_INFORMATION;
  _ACL_SIZE_INFORMATION = ACL_SIZE_INFORMATION;
  _ACTION_HEADER = ACTION_HEADER;
  _ADAPTER_STATUS = ADAPTER_STATUS;
  _AppBarData = APPBARDATA;
  _BLENDFUNCTION = BLENDFUNCTION;
  _BY_HANDLE_FILE_INFORMATION = BY_HANDLE_FILE_INFORMATION;
  _CHARFORMAT = CHARFORMATA;
  _CHARFORMATW = CHARFORMATW;
  _CHAR_INFO = CHAR_INFO;
  _CMInvokeCommandInfo = CMINVOKECOMMANDINFO;
  _COLORMAP = COLORMAP;
  _COMMPROP = COMMPROP;
  _COMMTIMEOUTS = COMMTIMEOUTS;
  _COMSTAT = COMSTAT;
  _CONNECTDLGSTRUCTA = CONNECTDLGSTRUCTA;
  _CONNECTDLGSTRUCTW = CONNECTDLGSTRUCTW;
  _CONSOLE_CURSOR_INFO = CONSOLE_CURSOR_INFO;
  _CONSOLE_FONT_INFO = CONSOLE_FONT_INFO;
  _CONSOLE_FONT_INFOEX = CONSOLE_FONT_INFOEX;
  _CONSOLE_HISTORY_INFO = CONSOLE_HISTORY_INFO;
  _CONSOLE_READCONSOLE_CONTROL = CONSOLE_READCONSOLE_CONTROL;
  _CONSOLE_SCREEN_BUFFER_INFO = CONSOLE_SCREEN_BUFFER_INFO;
  _CONSOLE_SCREEN_BUFFER_INFOEX = CONSOLE_SCREEN_BUFFER_INFOEX;
  _CONSOLE_SELECTION_INFO = CONSOLE_SELECTION_INFO;
  _CONTEXT = CONTEXT;
  _COORD = COORD;
  _CREATE_PROCESS_DEBUG_INFO = CREATE_PROCESS_DEBUG_INFO;
  _CREATE_THREAD_DEBUG_INFO = CREATE_THREAD_DEBUG_INFO;
  _CURRENCYFMTW = CURRENCYFMTW;
  _DCB = DCB;
  _DEBUG_EVENT = DEBUG_EVENT;
  _DEV_BROADCAST_HDR = DEV_BROADCAST_HDR;
  _DEV_BROADCAST_OEM = DEV_BROADCAST_OEM;
  _DEV_BROADCAST_USERDEFINED = record
    dbud_dbh: DEV_BROADCAST_HDR;
    dbud_szName: array[0..0] of AnsiChar;
  end;
  _DEV_BROADCAST_VOLUME = DEV_BROADCAST_VOLUME;
  _DISCDLGSTRUCTA = DISCDLGSTRUCTA;
  _DISCDLGSTRUCTW = DISCDLGSTRUCTW;
  _DISK_GEOMETRY = DISK_GEOMETRY;
  _DISK_PERFORMANCE = DISK_PERFORMANCE;
  _DRIVE_LAYOUT_INFORMATION = DRIVE_LAYOUT_INFORMATION;
  _ENUM_SERVICE_STATUSA = ENUM_SERVICE_STATUSA;
  _ENUM_SERVICE_STATUSW = ENUM_SERVICE_STATUSW;
  _EVENTLOGRECORD = EVENTLOGRECORD;
  _EXCEPTION_DEBUG_INFO = EXCEPTION_DEBUG_INFO;
  _EXCEPTION_POINTERS = EXCEPTION_POINTERS;
  _EXCEPTION_RECORD = EXCEPTION_RECORD;
  _EXCEPTION_RECORD32 = EXCEPTION_RECORD32;
  _EXCEPTION_RECORD64 = EXCEPTION_RECORD64;
  _EXIT_PROCESS_DEBUG_INFO = EXIT_PROCESS_DEBUG_INFO;
  _EXIT_THREAD_DEBUG_INFO = EXIT_THREAD_DEBUG_INFO;
  _FILETIME = FILETIME;
  _FINDEX_INFO_LEVELS = FINDEX_INFO_LEVELS;
  _FINDEX_SEARCH_OPS = FINDEX_SEARCH_OPS;
  _FIND_NAME_BUFFER = FIND_NAME_BUFFER;
  _FIND_NAME_HEADER = FIND_NAME_HEADER;
  _FIXED = FIXED;
  _FOCUS_EVENT_RECORD = FOCUS_EVENT_RECORD;
  _FORMAT_PARAMETERS = FORMAT_PARAMETERS;
  _FPO_DATA = FPO_DATA;
  _GENERIC_MAPPING = GENERIC_MAPPING;
  _GET_FILEEX_INFO_LEVELS = GET_FILEEX_INFO_LEVELS;
  _GLYPHMETRICS = GLYPHMETRICS;
  _GLYPHMETRICSFLOAT = GLYPHMETRICSFLOAT;
  _GRADIENT_RECT = GRADIENT_RECT;
  _GRADIENT_TRIANGLE = GRADIENT_TRIANGLE;
  _GUID = TGUID;
  _HD_HITTESTINFO = HDHITTESTINFO;
  _HD_LAYOUT = HDLAYOUT;
  _ICONINFO = ICONINFO;
  _IDA = CIDA;
  _IMAGEINFO = IMAGEINFO;
  _IMAGE_BOUND_FORWARDER_REF = IMAGE_BOUND_FORWARDER_REF;
  _IMAGE_BOUND_IMPORT_DESCRIPTOR = IMAGE_BOUND_IMPORT_DESCRIPTOR;
  _IMAGE_COFF_SYMBOLS_HEADER = IMAGE_COFF_SYMBOLS_HEADER;
  _IMAGE_DATA_DIRECTORY = IMAGE_DATA_DIRECTORY;
  _IMAGE_DEBUG_DIRECTORY = IMAGE_DEBUG_DIRECTORY;
  _IMAGE_DELAYLOAD_DESCRIPTOR = IMAGE_DELAYLOAD_DESCRIPTOR;
  _IMAGE_EXPORT_DIRECTORY = IMAGE_EXPORT_DIRECTORY;
  _IMAGE_FILE_HEADER = IMAGE_FILE_HEADER;
  _IMAGE_FUNCTION_ENTRY = IMAGE_FUNCTION_ENTRY;
  _IMAGE_FUNCTION_ENTRY64 = IMAGE_FUNCTION_ENTRY64;
  _IMAGE_IMPORT_BY_NAME = IMAGE_IMPORT_BY_NAME;
  _IMAGE_IMPORT_DESCRIPTOR = IMAGE_IMPORT_DESCRIPTOR;
  _IMAGE_NT_HEADERS = IMAGE_NT_HEADERS32;
  _IMAGE_NT_HEADERS64 = IMAGE_NT_HEADERS64;
  _IMAGE_OPTIONAL_HEADER = IMAGE_OPTIONAL_HEADER32;
  _IMAGE_OPTIONAL_HEADER64 = IMAGE_OPTIONAL_HEADER64;
  _IMAGE_ROM_HEADERS = IMAGE_ROM_HEADERS;
  _IMAGE_ROM_OPTIONAL_HEADER = IMAGE_ROM_OPTIONAL_HEADER;
  _IMAGE_SECTION_HEADER = IMAGE_SECTION_HEADER;
  _IMAGE_THUNK_DATA32 = IMAGE_THUNK_DATA32;
  _IMAGE_THUNK_DATA64 = IMAGE_THUNK_DATA64;
  _IMAGE_TLS_DIRECTORY32 = IMAGE_TLS_DIRECTORY32;
  _IMAGE_TLS_DIRECTORY64 = IMAGE_TLS_DIRECTORY64;
  _INPUT_RECORD = INPUT_RECORD;
  _ITEMIDLIST = ITEMIDLIST;
  _KEY_EVENT_RECORD = KEY_EVENT_RECORD;
  _LANA_ENUM = LANA_ENUM;
  _LARGE_INTEGER = LARGE_INTEGER;
  _LDT_ENTRY = LDT_ENTRY;
  _LIST_ENTRY = LIST_ENTRY;
  _LOAD_DLL_DEBUG_INFO = LOAD_DLL_DEBUG_INFO;
  _LOCALGROUP_MEMBERS_INFO_0 = LOCALGROUP_MEMBERS_INFO_0;
  _LOCALGROUP_MEMBERS_INFO_3 = LOCALGROUP_MEMBERS_INFO_3;
  _LUID_AND_ATTRIBUTES = LUID_AND_ATTRIBUTES;
  _M128A = M128A;
  _MAT2 = MAT2;
  _MEDIA_TYPE = MEDIA_TYPE;
  _MEMORYSTATUS = MEMORYSTATUS;
  _MEMORY_BASIC_INFORMATION = MEMORY_BASIC_INFORMATION;
  _MENU_EVENT_RECORD = MENU_EVENT_RECORD;
  _MOUSE_EVENT_RECORD = MOUSE_EVENT_RECORD;
  _NAME_BUFFER = NAME_BUFFER;
  _NCB = NCB;
  _NETCONNECTINFOSTRUCT = NETCONNECTINFOSTRUCT;
  _NETINFOSTRUCT = NETINFOSTRUCT;
  _NETRESOURCEA = NETRESOURCEA;
  _NETRESOURCEW = NETRESOURCEW;
  NMUPDOWN = record
    hdr: NMHDR;
    iPos: LongInt;
    iDelta: LongInt;
  end;
  _NM_UPDOWN = NMUPDOWN;
  _NOTIFYICONDATAA = NOTIFYICONDATAA;
  _NOTIFYICONDATAW = NOTIFYICONDATAW;
  _OBJECT_TYPE_LIST = OBJECT_TYPE_LIST;
  _OFSTRUCT = OFSTRUCT;
  _OSVERSIONINFOA = OSVERSIONINFOA;
  _OSVERSIONINFOW = OSVERSIONINFOW;
  _OUTLINETEXTMETRICA = OUTLINETEXTMETRICA;
  _OUTLINETEXTMETRICW = OUTLINETEXTMETRICW;
  _OUTPUT_DEBUG_STRING_INFO = OUTPUT_DEBUG_STRING_INFO;
  _OVERLAPPED = OVERLAPPED;
  _PARTITION_INFORMATION = PARTITION_INFORMATION;
  _PARTITION_INFORMATION_EX = PARTITION_INFORMATION_EX;
  _PERF_COUNTER_BLOCK = PERF_COUNTER_BLOCK;
  _PERF_COUNTER_DEFINITION = PERF_COUNTER_DEFINITION;
  _PERF_DATA_BLOCK = PERF_DATA_BLOCK;
  _PERF_INSTANCE_DEFINITION = PERF_INSTANCE_DEFINITION;
  _PERF_OBJECT_TYPE = PERF_OBJECT_TYPE;
  _POINTFLOAT = POINTFLOAT;
  _POINTL = TPoint;
  _PREVENT_MEDIA_REMOVAL = PREVENT_MEDIA_REMOVAL;
  _PRINTER_INFO_3 = PRINTER_INFO_3;
  _PRINTER_NOTIFY_INFO = PRINTER_NOTIFY_INFO;
  _PRINTER_NOTIFY_INFO_DATA = PRINTER_NOTIFY_INFO_DATA;
  _PRINTER_NOTIFY_OPTIONS = PRINTER_NOTIFY_OPTIONS;
  _PRINTER_NOTIFY_OPTIONS_TYPE = PRINTER_NOTIFY_OPTIONS_TYPE;
  _PRIVILEGE_SET = PRIVILEGE_SET;
  _PROCESS_HEAP_ENTRY = PROCESS_HEAP_ENTRY;
  _PROCESS_INFORMATION = PROCESS_INFORMATION;
  _PROPSHEETHEADERA = PROPSHEETHEADERA;
  _PROPSHEETHEADERW = PROPSHEETHEADERW;
  _PSHNOTIFY = PSHNOTIFY;
  _QUERY_SERVICE_CONFIGA = QUERY_SERVICE_CONFIGA;
  _QUERY_SERVICE_CONFIGW = QUERY_SERVICE_CONFIGW;
  _QUERY_SERVICE_LOCK_STATUSA = QUERY_SERVICE_LOCK_STATUSA;
  _QUERY_SERVICE_LOCK_STATUSW = QUERY_SERVICE_LOCK_STATUSW;
  _RASTERIZER_STATUS = RASTERIZER_STATUS;
  _REASSIGN_BLOCKS = REASSIGN_BLOCKS;
  _RECTL = TRect;
  _REMOTE_NAME_INFOA = REMOTE_NAME_INFOA;
  _REMOTE_NAME_INFOW = REMOTE_NAME_INFOW;
  _RGNDATA = RGNDATA;
  _RGNDATAHEADER = RGNDATAHEADER;
  _RIP_INFO = RIP_INFO;
  _SECURITY_ATTRIBUTES = SECURITY_ATTRIBUTES;
  _SECURITY_DESCRIPTOR = SECURITY_DESCRIPTOR;
  _SECURITY_IMPERSONATION_LEVEL = SECURITY_IMPERSONATION_LEVEL;
  _SECURITY_QUALITY_OF_SERVICE = SECURITY_QUALITY_OF_SERVICE;
  _SERVICE_STATUS = SERVICE_STATUS;
  _SERVICE_TABLE_ENTRYA = SERVICE_TABLE_ENTRYA;
  _SERVICE_TABLE_ENTRYW = SERVICE_TABLE_ENTRYW;
  _SESSION_BUFFER = SESSION_BUFFER;
  _SESSION_HEADER = SESSION_HEADER;
  _SET_PARTITION_INFORMATION = SET_PARTITION_INFORMATION;
  _SHITEMID = SHITEMID;
  _SID = SID;
  _SID_AND_ATTRIBUTES = SID_AND_ATTRIBUTES;
  _SID_IDENTIFIER_AUTHORITY = SID_IDENTIFIER_AUTHORITY;
  _SID_NAME_USE = SID_NAME_USE;
  _SINGLE_LIST_ENTRY = SINGLE_LIST_ENTRY;
  _SMALL_RECT = SMALL_RECT;
  _STARTUPINFOA = STARTUPINFOA;
  _STARTUPINFOW = STARTUPINFOW;
  _STRRET = STRRET;
  _SYSTEMTIME = SYSTEMTIME;
  _SYSTEM_AUDIT_ACE = SYSTEM_AUDIT_ACE;
  _SYSTEM_INFO = SYSTEM_INFO;
  _SYSTEM_POWER_STATUS = SYSTEM_POWER_STATUS;
  _TAPE_ERASE = TAPE_ERASE;
  _TAPE_GET_DRIVE_PARAMETERS = TAPE_GET_DRIVE_PARAMETERS;
  _TAPE_GET_MEDIA_PARAMETERS = TAPE_GET_MEDIA_PARAMETERS;
  _TAPE_GET_POSITION = TAPE_GET_POSITION;
  _TAPE_PREPARE = TAPE_PREPARE;
  _TAPE_SET_DRIVE_PARAMETERS = TAPE_SET_DRIVE_PARAMETERS;
  _TAPE_SET_MEDIA_PARAMETERS = TAPE_SET_MEDIA_PARAMETERS;
  _TAPE_SET_POSITION = TAPE_SET_POSITION;
  _TAPE_WRITE_MARKS = TAPE_WRITE_MARKS;
  _TBBUTTON = TBBUTTON;
  _TIME_ZONE_INFORMATION = TIME_ZONE_INFORMATION;
  _TOKEN_CONTROL = TOKEN_CONTROL;
  _TOKEN_DEFAULT_DACL = TOKEN_DEFAULT_DACL;
  _TOKEN_ELEVATION = TOKEN_ELEVATION;
  _TOKEN_ELEVATION_TYPE = TOKEN_ELEVATION_TYPE;
  _TOKEN_GROUPS = TOKEN_GROUPS;
  _TOKEN_INFORMATION_CLASS = TOKEN_INFORMATION_CLASS;
  _TOKEN_OWNER = TOKEN_OWNER;
  _TOKEN_PRIMARY_GROUP = TOKEN_PRIMARY_GROUP;
  _TOKEN_PRIVILEGES = TOKEN_PRIVILEGES;
  _TOKEN_SOURCE = TOKEN_SOURCE;
  _TOKEN_STATISTICS = TOKEN_STATISTICS;
  _TOKEN_TYPE = TOKEN_TYPE;
  _TOKEN_USER = TOKEN_USER;
  _TRANSMIT_FILE_BUFFERS = TRANSMIT_FILE_BUFFERS;
  _TRIVERTEX = TRIVERTEX;
  _ULARGE_INTEGER = ULARGE_INTEGER;
  _UNLOAD_DLL_DEBUG_INFO = UNLOAD_DLL_DEBUG_INFO;
  _VERIFY_INFORMATION = VERIFY_INFORMATION;
  _WIN32_FILE_ATTRIBUTE_DATA = WIN32_FILE_ATTRIBUTE_DATA;
  _WIN32_FIND_DATAA = WIN32_FIND_DATAA;
  _WIN32_FIND_DATAW = WIN32_FIND_DATAW;
  _WIN32_STREAM_ID = WIN32_STREAM_ID;
  _WINDOW_BUFFER_SIZE_RECORD = WINDOW_BUFFER_SIZE_RECORD;
  WIN_CERTIFICATE = record
    dwLength: DWORD;
    wRevision: Word;
    wCertificateType: Word;
    bCertificate: array[0..0] of Byte;
  end;
  _WIN_CERTIFICATE = WIN_CERTIFICATE;
  _XMM_SAVE_AREA32 = XMM_SAVE_AREA32;
  _charrange = CHARRANGE;
  _cpinfo = CPINFO;
  _cpinfoexA = CPINFOEXA;
  _cpinfoexW = CPINFOEXW;
  _currencyfmtA = CURRENCYFMTA;
  _devicemodeA = DEVMODEA;
  _devicemodeW = DEVMODEW;
  _editstream = EDITSTREAM;
  _encorrecttext = ENCORRECTTEXT;
  _endropfiles = ENDROPFILES;
  _enprotected = ENPROTECTED;
  FINDTEXTA = record
    chrg: CHARRANGE;
    lpstrText: LPCSTR;
  end;
  _findtext = FINDTEXTA;
  _formatrange = FORMATRANGE;
  _msgfilter = MSGFILTER;
  _numberfmtA = NUMBERFMTA;
  _numberfmtW = NUMBERFMTW;
  _paraformat = PARAFORMAT;
  _punctuation = PUNCTUATION;
  _repastespecial = REPASTESPECIAL;
  _reqresize = REQRESIZE;
  _selchange = SELCHANGE;
  _textrange = TEXTRANGEA;
  tagABORTPATH = EMRABORTPATH;
  tagBITMAP = BITMAP;
  tagBITMAPCOREHEADER = BITMAPCOREHEADER;
  tagBITMAPFILEHEADER = BITMAPFILEHEADER;
  tagBSTRBLOB = BSTRBLOB;
  tagCBTACTIVATESTRUCT = CBTACTIVATESTRUCT;
  tagCIEXYZ = CIEXYZ;
  tagCLIENTCREATESTRUCT = CLIENTCREATESTRUCT;
  tagCLIPDATA = CLIPDATA;
  tagCOLORADJUSTMENT = COLORADJUSTMENT;
  tagCOMBOBOXINFO = COMBOBOXINFO;
  tagCOMPAREITEMSTRUCT = COMPAREITEMSTRUCT;
  tagCONVCONTEXT = CONVCONTEXT;
  tagCONVINFO = CONVINFO;
  tagCOPYDATASTRUCT = COPYDATASTRUCT;
  tagCPLINFO = CPLINFO;
  tagCURSORSHAPE = CURSORSHAPE;
  tagCWPRETSTRUCT = CWPRETSTRUCT;
  tagCWPSTRUCT = CWPSTRUCT;
  tagDDEML_MSG_HOOK_DATA = DDEML_MSG_HOOK_DATA;
  tagDEBUGHOOKINFO = DEBUGHOOKINFO;
  tagDELETEITEMSTRUCT = DELETEITEMSTRUCT;
  tagDEVNAMES = DEVNAMES;
  tagDIBSECTION = DIBSECTION;
  tagDRAWITEMSTRUCT = DRAWITEMSTRUCT;
  tagEMR = EMR;
  tagEMRANGLEARC = EMRANGLEARC;
  tagEMRARC = EMRARC;
  tagEMRBITBLT = EMRBITBLT;
  tagEMRCREATEBRUSHINDIRECT = EMRCREATEBRUSHINDIRECT;
  tagEMRCREATECOLORSPACE = EMRCREATECOLORSPACE;
  tagEMRCREATEDIBPATTERNBRUSHPT = EMRCREATEDIBPATTERNBRUSHPT;
  tagEMRCREATEMONOBRUSH = EMRCREATEMONOBRUSH;
  tagEMRCREATEPALETTE = EMRCREATEPALETTE;
  tagEMRCREATEPEN = EMRCREATEPEN;
  tagEMRELLIPSE = EMRELLIPSE;
  tagEMREOF = EMREOF;
  tagEMREXCLUDECLIPRECT = EMREXCLUDECLIPRECT;
  tagEMREXTCREATEFONTINDIRECTW = EMREXTCREATEFONTINDIRECTW;
  tagEMREXTCREATEPEN = EMREXTCREATEPEN;
  tagEMREXTFLOODFILL = EMREXTFLOODFILL;
  tagEMREXTSELECTCLIPRGN = EMREXTSELECTCLIPRGN;
  tagEMREXTTEXTOUTA = EMREXTTEXTOUTA;
  tagEMRFILLPATH = EMRFILLPATH;
  tagEMRFILLRGN = EMRFILLRGN;
  tagEMRFORMAT = EMRFORMAT;
  tagEMRFRAMERGN = EMRFRAMERGN;
  tagEMRGDICOMMENT = EMRGDICOMMENT;
  tagEMRINVERTRGN = EMRINVERTRGN;
  tagEMRLINETO = EMRLINETO;
  tagEMRMASKBLT = EMRMASKBLT;
  tagEMRMODIFYWORLDTRANSFORM = EMRMODIFYWORLDTRANSFORM;
  tagEMROFFSETCLIPRGN = EMROFFSETCLIPRGN;
  tagEMRPLGBLT = EMRPLGBLT;
  tagEMRPOLYDRAW = EMRPOLYDRAW;
  tagEMRPOLYDRAW16 = EMRPOLYDRAW16;
  tagEMRPOLYLINE = EMRPOLYLINE;
  tagEMRPOLYLINE16 = EMRPOLYLINE16;
  tagEMRPOLYPOLYLINE = EMRPOLYPOLYLINE;
  tagEMRPOLYPOLYLINE16 = EMRPOLYPOLYLINE16;
  tagEMRPOLYTEXTOUTA = EMRPOLYTEXTOUTA;
  tagEMRRESIZEPALETTE = EMRRESIZEPALETTE;
  tagEMRRESTOREDC = EMRRESTOREDC;
  tagEMRROUNDRECT = EMRROUNDRECT;
  tagEMRSCALEVIEWPORTEXTEX = EMRSCALEVIEWPORTEXTEX;
  tagEMRSELECTCLIPPATH = EMRSELECTCLIPPATH;
  tagEMRSELECTOBJECT = EMRSELECTOBJECT;
  tagEMRSELECTPALETTE = EMRSELECTPALETTE;
  tagEMRSETARCDIRECTION = EMRSETARCDIRECTION;
  tagEMRSETCOLORADJUSTMENT = EMRSETCOLORADJUSTMENT;
  tagEMRSETDIBITSTODEVICE = EMRSETDIBITSTODEVICE;
  tagEMRSETMAPPERFLAGS = EMRSETMAPPERFLAGS;
  tagEMRSETMITERLIMIT = EMRSETMITERLIMIT;
  tagEMRSETPALETTEENTRIES = EMRSETPALETTEENTRIES;
  tagEMRSETPIXELV = EMRSETPIXELV;
  tagEMRSETTEXTCOLOR = EMRSETBKCOLOR;
  tagEMRSETVIEWPORTEXTEX = EMRSETVIEWPORTEXTEX;
  tagEMRSETVIEWPORTORGEX = EMRSETVIEWPORTORGEX;
  tagEMRSETWORLDTRANSFORM = EMRSETWORLDTRANSFORM;
  tagEMRSTRETCHBLT = EMRSTRETCHBLT;
  tagEMRSTRETCHDIBITS = EMRSTRETCHDIBITS;
  tagEMRTEXT = EMRTEXT;
  tagENHMETAHEADER = ENHMETAHEADER;
  tagENHMETARECORD = ENHMETARECORD;
  tagENUMLOGFONTA = ENUMLOGFONTA;
  tagENUMLOGFONTEXA = ENUMLOGFONTEXA;
  tagENUMLOGFONTEXW = ENUMLOGFONTEXW;
  tagENUMLOGFONTW = ENUMLOGFONTW;
  tagEVENTMSG = EVENTMSG;
  tagEXTLOGFONTA = EXTLOGFONTA;
  tagEXTLOGFONTW = EXTLOGFONTW;
  tagEXTLOGPEN = EXTLOGPEN;
  tagFILTERKEYS = FILTERKEYS;
  tagFONTSIGNATURE = FONTSIGNATURE;
  tagGCP_RESULTSA = GCP_RESULTSA;
  tagGCP_RESULTSW = GCP_RESULTSW;
  tagHANDLETABLE = HANDLETABLE;
  tagHELPINFO = HELPINFO;
  tagHSZPAIR = HSZPAIR;
  tagKERNINGPAIR = KERNINGPAIR;
  tagLAYERPLANEDESCRIPTOR = LAYERPLANEDESCRIPTOR;
  tagLOCALESIGNATURE = LOCALESIGNATURE;
  tagLOGBRUSH = LOGBRUSH;
  tagLOGCOLORSPACEA = LOGCOLORSPACEA;
  tagLOGCOLORSPACEW = LOGCOLORSPACEW;
  tagLOGFONTA = LOGFONTA;
  tagLOGFONTW = LOGFONTW;
  tagLOGPALETTE = LOGPALETTE;
  tagLOGPEN = LOGPEN;
  tagMEASUREITEMSTRUCT = MEASUREITEMSTRUCT;
  tagMENUBARINFO = MENUBARINFO;
  tagMENUGETOBJECTINFO = MENUGETOBJECTINFO;
  tagMENUINFO = MENUINFO;
  tagMENUITEMINFOA = MENUITEMINFOA;
  tagMENUITEMINFOW = MENUITEMINFOW;
  tagMETAFILEPICT = METAFILEPICT;
  tagMETAHEADER = METAHEADER;
  tagMETARECORD = METARECORD;
  tagMINIMIZEDMETRICS = MINIMIZEDMETRICS;
  tagMINMAXINFO = MINMAXINFO;
  tagMONCBSTRUCT = MONCBSTRUCT;
  tagMONCONVSTRUCT = MONCONVSTRUCT;
  tagMONERRSTRUCT = MONERRSTRUCT;
  tagMONHSZSTRUCTA = MONHSZSTRUCTA;
  tagMONHSZSTRUCTW = MONHSZSTRUCTW;
  tagMONLINKSTRUCT = MONLINKSTRUCT;
  tagMONMSGSTRUCT = MONMSGSTRUCT;
  tagMOUSEHOOKSTRUCT = MOUSEHOOKSTRUCT;
  tagMSG = MSG;
  tagMULTIKEYHELPA = MULTIKEYHELPA;
  tagMULTIKEYHELPW = MULTIKEYHELPW;
  tagNEWCPLINFOA = NEWCPLINFOA;
  tagNEWCPLINFOW = NEWCPLINFOW;
  tagNEWTEXTMETRICA = NEWTEXTMETRICA;
  tagNEWTEXTMETRICEXA = NEWTEXTMETRICEXA;
  tagNEWTEXTMETRICEXW = NEWTEXTMETRICEXW;
  tagNEWTEXTMETRICW = NEWTEXTMETRICW;
  tagNMHDR = NMHDR;
  tagPAINTSTRUCT = PAINTSTRUCT;
  tagPALETTEENTRY = PALETTEENTRY;
  tagPANOSE = PANOSE;
  tagPIXELFORMATDESCRIPTOR = PIXELFORMATDESCRIPTOR;
  tagPOINT = TPoint;
  tagPOINTFX = POINTFX;
  tagPOINTS = POINTS;
  tagRAWHID = RAWHID;
  tagRAWINPUT = RAWINPUT;
  tagRAWINPUTDEVICE = RAWINPUTDEVICE;
  tagRAWINPUTDEVICELIST = RAWINPUTDEVICELIST;
  tagRAWINPUTHEADER = RAWINPUTHEADER;
  tagRAWKEYBOARD = RAWKEYBOARD;
  tagRAWMOUSE = RAWMOUSE;
  tagRGBQUAD = RGBQUAD;
  tagRGBTRIPLE = RGBTRIPLE;
  tagRID_DEVICE_INFO = RID_DEVICE_INFO;
  tagRID_DEVICE_INFO_HID = RID_DEVICE_INFO_HID;
  tagRID_DEVICE_INFO_KEYBOARD = RID_DEVICE_INFO_KEYBOARD;
  tagRID_DEVICE_INFO_MOUSE = RID_DEVICE_INFO_MOUSE;
  tagSCROLLINFO = SCROLLINFO;
  tagSIZE = TSize;
  tagSTICKYKEYS = STICKYKEYS;
  tagSTYLESTRUCT = STYLESTRUCT;
  tagTEXTMETRICA = TEXTMETRICA;
  tagTEXTMETRICW = TEXTMETRICW;
  tagTOGGLEKEYS = TOGGLEKEYS;
  tagTPMPARAMS = TPMPARAMS;
  tagTTPOLYCURVE = TTPOLYCURVE;
  tagUSEROBJECTFLAGS = USEROBJECTFLAGS;
  tagWINDOWINFO = WINDOWINFO;
  DeviceMode = DEVMODEA;
  ENHMETAFILEPROC = ENHMFENUMPROC;
  ENUMFONTSEXPROC = FONTENUMPROCA;
  ENUMFONTSEXPROCA = FONTENUMPROCA;
  ENUMFONTSEXPROCW = FONTENUMPROCW;
  ENUMFONTSPROC = FONTENUMPROCA;
  ENUMFONTSPROCA = FONTENUMPROCA;
  ENUMFONTSPROCW = FONTENUMPROCW;
  ENUMMETAFILEPROC = MFENUMPROC;
  ENUMOBJECTSPROC = GOBJENUMPROC;
  ENUM_SERVICE_STATUS = ENUM_SERVICE_STATUSA;
  ENUMSERVICESTATUS = ENUM_SERVICE_STATUS;
  ENUMWINDOWSPROC = WNDENUMPROC;
  ENUMWINDOWSTATIONPROC = WINSTAENUMPROCA;
  ENUMWINDOWSTATIONPROCA = WINSTAENUMPROCA;
  ENUMWINDOWSTATIONPROCW = WINSTAENUMPROCW;
  FONTENUMEXPROC = FONTENUMPROCA;
  FONTENUMEXPROCA = FONTENUMPROCA;
  FONTENUMEXPROCW = FONTENUMPROCW;
  GCP_RESULTS = GCP_RESULTSA;
  GCPRESULTS = GCP_RESULTS;
  HALFLRESULT = Word;
  HALFPARAM = Word;
  HALFPARAMBOOL = WordBool;
  HDITEMA = record
    mask: UINT;
    cxy: LongInt;
    pszText: LPSTR;
    hbm: HBITMAP;
    cchTextMax: LongInt;
    fmt: LongInt;
    lParam: LPARAM;
    iImage: LongInt;
    iOrder: LongInt;
    _type: UINT;
    pvFilter: Pointer;
    state: UINT;
  end;
  HD_ITEM = HDITEMA;
  PHDITEMA = ^HDITEMA;
  NMHEADERA = record
    hdr: NMHDR;
    iItem: LongInt;
    iButton: LongInt;
    pitem: PHDITEMA;
  end;
  HD_NOTIFY = NMHEADERA;
  IMAGESECTIONHEADER = IMAGE_SECTION_HEADER;
  LPFPO_DATA = PFPO_DATA;
  LPHITTESTINFO = ^TVHITTESTINFO;
  LPIMAGE_BOUND_FORWARDER_REF = PIMAGE_BOUND_FORWARDER_REF;
  LPIMAGE_BOUND_IMPORT_DESCRIPTOR = PIMAGE_BOUND_IMPORT_DESCRIPTOR;
  LPIMAGE_COFF_SYMBOLS_HEADER = PIMAGE_COFF_SYMBOLS_HEADER;
  LPIMAGE_EXPORT_DIRECTORY = PIMAGE_EXPORT_DIRECTORY;
  LPIMAGE_FUNCTION_ENTRY = PIMAGE_FUNCTION_ENTRY;
  LPIMAGE_FUNCTION_ENTRY64 = PIMAGE_FUNCTION_ENTRY64;
  LPIMAGE_IMPORT_BY_NAME = PIMAGE_IMPORT_BY_NAME;
  LPIMAGE_IMPORT_DESCRIPTOR = PIMAGE_IMPORT_DESCRIPTOR;
  LPIMAGE_THUNK_DATA = PIMAGE_THUNK_DATA;
  LPIMAGE_THUNK_DATA32 = PIMAGE_THUNK_DATA32;
  LPIMAGE_THUNK_DATA64 = PIMAGE_THUNK_DATA64;
  LPIMAGE_TLS_DIRECTORY = PIMAGE_TLS_DIRECTORY;
  LPIMAGE_TLS_DIRECTORY32 = PIMAGE_TLS_DIRECTORY32;
  LPIMAGE_TLS_DIRECTORY64 = PIMAGE_TLS_DIRECTORY64;
  LPLONGLONG = PInt64;
  PLPRAWINPUT = ^LPRAWINPUT;
  LPLPRAWINPUT = PLPRAWINPUT;
  LPMENUGETOBJECTINFO = PMENUGETOBJECTINFO;
  PNEWTEXTMETRICEX = ^NEWTEXTMETRICEX;
  LPNEWTEXTMETRICEX = PNEWTEXTMETRICEX;
  PNEWTEXTMETRICEXA = ^NEWTEXTMETRICEXA;
  LPNEWTEXTMETRICEXA = PNEWTEXTMETRICEXA;
  PNEWTEXTMETRICEXW = ^NEWTEXTMETRICEXW;
  LPNEWTEXTMETRICEXW = PNEWTEXTMETRICEXW;
  TVITEMA = record
    mask: UINT;
    hItem: HTREEITEM;
    state: UINT;
    stateMask: UINT;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iImage: LongInt;
    iSelectedImage: LongInt;
    cChildren: LongInt;
    lParam: LPARAM;
  end;
  NMTREEVIEWA = record
    hdr: NMHDR;
    action: UINT;
    itemOld: TVITEMA;
    itemNew: TVITEMA;
    ptDrag: TPoint;
  end;
  PNMTREEVIEWA = ^NMTREEVIEWA;
  LPNM_TREEVIEW = PNMTREEVIEWA;
  PPCSTR = ^PCSTR;
  LPPCSTR = PPCSTR;
  PCTSTR = LPCSTR;
  PPCTSTR = ^PCTSTR;
  LPPCTSTR = PPCTSTR;
  PPCWSTR = ^PCWSTR;
  LPPCWSTR = PPCWSTR;
  LPPRIVILEGE_SET = PPRIVILEGE_SET;
  LPPSTR = PPAnsiChar;
  PPTSTR = ^PTSTR;
  LPPTSTR = PPTSTR;
  LPPWSTR = PPWSTR;
  LPSID_IDENTIFIER_AUTHORITY = PSID_IDENTIFIER_AUTHORITY;
  NMTOOLBARA = record
    hdr: NMHDR;
    iItem: LongInt;
    tbButton: TBBUTTON;
    cchText: LongInt;
    pszText: LPSTR;
    rcButton: TRect;
  end;
  PNMTOOLBARA = ^NMTOOLBARA;
  LPTBNOTIFY = PNMTOOLBARA;
  LPTOKEN_GROUPS = PTOKEN_GROUPS;
  LPTOKEN_PRIVILEGES = PTOKEN_PRIVILEGES;
  PTTTOOLINFOA = ^TTTOOLINFOA;
  LPTOOLINFO = PTTTOOLINFOA;
  PNMTTDISPINFOA = ^NMTTDISPINFOA;
  LPTOOLTIPTEXT = PNMTTDISPINFOA;
  TVINSERTSTRUCTA = record
    hParent: HTREEITEM;
    hInsertAfter: HTREEITEM;
    case Integer of
      0: (
        itemex: TVITEMEXA;
      );
      1: (
        item: TVITEMA;
      );
  end;
  PTVINSERTSTRUCTA = ^TVINSERTSTRUCTA;
  LPTV_INSERTSTRUCT = PTVINSERTSTRUCTA;
  PTVITEMA = ^TVITEMA;
  LPTV_ITEM = PTVITEMA;
  LVCOLUMNA = record
    mask: UINT;
    fmt: LongInt;
    cx: LongInt;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iSubItem: LongInt;
    iImage: LongInt;
    iOrder: LongInt;
    cxMin: LongInt;
    cxDefault: LongInt;
    cxIdeal: LongInt;
  end;
  LV_COLUMN = LVCOLUMNA;
  LVITEMA = record
    mask: UINT;
    iItem: LongInt;
    iSubItem: LongInt;
    state: UINT;
    stateMask: UINT;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iImage: LongInt;
    lParam: LPARAM;
    iIndent: LongInt;
    iGroupId: LongInt;
    cColumns: UINT;
    puColumns: PUINT;
    piColFmt: PLongInt;
    iGroup: LongInt;
  end;
  NMLVDISPINFOA = record
    hdr: NMHDR;
    item: LVITEMA;
  end;
  LV_DISPINFO = NMLVDISPINFOA;
  LVFINDINFOA = record
    flags: UINT;
    psz: LPCSTR;
    lParam: LPARAM;
    pt: TPoint;
    vkDirection: UINT;
  end;
  LV_FINDINFO = LVFINDINFOA;
  LV_ITEM = LVITEMA;
  MakeIntResource = PAnsiChar;
  MakeIntResourceA = PAnsiChar;
  MakeIntResourceW = PWideChar;
  NM_TREEVIEW = NMTREEVIEWA;
  PACCEL = ^ACCEL;
  PACCESSTIMEOUT = ^ACCESSTIMEOUT;
  PACL_REVISION_INFORMATION = ^ACL_REVISION_INFORMATION;
  PACLREVISIONINFORMATION = PACL_REVISION_INFORMATION;
  PACL_SIZE_INFORMATION = ^ACL_SIZE_INFORMATION;
  PACLSIZEINFORMATION = PACL_SIZE_INFORMATION;
  PACTION_HEADER = ^ACTION_HEADER;
  PACTIONHEADER = PACTION_HEADER;
  PADAPTER_STATUS = ^ADAPTER_STATUS;
  PADAPTERSTATUS = PADAPTER_STATUS;
  PANIMATIONINFO = ^ANIMATIONINFO;
  PBLOB = ^BLOB;
  PBSTRBLOB = ^BSTRBLOB;
  PBY_HANDLE_FILE_INFORMATION = ^BY_HANDLE_FILE_INFORMATION;
  PBYHANDLEFILEINFORMATION = PBY_HANDLE_FILE_INFORMATION;
  PCBTACTIVATESTRUCT = ^CBTACTIVATESTRUCT;
  PCBT_CREATEWND = ^CBT_CREATEWND;
  PCHARFORMATA = ^CHARFORMATA;
  PCHARFORMAT = PCHARFORMATA;
  PCHARFORMATW = ^CHARFORMATW;
  CHOOSECOLOR = CHOOSECOLORA;
  PCHOOSECOLOR = ^CHOOSECOLOR;
  CHOOSEFONT = CHOOSEFONTA;
  PCHOOSEFONT = ^CHOOSEFONT;
  PCIEXYZ = ^CIEXYZ;
  PCIEXYZTRIPLE = ^CIEXYZTRIPLE;
  PCLIENTCREATESTRUCT = ^CLIENTCREATESTRUCT;
  PCLIPDATA = ^CLIPDATA;
  PCLSID = PGUID;
  PCMINVOKECOMMANDINFO = ^CMINVOKECOMMANDINFO;
  PCOLORMAP = ^COLORMAP;
  PCOMMCONFIG = ^COMMCONFIG;
  PCOMMPROP = ^COMMPROP;
  PCOMMTIMEOUTS = ^COMMTIMEOUTS;
  PCOMPCOLOR = ^COMPCOLOR;
  PCOMSTAT = ^COMSTAT;
  PCONNECTDLGSTRUCT = ^CONNECTDLGSTRUCT;
  PCONNECTDLGSTRUCTA = ^CONNECTDLGSTRUCTA;
  PCONNECTDLGSTRUCTW = ^CONNECTDLGSTRUCTW;
  PCONSOLECURSORINFO = PCONSOLE_CURSOR_INFO;
  PCONSOLESCREENBUFFERINFO = PCONSOLE_SCREEN_BUFFER_INFO;
  PCPLINFO = ^CPLINFO;
  PCREATE_PROCESS_DEBUG_INFO = ^CREATE_PROCESS_DEBUG_INFO;
  PCREATEPROCESSDEBUGINFO = PCREATE_PROCESS_DEBUG_INFO;
  PCREATESTRUCT = ^CREATESTRUCT;
  PCREATE_THREAD_DEBUG_INFO = ^CREATE_THREAD_DEBUG_INFO;
  PCREATETHREADDEBUGINFO = PCREATE_THREAD_DEBUG_INFO;
  PCRITICALSECTION = PRTLCriticalSection;
  PCRITICALSECTIONDEBUG = PCRITICAL_SECTION_DEBUG;
  PCURRENCYFMT = ^CURRENCYFMT;
  PCURSORSHAPE = ^CURSORSHAPE;
  PCharInfo = PCHAR_INFO;
  PDATATYPES_INFO_1 = ^DATATYPES_INFO_1;
  PDATATYPESINFO1 = PDATATYPES_INFO_1;
  PDCB = ^DCB;
  PDDEACK = ^DDEACK;
  PDDEADVISE = ^DDEADVISE;
  PDDEDATA = ^DDEDATA;
  PDDELN = ^DDELN;
  PDDEML_MSG_HOOK_DATA = ^DDEML_MSG_HOOK_DATA;
  PDDEMLMSGHOOKDATA = PDDEML_MSG_HOOK_DATA;
  PDDEPOKE = ^DDEPOKE;
  PDDEUP = ^DDEUP;
  PDEBUG_EVENT = ^DEBUG_EVENT;
  PDEBUGEVENT = PDEBUG_EVENT;
  PDEVBROADCASTHDR = PDEV_BROADCAST_HDR;
  PDEVBROADCASTOEM = PDEV_BROADCAST_OEM;
  PDEVBROADCASTPORT = PDEV_BROADCAST_PORT;
  PDEV_BROADCAST_USERDEFINED = ^_DEV_BROADCAST_USERDEFINED;
  PDEVBROADCASTUSERDEFINED = PDEV_BROADCAST_USERDEFINED;
  PDEVBROADCASTVOLUME = PDEV_BROADCAST_VOLUME;
  PDEVNAMES = ^DEVNAMES;
  PDISCDLGSTRUCT = ^DISCDLGSTRUCT;
  PDISCDLGSTRUCTA = ^DISCDLGSTRUCTA;
  PDISCDLGSTRUCTW = ^DISCDLGSTRUCTW;
  PDISK_GEOMETRY = ^DISK_GEOMETRY;
  PDISKGEOMETRY = PDISK_GEOMETRY;
  PDISK_PERFORMANCE = ^DISK_PERFORMANCE;
  PDISKPERFORMANCE = PDISK_PERFORMANCE;
  PDLGTEMPLATE = ^DLGTEMPLATE;
  PDOCINFO = ^DOCINFO;
  PDOC_INFO_1 = ^DOC_INFO_1;
  PDOCINFO1 = PDOC_INFO_1;
  PDOC_INFO_2 = ^DOC_INFO_2;
  PDOCINFO2 = PDOC_INFO_2;
  PDRAGLISTINFO = ^DRAGLISTINFO;
  PDRAWTEXTPARAMS = ^DRAWTEXTPARAMS;
  PDRIVE_LAYOUT_INFORMATION = ^DRIVE_LAYOUT_INFORMATION;
  PDRIVELAYOUTINFORMATION = PDRIVE_LAYOUT_INFORMATION;
  PDRIVER_INFO_1 = ^DRIVER_INFO_1;
  PDRIVERINFO1 = PDRIVER_INFO_1;
  PDRIVER_INFO_2 = ^DRIVER_INFO_2;
  PDRIVERINFO2 = PDRIVER_INFO_2;
  PDRIVER_INFO_3 = ^DRIVER_INFO_3;
  PDRIVERINFO3 = PDRIVER_INFO_3;
  PDeviceMode = PDEVMODEA;
  PDeviceModeA = PDEVMODEA;
  PDeviceModeW = PDEVMODEW;
  PENOLEOPFAILED = ^ENOLEOPFAILED;
  PENSAVECLIPBOARD = ^ENSAVECLIPBOARD;
  PENUMLOGFONT = ^ENUMLOGFONT;
  PENUMLOGFONTA = ^ENUMLOGFONTA;
  PENUMLOGFONTEX = ^ENUMLOGFONTEX;
  PENUMLOGFONTEXA = ^ENUMLOGFONTEXA;
  PENUMLOGFONTEXW = ^ENUMLOGFONTEXW;
  PENUMLOGFONTW = ^ENUMLOGFONTW;
  PENUM_SERVICE_STATUS = ^ENUM_SERVICE_STATUS;
  PENUMSERVICESTATUS = PENUM_SERVICE_STATUS;
  PENUM_SERVICE_STATUSA = ^ENUM_SERVICE_STATUSA;
  PENUMSERVICESTATUSA = PENUM_SERVICE_STATUSA;
  PENUM_SERVICE_STATUSW = ^ENUM_SERVICE_STATUSW;
  PENUMSERVICESTATUSW = PENUM_SERVICE_STATUSW;
  PEXCEPTION_DEBUG_INFO = ^EXCEPTION_DEBUG_INFO;
  PEXCEPTIONDEBUGINFO = PEXCEPTION_DEBUG_INFO;
  PEXCEPTIONPOINTERS = PEXCEPTION_POINTERS;
  PEXCEPTIONRECORD = PEXCEPTION_RECORD;
  PEXIT_PROCESS_DEBUG_INFO = ^EXIT_PROCESS_DEBUG_INFO;
  PEXITPROCESSDEBUGINFO = PEXIT_PROCESS_DEBUG_INFO;
  PEXIT_THREAD_DEBUG_INFO = ^EXIT_THREAD_DEBUG_INFO;
  PEXITTHREADDEBUGINFO = PEXIT_THREAD_DEBUG_INFO;
  PExceptionRecord32 = PEXCEPTION_RECORD32;
  PExceptionRecord64 = PEXCEPTION_RECORD64;
  PFILEOP_FLAGS = ^FILEOP_FLAGS;
  PFILEOPFLAGS = PFILEOP_FLAGS;
  PFILTERKEYS = ^FILTERKEYS;
  PFINDEX_INFO_LEVELS = ^FINDEX_INFO_LEVELS;
  PFINDEX_SEARCH_OPS = ^FINDEX_SEARCH_OPS;
  PFIND_NAME_BUFFER = ^FIND_NAME_BUFFER;
  PFINDNAMEBUFFER = PFIND_NAME_BUFFER;
  PFIND_NAME_HEADER = ^FIND_NAME_HEADER;
  PFINDNAMEHEADER = PFIND_NAME_HEADER;
  PFINDREPLACE = ^FINDREPLACE;
  PFIXED = ^FIXED;
  PFOCUS_EVENT_RECORD = ^FOCUS_EVENT_RECORD;
  PFOCUSEVENTRECORD = PFOCUS_EVENT_RECORD;
  PFORMAT_PARAMETERS = ^FORMAT_PARAMETERS;
  PFORMATPARAMETERS = PFORMAT_PARAMETERS;
  PFORM_INFO_1 = ^FORM_INFO_1;
  PFORMINFO1 = PFORM_INFO_1;
  PFXPT16DOT16 = ^FXPT16DOT16;
  PFXPT2DOT30 = ^FXPT2DOT30;
  PGCP_RESULTS = ^GCP_RESULTS;
  PGCPRESULTS = PGCP_RESULTS;
  PGCP_RESULTSA = ^GCP_RESULTSA;
  PGCPRESULTSA = PGCP_RESULTSA;
  PGCP_RESULTSW = ^GCP_RESULTSW;
  PGCPRESULTSW = PGCP_RESULTSW;
  PGENERICMAPPING = PGENERIC_MAPPING;
  PGLYPHMETRICS = ^GLYPHMETRICS;
  PGROUPINFO2 = PGROUP_INFO_2;
  PHDHITTESTINFO = ^HDHITTESTINFO;
  PHDITEM = PHDITEMA;
  PHDLAYOUT = ^HDLAYOUT;
  PNMHEADERA = ^NMHEADERA;
  PHDNOTIFY = PNMHEADERA;
  PHELPINFO = ^HELPINFO;
  PHIGHCONTRAST = ^HIGHCONTRAST;
  PHRESULT = ^HRESULT;
  PCIDA = ^CIDA;
  PIDA = PCIDA;
  PIID = PGUID;
  PIMAGEDOSHEADER = PIMAGE_DOS_HEADER;
  PIMAGEINFO = ^IMAGEINFO;
  PIMAGESECTIONHEADER = PIMAGE_SECTION_HEADER;
  PINPUTRECORD = PINPUT_RECORD;
  PITEMIDLIST = ^ITEMIDLIST;
  PImageDataDirectory = PIMAGE_DATA_DIRECTORY;
  PImageDebugDirectory = PIMAGE_DEBUG_DIRECTORY;
  PImageFileHeader = PIMAGE_FILE_HEADER;
  PImageNtHeaders = PIMAGE_NT_HEADERS;
  PImageNtHeaders32 = PIMAGE_NT_HEADERS32;
  PImageNtHeaders64 = PIMAGE_NT_HEADERS64;
  PImageOptionalHeader = PIMAGE_OPTIONAL_HEADER;
  PImageOptionalHeader32 = PIMAGE_OPTIONAL_HEADER32;
  PImageOptionalHeader64 = PIMAGE_OPTIONAL_HEADER64;
  PImageRomHeaders = PIMAGE_ROM_HEADERS;
  PImageRomOptionalHeader = PIMAGE_ROM_OPTIONAL_HEADER;
  PJOB_INFO_1 = ^JOB_INFO_1;
  PJOBINFO1 = PJOB_INFO_1;
  PJOB_INFO_2 = ^JOB_INFO_2;
  PJOBINFO2 = PJOB_INFO_2;
  PKERNINGPAIR = ^KERNINGPAIR;
  PKEY_EVENT_RECORD = ^KEY_EVENT_RECORD;
  PKEYEVENTRECORD = PKEY_EVENT_RECORD;
  PKeyboardState = ^TKeyboardState;
  PLANA_ENUM = ^LANA_ENUM;
  PLANAENUM = PLANA_ENUM;
  PLDTENTRY = PLDT_ENTRY;
  PLISTENTRY = PLIST_ENTRY;
  PLOAD_DLL_DEBUG_INFO = ^LOAD_DLL_DEBUG_INFO;
  PLOADDLLDEBUGINFO = PLOAD_DLL_DEBUG_INFO;
  PLOCALGROUPINFO0 = PLOCALGROUP_INFO_0;
  PLOCALGROUP_MEMBERS_INFO_0 = ^LOCALGROUP_MEMBERS_INFO_0;
  PLOCALGROUPMEMBERSINFO0 = PLOCALGROUP_MEMBERS_INFO_0;
  PLOCALGROUP_MEMBERS_INFO_3 = ^LOCALGROUP_MEMBERS_INFO_3;
  PLOCALGROUPMEMBERSINFO3 = PLOCALGROUP_MEMBERS_INFO_3;
  PLOGCOLORSPACE = ^LOGCOLORSPACE;
  PLOGCOLORSPACEA = ^LOGCOLORSPACEA;
  PLOGCOLORSPACEW = ^LOGCOLORSPACEW;
  PLRESULT = ^LRESULT;
  PLUIDANDATTRIBUTES = PLUID_AND_ATTRIBUTES;
  PLUIDANDATTRIBUTESARRAY = PLUID_AND_ATTRIBUTES_ARRAY;
  PLVCOLUMNA = ^LVCOLUMNA;
  PLVCOLUMN = PLVCOLUMNA;
  PNMLVDISPINFOA = ^NMLVDISPINFOA;
  PLVDISPINFO = PNMLVDISPINFOA;
  PLVFINDINFOA = ^LVFINDINFOA;
  PLVFINDINFO = PLVFINDINFOA;
  PLVHITTESTINFO = ^LVHITTESTINFO;
  PLVITEMA = ^LVITEMA;
  PLVITEM = PLVITEMA;
  PNMLVKEYDOWN = ^NMLVKEYDOWN;
  PLVKEYDOWN = PNMLVKEYDOWN;
  PMDICREATESTRUCT = ^MDICREATESTRUCT;
  PMEMORYBASICINFORMATION = PMEMORY_BASIC_INFORMATION;
  PMEMORYSTATUS = ^MEMORYSTATUS;
  PMENUEVENTRECORD = PMENU_EVENT_RECORD;
  PMENUINFO = ^MENUINFO;
  PMENUITEMINFO = ^MENUITEMINFO;
  PMENUITEMINFOA = ^MENUITEMINFOA;
  PMENUITEMINFOW = ^MENUITEMINFOW;
  PMETAFILEPICT = ^METAFILEPICT;
  PMONITOR_INFO_1 = ^MONITOR_INFO_1;
  PMONITORINFO1 = PMONITOR_INFO_1;
  PMONITOR_INFO_2 = ^MONITOR_INFO_2;
  PMONITORINFO2 = PMONITOR_INFO_2;
  PMOUSE_EVENT_RECORD = ^MOUSE_EVENT_RECORD;
  PMOUSEEVENTRECORD = PMOUSE_EVENT_RECORD;
  PMOUSEKEYS = ^MOUSEKEYS;
  PNAME_BUFFER = ^NAME_BUFFER;
  PNAMEBUFFER = PNAME_BUFFER;
  PNCCALCSIZE_PARAMS = ^NCCALCSIZE_PARAMS;
  PNCCALCSIZEPARAMS = PNCCALCSIZE_PARAMS;
  PNETCONNECTINFOSTRUCT = ^NETCONNECTINFOSTRUCT;
  PNETINFOSTRUCT = ^NETINFOSTRUCT;
  PNETRESOURCE = ^NETRESOURCE;
  PNETRESOURCEA = ^NETRESOURCEA;
  PNETRESOURCEW = ^NETRESOURCEW;
  PNEWCPLINFO = ^NEWCPLINFO;
  PNEWCPLINFOA = ^NEWCPLINFOA;
  PNEWCPLINFOW = ^NEWCPLINFOW;
  PNMHDR = ^NMHDR;
  PNMLISTVIEW = ^NMLISTVIEW;
  PNMTREEVIEW = PNMTREEVIEWA;
  PNMUPDOWN = ^NMUPDOWN;
  PNUMBERFMT = ^NUMBERFMT;
  POFN = ^OPENFILENAMEA;
  POFNOTIFY = ^OFNOTIFY;
  POPENFILENAME = ^OPENFILENAME;
  POPENFILENAME_NT4 = ^OPENFILENAME_NT4;
  POUTPUT_DEBUG_STRING_INFO = ^OUTPUT_DEBUG_STRING_INFO;
  POUTPUTDEBUGSTRINGINFO = POUTPUT_DEBUG_STRING_INFO;
  POVERLAPPED = ^OVERLAPPED;
  POBJECT_TYPE_LIST = ^OBJECT_TYPE_LIST;
  PObjectTypeList = POBJECT_TYPE_LIST;
  PAGESETUPDLG = PAGESETUPDLGA;
  PPAGESETUPDLG = ^PAGESETUPDLG;
  PPANOSE = ^PANOSE;
  PPARTITION_INFORMATION = ^PARTITION_INFORMATION;
  PPARTITIONINFORMATION = PPARTITION_INFORMATION;
  PPARTITION_INFORMATION_EX = ^PARTITION_INFORMATION_EX;
  PPARTITIONINFORMATION_EX = PPARTITION_INFORMATION_EX;
  PPARTITION_STYLE = ^PARTITION_STYLE;
  PPD = ^PRINTDLGA;
  PPERF_COUNTER_BLOCK = ^PERF_COUNTER_BLOCK;
  PPERFCOUNTERBLOCK = PPERF_COUNTER_BLOCK;
  PPERF_COUNTER_DEFINITION = ^PERF_COUNTER_DEFINITION;
  PPERFCOUNTERDEFINITION = PPERF_COUNTER_DEFINITION;
  PPERF_DATA_BLOCK = ^PERF_DATA_BLOCK;
  PPERFDATABLOCK = PPERF_DATA_BLOCK;
  PPERF_INSTANCE_DEFINITION = ^PERF_INSTANCE_DEFINITION;
  PPERFINSTANCEDEFINITION = PPERF_INSTANCE_DEFINITION;
  PPERF_OBJECT_TYPE = ^PERF_OBJECT_TYPE;
  PPERFOBJECTTYPE = PPERF_OBJECT_TYPE;
  PPIMAGE_BOUND_FORWARDER_REF = ^PIMAGE_BOUND_FORWARDER_REF;
  PPIMAGE_BOUND_IMPORT_DESCRIPTOR = ^PIMAGE_BOUND_IMPORT_DESCRIPTOR;
  PPIMAGE_IMPORT_BY_NAME = ^PIMAGE_IMPORT_BY_NAME;
  PPIMAGE_IMPORT_DESCRIPTOR = ^PIMAGE_IMPORT_DESCRIPTOR;
  PPIMAGE_SECTION_HEADER = ^PIMAGE_SECTION_HEADER;
  PPIMAGE_THUNK_DATA = ^PIMAGE_THUNK_DATA;
  PPIMAGE_THUNK_DATA32 = ^PIMAGE_THUNK_DATA32;
  PPIMAGE_THUNK_DATA64 = ^PIMAGE_THUNK_DATA64;
  PPIMAGE_TLS_DIRECTORY = ^PIMAGE_TLS_DIRECTORY;
  PPIMAGE_TLS_DIRECTORY32 = ^PIMAGE_TLS_DIRECTORY32;
  PPIMAGE_TLS_DIRECTORY64 = ^PIMAGE_TLS_DIRECTORY64;
  PPOINTFX = ^POINTFX;
  PPORT_INFO_1 = ^PORT_INFO_1;
  PPORTINFO1 = PPORT_INFO_1;
  PPORT_INFO_2 = ^PORT_INFO_2;
  PPORTINFO2 = PPORT_INFO_2;
  PPREVENT_MEDIA_REMOVAL = ^PREVENT_MEDIA_REMOVAL;
  PPREVENTMEDIAREMOVAL = PPREVENT_MEDIA_REMOVAL;
  PRINTDLG = PRINTDLGA;
  PPRINTDLG = ^PRINTDLG;
  PPRINTER_DEFAULTS = ^PRINTER_DEFAULTS;
  PPRINTERDEFAULTS = PPRINTER_DEFAULTS;
  PPRINTERINFO1 = PPRINTER_INFO_1;
  PPRINTER_INFO_2 = ^PRINTER_INFO_2;
  PPRINTERINFO2 = PPRINTER_INFO_2;
  PPRINTER_INFO_3 = ^PRINTER_INFO_3;
  PPRINTERINFO3 = PPRINTER_INFO_3;
  PPRINTER_INFO_4 = ^PRINTER_INFO_4;
  PPRINTERINFO4 = PPRINTER_INFO_4;
  PPRINTER_INFO_5 = ^PRINTER_INFO_5;
  PPRINTERINFO5 = PPRINTER_INFO_5;
  PPRINTER_NOTIFY_INFO = ^PRINTER_NOTIFY_INFO;
  PPRINTERNOTIFYINFO = PPRINTER_NOTIFY_INFO;
  PPRINTER_NOTIFY_INFO_DATA = ^PRINTER_NOTIFY_INFO_DATA;
  PPRINTERNOTIFYINFODATA = PPRINTER_NOTIFY_INFO_DATA;
  PPRINTER_NOTIFY_OPTIONS = ^PRINTER_NOTIFY_OPTIONS;
  PPRINTERNOTIFYOPTIONS = PPRINTER_NOTIFY_OPTIONS;
  PPRINTERNOTIFYOPTIONSTYPE = PPRINTER_NOTIFY_OPTIONS_TYPE;
  PPRINTPROCESSOR_INFO_1 = ^PRINTPROCESSOR_INFO_1;
  PPRINTPROCESSORINFO1 = PPRINTPROCESSOR_INFO_1;
  PPRIVILEGESET = PPRIVILEGE_SET;
  PPROCESS_HEAP_ENTRY = ^PROCESS_HEAP_ENTRY;
  PPROCESSHEAPENTRY = PPROCESS_HEAP_ENTRY;
  PPROCESS_INFORMATION = ^PROCESS_INFORMATION;
  PPROCESSINFORMATION = PPROCESS_INFORMATION;
  PPROPSHEETHEADERA = ^PROPSHEETHEADERA;
  PPROPSHEETHEADER = PPROPSHEETHEADERA;
  PPROPSHEETHEADERW = ^PROPSHEETHEADERW;
  PPROPSHEETPAGEA = ^PROPSHEETPAGEA;
  PPROPSHEETPAGE = PPROPSHEETPAGEA;
  PPROVIDOR_INFO_1 = ^PROVIDOR_INFO_1;
  PPROVIDORINFO1 = PPROVIDOR_INFO_1;
  PPSD = ^PAGESETUPDLGA;
  PPSHNOTIFY = ^PSHNOTIFY;
  PQUERY_SERVICE_CONFIG = ^QUERY_SERVICE_CONFIG;
  PQUERYSERVICECONFIG = PQUERY_SERVICE_CONFIG;
  PQUERY_SERVICE_CONFIGA = ^QUERY_SERVICE_CONFIGA;
  PQUERYSERVICECONFIGA = PQUERY_SERVICE_CONFIGA;
  PQUERY_SERVICE_CONFIGW = ^QUERY_SERVICE_CONFIGW;
  PQUERYSERVICECONFIGW = PQUERY_SERVICE_CONFIGW;
  PQUERY_SERVICE_LOCK_STATUS = ^QUERY_SERVICE_LOCK_STATUS;
  PQUERYSERVICELOCKSTATUS = PQUERY_SERVICE_LOCK_STATUS;
  PQUERY_SERVICE_LOCK_STATUSA = ^QUERY_SERVICE_LOCK_STATUSA;
  PQUERYSERVICELOCKSTATUSA = PQUERY_SERVICE_LOCK_STATUSA;
  PQUERY_SERVICE_LOCK_STATUSW = ^QUERY_SERVICE_LOCK_STATUSW;
  PQUERYSERVICELOCKSTATUSW = PQUERY_SERVICE_LOCK_STATUSW;
  PRASTERIZER_STATUS = ^RASTERIZER_STATUS;
  PRASTERIZERSTATUS = PRASTERIZER_STATUS;
  PREASSIGN_BLOCKS = ^REASSIGN_BLOCKS;
  PREASSIGNBLOCKS = PREASSIGN_BLOCKS;
  PREMOTE_NAME_INFO = ^REMOTE_NAME_INFO;
  PREMOTENAMEINFO = PREMOTE_NAME_INFO;
  PREMOTE_NAME_INFOA = ^REMOTE_NAME_INFOA;
  PREMOTENAMEINFOA = PREMOTE_NAME_INFOA;
  PREMOTE_NAME_INFOW = ^REMOTE_NAME_INFOW;
  PREMOTENAMEINFOW = PREMOTE_NAME_INFOW;
  PRGBQUAD = ^RGBQUAD;
  PRIP_INFO = ^RIP_INFO;
  PRIPINFO = PRIP_INFO;
  PROCESS_HEAPENTRY = PROCESS_HEAP_ENTRY;
  PSCROLLINFO = ^SCROLLINFO;
  PSECURITYATTRIBUTES = PSECURITY_ATTRIBUTES;
  PSECURITYDESCRIPTOR = PSECURITY_DESCRIPTOR;
  PSECURITYDESCRIPTORCONTROL = PSECURITY_DESCRIPTOR_CONTROL;
  PSECURITYINFORMATION = PSECURITY_INFORMATION;
  PSECURITYQUALITYOFSERVICE = PSECURITY_QUALITY_OF_SERVICE;
  PSERIALKEYS = ^SERIALKEYS;
  PSERVICE_STATUS = ^SERVICE_STATUS;
  PSERVICESTATUS = PSERVICE_STATUS;
  PSERVICE_TABLE_ENTRY = ^SERVICE_TABLE_ENTRY;
  PSERVICETABLEENTRY = PSERVICE_TABLE_ENTRY;
  PSERVICETABLEENTRYA = PSERVICE_TABLE_ENTRYA;
  PSERVICETABLEENTRYW = PSERVICE_TABLE_ENTRYW;
  PSESSION_BUFFER = ^SESSION_BUFFER;
  PSESSIONBUFFER = PSESSION_BUFFER;
  PSESSION_HEADER = ^SESSION_HEADER;
  PSESSIONHEADER = PSESSION_HEADER;
  PSET_PARTITION_INFORMATION = ^SET_PARTITION_INFORMATION;
  PSETPARTITIONINFORMATION = PSET_PARTITION_INFORMATION;
  PSHFILEINFO = ^SHFILEINFO;
  PSHFILEOPSTRUCT = ^SHFILEOPSTRUCT;
  PSHITEMID = ^SHITEMID;
  PSHNAMEMAPPING = ^SHNAMEMAPPING;
  PSIDANDATTRIBUTES = PSID_AND_ATTRIBUTES;
  PSIDANDATTRIBUTESARRAY = PSID_AND_ATTRIBUTES_ARRAY;
  PSIDIDENTIFIERAUTHORITY = PSID_IDENTIFIER_AUTHORITY;
  PSINGLELISTENTRY = PSINGLE_LIST_ENTRY;
  PSOUNDSENTRY = ^SOUNDSENTRY;
  PSTARTUPINFO = ^STARTUPINFO;
  PSTARTUPINFOA = ^STARTUPINFOA;
  PSTARTUPINFOW = ^STARTUPINFOW;
  PSTICKYKEYS = ^STICKYKEYS;
  PSTRRET = ^STRRET;
  PSTYLESTRUCT = ^STYLESTRUCT;
  PSYSTEM_AUDIT_ACE = ^SYSTEM_AUDIT_ACE;
  PSYSTEMAUDITACE = PSYSTEM_AUDIT_ACE;
  PSYSTEM_INFO = ^SYSTEM_INFO;
  PSYSTEMINFO = PSYSTEM_INFO;
  PSYSTEM_POWER_STATUS = ^SYSTEM_POWER_STATUS;
  PSYSTEMPOWERSTATUS = PSYSTEM_POWER_STATUS;
  PSmallRect = PSMALL_RECT;
  PTAPE_ERASE = ^TAPE_ERASE;
  PTAPEERASE = PTAPE_ERASE;
  PTAPE_GET_DRIVE_PARAMETERS = ^TAPE_GET_DRIVE_PARAMETERS;
  PTAPEGETDRIVEPARAMETERS = PTAPE_GET_DRIVE_PARAMETERS;
  PTAPE_GET_MEDIA_PARAMETERS = ^TAPE_GET_MEDIA_PARAMETERS;
  PTAPEGETMEDIAPARAMETERS = PTAPE_GET_MEDIA_PARAMETERS;
  PTAPE_GET_POSITION = ^TAPE_GET_POSITION;
  PTAPEGETPOSITION = PTAPE_GET_POSITION;
  PTAPE_PREPARE = ^TAPE_PREPARE;
  PTAPEPREPARE = PTAPE_PREPARE;
  PTAPE_SET_DRIVE_PARAMETERS = ^TAPE_SET_DRIVE_PARAMETERS;
  PTAPESETDRIVEPARAMETERS = PTAPE_SET_DRIVE_PARAMETERS;
  PTAPE_SET_MEDIA_PARAMETERS = ^TAPE_SET_MEDIA_PARAMETERS;
  PTAPESETMEDIAPARAMETERS = PTAPE_SET_MEDIA_PARAMETERS;
  PTAPE_SET_POSITION = ^TAPE_SET_POSITION;
  PTAPESETPOSITION = PTAPE_SET_POSITION;
  PTAPE_WRITE_MARKS = ^TAPE_WRITE_MARKS;
  PTAPEWRITEMARKS = PTAPE_WRITE_MARKS;
  PTBADDBITMAP = ^TBADDBITMAP;
  PTBNOTIFY = PNMTOOLBARA;
  PTBSAVEPARAMSA = ^TBSAVEPARAMSA;
  PTBSAVEPARAMS = PTBSAVEPARAMSA;
  PTCHITTESTINFO = ^TCHITTESTINFO;
  TCITEMA = record
    mask: UINT;
    dwState: DWORD;
    dwStateMask: DWORD;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iImage: LongInt;
    lParam: LPARAM;
  end;
  PTCITEMA = ^TCITEMA;
  PTCITEM = PTCITEMA;
  TCITEMHEADERA = record
    mask: UINT;
    lpReserved1: UINT;
    lpReserved2: UINT;
    pszText: LPSTR;
    cchTextMax: LongInt;
    iImage: LongInt;
  end;
  PTCITEMHEADERA = ^TCITEMHEADERA;
  PTCITEMHEADER = PTCITEMHEADERA;
  PNMTCKEYDOWN = ^NMTCKEYDOWN;
  PTCKEYDOWN = PNMTCKEYDOWN;
  PTIMEZONEINFORMATION = PTIME_ZONE_INFORMATION;
  PTOGGLEKEYS = ^TOGGLEKEYS;
  PTOKEN_CONTROL = ^TOKEN_CONTROL;
  PTOKENCONTROL = PTOKEN_CONTROL;
  PTOKEN_DEFAULT_DACL = ^TOKEN_DEFAULT_DACL;
  PTOKENDEFAULTDACL = PTOKEN_DEFAULT_DACL;
  PTOKENGROUPS = PTOKEN_GROUPS;
  PTOKEN_OWNER = ^TOKEN_OWNER;
  PTOKENOWNER = PTOKEN_OWNER;
  PTOKEN_PRIMARY_GROUP = ^TOKEN_PRIMARY_GROUP;
  PTOKENPRIMARYGROUP = PTOKEN_PRIMARY_GROUP;
  PTOKENPRIVILEGES = PTOKEN_PRIVILEGES;
  PTOKEN_SOURCE = ^TOKEN_SOURCE;
  PTOKENSOURCE = PTOKEN_SOURCE;
  PTOKEN_STATISTICS = ^TOKEN_STATISTICS;
  PTOKENSTATISTICS = PTOKEN_STATISTICS;
  PTOKEN_USER = ^TOKEN_USER;
  PTOKENUSER = PTOKEN_USER;
  PTOOLTIPTEXT = PNMTTDISPINFOA;
  PTOOLTIPTEXTA = PNMTTDISPINFOA;
  PNMTTDISPINFOW = ^NMTTDISPINFOW;
  PTOOLTIPTEXTW = PNMTTDISPINFOW;
  PTPMPARAMS = ^TPMPARAMS;
  PTRANSMIT_FILE_BUFFERS = ^TRANSMIT_FILE_BUFFERS;
  PTRANSMITFILEBUFFERS = PTRANSMIT_FILE_BUFFERS;
  PTTHITTESTINFOA = ^TTHITTESTINFOA;
  PTTHITTESTINFO = PTTHITTESTINFOA;
  PTTPOLYCURVE = ^TTPOLYCURVE;
  PTTPOLYGONHEADER = ^TTPOLYGONHEADER;
  NMTVDISPINFOA = record
    hdr: NMHDR;
    item: TVITEMA;
  end;
  PNMTVDISPINFOA = ^NMTVDISPINFOA;
  PTVDISPINFO = PNMTVDISPINFOA;
  PTVHITTESTINFO = ^TVHITTESTINFO;
  PTVINSERTSTRUCT = PTVINSERTSTRUCTA;
  PTVITEM = PTVITEMA;
  PNMTVKEYDOWN = ^NMTVKEYDOWN;
  PTVKEYDOWN = PNMTVKEYDOWN;
  PTVSORTCB = ^TVSORTCB;
  PTOKEN_ELEVATION = ^TOKEN_ELEVATION;
  PTokenElevation = PTOKEN_ELEVATION;
  PtagTRACKMOUSEEVENT = ^tagTRACKMOUSEEVENT;
  PTrackMouseEvent = PtagTRACKMOUSEEVENT;
  PUDACCEL = ^UDACCEL;
  PUNIVERSAL_NAME_INFO = ^UNIVERSAL_NAME_INFO;
  PUNIVERSALNAMEINFO = PUNIVERSAL_NAME_INFO;
  PUNLOAD_DLL_DEBUG_INFO = ^UNLOAD_DLL_DEBUG_INFO;
  PUNLOADDLLDEBUGINFO = PUNLOAD_DLL_DEBUG_INFO;
  PUSERINFO0 = PUSER_INFO_0;
  PUSERINFO2 = PUSER_INFO_2;
  PUSERINFO3 = PUSER_INFO_3;
  PVERIFY_INFORMATION = ^VERIFY_INFORMATION;
  PVERIFYINFORMATION = PVERIFY_INFORMATION;
  PVS_FIXEDFILEINFO = ^VS_FIXEDFILEINFO;
  PVSFIXEDFILEINFO = PVS_FIXEDFILEINFO;
  PWIN32_FILE_ATTRIBUTE_DATA = ^WIN32_FILE_ATTRIBUTE_DATA;
  PWIN32FILEATTRIBUTEDATA = PWIN32_FILE_ATTRIBUTE_DATA;
  PWIN32FINDDATA = PWIN32_FIND_DATA;
  PWIN32FINDDATAA = PWIN32_FIND_DATAA;
  PWIN32FINDDATAW = PWIN32_FIND_DATAW;
  PWIN32_STREAM_ID = ^WIN32_STREAM_ID;
  PWIN32STREAMID = PWIN32_STREAM_ID;
  PWINDOW_BUFFER_SIZE_RECORD = ^WINDOW_BUFFER_SIZE_RECORD;
  PWINDOWBUFFERSIZERECORD = PWINDOW_BUFFER_SIZE_RECORD;
  PWOHandleArray = ^TWOHandleArray;
  PWinCertificate = ^WIN_CERTIFICATE;
  P_IMAGE_BOUND_FORWARDER_REF = PIMAGE_BOUND_FORWARDER_REF;
  P_IMAGE_BOUND_IMPORT_DESCRIPTOR = PIMAGE_BOUND_IMPORT_DESCRIPTOR;
  P_IMAGE_IMPORT_BY_NAME = PIMAGE_IMPORT_BY_NAME;
  P_IMAGE_IMPORT_DESCRIPTOR = PIMAGE_IMPORT_DESCRIPTOR;
  P_IMAGE_THUNK_DATA32 = PIMAGE_THUNK_DATA32;
  P_IMAGE_THUNK_DATA64 = PIMAGE_THUNK_DATA64;
  P_IMAGE_TLS_DIRECTORY32 = PIMAGE_TLS_DIRECTORY32;
  P_IMAGE_TLS_DIRECTORY64 = PIMAGE_TLS_DIRECTORY64;
  PCHARRANGE = ^CHARRANGE;
  PCPINFO = ^CPINFO;
  PCPINFOEX = ^CPINFOEX;
  PCPINFOEXA = ^CPINFOEXA;
  PCPINFOEXW = ^CPINFOEXW;
  PEDITSTREAM = ^EDITSTREAM;
  PENCORRECTTEXT = ^ENCORRECTTEXT;
  PENDROPFILES = ^ENDROPFILES;
  PENPROTECTED = ^ENPROTECTED;
  PFINDTEXTA = ^FINDTEXTA;
  Pfindtext = PFINDTEXTA;
  PFINDTEXTEXA = ^FINDTEXTEXA;
  Pfindtextex = PFINDTEXTEXA;
  PFORMATRANGE = ^FORMATRANGE;
  PMSGFILTER = ^MSGFILTER;
  PPARAFORMAT = ^PARAFORMAT;
  PPUNCTUATION = ^PUNCTUATION;
  PREPASTESPECIAL = ^REPASTESPECIAL;
  PREQRESIZE = ^REQRESIZE;
  PSELCHANGE = ^SELCHANGE;
  PTEXTRANGEA = ^TEXTRANGEA;
  Ptextrange = PTEXTRANGEA;
  Pvalue_ent = PVALENTA;
  TABC = ABC;
  TABCFLOAT = ABCFLOAT;
  TABORTPROC = ABORTPROC;
  TACCEL = ACCEL;
  TACCESSTIMEOUT = ACCESSTIMEOUT;
  TACCESS_ALLOWED_ACE = ACCESS_ALLOWED_ACE;
  TACCESS_DENIED_ACE = ACCESS_DENIED_ACE;
  TACE_HEADER = ACE_HEADER;
  TACL = ACL;
  TACLREVISIONINFORMATION = ACL_REVISION_INFORMATION;
  TACLSIZEINFORMATION = ACL_SIZE_INFORMATION;
  TACTIONHEADER = ACTION_HEADER;
  TADAPTERSTATUS = ADAPTER_STATUS;
  TADDJOB_INFO_1 = ADDJOB_INFO_1;
  TANIMATIONINFO = ANIMATIONINFO;
  TAppBarData = APPBARDATA;
  TAtom = ATOM;
  TBITMAP = BITMAP;
  TBITMAPCOREHEADER = BITMAPCOREHEADER;
  TBITMAPCOREINFO = BITMAPCOREINFO;
  TBITMAPINFO = BITMAPINFO;
  TBITMAPINFOHEADER = BITMAPINFOHEADER;
  TBITMAPV4HEADER = BITMAPV4HEADER;
  TBLOB = BLOB;
  TBNOTIFY = NMTOOLBARA;
  TBSTRBLOB = BSTRBLOB;
  TBYHANDLEFILEINFORMATION = BY_HANDLE_FILE_INFORMATION;
  TBitmapFileHeader = BITMAPFILEHEADER;
  TBlendFunction = BLENDFUNCTION;
  TCANDIDATEFORM = CANDIDATEFORM;
  TCANDIDATELIST = CANDIDATELIST;
  TCBTACTIVATESTRUCT = CBTACTIVATESTRUCT;
  TCBT_CREATEWND = CBT_CREATEWND;
  TCHARFORMAT = CHARFORMATA;
  TCHARFORMATA = CHARFORMATA;
  TCHARFORMATW = CHARFORMATW;
  TCHARSETINFO = CHARSETINFO;
  TCHAR_INFO = CHAR_INFO;
  TCHOOSECOLOR = CHOOSECOLOR;
  TCHOOSEFONT = CHOOSEFONT;
  TCIEXYZTRIPLE = CIEXYZTRIPLE;
  TCLIENTCREATESTRUCT = CLIENTCREATESTRUCT;
  TCLIPDATA = CLIPDATA;
  TCLSID = TGUID;
  TCMInvokeCommandInfo = CMINVOKECOMMANDINFO;
  TCOLORADJUSTMENT = COLORADJUSTMENT;
  TCOLORMAP = COLORMAP;
  TCOLORREF = COLORREF;
  TCOMMCONFIG = COMMCONFIG;
  TCOMMPROP = COMMPROP;
  TCOMMTIMEOUTS = COMMTIMEOUTS;
  TCOMPAREITEMSTRUCT = COMPAREITEMSTRUCT;
  TCOMPCOLOR = COMPCOLOR;
  TCOMPOSITIONFORM = COMPOSITIONFORM;
  TCOMPUTER_NAME_FORMAT = COMPUTER_NAME_FORMAT;
  TCOMSTAT = COMSTAT;
  TCONNECTDLGSTRUCT = CONNECTDLGSTRUCT;
  TCONNECTDLGSTRUCTA = CONNECTDLGSTRUCTA;
  TCONNECTDLGSTRUCTW = CONNECTDLGSTRUCTW;
  TCONSOLECURSORINFO = CONSOLE_CURSOR_INFO;
  TCONSOLESCREENBUFFERINFO = CONSOLE_SCREEN_BUFFER_INFO;
  TCONTEXT = CONTEXT;
  TCONVCONTEXT = CONVCONTEXT;
  TCONVINFO = CONVINFO;
  TCOORD = COORD;
  TCOPYDATASTRUCT = COPYDATASTRUCT;
  TCPLINFO = CPLINFO;
  TCREATEPROCESSDEBUGINFO = CREATE_PROCESS_DEBUG_INFO;
  TCREATESTRUCT = CREATESTRUCT;
  TCREATETHREADDEBUGINFO = CREATE_THREAD_DEBUG_INFO;
  TCREATE_DISK = CREATE_DISK;
  TCREATE_DISK_GPT = CREATE_DISK_GPT;
  TCREATE_DISK_MBR = CREATE_DISK_MBR;
  TCRITICALSECTION = TRTLCriticalSection;
  TCRITICALSECTIONDEBUG = CRITICAL_SECTION_DEBUG;
  TCRITICAL_SECTION = TRTLCriticalSection;
  TCURRENCYFMT = CURRENCYFMT;
  TCURRENCYFMTW = CURRENCYFMTW;
  TCURSORINFO = CURSORINFO;
  TCURSORSHAPE = CURSORSHAPE;
  TCWPRETSTRUCT = CWPRETSTRUCT;
  TCWPSTRUCT = CWPSTRUCT;
  TC_ITEM = TCITEMA;
  TC_ITEMHEADER = TCITEMHEADERA;
  TCharInfo = CHAR_INFO;
  TComboboxInfo = COMBOBOXINFO;
  TDATATYPESINFO1 = DATATYPES_INFO_1;
  TDCB = DCB;
  TDDEACK = DDEACK;
  TDDEADVISE = DDEADVISE;
  TDDELN = DDELN;
  TDDEMLMSGHOOKDATA = DDEML_MSG_HOOK_DATA;
  TDDEPOKE = DDEPOKE;
  TDDEUP = DDEUP;
  TDEBUGEVENT = DEBUG_EVENT;
  TDEBUGHOOKINFO = DEBUGHOOKINFO;
  TDELETEITEMSTRUCT = DELETEITEMSTRUCT;
  TDEVBROADCASTHDR = DEV_BROADCAST_HDR;
  TDEVBROADCASTOEM = DEV_BROADCAST_OEM;
  TDEVBROADCASTPORT = DEV_BROADCAST_PORT;
  TDEVBROADCASTUSERDEFINED = _DEV_BROADCAST_USERDEFINED;
  TDEVBROADCASTVOLUME = DEV_BROADCAST_VOLUME;
  TDEVMODE = DEVMODE;
  TDEVMODEA = DEVMODEA;
  TDEVMODEW = DEVMODEW;
  TDEVNAMES = DEVNAMES;
  TDIBSECTION = DIBSECTION;
  TDISCDLGSTRUCT = DISCDLGSTRUCT;
  TDISCDLGSTRUCTA = DISCDLGSTRUCTA;
  TDISCDLGSTRUCTW = DISCDLGSTRUCTW;
  TDISKGEOMETRY = DISK_GEOMETRY;
  TDISKPERFORMANCE = DISK_PERFORMANCE;
  TDLGITEMTEMPLATE = DLGITEMTEMPLATE;
  TDLGTEMPLATE = DLGTEMPLATE;
  TDOCINFO = DOCINFO;
  TDOCINFO1 = DOC_INFO_1;
  TDOCINFO2 = DOC_INFO_2;
  TDOCINFOA = DOCINFOA;
  TDOCINFOW = DOCINFOW;
  TDRAGLISTINFO = DRAGLISTINFO;
  TDRAWITEMSTRUCT = DRAWITEMSTRUCT;
  TDRAWTEXTPARAMS = DRAWTEXTPARAMS;
  TDRIVELAYOUTINFORMATION = DRIVE_LAYOUT_INFORMATION;
  TDRIVERINFO1 = DRIVER_INFO_1;
  TDRIVERINFO2 = DRIVER_INFO_2;
  TDRIVERINFO3 = DRIVER_INFO_3;
  TDeviceMode = DEVMODEA;
  TDeviceModeW = DEVMODEW;
  TEMR = EMR;
  TEMRABORTPATH = EMRABORTPATH;
  TEMRANGLEARC = EMRANGLEARC;
  TEMRARC = EMRARC;
  TEMRARCTO = EMRARCTO;
  TEMRBEGINPATH = EMRBEGINPATH;
  TEMRBITBLT = EMRBITBLT;
  TEMRCHORD = EMRCHORD;
  TEMRCLOSEFIGURE = EMRCLOSEFIGURE;
  TEMRCREATEBRUSHINDIRECT = EMRCREATEBRUSHINDIRECT;
  TEMRCREATECOLORSPACE = EMRCREATECOLORSPACE;
  TEMRCREATEDIBPATTERNBRUSHPT = EMRCREATEDIBPATTERNBRUSHPT;
  TEMRCREATEMONOBRUSH = EMRCREATEMONOBRUSH;
  TEMRCREATEPALETTE = EMRCREATEPALETTE;
  TEMRCREATEPEN = EMRCREATEPEN;
  TEMRDELETECOLORSPACE = EMRDELETECOLORSPACE;
  TEMRDELETEOBJECT = EMRDELETEOBJECT;
  TEMRELLIPSE = EMRELLIPSE;
  TEMRENDPATH = EMRENDPATH;
  TEMREOF = EMREOF;
  TEMREXCLUDECLIPRECT = EMREXCLUDECLIPRECT;
  TEMREXTCREATEFONTINDIRECTW = EMREXTCREATEFONTINDIRECTW;
  TEMREXTCREATEPEN = EMREXTCREATEPEN;
  TEMREXTFLOODFILL = EMREXTFLOODFILL;
  TEMREXTSELECTCLIPRGN = EMREXTSELECTCLIPRGN;
  TEMREXTTEXTOUTA = EMREXTTEXTOUTA;
  TEMREXTTEXTOUTW = EMREXTTEXTOUTW;
  TEMRFILLPATH = EMRFILLPATH;
  TEMRFILLRGN = EMRFILLRGN;
  TEMRFLATTENPATH = EMRFLATTENPATH;
  TEMRFORMAT = EMRFORMAT;
  TEMRFRAMERGN = EMRFRAMERGN;
  TEMRGDICOMMENT = EMRGDICOMMENT;
  TEMRINTERSECTCLIPRECT = EMRINTERSECTCLIPRECT;
  TEMRINVERTRGN = EMRINVERTRGN;
  TEMRLINETO = EMRLINETO;
  TEMRMASKBLT = EMRMASKBLT;
  TEMRMODIFYWORLDTRANSFORM = EMRMODIFYWORLDTRANSFORM;
  TEMRMOVETOEX = EMRMOVETOEX;
  TEMROFFSETCLIPRGN = EMROFFSETCLIPRGN;
  TEMRPAINTRGN = EMRPAINTRGN;
  TEMRPIE = EMRPIE;
  TEMRPLGBLT = EMRPLGBLT;
  TEMRPOLYBEZIER = EMRPOLYBEZIER;
  TEMRPOLYBEZIER16 = EMRPOLYBEZIER16;
  TEMRPOLYBEZIERTO = EMRPOLYBEZIERTO;
  TEMRPOLYBEZIERTO16 = EMRPOLYBEZIERTO16;
  TEMRPOLYDRAW = EMRPOLYDRAW;
  TEMRPOLYDRAW16 = EMRPOLYDRAW16;
  TEMRPOLYGON = EMRPOLYGON;
  TEMRPOLYGON16 = EMRPOLYGON16;
  TEMRPOLYLINE = EMRPOLYLINE;
  TEMRPOLYLINE16 = EMRPOLYLINE16;
  TEMRPOLYLINETO = EMRPOLYLINETO;
  TEMRPOLYLINETO16 = EMRPOLYLINETO16;
  TEMRPOLYPOLYGON = EMRPOLYPOLYGON;
  TEMRPOLYPOLYGON16 = EMRPOLYPOLYGON16;
  TEMRPOLYPOLYLINE = EMRPOLYPOLYLINE;
  TEMRPOLYPOLYLINE16 = EMRPOLYPOLYLINE16;
  TEMRPOLYTEXTOUTA = EMRPOLYTEXTOUTA;
  TEMRPOLYTEXTOUTW = EMRPOLYTEXTOUTW;
  TEMRREALIZEPALETTE = EMRREALIZEPALETTE;
  TEMRRECTANGLE = EMRRECTANGLE;
  TEMRRESIZEPALETTE = EMRRESIZEPALETTE;
  TEMRRESTOREDC = EMRRESTOREDC;
  TEMRROUNDRECT = EMRROUNDRECT;
  TEMRSAVEDC = EMRSAVEDC;
  TEMRSCALEVIEWPORTEXTEX = EMRSCALEVIEWPORTEXTEX;
  TEMRSCALEWINDOWEXTEX = EMRSCALEWINDOWEXTEX;
  TEMRSELECTCLIPPATH = EMRSELECTCLIPPATH;
  TEMRSELECTCOLORSPACE = EMRSELECTCOLORSPACE;
  TEMRSELECTOBJECT = EMRSELECTOBJECT;
  TEMRSELECTPALETTE = EMRSELECTPALETTE;
  TEMRSETARCDIRECTION = EMRSETARCDIRECTION;
  TEMRSETBKCOLOR = EMRSETBKCOLOR;
  TEMRSETBKMODE = EMRSETBKMODE;
  TEMRSETBRUSHORGEX = EMRSETBRUSHORGEX;
  TEMRSETCOLORADJUSTMENT = EMRSETCOLORADJUSTMENT;
  TEMRSETDIBITSTODEVICE = EMRSETDIBITSTODEVICE;
  TEMRSETMAPMODE = EMRSETMAPMODE;
  TEMRSETMAPPERFLAGS = EMRSETMAPPERFLAGS;
  TEMRSETMETARGN = EMRSETMETARGN;
  TEMRSETMITERLIMIT = EMRSETMITERLIMIT;
  TEMRSETPALETTEENTRIES = EMRSETPALETTEENTRIES;
  TEMRSETPIXELV = EMRSETPIXELV;
  TEMRSETPOLYFILLMODE = EMRSETPOLYFILLMODE;
  TEMRSETROP2 = EMRSETROP2;
  TEMRSETSTRETCHBLTMODE = EMRSETSTRETCHBLTMODE;
  TEMRSETTEXTALIGN = EMRSETTEXTALIGN;
  TEMRSETTEXTCOLOR = EMRSETTEXTCOLOR;
  TEMRSETVIEWPORTEXTEX = EMRSETVIEWPORTEXTEX;
  TEMRSETVIEWPORTORGEX = EMRSETVIEWPORTORGEX;
  TEMRSETWINDOWEXTEX = EMRSETWINDOWEXTEX;
  TEMRSETWINDOWORGEX = EMRSETWINDOWORGEX;
  TEMRSETWORLDTRANSFORM = EMRSETWORLDTRANSFORM;
  TEMRSTRETCHBLT = EMRSTRETCHBLT;
  TEMRSTRETCHDIBITS = EMRSTRETCHDIBITS;
  TEMRSTROKEANDFILLPATH = EMRSTROKEANDFILLPATH;
  TEMRSTROKEPATH = EMRSTROKEPATH;
  TEMRTEXT = EMRTEXT;
  TEMRWIDENPATH = EMRWIDENPATH;
  TENHMETAHEADER = ENHMETAHEADER;
  TENHMETARECORD = ENHMETARECORD;
  TENOLEOPFAILED = ENOLEOPFAILED;
  TENSAVECLIPBOARD = ENSAVECLIPBOARD;
  TENUMLOGFONT = ENUMLOGFONT;
  TENUMLOGFONTA = ENUMLOGFONTA;
  TENUMLOGFONTEX = ENUMLOGFONTEX;
  TENUMLOGFONTEXA = ENUMLOGFONTEXA;
  TENUMLOGFONTEXW = ENUMLOGFONTEXW;
  TENUMLOGFONTW = ENUMLOGFONTW;
  TENUMSERVICESTATUS = ENUM_SERVICE_STATUS;
  TENUMSERVICESTATUSA = ENUM_SERVICE_STATUSA;
  TENUMSERVICESTATUSW = ENUM_SERVICE_STATUSW;
  TEVENTLOGRECORD = EVENTLOGRECORD;
  TEVENTMSG = EVENTMSG;
  TEXCEPTIONDEBUGINFO = EXCEPTION_DEBUG_INFO;
  TEXCEPTIONPOINTERS = EXCEPTION_POINTERS;
  TEXCEPTIONRECORD = EXCEPTION_RECORD;
  TEXITPROCESSDEBUGINFO = EXIT_PROCESS_DEBUG_INFO;
  TEXITTHREADDEBUGINFO = EXIT_THREAD_DEBUG_INFO;
  TEXTLOGFONT = EXTLOGFONT;
  TEXTLOGFONTA = EXTLOGFONTA;
  TEXTLOGFONTW = EXTLOGFONTW;
  TEXTLOGPEN = EXTLOGPEN;
  TExceptionRecord32 = EXCEPTION_RECORD32;
  TExceptionRecord64 = EXCEPTION_RECORD64;
  TFILEOPFLAGS = FILEOP_FLAGS;
  TFILETIME = FILETIME;
  TFILTERKEYS = FILTERKEYS;
  TFINDEX_INFO_LEVELS = FINDEX_INFO_LEVELS;
  TFINDEX_SEARCH_OPS = FINDEX_SEARCH_OPS;
  TFINDNAMEBUFFER = FIND_NAME_BUFFER;
  TFINDNAMEHEADER = FIND_NAME_HEADER;
  TFINDREPLACE = FINDREPLACE;
  TFINDTEXT = FINDTEXTA;
  TFIXED = FIXED;
  TFLASHWINFO = FLASHWINFO;
  TFNDlgProc = FARPROC;
  TFNFiberStartRoutine = FARPROC;
  TFNHookProc = HOOKPROC;
  TFNThreadStartRoutine = FARPROC;
  TFNTimerAPCRoutine = FARPROC;
  TFNWndProc = FARPROC;
  TFOCUSEVENTRECORD = FOCUS_EVENT_RECORD;
  TFONTSIGNATURE = FONTSIGNATURE;
  TFORMATPARAMETERS = FORMAT_PARAMETERS;
  TFORMINFO1 = FORM_INFO_1;
  TFPO_DATA = FPO_DATA;
  TFXPT16DOT16 = FXPT16DOT16;
  TFXPT2DOT30 = FXPT2DOT30;
  TGCPRESULTS = GCP_RESULTS;
  TGCPRESULTSA = GCP_RESULTSA;
  TGCPRESULTSW = GCP_RESULTSW;
  TGENERICMAPPING = GENERIC_MAPPING;
  TGET_LENGTH_INFORMATION = GET_LENGTH_INFORMATION;
  TGLYPHMETRICS = GLYPHMETRICS;
  TGLYPHMETRICSFLOAT = GLYPHMETRICSFLOAT;
  TGRADIENT_RECT = GRADIENT_RECT;
  TGRADIENT_TRIANGLE = GRADIENT_TRIANGLE;
  TGROUPINFO2 = GROUP_INFO_2;
  TGetFileExInfoLevels = GET_FILEEX_INFO_LEVELS;
  TGet_FileEx_Info_Levels = GET_FILEEX_INFO_LEVELS;
  THANDLETABLE = HANDLETABLE;
  THARDWAREINPUT = HARDWAREINPUT;
  THDHITTESTINFO = HDHITTESTINFO;
  THDITEM = HDITEMA;
  THDLAYOUT = HDLAYOUT;
  THDNOTIFY = NMHEADERA;
  THELPINFO = HELPINFO;
  THELPWININFO = HELPWININFO;
  THELPWININFOA = HELPWININFOA;
  THELPWININFOW = HELPWININFOW;
  THIGHCONTRAST = HIGHCONTRAST;
  THSZPAIR = HSZPAIR;
  TICONINFO = ICONINFO;
  TICONMETRICS = ICONMETRICS;
  TIDA = CIDA;
  TIID = TGUID;
  TIMAGEDOSHEADER = IMAGE_DOS_HEADER;
  TIMAGEINFO = IMAGEINFO;
  TIMAGESECTIONHEADER = IMAGE_SECTION_HEADER;
  TIMAGE_COFF_SYMBOLS_HEADER = IMAGE_COFF_SYMBOLS_HEADER;
  TIMAGE_DATA_DIRECTORY = IMAGE_DATA_DIRECTORY;
  TIMAGE_DOS_HEADER = IMAGE_DOS_HEADER;
  TIMAGE_EXPORT_DIRECTORY = IMAGE_EXPORT_DIRECTORY;
  TIMAGE_FUNCTION_ENTRY = IMAGE_FUNCTION_ENTRY;
  TIMAGE_FUNCTION_ENTRY64 = IMAGE_FUNCTION_ENTRY64;
  TIMAGE_LOAD_CONFIG_DIRECTORY = IMAGE_LOAD_CONFIG_DIRECTORY;
  TIMAGE_LOAD_CONFIG_DIRECTORY32 = IMAGE_LOAD_CONFIG_DIRECTORY32;
  TIMAGE_LOAD_CONFIG_DIRECTORY64 = IMAGE_LOAD_CONFIG_DIRECTORY64;
  TIMAGE_ROM_OPTIONAL_HEADER = IMAGE_ROM_OPTIONAL_HEADER;
  TIMAGE_SECTION_HEADER = IMAGE_SECTION_HEADER;
  TINPUTRECORD = INPUT_RECORD;
  TITEMIDLIST = ITEMIDLIST;
  TImageDataDirectory = IMAGE_DATA_DIRECTORY;
  TImageDebugDirectory = IMAGE_DEBUG_DIRECTORY;
  TImageFileHeader = IMAGE_FILE_HEADER;
  TImageNtHeaders = IMAGE_NT_HEADERS;
  TImageNtHeaders32 = IMAGE_NT_HEADERS32;
  TImageNtHeaders64 = IMAGE_NT_HEADERS64;
  TImageOptionalHeader = IMAGE_OPTIONAL_HEADER;
  TImageOptionalHeader32 = IMAGE_OPTIONAL_HEADER32;
  TImageOptionalHeader64 = IMAGE_OPTIONAL_HEADER64;
  TImageRomHeaders = IMAGE_ROM_HEADERS;
  TImageRomOptionalHeader = IMAGE_ROM_OPTIONAL_HEADER;
  TJOBINFO1 = JOB_INFO_1;
  TJOBINFO2 = JOB_INFO_2;
  TKERNINGPAIR = KERNINGPAIR;
  TKEYBDINPUT = KEYBDINPUT;
  TKEYEVENTRECORD = KEY_EVENT_RECORD;
  TKeyboardState = array[0..255] of Byte;
  TLANAENUM = LANA_ENUM;
  TLAYERPLANEDESCRIPTOR = LAYERPLANEDESCRIPTOR;
  TLDTENTRY = LDT_ENTRY;
  TLISTENTRY = LIST_ENTRY;
  TLOADDLLDEBUGINFO = LOAD_DLL_DEBUG_INFO;
  TLOCALESIGNATURE = LOCALESIGNATURE;
  TLOCALGROUPINFO0 = LOCALGROUP_INFO_0;
  TLOCALGROUPMEMBERSINFO0 = LOCALGROUP_MEMBERS_INFO_0;
  TLOCALGROUPMEMBERSINFO3 = LOCALGROUP_MEMBERS_INFO_3;
  TLOGBRUSH = LOGBRUSH;
  TLOGCOLORSPACE = LOGCOLORSPACE;
  TLOGCOLORSPACEA = LOGCOLORSPACEA;
  TLOGCOLORSPACEW = LOGCOLORSPACEW;
  TLOGFONT = LOGFONT;
  TLOGFONTA = LOGFONTA;
  TLOGPALETTE = LOGPALETTE;
  TLOGPEN = LOGPEN;
  TLUID = LUID;
  TLUIDANDATTRIBUTES = LUID_AND_ATTRIBUTES;
  TLUIDANDATTRIBUTESARRAY = LUID_AND_ATTRIBUTES_ARRAY;
  TLVCOLUMN = LVCOLUMNA;
  TLVDISPINFO = NMLVDISPINFOA;
  TLVFINDINFO = LVFINDINFOA;
  TLVHITTESTINFO = LVHITTESTINFO;
  TLVITEM = LVITEMA;
  TLVKEYDOWN = NMLVKEYDOWN;
  TLogFontW = LOGFONTW;
  TM128A = M128A;
  TMAT2 = MAT2;
  TMDICREATESTRUCT = MDICREATESTRUCT;
  TMEASUREITEMSTRUCT = MEASUREITEMSTRUCT;
  TMEMORYBASICINFORMATION = MEMORY_BASIC_INFORMATION;
  TMEMORYSTATUS = MEMORYSTATUS;
  TMENUEVENTRECORD = MENU_EVENT_RECORD;
  TMENUINFO = MENUINFO;
  TMENUITEMINFO = MENUITEMINFO;
  TMENUITEMINFOA = MENUITEMINFOA;
  TMENUITEMINFOW = MENUITEMINFOW;
  TMENUITEMTEMPLATE = MENUITEMTEMPLATE;
  TMENUITEMTEMPLATEHEADER = MENUITEMTEMPLATEHEADER;
  TMETAFILEPICT = METAFILEPICT;
  TMETAHEADER = METAHEADER;
  TMETARECORD = METARECORD;
  TMINIMIZEDMETRICS = MINIMIZEDMETRICS;
  TMINMAXINFO = MINMAXINFO;
  TMODEMDEVCAPS = MODEMDEVCAPS;
  TMODEMSETTINGS = MODEMSETTINGS;
  TMONCBSTRUCT = MONCBSTRUCT;
  TMONCONVSTRUCT = MONCONVSTRUCT;
  TMONERRSTRUCT = MONERRSTRUCT;
  TMONHSZSTRUCT = MONHSZSTRUCT;
  TMONHSZSTRUCTA = MONHSZSTRUCTA;
  TMONHSZSTRUCTW = MONHSZSTRUCTW;
  TMONITORINFO1 = MONITOR_INFO_1;
  TMONITORINFO2 = MONITOR_INFO_2;
  TMONLINKSTRUCT = MONLINKSTRUCT;
  TMONMSGSTRUCT = MONMSGSTRUCT;
  TMOUSEEVENTRECORD = MOUSE_EVENT_RECORD;
  TMOUSEHOOKSTRUCT = MOUSEHOOKSTRUCT;
  TMOUSEINPUT = MOUSEINPUT;
  TMOUSEKEYS = MOUSEKEYS;
  TMSG = MSG;
  TMSGBOXCALLBACK = MSGBOXCALLBACK;
  TMSGBOXPARAMS = MSGBOXPARAMS;
  TMSGBOXPARAMSA = MSGBOXPARAMSA;
  TMSGBOXPARAMSW = MSGBOXPARAMSW;
  TMULTIKEYHELP = MULTIKEYHELP;
  TMULTIKEYHELPA = MULTIKEYHELPA;
  TMULTIKEYHELPW = MULTIKEYHELPW;
  TNAMEBUFFER = NAME_BUFFER;
  TNCB = NCB;
  TNCCALCSIZEPARAMS = NCCALCSIZE_PARAMS;
  TNETCONNECTINFOSTRUCT = NETCONNECTINFOSTRUCT;
  TNETINFOSTRUCT = NETINFOSTRUCT;
  TNETRESOURCE = NETRESOURCE;
  TNETRESOURCEA = NETRESOURCEA;
  TNETRESOURCEW = NETRESOURCEW;
  TNEWCPLINFO = NEWCPLINFO;
  TNEWCPLINFOA = NEWCPLINFOA;
  TNEWCPLINFOW = NEWCPLINFOW;
  TNEWTEXTMETRIC = NEWTEXTMETRIC;
  TNEWTEXTMETRICA = NEWTEXTMETRICA;
  TNEWTEXTMETRICEX = NEWTEXTMETRICEX;
  TNEWTEXTMETRICEXA = NEWTEXTMETRICEXA;
  TNEWTEXTMETRICEXW = NEWTEXTMETRICEXW;
  TNEWTEXTMETRICW = NEWTEXTMETRICW;
  TNMHDR = NMHDR;
  TNMLISTVIEW = NMLISTVIEW;
  TNMTREEVIEW = NMTREEVIEWA;
  TNMUPDOWN = NMUPDOWN;
  TNONCLIENTMETRICS = NONCLIENTMETRICS;
  TNUMBERFMT = NUMBERFMT;
  TNotifyIconData = NOTIFYICONDATA;
  TNotifyIconDataA = NOTIFYICONDATAA;
  TNotifyIconDataW = NOTIFYICONDATAW;
  TOFN = OPENFILENAMEA;
  TOFNOTIFY = OFNOTIFY;
  TOFSTRUCT = OFSTRUCT;
  TOOLINFO = TTTOOLINFOA;
  TOOLTIPTEXT = NMTTDISPINFOA;
  TOPENFILENAME = OPENFILENAME;
  TOPENFILENAME_NT4 = OPENFILENAME_NT4;
  TOSVERSIONINFO = OSVERSIONINFO;
  TOSVERSIONINFOA = OSVERSIONINFOA;
  TOSVERSIONINFOW = OSVERSIONINFOW;
  TOUTLINETEXTMETRIC = OUTLINETEXTMETRIC;
  TOUTLINETEXTMETRICA = OUTLINETEXTMETRICA;
  TOUTLINETEXTMETRICW = OUTLINETEXTMETRICW;
  TOUTPUTDEBUGSTRINGINFO = OUTPUT_DEBUG_STRING_INFO;
  TOVERLAPPED = OVERLAPPED;
  TObjectTypeList = OBJECT_TYPE_LIST;
  TPAGESETUPDLG = PAGESETUPDLG;
  TPAINTSTRUCT = PAINTSTRUCT;
  TPALETTEENTRY = PALETTEENTRY;
  TPANOSE = PANOSE;
  TPARTITIONINFORMATION = PARTITION_INFORMATION;
  TPARTITIONINFORMATION_EX = PARTITION_INFORMATION_EX;
  TPARTITION_INFORMATION_GPT = PARTITION_INFORMATION_GPT;
  TPARTITION_INFORMATION_MBR = PARTITION_INFORMATION_MBR;
  TPARTITION_STYLE = PARTITION_STYLE;
  TPCIEXYZ = ^CIEXYZ;
  TPD = PRINTDLGA;
  TPERFCOUNTERBLOCK = PERF_COUNTER_BLOCK;
  TPERFCOUNTERDEFINITION = PERF_COUNTER_DEFINITION;
  TPERFDATABLOCK = PERF_DATA_BLOCK;
  TPERFINSTANCEDEFINITION = PERF_INSTANCE_DEFINITION;
  TPERFOBJECTTYPE = PERF_OBJECT_TYPE;
  TPIXELFORMATDESCRIPTOR = PIXELFORMATDESCRIPTOR;
  TPOINTFLOAT = POINTFLOAT;
  TPOINTFX = POINTFX;
  TPOINTL = TPoint;
  TPOINTS = POINTS;
  TPOLYTEXT = POLYTEXT;
  TPOLYTEXTA = POLYTEXTA;
  TPOLYTEXTW = POLYTEXTW;
  TPORTINFO1 = PORT_INFO_1;
  TPORTINFO2 = PORT_INFO_2;
  TPREVENTMEDIAREMOVAL = PREVENT_MEDIA_REMOVAL;
  TPRINTDLG = PRINTDLG;
  TPRINTERDEFAULTS = PRINTER_DEFAULTS;
  TPRINTERINFO1 = PRINTER_INFO_1;
  TPRINTERINFO2 = PRINTER_INFO_2;
  TPRINTERINFO3 = PRINTER_INFO_3;
  TPRINTERINFO4 = PRINTER_INFO_4;
  TPRINTERINFO5 = PRINTER_INFO_5;
  TPRINTERNOTIFYINFO = PRINTER_NOTIFY_INFO;
  TPRINTERNOTIFYINFODATA = PRINTER_NOTIFY_INFO_DATA;
  TPRINTERNOTIFYOPTIONS = PRINTER_NOTIFY_OPTIONS;
  TPRINTERNOTIFYOPTIONSTYPE = PRINTER_NOTIFY_OPTIONS_TYPE;
  TPRINTPROCESSORINFO1 = PRINTPROCESSOR_INFO_1;
  TPRIVILEGESET = PRIVILEGE_SET;
  TPROCESSHEAPENTRY = PROCESS_HEAP_ENTRY;
  TPROCESSINFORMATION = PROCESS_INFORMATION;
  TPROGRESS_ROUTINE = FARPROC;
  TPROPSHEETHEADER = PROPSHEETHEADERA;
  TPROPSHEETHEADERA = PROPSHEETHEADERA;
  TPROPSHEETHEADERW = PROPSHEETHEADERW;
  TPROPSHEETPAGE = PROPSHEETPAGEA;
  TPROVIDORINFO1 = PROVIDOR_INFO_1;
  TPSD = PAGESETUPDLGA;
  TPSHNOTIFY = PSHNOTIFY;
  TQUERYSERVICECONFIG = QUERY_SERVICE_CONFIG;
  TQUERYSERVICECONFIGA = QUERY_SERVICE_CONFIGA;
  TQUERYSERVICECONFIGW = QUERY_SERVICE_CONFIGW;
  TQUERYSERVICELOCKSTATUS = QUERY_SERVICE_LOCK_STATUS;
  TQUERYSERVICELOCKSTATUSA = QUERY_SERVICE_LOCK_STATUSA;
  TQUERYSERVICELOCKSTATUSW = QUERY_SERVICE_LOCK_STATUSW;
  TRASTERIZERSTATUS = RASTERIZER_STATUS;
  TRAWHID = RAWHID;
  TRAWINPUT = RAWINPUT;
  TRAWINPUTDEVICE = RAWINPUTDEVICE;
  TRAWINPUTHEADER = RAWINPUTHEADER;
  TRAWKEYBOARD = RAWKEYBOARD;
  TRAWMOUSE = RAWMOUSE;
  TREASSIGNBLOCKS = REASSIGN_BLOCKS;
  TRECTL = TRect;
  TREMOTENAMEINFO = REMOTE_NAME_INFO;
  TREMOTENAMEINFOA = REMOTE_NAME_INFOA;
  TREMOTENAMEINFOW = REMOTE_NAME_INFOW;
  TRGBQUAD = RGBQUAD;
  TRGBTRIPLE = RGBTRIPLE;
  TRGNDATA = RGNDATA;
  TRGNDATAHEADER = RGNDATAHEADER;
  TRID_DEVICE_INFO_HID = RID_DEVICE_INFO_HID;
  TRID_DEVICE_INFO_KEYBOARD = RID_DEVICE_INFO_KEYBOARD;
  TRID_DEVICE_INFO_MOUSE = RID_DEVICE_INFO_MOUSE;
  TRIPINFO = RIP_INFO;
  TSCROLLINFO = SCROLLINFO;
  TSECURITYATTRIBUTES = SECURITY_ATTRIBUTES;
  TSECURITYDESCRIPTOR = SECURITY_DESCRIPTOR;
  TSECURITYDESCRIPTORCONTROL = SECURITY_DESCRIPTOR_CONTROL;
  TSECURITYINFORMATION = SECURITY_INFORMATION;
  TSECURITYQUALITYOFSERVICE = SECURITY_QUALITY_OF_SERVICE;
  TSERIALKEYS = SERIALKEYS;
  TSERVICESTATUS = SERVICE_STATUS;
  TSERVICETABLEENTRY = SERVICE_TABLE_ENTRY;
  TSERVICETABLEENTRYA = SERVICE_TABLE_ENTRYA;
  TSERVICETABLEENTRYW = SERVICE_TABLE_ENTRYW;
  TSESSIONBUFFER = SESSION_BUFFER;
  TSESSIONHEADER = SESSION_HEADER;
  TSETPARTITIONINFORMATION = SET_PARTITION_INFORMATION;
  TSET_PARTITION_INFORMATION_EX = SET_PARTITION_INFORMATION_EX;
  TSET_PARTITION_INFORMATION_GPT = SET_PARTITION_INFORMATION_GPT;
  TSET_PARTITION_INFORMATION_MBR = SET_PARTITION_INFORMATION_MBR;
  TSHCONTF = SHCONTF;
  TSHFILEINFO = SHFILEINFO;
  TSHFILEOPSTRUCT = SHFILEOPSTRUCT;
  TSHITEMID = SHITEMID;
  TSHNAMEMAPPING = SHNAMEMAPPING;
  TSID = SID;
  TSIDANDATTRIBUTES = SID_AND_ATTRIBUTES;
  TSIDANDATTRIBUTESARRAY = SID_AND_ATTRIBUTES_ARRAY;
  TSIDIDENTIFIERAUTHORITY = SID_IDENTIFIER_AUTHORITY;
  TSINGLELISTENTRY = SINGLE_LIST_ENTRY;
  TSIZEL = TSize;
  TSMALL_RECT = SMALL_RECT;
  TSOUNDSENTRY = SOUNDSENTRY;
  TSTARTUPINFO = STARTUPINFO;
  TSTARTUPINFOA = STARTUPINFOA;
  TSTARTUPINFOW = STARTUPINFOW;
  TSTICKYKEYS = STICKYKEYS;
  TSTRRET = STRRET;
  TSTYLEBUF = STYLEBUF;
  TSTYLESTRUCT = STYLESTRUCT;
  TSYSTEMAUDITACE = SYSTEM_AUDIT_ACE;
  TSYSTEMINFO = SYSTEM_INFO;
  TSYSTEMPOWERSTATUS = SYSTEM_POWER_STATUS;
  TSYSTEMTIME = SYSTEMTIME;
  TSmallRect = SMALL_RECT;
  TTAPEERASE = TAPE_ERASE;
  TTAPEGETDRIVEPARAMETERS = TAPE_GET_DRIVE_PARAMETERS;
  TTAPEGETMEDIAPARAMETERS = TAPE_GET_MEDIA_PARAMETERS;
  TTAPEGETPOSITION = TAPE_GET_POSITION;
  TTAPEPREPARE = TAPE_PREPARE;
  TTAPESETDRIVEPARAMETERS = TAPE_SET_DRIVE_PARAMETERS;
  TTAPESETMEDIAPARAMETERS = TAPE_SET_MEDIA_PARAMETERS;
  TTAPESETPOSITION = TAPE_SET_POSITION;
  TTAPEWRITEMARKS = TAPE_WRITE_MARKS;
  TTBADDBITMAP = TBADDBITMAP;
  TTBBUTTON = TBBUTTON;
  TTBNOTIFY = NMTOOLBARA;
  TTBSAVEPARAMS = TBSAVEPARAMSA;
  TTCHITTESTINFO = TCHITTESTINFO;
  TTCITEM = TCITEMA;
  TTCITEMHEADER = TCITEMHEADERA;
  TTCKEYDOWN = NMTCKEYDOWN;
  TTEXTMETRIC = TEXTMETRIC;
  TTEXTMETRICA = TEXTMETRICA;
  TTEXTMETRICW = TEXTMETRICW;
  TTIMEZONEINFORMATION = TIME_ZONE_INFORMATION;
  TTOGGLEKEYS = TOGGLEKEYS;
  TTOKENCONTROL = TOKEN_CONTROL;
  TTOKENDEFAULTDACL = TOKEN_DEFAULT_DACL;
  TTOKENGROUPS = TOKEN_GROUPS;
  TTOKENOWNER = TOKEN_OWNER;
  TTOKENPRIMARYGROUP = TOKEN_PRIMARY_GROUP;
  TTOKENPRIVILEGES = TOKEN_PRIVILEGES;
  TTOKENSOURCE = TOKEN_SOURCE;
  TTOKENSTATISTICS = TOKEN_STATISTICS;
  TTOKENUSER = TOKEN_USER;
  TTOOLINFO = TTTOOLINFOA;
  TTOOLTIPTEXT = NMTTDISPINFOA;
  TTOOLTIPTEXTA = NMTTDISPINFOA;
  TTOOLTIPTEXTW = NMTTDISPINFOW;
  TTPMPARAMS = TPMPARAMS;
  TTRANSMITFILEBUFFERS = TRANSMIT_FILE_BUFFERS;
  TTTHITTESTINFO = TTHITTESTINFOA;
  TTTPOLYCURVE = TTPOLYCURVE;
  TTTPOLYGONHEADER = TTPOLYGONHEADER;
  TTVDISPINFO = NMTVDISPINFOA;
  TTVHITTESTINFO = TVHITTESTINFO;
  TTVINSERTSTRUCT = TVINSERTSTRUCTA;
  TTVITEM = TVITEMA;
  TTVKEYDOWN = NMTVKEYDOWN;
  TTVSORTCB = TVSORTCB;
  TTokenElevation = TOKEN_ELEVATION;
  TTokenElevationType = TOKEN_ELEVATION_TYPE;
  TTokenInformationClass = TOKEN_INFORMATION_CLASS;
  TTokenType = TOKEN_TYPE;
  TUDACCEL = UDACCEL;
  TUNIVERSALNAMEINFO = UNIVERSAL_NAME_INFO;
  TUNLOADDLLDEBUGINFO = UNLOAD_DLL_DEBUG_INFO;
  TUSERINFO0 = USER_INFO_0;
  TUSERINFO2 = USER_INFO_2;
  TUSERINFO3 = USER_INFO_3;
  TUSEROBJECTFLAGS = USEROBJECTFLAGS;
  TVALENT = VALENT;
  TVALENTA = VALENTA;
  TVALENTW = VALENTW;
  TVERIFYINFORMATION = VERIFY_INFORMATION;
  TVSFIXEDFILEINFO = VS_FIXEDFILEINFO;
  TV_DISPINFO = NMTVDISPINFOA;
  TV_INSERTSTRUCT = TVINSERTSTRUCTA;
  TV_ITEM = TVITEMA;
  TWIN32FILEATTRIBUTEDATA = WIN32_FILE_ATTRIBUTE_DATA;
  TWIN32FINDDATA = WIN32_FIND_DATA;
  TWIN32FINDDATAA = WIN32_FIND_DATAA;
  TWIN32FINDDATAW = WIN32_FIND_DATAW;
  TWIN32STREAMID = WIN32_STREAM_ID;
  TWINDOWBUFFERSIZERECORD = WINDOW_BUFFER_SIZE_RECORD;
  TWINDOWPLACEMENT = WINDOWPLACEMENT;
  TWINDOWPOS = WINDOWPOS;
  TWNDCLASS = WNDCLASS;
  TWNDCLASSA = WNDCLASSA;
  TWNDCLASSEXA = WNDCLASSEXA;
  TWNDCLASSEXW = WNDCLASSEXW;
  TWNDCLASSW = WNDCLASSW;
  TWNDClassEx = WNDCLASSEX;
  TWOHandleArray = array[0..63] of HANDLE;
  TWinCertificate = WIN_CERTIFICATE;
  TWindowInfo = WINDOWINFO;
  TXFORM = XFORM;
  Tbrowseinfo = BROWSEINFOA;
  Tcharrange = CHARRANGE;
  Tcpinfo = CPINFO;
  Tcpinfoex = CPINFOEX;
  TcpinfoexA = CPINFOEXA;
  TcpinfoexW = CPINFOEXW;
  TcurrencyfmtA = CURRENCYFMTA;
  Teditstream = EDITSTREAM;
  Tencorrecttext = ENCORRECTTEXT;
  Tendropfiles = ENDROPFILES;
  Tenprotected = ENPROTECTED;
  Tfindtextex = FINDTEXTEXA;
  Tformatrange = FORMATRANGE;
  Tmsgfilter = MSGFILTER;
  TnumberfmtA = NUMBERFMTA;
  TnumberfmtW = NUMBERFMTW;
  Tparaformat = PARAFORMAT;
  Tpunctuation = PUNCTUATION;
  Trepastespecial = REPASTESPECIAL;
  Treqresize = REQRESIZE;
  Tselchange = SELCHANGE;
  Ttextrange = TEXTRANGEA;
  Tvalue_ent = VALENTA;
  WIN32FINDDATA = WIN32_FIND_DATA;
  WIN32FINDDATAA = WIN32_FIND_DATAA;
  _ACCEL = ACCEL;
  _ACCESSTIMEOUT = ACCESSTIMEOUT;
  _ADDJOB_INFO_1 = ADDJOB_INFO_1;
  _ANIMATIONINFO = ANIMATIONINFO;
  _BITMAPCOREINFO = BITMAPCOREINFO;
  _BLOB = BLOB;
  _CHARFORMATA = CHARFORMATA;
  _COMM_CONFIG = COMMCONFIG;
  _CONNECTDLGSTRUCT = CONNECTDLGSTRUCT;
  _CRITICAL_SECTION = TRTLCriticalSection;
  _CRITICAL_SECTION_DEBUG = CRITICAL_SECTION_DEBUG;
  _CURRENCYFMT = CURRENCYFMT;
  _DATATYPES_INFO_1 = DATATYPES_INFO_1;
  _DEVMODE = DEVMODE;
  _DEVMODEA = DEVMODEA;
  _DEVMODEW = DEVMODEW;
  _DEV_BROADCAST_PORT = DEV_BROADCAST_PORT;
  _DISCDLGSTRUCT = DISCDLGSTRUCT;
  _DOC_INFO_1 = DOC_INFO_1;
  _DOC_INFO_2 = DOC_INFO_2;
  _DRIVER_INFO_1 = DRIVER_INFO_1;
  _DRIVER_INFO_2 = DRIVER_INFO_2;
  _DRIVER_INFO_3 = DRIVER_INFO_3;
  _ENUM_SERVICE_STATUS = ENUM_SERVICE_STATUS;
  _FORM_INFO_1 = FORM_INFO_1;
  _HD_ITEM = HDITEMA;
  _HD_NOTIFY = NMHEADERA;
  _JOB_INFO_1 = JOB_INFO_1;
  _JOB_INFO_2 = JOB_INFO_2;
  _LOGFONT = LOGFONT;
  _LOGFONTA = LOGFONTA;
  _LOGFONTW = LOGFONTW;
  _LV_COLUMN = LVCOLUMNA;
  _LV_FINDINFO = LVFINDINFOA;
  _LV_HITTESTINFO = LVHITTESTINFO;
  _LV_ITEM = LVITEMA;
  _MONITOR_INFO_1 = MONITOR_INFO_1;
  _MONITOR_INFO_2 = MONITOR_INFO_2;
  _NCCALCSIZE_PARAMS = NCCALCSIZE_PARAMS;
  _NETRESOURCE = NETRESOURCE;
  _NEWTEXTMETRIC = NEWTEXTMETRIC;
  _NEWTEXTMETRICA = NEWTEXTMETRICA;
  _NEWTEXTMETRICEX = NEWTEXTMETRICEX;
  _NEWTEXTMETRICW = NEWTEXTMETRICW;
  _NM_TREEVIEW = NMTREEVIEWA;
  _NOTIFYICONDATA = NOTIFYICONDATA;
  _NUMBERFMT = NUMBERFMT;
  _OFNOTIFY = OFNOTIFY;
  _OSVERSIONINFO = OSVERSIONINFO;
  _OUTLINETEXTMETRIC = OUTLINETEXTMETRIC;
  _POLYTEXT = POLYTEXT;
  _POLYTEXTA = POLYTEXTA;
  _POLYTEXTW = POLYTEXTW;
  _PORT_INFO_1 = PORT_INFO_1;
  _PORT_INFO_2 = PORT_INFO_2;
  _PRINTER_DEFAULTS = PRINTER_DEFAULTS;
  _PRINTER_INFO_1 = PRINTER_INFO_1;
  _PRINTER_INFO_2 = PRINTER_INFO_2;
  _PRINTER_INFO_4 = PRINTER_INFO_4;
  _PRINTER_INFO_5 = PRINTER_INFO_5;
  _PRINTPROCESSOR_INFO_1 = PRINTPROCESSOR_INFO_1;
  _PROPSHEETHEADER = PROPSHEETHEADERA;
  _PROPSHEETPAGE = PROPSHEETPAGEA;
  _PROVIDOR_INFO_1 = PROVIDOR_INFO_1;
  _QUERY_SERVICE_CONFIG = QUERY_SERVICE_CONFIG;
  _QUERY_SERVICE_LOCK_STATUS = QUERY_SERVICE_LOCK_STATUS;
  _RECT = TRect;
  _REMOTE_NAME_INFO = REMOTE_NAME_INFO;
  _SERVICE_TABLE_ENTRY = SERVICE_TABLE_ENTRY;
  _SHFILEINFO = SHFILEINFO;
  _SHFILEOPSTRUCT = SHFILEOPSTRUCT;
  _SHNAMEMAPPING = SHNAMEMAPPING;
  _STARTUPINFO = STARTUPINFO;
  _TC_HITTESTINFO = TCHITTESTINFO;
  _TC_ITEM = TCITEMA;
  _TC_ITEMHEADER = TCITEMHEADERA;
  _TC_KEYDOWN = NMTCKEYDOWN;
  _TEXTMETRIC = TEXTMETRIC;
  _TEXTMETRICA = TEXTMETRICA;
  _TEXTMETRICW = TEXTMETRICW;
  _TTPOLYGONHEADER = TTPOLYGONHEADER;
  _TT_HITTESTINFO = TTHITTESTINFOA;
  _TVHITTESTINFO = TVHITTESTINFO;
  _TV_DISPINFO = NMTVDISPINFOA;
  _TV_INSERTSTRUCT = TVINSERTSTRUCTA;
  _TV_ITEM = TVITEMA;
  _TV_KEYDOWN = NMTVKEYDOWN;
  _TV_SORTCB = TVSORTCB;
  _UNIVERSAL_NAME_INFO = UNIVERSAL_NAME_INFO;
  _VS_FIXEDFILEINFO = VS_FIXEDFILEINFO;
  _WIN32_FIND_DATA = WIN32_FIND_DATA;
  _WINDOWPLACEMENT = WINDOWPLACEMENT;
  _WINDOWPOS = WINDOWPOS;
  _WNDCLASS = WNDCLASS;
  _WNDCLASSA = WNDCLASSA;
  _WNDCLASSEXA = WNDCLASSEXA;
  _WNDCLASSEXW = WNDCLASSEXW;
  _WNDCLASSW = WNDCLASSW;
  _WNDClassEx = WNDCLASSEX;
  _XFORM = XFORM;
  _browseinfo = BROWSEINFOA;
  _cpinfoex = CPINFOEX;
  _devicemode = DEVMODEA;
  _findtextex = FINDTEXTEXA;
  _tagCANDIDATEFORM = CANDIDATEFORM;
  _tagCANDIDATELIST = CANDIDATELIST;
  _tagCOMPOSITIONFORM = COMPOSITIONFORM;
  _tagSTYLEBUF = STYLEBUFA;
  devicemodeA = DEVMODEA;
  devicemodeW = DEVMODEW;
  p_NCB = PNCB;
  tagCBT_CREATEWND = CBT_CREATEWNDA;
  tagCIEXYZTRIPLE = CIEXYZTRIPLE;
  tagCREATESTRUCT = CREATESTRUCTA;
  tagENUMLOGFONT = ENUMLOGFONTA;
  tagENUMLOGFONTEX = ENUMLOGFONTEXA;
  tagEXTLOGFONT = EXTLOGFONTA;
  tagGCP_RESULTS = GCP_RESULTSA;
  tagHIGHCONTRAST = HIGHCONTRASTA;
  tagICONMETRICS = ICONMETRICSA;
  tagLOGCOLORSPACE = LOGCOLORSPACEA;
  tagLOGFONT = LOGFONTA;
  tagLV_DISPINFO = NMLVDISPINFOA;
  tagLV_KEYDOWN = NMLVKEYDOWN;
  tagMDICREATESTRUCT = MDICREATESTRUCTA;
  tagMENUITEMINFO = MENUITEMINFOA;
  tagMONHSZSTRUCT = MONHSZSTRUCTA;
  tagMULTIKEYHELP = MULTIKEYHELPA;
  tagNEWCPLINFO = NEWCPLINFOA;
  tagNEWTEXTMETRIC = NEWTEXTMETRICA;
  tagNEWTEXTMETRICEX = NEWTEXTMETRICEXA;
  tagNM_LISTVIEW = NMLISTVIEW;
  tagNONCLIENTMETRICS = NONCLIENTMETRICSA;
  tagOFN = OPENFILENAMEA;
  tagPD = PRINTDLGA;
  tagPSD = PAGESETUPDLGA;
  tagSERIALKEYS = SERIALKEYSA;
  tagSOUNDSENTRY = SOUNDSENTRYA;
  tagTEXTMETRIC = TEXTMETRICA;
  tdevicemodeA = DEVMODEA;
  value_ent = VALENTA;
  TSmallPoint = POINTS;
  PSmallPoint = ^POINTS;
