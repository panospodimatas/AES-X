unit Dialogs;
{ gxPascal's Dialogs: ShowMessage, MessageDlg, InputBox and InputQuery; and the
  components' dialogs (ncdialogs.inc, ncompgen's): open, save, folder, colour, font,
  find and replace, a .nform's or one the program makes (TOpenDialog.Create(nil)),
  each shown by its Execute. A message is the system's message box (Windows'; on the
  others nbgui's window); in a program without forms, and in hidden mode
  (NBRT_GUI_HIDDEN), it is printed and answered with its first button, and an input
  box gives its default. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls;

{$I ncdialogs.inc}

type
  TMsgDlgType = (mtWarning, mtError, mtInformation, mtConfirmation, mtCustom);
  TMsgDlgBtn = (mbYes, mbNo, mbOK, mbCancel, mbAbort, mbRetry, mbIgnore, mbAll, mbNoToAll, mbYesToAll, mbHelp, mbClose);
  TMsgDlgButtons = set of TMsgDlgBtn;

const
  mbYesNo = [mbYes, mbNo];
  mbYesNoCancel = [mbYes, mbNo, mbCancel];
  mbOKCancel = [mbOK, mbCancel];
  mbAbortRetryIgnore = [mbAbort, mbRetry, mbIgnore];

procedure ShowMessage(const Msg: string);
procedure ShowMessageFmt(const Msg: string; const Params: array of const);
function MessageDlg(const Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons; HelpCtx: Longint): Integer;
function InputBox(const ACaption, APrompt, ADefault: string): string;
function InputQuery(const ACaption, APrompt: string; var Value: string): Boolean;

implementation

{$I ncdialogs_imp.inc}

function npg_msgbox(const Text: string; Flags: Integer; const Title: string): Integer; external;
function npg_inputbox(const Prompt, Title, Def: string; var Ok: Integer): string; external;

procedure ShowMessage(const Msg: string);
begin
  npg_msgbox(Msg, 0, '');
end;

procedure ShowMessageFmt(const Msg: string; const Params: array of const);
begin
  ShowMessage(Format(Msg, Params));
end;

{ The message box's buttons (MB_) for the set, its icon for the type }
function MessageDlg(const Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons; HelpCtx: Longint): Integer;
var
  Flags: Integer;
begin
  if (mbYes in Buttons) and (mbCancel in Buttons) then
    Flags := 3
  else if mbYes in Buttons then
    Flags := 4
  else if mbAbort in Buttons then
    Flags := 2
  else if (mbRetry in Buttons) and (mbCancel in Buttons) then
    Flags := 5
  else if mbCancel in Buttons then
    Flags := 1
  else
    Flags := 0;
  case DlgType of
    mtWarning: Flags := Flags or $30;
    mtError: Flags := Flags or $10;
    mtInformation: Flags := Flags or $40;
    mtConfirmation: Flags := Flags or $20;
  end;
  Result := npg_msgbox(Msg, Flags, '');
end;

function InputBox(const ACaption, APrompt, ADefault: string): string;
var
  Ok: Integer;
begin
  Result := npg_inputbox(APrompt, ACaption, ADefault, Ok);
end;

function InputQuery(const ACaption, APrompt: string; var Value: string): Boolean;
var
  Ok: Integer;
  S: string;
begin
  S := npg_inputbox(APrompt, ACaption, Value, Ok);
  Result := Ok <> 0;
  if Result then
    Value := S;
end;

end.
