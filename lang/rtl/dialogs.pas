unit Dialogs;
{ gxPascal's Dialogs: ShowMessage, MessageDlg, InputBox and InputQuery; and the
  components' dialogs (ncdialogs.inc, ncompgen's): open, save, folder, colour, font,
  find and replace, a .nform's or one the program makes (TOpenDialog.Create(nil)),
  each shown by its Execute; TPrintDialog and TPrinterSetupDialog (made by the program),
  whose choice is the Printers unit's Printer from then on; TTaskDialog and TaskMessageDlg
  (taskdlg.inc). A message is the system's message box (Windows'; on the
  others nbgui's window); in a program without forms, and in hidden mode
  (GXRT_GUI_HIDDEN), it is printed and answered with its first button, and an input
  box gives its default. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls, UITypes;

const
  { UITypes' values }
  mtWarning = UITypes.mtWarning;
  mtError = UITypes.mtError;
  mtInformation = UITypes.mtInformation;
  mtConfirmation = UITypes.mtConfirmation;
  mtCustom = UITypes.mtCustom;
  mbYes = UITypes.mbYes;
  mbNo = UITypes.mbNo;
  mbOK = UITypes.mbOK;
  mbCancel = UITypes.mbCancel;
  mbAbort = UITypes.mbAbort;
  mbRetry = UITypes.mbRetry;
  mbIgnore = UITypes.mbIgnore;
  mbAll = UITypes.mbAll;
  mbNoToAll = UITypes.mbNoToAll;
  mbYesToAll = UITypes.mbYesToAll;
  mbHelp = UITypes.mbHelp;
  mbClose = UITypes.mbClose;
  ofReadOnly = UITypes.ofReadOnly;
  ofOverwritePrompt = UITypes.ofOverwritePrompt;
  ofHideReadOnly = UITypes.ofHideReadOnly;
  ofNoChangeDir = UITypes.ofNoChangeDir;
  ofShowHelp = UITypes.ofShowHelp;
  ofNoValidate = UITypes.ofNoValidate;
  ofAllowMultiSelect = UITypes.ofAllowMultiSelect;
  ofExtensionDifferent = UITypes.ofExtensionDifferent;
  ofPathMustExist = UITypes.ofPathMustExist;
  ofFileMustExist = UITypes.ofFileMustExist;
  ofCreatePrompt = UITypes.ofCreatePrompt;
  ofShareAware = UITypes.ofShareAware;
  ofNoReadOnlyReturn = UITypes.ofNoReadOnlyReturn;
  ofNoTestFileCreate = UITypes.ofNoTestFileCreate;
  ofNoNetworkButton = UITypes.ofNoNetworkButton;
  ofNoLongNames = UITypes.ofNoLongNames;
  ofOldStyleDialog = UITypes.ofOldStyleDialog;
  ofNoDereferenceLinks = UITypes.ofNoDereferenceLinks;
  ofEnableIncludeNotify = UITypes.ofEnableIncludeNotify;
  ofEnableSizing = UITypes.ofEnableSizing;
  ofDontAddToRecent = UITypes.ofDontAddToRecent;
  ofForceShowHidden = UITypes.ofForceShowHidden;

{$DEFINE NC_OWN_TOpenDialog}
{$DEFINE NC_OWN_TSaveDialog}
{$DEFINE NC_OWN_TColorDialog}
{$DEFINE NC_OWN_TFontDialog}
{$I ncdialogs.inc}

type
  TMsgDlgType = UITypes.TMsgDlgType;
  TMsgDlgBtn = UITypes.TMsgDlgBtn;
  TMsgDlgButtons = set of TMsgDlgBtn;

const
  mbYesNo = [mbYes, mbNo];
  mbYesNoCancel = [mbYes, mbNo, mbCancel];
  mbOKCancel = [mbOK, mbCancel];
  mbAbortRetryIgnore = [mbAbort, mbRetry, mbIgnore];

type
  TOpenOption = UITypes.TOpenOption;
  { ofOverwritePrompt, ofFileMustExist, ofPathMustExist and ofAllowMultiSelect (Windows' dialog: elsewhere one file
    is chosen) do what they say; the others are kept }
  TOpenOptions = set of TOpenOption;

  TOpenDialog = class(TCustomOpenDialog)
  private
    FFiles: TStrings;
    FOnShow, FOnClose, FOnSelectionChange: TNotifyEvent;
    function GetFiles: TStrings;
    function GetOptions: TOpenOptions;
    procedure SetOptions(Value: TOpenOptions);
  public
    destructor Destroy; override;
    function Execute: Boolean; virtual;
    { the files chosen, FileName first }
    property Files: TStrings read GetFiles;
    property Options: TOpenOptions read GetOptions write SetOptions;
    { before it shows, after it has gone; OnSelectionChange is kept: the system's dialog does not tell }
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnClose: TNotifyEvent read FOnClose write FOnClose;
    property OnSelectionChange: TNotifyEvent read FOnSelectionChange write FOnSelectionChange;
  end;

  TSaveDialog = class(TCustomSaveDialog)
  private
    FFiles: TStrings;
    FOnShow, FOnClose, FOnSelectionChange: TNotifyEvent;
    function GetFiles: TStrings;
    function GetOptions: TOpenOptions;
    procedure SetOptions(Value: TOpenOptions);
  public
    destructor Destroy; override;
    function Execute: Boolean; virtual;
    property Files: TStrings read GetFiles;
    property Options: TOpenOptions read GetOptions write SetOptions;
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnClose: TNotifyEvent read FOnClose write FOnClose;
    property OnSelectionChange: TNotifyEvent read FOnSelectionChange write FOnSelectionChange;
  end;

  TColorDialogOption = (cdFullOpen, cdPreventFullOpen, cdShowHelp, cdSolidColor, cdAnyColor);
  TColorDialogOptions = set of TColorDialogOption;

  { CustomColors ('ColorA=FF0000' to ColorP, as Delphi's) and Options are Windows' dialog's }
  TColorDialog = class(TCustomColorDialog)
  private
    FCustomColors: TStrings;
    FOnShow, FOnClose: TNotifyEvent;
    function GetCustomColors: TStrings;
    procedure SetCustomColors(Value: TStrings);
    function GetOptions: TColorDialogOptions;
    procedure SetOptions(Value: TColorDialogOptions);
  public
    destructor Destroy; override;
    function Execute: Boolean; virtual;
    property CustomColors: TStrings read GetCustomColors write SetCustomColors;
    property Options: TColorDialogOptions read GetOptions write SetOptions;
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnClose: TNotifyEvent read FOnClose write FOnClose;
  end;

  TFontDialogOption = (fdAnsiOnly, fdTrueTypeOnly, fdEffects, fdFixedPitchOnly, fdForceFontExist, fdNoFaceSel, fdNoOEMFonts,
    fdNoSimulations, fdNoSizeSel, fdNoStyleSel, fdNoVectorFonts, fdShowHelp, fdWysiwyg, fdLimitSize, fdScalableOnly,
    fdApplyButton);
  { fdFixedPitchOnly everywhere, fdEffects and fdLimitSize in Windows' dialog; the others are kept }
  TFontDialogOptions = set of TFontDialogOption;

  TFontDialog = class(TCustomFontDialog)
  private
    FOnShow, FOnClose: TNotifyEvent;
    function GetOptions: TFontDialogOptions;
    procedure SetOptions(Value: TFontDialogOptions);
    function GetLimit(Index: Integer): Integer;
    procedure SetLimit(Index, Value: Integer);
  public
    function Execute: Boolean; virtual;
    property Options: TFontDialogOptions read GetOptions write SetOptions;
    { with fdLimitSize }
    property MinFontSize: Integer index 0 read GetLimit write SetLimit;
    property MaxFontSize: Integer index 1 read GetLimit write SetLimit;
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnClose: TNotifyEvent read FOnClose write FOnClose;
  end;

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

{$I taskdlg.inc}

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

function npg_ctl_member(Ctl: Pointer; const Name: string; ASet: Integer; Num, Str: Pointer): Integer; external;
function npg_cstr(P: PAnsiChar): string; external;
function ax_file_count(D: Pointer): Integer; cdecl; external;
function ax_file_at(D: Pointer; I: Integer): PAnsiChar; cdecl; external;
procedure ax_set_custom_color(D: Pointer; I: Integer; RGB: LongWord); cdecl; external;
function ax_custom_color(D: Pointer; I: Integer): LongWord; cdecl; external;

function NumberOf(D: Pointer; const Name: string): Integer;
begin
  Result := 0;
  npg_ctl_member(D, Name, 0, @Result, nil);
end;

procedure SetNumber(D: Pointer; const Name: string; N: Integer);
begin
  npg_ctl_member(D, Name, 1, @N, nil);
end;

procedure FilesOf(D: Pointer; Files: TStrings);
var
  I: Integer;
begin
  Files.Clear;
  for I := 0 to ax_file_count(D) - 1 do
    Files.Add(npg_cstr(ax_file_at(D, I)));
end;

destructor TOpenDialog.Destroy;
begin
  FFiles.Free;
  FFiles := nil;
  inherited Destroy;
end;

function TOpenDialog.GetFiles: TStrings;
begin
  if FFiles = nil then
    FFiles := TStringList.Create;
  FilesOf(NPHandle, FFiles);
  Result := FFiles;
end;

function TOpenDialog.GetOptions: TOpenOptions;
var
  O: TOpenOption;
  N: Integer;
begin
  N := NumberOf(NPHandle, 'Options');
  Result := [];
  for O := Low(TOpenOption) to High(TOpenOption) do
    if N and (1 shl Ord(O)) <> 0 then
      Include(Result, O);
end;

procedure TOpenDialog.SetOptions(Value: TOpenOptions);
var
  O: TOpenOption;
  N: Integer;
begin
  N := 0;
  for O := Low(TOpenOption) to High(TOpenOption) do
    if O in Value then
      N := N or (1 shl Ord(O));
  SetNumber(NPHandle, 'Options', N);
end;

function TOpenDialog.Execute: Boolean;
begin
  if Assigned(FOnShow) then
    FOnShow(Self);
  Result := inherited Execute;
  if Assigned(FOnClose) then
    FOnClose(Self);
end;

destructor TSaveDialog.Destroy;
begin
  FFiles.Free;
  FFiles := nil;
  inherited Destroy;
end;

function TSaveDialog.GetFiles: TStrings;
begin
  if FFiles = nil then
    FFiles := TStringList.Create;
  FilesOf(NPHandle, FFiles);
  Result := FFiles;
end;

function TSaveDialog.GetOptions: TOpenOptions;
var
  O: TOpenOption;
  N: Integer;
begin
  N := NumberOf(NPHandle, 'Options');
  Result := [];
  for O := Low(TOpenOption) to High(TOpenOption) do
    if N and (1 shl Ord(O)) <> 0 then
      Include(Result, O);
end;

procedure TSaveDialog.SetOptions(Value: TOpenOptions);
var
  O: TOpenOption;
  N: Integer;
begin
  N := 0;
  for O := Low(TOpenOption) to High(TOpenOption) do
    if O in Value then
      N := N or (1 shl Ord(O));
  SetNumber(NPHandle, 'Options', N);
end;

function TSaveDialog.Execute: Boolean;
begin
  if Assigned(FOnShow) then
    FOnShow(Self);
  Result := inherited Execute;
  if Assigned(FOnClose) then
    FOnClose(Self);
end;

function TColorDialog.GetOptions: TColorDialogOptions;
var
  O: TColorDialogOption;
  N: Integer;
begin
  N := NumberOf(NPHandle, 'Options');
  Result := [];
  for O := Low(TColorDialogOption) to High(TColorDialogOption) do
    if N and (1 shl Ord(O)) <> 0 then
      Include(Result, O);
end;

procedure TColorDialog.SetOptions(Value: TColorDialogOptions);
var
  O: TColorDialogOption;
  N: Integer;
begin
  N := 0;
  for O := Low(TColorDialogOption) to High(TColorDialogOption) do
    if O in Value then
      N := N or (1 shl Ord(O));
  SetNumber(NPHandle, 'Options', N);
end;

function TFontDialog.GetOptions: TFontDialogOptions;
var
  O: TFontDialogOption;
  N: Integer;
begin
  N := NumberOf(NPHandle, 'Options');
  Result := [];
  for O := Low(TFontDialogOption) to High(TFontDialogOption) do
    if N and (1 shl Ord(O)) <> 0 then
      Include(Result, O);
end;

procedure TFontDialog.SetOptions(Value: TFontDialogOptions);
var
  O: TFontDialogOption;
  N: Integer;
begin
  N := 0;
  for O := Low(TFontDialogOption) to High(TFontDialogOption) do
    if O in Value then
      N := N or (1 shl Ord(O));
  SetNumber(NPHandle, 'Options', N);
end;

destructor TColorDialog.Destroy;
begin
  FCustomColors.Free;
  FCustomColors := nil;
  inherited Destroy;
end;

function TColorDialog.GetCustomColors: TStrings;
begin
  if FCustomColors = nil then
    FCustomColors := TStringList.Create;
  Result := FCustomColors;
end;

procedure TColorDialog.SetCustomColors(Value: TStrings);
begin
  GetCustomColors.Assign(Value);
end;

{ a colour's number and AESXCL's, red and blue exchanged }
function Turned(C: LongWord): LongWord;
begin
  Result := ((C and $FF) shl 16) or (C and $FF00) or ((C shr 16) and $FF);
end;

function TColorDialog.Execute: Boolean;
var
  I: Integer;
  S: string;
  C: LongWord;
begin
  for I := 0 to 15 do
  begin
    S := CustomColors.Values['Color' + Chr(Ord('A') + I)];
    if (S = '') or (S = 'FFFFFFFF') then
      C := $FFFFFFFF
    else
      C := Turned(LongWord(StrToInt64Def('$' + S, 0)) and $FFFFFF);
    ax_set_custom_color(NPHandle, I, C);
  end;
  if Assigned(FOnShow) then
    FOnShow(Self);
  Result := inherited Execute;
  if Result then
  begin
    CustomColors.Clear;
    for I := 0 to 15 do
    begin
      C := ax_custom_color(NPHandle, I);
      if C <> $FFFFFFFF then
        CustomColors.Add('Color' + Chr(Ord('A') + I) + '=' + IntToHex(Turned(C), 6));
    end;
  end;
  if Assigned(FOnClose) then
    FOnClose(Self);
end;

function TFontDialog.GetLimit(Index: Integer): Integer;
begin
  if Index = 0 then
    Result := NumberOf(NPHandle, 'MinFontSize')
  else
    Result := NumberOf(NPHandle, 'MaxFontSize');
end;

procedure TFontDialog.SetLimit(Index, Value: Integer);
begin
  if Index = 0 then
    SetNumber(NPHandle, 'MinFontSize', Value)
  else
    SetNumber(NPHandle, 'MaxFontSize', Value);
end;

function TFontDialog.Execute: Boolean;
begin
  if Assigned(FOnShow) then
    FOnShow(Self);
  Result := inherited Execute;
  if Assigned(FOnClose) then
    FOnClose(Self);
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

{$I taskdlg_imp.inc}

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
