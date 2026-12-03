{ ncdialogs_imp.inc - the code of ncdialogs.inc's classes; made by ncompgen, do not edit }

{ TCustomOpenDialog }

class function TCustomOpenDialog.NCWord: string;
begin
  Result := 'opendialog';
end;

function TCustomOpenDialog.GetTitle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Title', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomOpenDialog.SetTitle(const Value: string);
begin
  NCSet(Self, 'Title', NCArgS(Value));
end;

function TCustomOpenDialog.GetFilter: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Filter', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomOpenDialog.SetFilter(const Value: string);
begin
  NCSet(Self, 'Filter', NCArgS(Value));
end;

function TCustomOpenDialog.GetFilterIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FilterIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomOpenDialog.SetFilterIndex(Value: Integer);
begin
  NCSet(Self, 'FilterIndex', NCArgI(Value));
end;

function TCustomOpenDialog.GetInitialDir: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'InitialDir', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomOpenDialog.SetInitialDir(const Value: string);
begin
  NCSet(Self, 'InitialDir', NCArgS(Value));
end;

function TCustomOpenDialog.GetDefaultExt: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultExt', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomOpenDialog.SetDefaultExt(const Value: string);
begin
  NCSet(Self, 'DefaultExt', NCArgS(Value));
end;

function TCustomOpenDialog.GetFileName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileName', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomOpenDialog.SetFileName(const Value: string);
begin
  NCSet(Self, 'FileName', NCArgS(Value));
end;

function TCustomOpenDialog.GetFileTitle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileTitle', @A[0], 0);
  Result := NCValStr(V);
end;

function TCustomOpenDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

{ TCustomSaveDialog }

class function TCustomSaveDialog.NCWord: string;
begin
  Result := 'savedialog';
end;

function TCustomSaveDialog.GetTitle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Title', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSaveDialog.SetTitle(const Value: string);
begin
  NCSet(Self, 'Title', NCArgS(Value));
end;

function TCustomSaveDialog.GetFilter: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Filter', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSaveDialog.SetFilter(const Value: string);
begin
  NCSet(Self, 'Filter', NCArgS(Value));
end;

function TCustomSaveDialog.GetFilterIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FilterIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomSaveDialog.SetFilterIndex(Value: Integer);
begin
  NCSet(Self, 'FilterIndex', NCArgI(Value));
end;

function TCustomSaveDialog.GetInitialDir: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'InitialDir', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSaveDialog.SetInitialDir(const Value: string);
begin
  NCSet(Self, 'InitialDir', NCArgS(Value));
end;

function TCustomSaveDialog.GetDefaultExt: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultExt', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSaveDialog.SetDefaultExt(const Value: string);
begin
  NCSet(Self, 'DefaultExt', NCArgS(Value));
end;

function TCustomSaveDialog.GetFileName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileName', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSaveDialog.SetFileName(const Value: string);
begin
  NCSet(Self, 'FileName', NCArgS(Value));
end;

function TCustomSaveDialog.GetFileTitle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileTitle', @A[0], 0);
  Result := NCValStr(V);
end;

function TCustomSaveDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

{ TCustomSelectDirectoryDialog }

class function TCustomSelectDirectoryDialog.NCWord: string;
begin
  Result := 'folderdialog';
end;

function TCustomSelectDirectoryDialog.GetTitle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Title', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSelectDirectoryDialog.SetTitle(const Value: string);
begin
  NCSet(Self, 'Title', NCArgS(Value));
end;

function TCustomSelectDirectoryDialog.GetInitialDir: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'InitialDir', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSelectDirectoryDialog.SetInitialDir(const Value: string);
begin
  NCSet(Self, 'InitialDir', NCArgS(Value));
end;

function TCustomSelectDirectoryDialog.GetFileName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileName', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomSelectDirectoryDialog.SetFileName(const Value: string);
begin
  NCSet(Self, 'FileName', NCArgS(Value));
end;

function TCustomSelectDirectoryDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

{ TCustomColorDialog }

class function TCustomColorDialog.NCWord: string;
begin
  Result := 'colordialog';
end;

function TCustomColorDialog.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomColorDialog.SetColor(Value: TColor);
begin
  NCSet(Self, 'Color', NCArgI(Value));
end;

function TCustomColorDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

{ TCustomFontDialogFont }

function TCustomFontDialogFont.GetName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Name', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomFontDialogFont.SetName(const Value: string);
begin
  NCSet(FOwner, FPrefix + '.Name', NCArgS(Value));
end;

function TCustomFontDialogFont.GetSize: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Size', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomFontDialogFont.SetSize(Value: Integer);
begin
  NCSet(FOwner, FPrefix + '.Size', NCArgR(Value));
end;

function TCustomFontDialogFont.GetBold: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Bold', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFontDialogFont.SetBold(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.Bold', NCArgB(Value));
end;

