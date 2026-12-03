{
  AESBuilder
  Mouse: Free Pascal's mouse unit. Its common part is Free Pascal's own
  (third_party/fpc/rtl-console, mouseh.inc and mouse.inc); the driver below reads
  nprt's console (npcon.c): the Windows console's mouse events, xterm's reports.
}
unit Mouse;

{$MODE FPC}

interface

{$i mouseh.inc}

implementation

{$i mouse.inc}

function np_con_mouse(var X, Y, Buttons, Action: LongInt; Take: LongInt): LongInt; external name 'np_con_mouse';
procedure np_con_mousestate(var X, Y, Buttons: LongInt); external name 'np_con_mousestate';
function np_con_hasmouse: LongInt; external name 'np_con_hasmouse';

procedure SysInitMouse;
begin
end;

procedure SysDoneMouse;
begin
end;

function SysDetectMouse: Byte;
begin
  SysDetectMouse := np_con_hasmouse;
end;

function SysGetMouseX: Word;
var
  X, Y, B: LongInt;
begin
  np_con_mousestate(X, Y, B);
  SysGetMouseX := X;
end;

function SysGetMouseY: Word;
var
  X, Y, B: LongInt;
begin
  np_con_mousestate(X, Y, B);
  SysGetMouseY := Y;
end;

function SysGetMouseButtons: Word;
var
  X, Y, B: LongInt;
begin
  np_con_mousestate(X, Y, B);
  SysGetMouseButtons := B;
end;

function SysPollMouseEvent(var MouseEvent: TMouseEvent): Boolean;
var
  X, Y, B, A: LongInt;
begin
  SysPollMouseEvent := False;
  if np_con_mouse(X, Y, B, A, 0) <> 0 then
  begin
    SysPollMouseEvent := True;
    MouseEvent.X := X;
    MouseEvent.Y := Y;
    MouseEvent.Buttons := B;
    MouseEvent.Action := A;
  end;
end;

procedure SysGetMouseEvent(var MouseEvent: TMouseEvent);
var
  X, Y, B, A: LongInt;
begin
  while np_con_mouse(X, Y, B, A, 1) = 0 do
    ;
  MouseEvent.X := X;
  MouseEvent.Y := Y;
  MouseEvent.Buttons := B;
  MouseEvent.Action := A;
end;

procedure SysPutMouseEvent(const MouseEvent: TMouseEvent);
begin
end;

const
  SysMouseDriver: TMouseDriver = (
    UseDefaultQueue: False;
    InitDriver: @SysInitMouse;
    DoneDriver: @SysDoneMouse;
    DetectMouse: @SysDetectMouse;
    ShowMouse: nil;
    HideMouse: nil;
    GetMouseX: @SysGetMouseX;
    GetMouseY: @SysGetMouseY;
    GetMouseButtons: @SysGetMouseButtons;
    SetMouseXY: nil;
    GetMouseEvent: @SysGetMouseEvent;
    PollMouseEvent: @SysPollMouseEvent;
    PutMouseEvent: @SysPutMouseEvent);

initialization
  SetMouseDriver(SysMouseDriver);
end.
