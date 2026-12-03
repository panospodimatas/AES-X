{
  AESBuilder
  Keyboard: Free Pascal's key events unit. Its common part is Free Pascal's own
  (third_party/fpc/rtl-console, keybrdh.inc and keyboard.inc); the driver below reads
  nprt's console (npcon.c): keys as the PC BIOS gives them, the scan code in the high
  byte, the character in the low one, the shift state above (kbPhys).
}
unit Keyboard;

{$MODE FPC}

interface

{$i keybrdh.inc}

implementation

uses
  Video; { ErrorCode }

type
  TCtrlBreakHandler = function(CtrlBreak: Boolean): Boolean;

{ no Ctrl+Break handler to swap: Ctrl+C and Ctrl+Break are keys like the others }
function SysSetCtrlBreakHandler(Handler: TCtrlBreakHandler): TCtrlBreakHandler;
begin
  SysSetCtrlBreakHandler := nil;
end;

{$i keyboard.inc}

function np_con_key(Wait: LongInt): Cardinal; external name 'np_con_key';
function np_con_peekkey: Cardinal; external name 'np_con_peekkey';
function np_con_shift: LongInt; external name 'np_con_shift';

procedure SysInitKeyboard;
begin
end;

procedure SysDoneKeyboard;
begin
end;

function SysGetKeyEvent: TKeyEvent;
begin
  SysGetKeyEvent := np_con_key(1);
end;

function SysPollKeyEvent: TKeyEvent;
begin
  SysPollKeyEvent := np_con_peekkey;
end;

function SysGetShiftState: Byte;
begin
  SysGetShiftState := np_con_shift;
end;

const
  SysKeyboardDriver: TKeyboardDriver = (
    InitDriver: @SysInitKeyboard;
    DoneDriver: @SysDoneKeyboard;
    GetKeyEvent: @SysGetKeyEvent;
    PollKeyEvent: @SysPollKeyEvent;
    GetShiftState: @SysGetShiftState;
    TranslateKeyEvent: nil;
    TranslateKeyEventUniCode: nil);

initialization
  SetKeyboardDriver(SysKeyboardDriver);
end.