function TCustomFontDialogFont.GetItalic: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Italic', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFontDialogFont.SetItalic(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.Italic', NCArgB(Value));
end;

function TCustomFontDialogFont.GetUnderline: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Underline', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFontDialogFont.SetUnderline(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.Underline', NCArgB(Value));
end;

function TCustomFontDialogFont.GetStrikeOut: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.StrikeOut', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFontDialogFont.SetStrikeOut(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.StrikeOut', NCArgB(Value));
end;

function TCustomFontDialogFont.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomFontDialogFont.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

{ TCustomFontDialog }

class function TCustomFontDialog.NCWord: string;
begin
  Result := 'fontdialog';
end;

destructor TCustomFontDialog.Destroy;
begin
  FNCFont.Free;
  inherited Destroy;
end;

function TCustomFontDialog.GetFont: TCustomFontDialogFont;
begin
  if FNCFont = nil then
    FNCFont := TCustomFontDialogFont.Create(Self, 'Font');
  Result := FNCFont;
end;

function TCustomFontDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

{ TCustomFindDialog }

class function TCustomFindDialog.NCWord: string;
begin
  Result := 'finddialog';
end;

function TCustomFindDialog.GetFindText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FindText', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomFindDialog.SetFindText(const Value: string);
begin
  NCSet(Self, 'FindText', NCArgS(Value));
end;

function TCustomFindDialog.GetMatchCase: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'MatchCase', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFindDialog.SetMatchCase(Value: Boolean);
begin
  NCSet(Self, 'MatchCase', NCArgB(Value));
end;

function TCustomFindDialog.GetWholeWord: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'WholeWord', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFindDialog.SetWholeWord(Value: Boolean);
begin
  NCSet(Self, 'WholeWord', NCArgB(Value));
end;

function TCustomFindDialog.GetUp: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Up', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFindDialog.SetUp(Value: Boolean);
begin
  NCSet(Self, 'Up', NCArgB(Value));
end;

function TCustomFindDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomFindDialog.CloseDialog;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'CloseDialog', @A[0], 0);
end;

{ TCustomReplaceDialog }

class function TCustomReplaceDialog.NCWord: string;
begin
  Result := 'replacedialog';
end;

function TCustomReplaceDialog.GetFindText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FindText', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomReplaceDialog.SetFindText(const Value: string);
begin
  NCSet(Self, 'FindText', NCArgS(Value));
end;

function TCustomReplaceDialog.GetMatchCase: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'MatchCase', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomReplaceDialog.SetMatchCase(Value: Boolean);
begin
  NCSet(Self, 'MatchCase', NCArgB(Value));
end;

function TCustomReplaceDialog.GetWholeWord: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'WholeWord', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomReplaceDialog.SetWholeWord(Value: Boolean);
begin
  NCSet(Self, 'WholeWord', NCArgB(Value));
end;

function TCustomReplaceDialog.GetUp: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Up', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomReplaceDialog.SetUp(Value: Boolean);
begin
  NCSet(Self, 'Up', NCArgB(Value));
end;

function TCustomReplaceDialog.Execute: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Execute', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomReplaceDialog.CloseDialog;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'CloseDialog', @A[0], 0);
end;

function TCustomReplaceDialog.GetReplaceText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ReplaceText', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomReplaceDialog.SetReplaceText(const Value: string);
begin
  NCSet(Self, 'ReplaceText', NCArgS(Value));
end;

function TCustomReplaceDialog.GetReplaceAll: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ReplaceAll', @A[0], 0);
  Result := V.I <> 0;
end;

