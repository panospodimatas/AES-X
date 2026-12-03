{
  AESBuilder
  Video: Free Pascal's text screen unit. Its common part is Free Pascal's own
  (third_party/fpc/rtl-console, videoh.inc and video.inc); the driver below draws
  through nprt's console (npcon.c): the Windows console, a terminal on Linux and GemX.
}
unit Video;

{$MODE FPC}

interface

{$i videoh.inc}

implementation

{$i video.inc}

function np_con_init(var Cols, Rows: LongInt): LongInt; external name 'np_con_init';
procedure np_con_done; external name 'np_con_done';
procedure np_con_update(Buf: Pointer; Cols, Rows: LongInt); external name 'np_con_update';
procedure np_con_cursor(X, Y, CurType: LongInt); external name 'np_con_cursor';

var
  CurType: Word;

procedure SysInitVideo;
var
  C, R: LongInt;
begin
  if np_con_init(C, R) = 0 then
  begin
    ErrorCode := errVioInit;
    Exit;
  end;
  ScreenWidth := C;
  ScreenHeight := R;
  ScreenColor := True;
  CursorX := 0;
  CursorY := 0;
  CursorLines := 2;
  CurType := crUnderLine;
end;

procedure SysDoneVideo;
begin
  np_con_cursor(0, 0, crUnderLine);
  np_con_done;
end;

procedure SysUpdateScreen(Force: Boolean);
begin
  if VideoBuf <> nil then
    np_con_update(VideoBuf, ScreenWidth, ScreenHeight);
  np_con_cursor(CursorX, CursorY, CurType);
end;

procedure SysClearScreen;
begin
  UpdateScreen(True);
end;

function SysSetVideoMode(const Mode: TVideoMode): Boolean;
begin
  { the console's size is the window's }
  SysSetVideoMode := (Mode.Col = ScreenWidth) and (Mode.Row = ScreenHeight);
end;

function SysGetVideoModeCount: Word;
begin
  SysGetVideoModeCount := 1;
end;

function SysGetVideoModeData(Index: Word; var Data: TVideoMode): Boolean;
begin
  Data.Col := ScreenWidth;
  Data.Row := ScreenHeight;
  Data.Color := True;
  SysGetVideoModeData := Index = 0;
end;

procedure SysSetCursorPos(NewCursorX, NewCursorY: Word);
begin
  CursorX := NewCursorX;
  CursorY := NewCursorY;
  np_con_cursor(CursorX, CursorY, CurType);
end;

function SysGetCursorType: Word;
begin
  SysGetCursorType := CurType;
end;

procedure SysSetCursorType(NewType: Word);
begin
  CurType := NewType;
  np_con_cursor(CursorX, CursorY, CurType);
end;

function SysGetCapabilities: Word;
begin
  SysGetCapabilities := cpColor or cpChangeCursor;
end;

const
  SysVideoDriver: TVideoDriver = (
    InitDriver: @SysInitVideo;
    DoneDriver: @SysDoneVideo;
    UpdateScreen: @SysUpdateScreen;
    ClearScreen: @SysClearScreen;
    SetVideoMode: @SysSetVideoMode;
    GetVideoModeCount: @SysGetVideoModeCount;
    GetVideoModeData: @SysGetVideoModeData;
    SetCursorPos: @SysSetCursorPos;
    GetCursorType: @SysGetCursorType;
    SetCursorType: @SysSetCursorType;
    GetCapabilities: @SysGetCapabilities);

initialization
  SetVideoDriver(SysVideoDriver);
end.
