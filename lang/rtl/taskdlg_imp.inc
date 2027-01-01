{ gxPascal's own: TTaskDialog, a part of Dialogs }

type
  { AESXCL's (aesxcl.h): AxTaskButton, AxTaskDialog }
{$PACKRECORDS C}
  TTaskItem = record
    Caption, Hint: PAnsiChar;
    Number, Enabled, IsDefault, Shield: LongInt;
  end;
  PTaskItem = ^TTaskItem;

  PTask = ^TTask;
  TTaskEvent = function(D: PTask; What: LongInt; N: PtrInt; Link: PAnsiChar): LongInt; cdecl;

  TTask = record
    Caption, Title, Text, Footer, Expanded, Expand, Verification: PAnsiChar;
    Flags, Icon, FooterIcon, Common, Chosen: LongInt;
    Buttons, Radios: PTaskItem;
    ButtonCount, RadioCount: LongInt;
    Least, Greatest, Position, State, Marquee: LongInt;
    Picture, FooterPicture: Pointer;
    PictureW, PictureH, FooterW, FooterH: LongInt;
    Event: TTaskEvent;
    Data: Pointer;
    Number, Radio, Verified: LongInt;
    Handle, Own: Pointer;
  end;
{$PACKRECORDS DEFAULT}

  { what a shown dialog's C structure points to }
  TTaskData = class
    Task: TTask;
    Texts: array[0..6] of string;
    Words: array of string;
    Buttons, Radios: array of TTaskItem;
  end;

const
  TaskTextText = 0;
  TaskTextExpanded = 1;
  TaskTextFooter = 2;
  TaskTextTitle = 3;
  TaskTextCaption = 4;

  CommonResults: array[TTaskDialogCommonButton] of Integer = (mrOk, mrYes, mrNo, mrCancel, mrRetry, mrClose);
  { Windows' number of its Close button: another one's (mrAll) here }
  CloseNumber = 8;
  Elsewhere = 10000;

function npg_task_dialog(D: Pointer): Integer; external;
function npc_pixels(C: Pointer; var W, H: Integer): Pointer; external;
procedure ax_task_set_text(D: Pointer; Which: LongInt; S: PAnsiChar); cdecl; external;
procedure ax_task_set_icons(D: Pointer); cdecl; external;
procedure ax_task_set_progress(D: Pointer); cdecl; external;
procedure ax_task_enable(D: Pointer; Number, IsOn: LongInt); cdecl; external;
procedure ax_task_enable_radio(D: Pointer; Number, IsOn: LongInt); cdecl; external;
procedure ax_task_press(D: Pointer; Number: LongInt); cdecl; external;
procedure ax_task_navigate(D: Pointer); cdecl; external;

function ax_tr(Id: PAnsiChar): PAnsiChar; cdecl; external;

{ A modal result as a button's number there, and back }
function NumberOfResult(R: TModalResult; Own: Boolean): Integer;
begin
  Result := R;
  if Own and (R = CloseNumber) then
    Result := R + Elsewhere
  else if not Own and (R = mrClose) then
    Result := CloseNumber;
end;

function ResultOfNumber(N: Integer): TModalResult;
begin
  Result := N;
  if N = CloseNumber then
    Result := mrClose
  else if N >= Elsewhere then
    Result := N - Elsewhere;
end;

{ --- the progress bar --- }

constructor TTaskDialogProgressBar.Create(AClient: TCustomTaskDialog);
begin
  inherited Create;
  FClient := AClient;
  FMax := 100;
end;

procedure TTaskDialogProgressBar.Assign(Source: TPersistent);
var
  S: TTaskDialogProgressBar;
begin
  if not (Source is TTaskDialogProgressBar) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  S := TTaskDialogProgressBar(Source);
  FMarqueeSpeed := S.FMarqueeSpeed;
  FMax := S.FMax;
  FMin := S.FMin;
  FPosition := S.FPosition;
  FState := S.FState;
  FClient.ShowProgress;
end;

procedure TTaskDialogProgressBar.SetMarqueeSpeed(Value: Cardinal);
begin
  FMarqueeSpeed := Value;
  FClient.ShowProgress;
end;

procedure TTaskDialogProgressBar.SetMax(Value: Integer);
begin
  FMax := Value;
  FClient.ShowProgress;
end;

procedure TTaskDialogProgressBar.SetMin(Value: Integer);
begin
  FMin := Value;
  FClient.ShowProgress;
end;

procedure TTaskDialogProgressBar.SetPosition(Value: Integer);
begin
  if Value = FPosition then
    Exit;
  FPosition := Value;
  FClient.ShowProgress;
end;

procedure TTaskDialogProgressBar.SetState(Value: TProgressBarState);
begin
  FState := Value;
  FClient.ShowProgress;
end;

{ --- the buttons --- }

constructor TTaskDialogBaseButtonItem.Create(Collection: TCollection);
var
  I: Integer;
  B: string;
begin
  inherited Create(Collection);
  FEnabled := True;
  { numbers from 100 on, as Delphi's: none is another's }
  FModalResult := 100;
  for I := 0 to Collection.Count - 1 do
    if (Collection.Items[I] <> Self) and
      (TTaskDialogBaseButtonItem(Collection.Items[I]).FModalResult >= FModalResult) then
      FModalResult := TTaskDialogBaseButtonItem(Collection.Items[I]).FModalResult + 1;
  B := 'Button';
  if Self is TTaskDialogRadioButtonItem then
    B := 'RadioButton';
  FCaption := B + IntToStr(Collection.Count);
end;

function TTaskDialogBaseButtonItem.Client: TCustomTaskDialog;
begin
  Result := nil;
  if (Collection is TTaskDialogButtons) and (Collection.Owner is TCustomTaskDialog) then
    Result := TCustomTaskDialog(Collection.Owner);
end;

procedure TTaskDialogBaseButtonItem.Assign(Source: TPersistent);
var
  S: TTaskDialogBaseButtonItem;
begin
  if not (Source is TTaskDialogBaseButtonItem) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  S := TTaskDialogBaseButtonItem(Source);
  Caption := S.Caption;
  Default := S.Default;
  Enabled := S.Enabled;
  ModalResult := S.ModalResult;
end;

function TTaskDialogBaseButtonItem.GetDisplayName: string;
begin
  Result := FCaption;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

function TTaskDialogBaseButtonItem.GetDefault: Boolean;
begin
  Result := TTaskDialogButtons(Collection).DefaultButton = Self;
end;

procedure TTaskDialogBaseButtonItem.SetDefault(Value: Boolean);
begin
  if Value then
    TTaskDialogButtons(Collection).DefaultButton := Self
  else if GetDefault then
    TTaskDialogButtons(Collection).DefaultButton := nil;
end;

procedure TTaskDialogBaseButtonItem.SetEnabled(Value: Boolean);
begin
  if Value = FEnabled then
    Exit;
  FEnabled := Value;
  DoSetEnabled;
end;

procedure TTaskDialogBaseButtonItem.DoSetEnabled;
begin
end;

procedure TTaskDialogBaseButtonItem.Click;
begin
  if (Client <> nil) and (Client.FTask <> nil) then
    ax_task_press(@TTaskData(Client.FTask).Task, NumberOfResult(FModalResult, True));
end;

procedure TTaskDialogButtonItem.Assign(Source: TPersistent);
begin
  inherited Assign(Source);
  if Source is TTaskDialogButtonItem then
  begin
    FCommandLinkHint := TTaskDialogButtonItem(Source).FCommandLinkHint;
    FElevationRequired := TTaskDialogButtonItem(Source).FElevationRequired;
  end;
end;

procedure TTaskDialogButtonItem.DoSetEnabled;
begin
  if (Client <> nil) and (Client.FTask <> nil) then
    ax_task_enable(@TTaskData(Client.FTask).Task, NumberOfResult(ModalResult, True), Ord(Enabled));
end;

procedure TTaskDialogRadioButtonItem.DoSetEnabled;
begin
  if (Client <> nil) and (Client.FTask <> nil) then
    ax_task_enable_radio(@TTaskData(Client.FTask).Task, ModalResult, Ord(Enabled));
end;

constructor TTaskDialogButtonsEnumerator.Create(ACollection: TTaskDialogButtons);
begin
  inherited Create;
  FIndex := -1;
  FCollection := ACollection;
end;

function TTaskDialogButtonsEnumerator.GetCurrent: TTaskDialogBaseButtonItem;
begin
  Result := FCollection[FIndex];
end;

function TTaskDialogButtonsEnumerator.MoveNext: Boolean;
begin
  Result := FIndex < FCollection.Count - 1;
  if Result then
    Inc(FIndex);
end;

function TTaskDialogButtons.Add: TTaskDialogBaseButtonItem;
begin
  Result := TTaskDialogBaseButtonItem(inherited Add);
end;

function TTaskDialogButtons.FindButton(AModalResult: TModalResult): TTaskDialogBaseButtonItem;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if Items[I].ModalResult = AModalResult then
      Exit(Items[I]);
  Result := nil;
end;

function TTaskDialogButtons.GetEnumerator: TTaskDialogButtonsEnumerator;
begin
  Result := TTaskDialogButtonsEnumerator.Create(Self);
end;

function TTaskDialogButtons.GetItem(Index: Integer): TTaskDialogBaseButtonItem;
begin
  Result := TTaskDialogBaseButtonItem(inherited GetItem(Index));
end;

procedure TTaskDialogButtons.SetItem(Index: Integer; Value: TTaskDialogBaseButtonItem);
begin
  inherited SetItem(Index, Value);
end;

{ --- the dialog --- }

constructor TCustomTaskDialog.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FButtons := TTaskDialogButtons.Create(Self, TTaskDialogButtonItem);
  FRadioButtons := TTaskDialogButtons.Create(Self, TTaskDialogRadioButtonItem);
  FCommonButtons := [tcbOk, tcbCancel];
  FDefaultButton := tcbOk;
  FFlags := [tfAllowDialogCancellation];
  FMainIcon := tdiInformation;
  FProgressBar := TTaskDialogProgressBar.Create(Self);
  FCustomMainIcon := TIcon.Create;
  FCustomFooterIcon := TIcon.Create;
end;

destructor TCustomTaskDialog.Destroy;
begin
  FButtons.Free;
  FRadioButtons.Free;
  FProgressBar.Free;
  FCustomMainIcon.Free;
  FCustomFooterIcon.Free;
  inherited Destroy;
end;

procedure TCustomTaskDialog.SetButtons(Value: TTaskDialogButtons);
begin
  FButtons.Assign(Value);
end;

procedure TCustomTaskDialog.SetRadioButtons(Value: TTaskDialogButtons);
begin
  FRadioButtons.Assign(Value);
end;

procedure TCustomTaskDialog.SetCustomMainIcon(Value: TIcon);
begin
  FCustomMainIcon.Assign(Value);
end;

procedure TCustomTaskDialog.SetCustomFooterIcon(Value: TIcon);
begin
  FCustomFooterIcon.Assign(Value);
end;

procedure TCustomTaskDialog.SetProgressBar(Value: TTaskDialogProgressBar);
begin
  FProgressBar.Assign(Value);
end;

procedure TCustomTaskDialog.SetMainIcon(Value: TTaskDialogIcon);
begin
  FMainIcon := Value;
  if FTask = nil then
    Exit;
  TTaskData(FTask).Task.Icon := Value;
  ax_task_set_icons(@TTaskData(FTask).Task);
end;

procedure TCustomTaskDialog.SetFooterIcon(Value: TTaskDialogIcon);
begin
  FFooterIcon := Value;
  if FTask = nil then
    Exit;
  TTaskData(FTask).Task.FooterIcon := Value;
  ax_task_set_icons(@TTaskData(FTask).Task);
end;

procedure TCustomTaskDialog.SetCaption(const Value: string);
begin
  FCaption := Value;
  if FTask <> nil then
    ax_task_set_text(@TTaskData(FTask).Task, TaskTextCaption, PAnsiChar(Value));
end;

procedure TCustomTaskDialog.SetTitle(const Value: string);
begin
  FTitle := Value;
  if FTask <> nil then
    ax_task_set_text(@TTaskData(FTask).Task, TaskTextTitle, PAnsiChar(Value));
end;

procedure TCustomTaskDialog.SetText(const Value: string);
begin
  FText := Value;
  if FTask <> nil then
    ax_task_set_text(@TTaskData(FTask).Task, TaskTextText, PAnsiChar(Value));
end;

procedure TCustomTaskDialog.SetFooterText(const Value: string);
begin
  FFooterText := Value;
  if FTask <> nil then
    ax_task_set_text(@TTaskData(FTask).Task, TaskTextFooter, PAnsiChar(Value));
end;

procedure TCustomTaskDialog.SetExpandedText(const Value: string);
begin
  FExpandedText := Value;
  if FTask <> nil then
    ax_task_set_text(@TTaskData(FTask).Task, TaskTextExpanded, PAnsiChar(Value));
end;

function TCustomTaskDialog.GetHandle: THandle;
begin
  Result := 0;
  if FTask <> nil then
    Result := THandle(TTaskData(FTask).Task.Handle);
end;

procedure TCustomTaskDialog.ShowProgress;
begin
  if FTask = nil then
    Exit;
  with TTaskData(FTask).Task do
  begin
    Least := FProgressBar.Min;
    Greatest := FProgressBar.Max;
    Position := FProgressBar.Position;
    State := Ord(FProgressBar.State);
    Marquee := FProgressBar.MarqueeSpeed;
  end;
  ax_task_set_progress(@TTaskData(FTask).Task);
end;

{ --- while it shows --- }

function OnTask(D: PTask; What: LongInt; N: PtrInt; Link: PAnsiChar): LongInt; cdecl;
begin
  Result := Ord(TCustomTaskDialog(D^.Data).CallEvent(What, N, Link));
end;

{ An exception can't go through Windows' dialog: it ends the dialog, and Execute raises it }
function TCustomTaskDialog.CallEvent(What: Integer; N: PtrInt; Link: PAnsiChar): Boolean;
begin
  Result := False;
  if FFailure <> nil then
    Exit;
  try
    Result := Happened(What, N, StrPas(Link));
  except
    FFailure := TObject(AcquireExceptionObject);
    { a button ends it by itself }
    if (What <> 2) and (What <> 5) then
      ax_task_press(@TTaskData(FTask).Task, mrCancel);
  end;
end;

function TCustomTaskDialog.Happened(What: Integer; N: PtrInt; const Link: string): Boolean;
var
  CanClose, Reset: Boolean;
begin
  Result := False;
  case What of
    0: DoOnDialogCreated;
    1: DoOnNavigated;
    2:
      begin
        FModalResult := ResultOfNumber(N);
        FButton := TTaskDialogButtonItem(FButtons.FindButton(FModalResult));
        CanClose := True;
        DoOnButtonClicked(FModalResult, CanClose);
        Result := not CanClose;
      end;
    3: DoOnHyperlinkClicked(Link);
    4:
      begin
        Reset := False;
        DoOnTimer(N, Reset);
        Result := Reset;
      end;
    5: DoOnDialogDestroyed;
    6: DoOnRadioButtonClicked(N);
    7: DoOnDialogConstructed;
    8: DoOnVerificationClicked(N <> 0);
    10: DoOnExpandButtonClicked(N <> 0);
  end;
end;

procedure TCustomTaskDialog.DoOnButtonClicked(AModalResult: TModalResult; var CanClose: Boolean);
begin
  if Assigned(FOnButtonClicked) then
    FOnButtonClicked(Self, AModalResult, CanClose);
end;

procedure TCustomTaskDialog.DoOnDialogConstructed;
begin
  if Assigned(FOnDialogConstructed) then
    FOnDialogConstructed(Self);
end;

procedure TCustomTaskDialog.DoOnDialogCreated;
begin
  if Assigned(FOnDialogCreated) then
    FOnDialogCreated(Self);
end;

procedure TCustomTaskDialog.DoOnDialogDestroyed;
begin
  if Assigned(FOnDialogDestroyed) then
    FOnDialogDestroyed(Self);
end;

procedure TCustomTaskDialog.DoOnExpandButtonClicked(Expanded: Boolean);
begin
  FExpanded := Expanded;
  if Assigned(FOnExpanded) then
    FOnExpanded(Self);
end;

procedure TCustomTaskDialog.DoOnHyperlinkClicked(const AURL: string);
begin
  FURL := AURL;
  if Assigned(FOnHyperlinkClicked) then
    FOnHyperlinkClicked(Self);
end;

procedure TCustomTaskDialog.DoOnNavigated;
begin
  if Assigned(FOnNavigated) then
    FOnNavigated(Self);
end;

procedure TCustomTaskDialog.DoOnRadioButtonClicked(ButtonID: Integer);
begin
  FRadioButton := TTaskDialogRadioButtonItem(FRadioButtons.FindButton(ButtonID));
  if Assigned(FOnRadioButtonClicked) then
    FOnRadioButtonClicked(Self);
end;

procedure TCustomTaskDialog.DoOnTimer(TickCount: Cardinal; var Reset: Boolean);
begin
  if Assigned(FOnTimer) then
    FOnTimer(Self, TickCount, Reset);
end;

procedure TCustomTaskDialog.DoOnVerificationClicked(Checked: Boolean);
begin
  if Checked then
    Include(FFlags, tfVerificationFlagChecked)
  else
    Exclude(FFlags, tfVerificationFlagChecked);
  if Assigned(FOnVerificationClicked) then
    FOnVerificationClicked(Self);
end;

{ --- showing it --- }

{ The C structure from the properties }
procedure TCustomTaskDialog.Fill;
var
  D: TTaskData;
  F: TTaskDialogFlag;
  C: TTaskDialogCommonButton;
  I, W, H, Word: Integer;

  function Text(Index: Integer; const S: string): PAnsiChar;
  begin
    D.Texts[Index] := S;
    Result := PAnsiChar(D.Texts[Index]);
  end;

  function Keep(const S: string): PAnsiChar;
  begin
    D.Words[Word] := S;
    Result := PAnsiChar(D.Words[Word]);
    Inc(Word);
  end;

begin
  D := TTaskData(FTask);
  D.Words := nil;
  SetLength(D.Words, (FButtons.Count + FRadioButtons.Count) * 2);
  Word := 0;
  SetLength(D.Buttons, FButtons.Count);
  for I := 0 to FButtons.Count - 1 do
    with TTaskDialogButtonItem(FButtons[I]) do
    begin
      D.Buttons[I].Caption := Keep(Caption);
      D.Buttons[I].Hint := Keep(CommandLinkHint);
      D.Buttons[I].Number := NumberOfResult(ModalResult, True);
      D.Buttons[I].Enabled := Ord(Enabled);
      D.Buttons[I].IsDefault := Ord(Default);
      D.Buttons[I].Shield := Ord(ElevationRequired);
    end;
  SetLength(D.Radios, FRadioButtons.Count);
  for I := 0 to FRadioButtons.Count - 1 do
    with FRadioButtons[I] do
    begin
      D.Radios[I].Caption := Keep(Caption);
      D.Radios[I].Hint := Keep('');
      D.Radios[I].Number := ModalResult;
      D.Radios[I].Enabled := Ord(Enabled);
      D.Radios[I].IsDefault := Ord(Default);
      D.Radios[I].Shield := 0;
    end;
  D.Task.Caption := Text(0, FCaption);
  D.Task.Title := Text(1, FTitle);
  D.Task.Text := Text(2, FText);
  D.Task.Footer := Text(3, FFooterText);
  D.Task.Expanded := Text(4, FExpandedText);
  D.Task.Expand := Text(5, FExpandButtonCaption);
  D.Task.Verification := Text(6, FVerificationText);
  D.Task.Flags := 0;
  for F := Low(TTaskDialogFlag) to High(TTaskDialogFlag) do
    if F in FFlags then
      D.Task.Flags := D.Task.Flags or (1 shl Ord(F));
  D.Task.Common := 0;
  for C := Low(TTaskDialogCommonButton) to High(TTaskDialogCommonButton) do
    if C in FCommonButtons then
      D.Task.Common := D.Task.Common or (1 shl Ord(C));
  D.Task.Chosen := 0;
  if FDefaultButton in FCommonButtons then
    D.Task.Chosen := NumberOfResult(CommonResults[FDefaultButton], False);
  D.Task.Icon := FMainIcon;
  D.Task.FooterIcon := FFooterIcon;
  D.Task.Buttons := nil;
  if FButtons.Count > 0 then
    D.Task.Buttons := @D.Buttons[0];
  D.Task.ButtonCount := FButtons.Count;
  D.Task.Radios := nil;
  if FRadioButtons.Count > 0 then
    D.Task.Radios := @D.Radios[0];
  D.Task.RadioCount := FRadioButtons.Count;
  D.Task.Least := FProgressBar.Min;
  D.Task.Greatest := FProgressBar.Max;
  D.Task.Position := FProgressBar.Position;
  D.Task.State := Ord(FProgressBar.State);
  D.Task.Marquee := FProgressBar.MarqueeSpeed;
  D.Task.Picture := nil;
  D.Task.FooterPicture := nil;
  if (tfUseHiconMain in FFlags) and not FCustomMainIcon.Empty then
  begin
    D.Task.Picture := npc_pixels(FCustomMainIcon.Canvas.Handle, W, H);
    D.Task.PictureW := W;
    D.Task.PictureH := H;
  end;
  if (tfUseHiconFooter in FFlags) and not FCustomFooterIcon.Empty then
  begin
    D.Task.FooterPicture := npc_pixels(FCustomFooterIcon.Canvas.Handle, W, H);
    D.Task.FooterW := W;
    D.Task.FooterH := H;
  end;
  D.Task.Event := @OnTask;
  D.Task.Data := Self;
end;

procedure TCustomTaskDialog.Navigate;
begin
  if FTask = nil then
    Exit;
  Fill;
  ax_task_navigate(@TTaskData(FTask).Task);
end;

function TCustomTaskDialog.DoExecute(ParentWnd: THandle): Boolean;
var
  D: TTaskData;
  E: TObject;
begin
  Result := False;
  { it is showing already }
  if FTask <> nil then
    Exit;
  D := TTaskData.Create;
  FTask := D;
  FFailure := nil;
  FButton := nil;
  FRadioButton := nil;
  FURL := '';
  FModalResult := mrNone;
  FExpanded := tfExpandedByDefault in FFlags;
  try
    Fill;
    Result := npg_task_dialog(@D.Task) <> 0;
    if Result then
    begin
      FModalResult := ResultOfNumber(D.Task.Number);
      FButton := TTaskDialogButtonItem(FButtons.FindButton(FModalResult));
      FRadioButton := TTaskDialogRadioButtonItem(FRadioButtons.FindButton(D.Task.Radio));
      if D.Task.Verified <> 0 then
        Include(FFlags, tfVerificationFlagChecked)
      else
        Exclude(FFlags, tfVerificationFlagChecked);
    end;
  finally
    FTask := nil;
    D.Free;
  end;
  if FFailure <> nil then
  begin
    E := FFailure;
    FFailure := nil;
    raise E;
  end;
end;

function TCustomTaskDialog.Execute: Boolean;
begin
  Result := DoExecute(0);
end;

function TCustomTaskDialog.Execute(ParentWnd: THandle): Boolean;
begin
  Result := DoExecute(ParentWnd);
end;

{ --- a message --- }

function TaskMessageDlg(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint; DefaultButton: TMsgDlgBtn): Integer;
const
  Icons: array[TMsgDlgType] of Integer = (tdiWarning, tdiError, tdiInformation, tdiInformation, tdiNone);
  { those that aren't a task dialog's own, with AESXCL's words }
  Words: array[TMsgDlgBtn] of string = ('', '', '', '', 'AX_ABORT', '', 'AX_IGNORE', 'AX_ALL', 'AX_NO_TO_ALL',
    'AX_YES_TO_ALL', 'AX_HELP', '');
  Results: array[TMsgDlgBtn] of Integer = (mrYes, mrNo, mrOk, mrCancel, mrAbort, mrRetry, mrIgnore, mrAll,
    mrNoToAll, mrYesToAll, mrHelp, mrClose);
var
  D: TTaskDialog;
  B: TMsgDlgBtn;
  Item: TTaskDialogBaseButtonItem;
begin
  D := TTaskDialog.Create(nil);
  try
    D.Title := Title;
    D.Text := Msg;
    D.MainIcon := Icons[DlgType];
    D.HelpContext := HelpCtx;
    D.CommonButtons := [];
    for B := Low(TMsgDlgBtn) to High(TMsgDlgBtn) do
      if B in Buttons then
        case B of
          mbYes: D.CommonButtons := D.CommonButtons + [tcbYes];
          mbNo: D.CommonButtons := D.CommonButtons + [tcbNo];
          mbOK: D.CommonButtons := D.CommonButtons + [tcbOk];
          mbCancel: D.CommonButtons := D.CommonButtons + [tcbCancel];
          mbRetry: D.CommonButtons := D.CommonButtons + [tcbRetry];
          mbClose: D.CommonButtons := D.CommonButtons + [tcbClose];
        else
          Item := D.Buttons.Add;
          Item.Caption := npg_cstr(ax_tr(PAnsiChar(Words[B])));
          Item.ModalResult := Results[B];
          Item.Default := B = DefaultButton;
        end;
    case DefaultButton of
      mbYes: D.DefaultButton := tcbYes;
      mbNo: D.DefaultButton := tcbNo;
      mbCancel: D.DefaultButton := tcbCancel;
      mbRetry: D.DefaultButton := tcbRetry;
      mbClose: D.DefaultButton := tcbClose;
    end;
    D.Execute;
    Result := D.ModalResult;
  finally
    D.Free;
  end;
end;

function TaskMessageDlg(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint): Integer;
var
  B, First: TMsgDlgBtn;
begin
  { Delphi's choice: OK, else Yes, else Retry, else the first }
  First := mbOK;
  if not (mbOK in Buttons) then
    if mbYes in Buttons then
      First := mbYes
    else if mbRetry in Buttons then
      First := mbRetry
    else
      for B := High(TMsgDlgBtn) downto Low(TMsgDlgBtn) do
        if B in Buttons then
          First := B;
  Result := TaskMessageDlg(Title, Msg, DlgType, Buttons, HelpCtx, First);
end;

function TaskMessageDlgPos(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint; X, Y: Integer): Integer;
begin
  Result := TaskMessageDlg(Title, Msg, DlgType, Buttons, HelpCtx);
end;
