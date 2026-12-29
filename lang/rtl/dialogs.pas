unit Dialogs;
{ gxPascal's Dialogs: ShowMessage, MessageDlg, InputBox and InputQuery; and the
  components' dialogs (ncdialogs.inc, ncompgen's): open, save, folder, colour, font,
  find and replace, a .nform's or one the program makes (TOpenDialog.Create(nil)),
  each shown by its Execute; TPrintDialog and TPrinterSetupDialog (made by the program),
  whose choice is the Printers unit's Printer from then on. A message is the system's message box (Windows'; on the
  others nbgui's window); in a program without forms, and in hidden mode
  (GXRT_GUI_HIDDEN), it is printed and answered with its first button, and an input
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

type
  TPrintRange = (prAllPages, prSelection, prPageNums);
  TPrintDialogOption = (poPrintToFile, poPageNums, poSelection, poWarning, poHelp, poDisablePrintToFile);
  TPrintDialogOptions = set of TPrintDialogOption;

  TPrintDialog = class(TComponent)
  private
    FFromPage, FToPage, FMinPage, FMaxPage, FCopies: Integer;
    FCollate, FPrintToFile: Boolean;
    FOptions: TPrintDialogOptions;
    FPrintRange: TPrintRange;
  public
    constructor Create(AOwner: TComponent); override;
    { False: cancelled (or no window is shown, or Printer is printing) }
    function Execute: Boolean;
    property Collate: Boolean read FCollate write FCollate;
    property Copies: Integer read FCopies write FCopies;
    property FromPage: Integer read FFromPage write FFromPage;
    property ToPage: Integer read FToPage write FToPage;
    property MinPage: Integer read FMinPage write FMinPage;
    property MaxPage: Integer read FMaxPage write FMaxPage;
    { poPageNums: pages may be chosen, MinPage to MaxPage; poSelection: the selection }
    property Options: TPrintDialogOptions read FOptions write FOptions;
    property PrintToFile: Boolean read FPrintToFile write FPrintToFile;
    property PrintRange: TPrintRange read FPrintRange write FPrintRange;
  end;

  TPrinterSetupDialog = class(TComponent)
  public
    function Execute: Boolean;
  end;

procedure ShowMessage(const Msg: string);
procedure ShowMessageFmt(const Msg: string; const Params: array of const);
function MessageDlg(const Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons; HelpCtx: Longint): Integer;
function InputBox(const ACaption, APrompt, ADefault: string): string;
function InputQuery(const ACaption, APrompt: string; var Value: string): Boolean;

implementation

{$I ncdialogs_imp.inc}

function npp_dialog(D: Pointer): Integer; external;
function npg_msgbox(const Text: string; Flags: Integer; const Title: string): Integer; external;
function npg_inputbox(const Prompt, Title, Def: string; var Ok: Integer): string; external;

constructor TPrintDialog.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCopies := 1;
end;

function TPrintDialog.Execute: Boolean;
var
  { gxpprint.c's npp_dialog }
  D: array[0..9] of LongInt;
begin
  D[0] := FCopies;
  D[1] := FMinPage;
  D[2] := FMaxPage;
  D[3] := FFromPage;
  D[4] := FToPage;
  D[5] := Ord(FPrintRange);
  D[6] := Ord(poSelection in FOptions);
  D[7] := Ord(poPageNums in FOptions);
  D[8] := Ord(FCollate);
  D[9] := Ord(FPrintToFile);
  Result := npp_dialog(@D[0]) <> 0;
  if not Result then
    Exit;
  FCopies := D[0];
  FFromPage := D[3];
  FToPage := D[4];
  FPrintRange := TPrintRange(D[5]);
  FCollate := D[8] <> 0;
  FPrintToFile := D[9] <> 0;
end;

function TPrinterSetupDialog.Execute: Boolean;
begin
  Result := npp_dialog(nil) <> 0;
end;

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
