{ ncfilectrl_imp.inc - the code of ncfilectrl.inc's classes; made by ncompgen, do not edit }

{ TCustomDriveComboBox }

class function TCustomDriveComboBox.NCWord: string;
begin
  Result := 'drivelist';
end;

function TCustomDriveComboBox.GetDrive: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Drive', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDriveComboBox.SetDrive(const Value: string);
begin
  NCSet(Self, 'Drive', NCArgS(Value));
end;

function TCustomDriveComboBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDriveComboBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

procedure TCustomDriveComboBox.Refresh;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Refresh', @A[0], 0);
end;

{ TCustomDirectoryListBox }

class function TCustomDirectoryListBox.NCWord: string;
begin
  Result := 'dirlist';
end;

function TCustomDirectoryListBox.GetDirectory: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Directory', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDirectoryListBox.SetDirectory(const Value: string);
begin
  NCSet(Self, 'Directory', NCArgS(Value));
end;

function TCustomDirectoryListBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDirectoryListBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

procedure TCustomDirectoryListBox.Refresh;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Refresh', @A[0], 0);
end;

{ TCustomFileListBox }

class function TCustomFileListBox.NCWord: string;
begin
  Result := 'filelist';
end;

function TCustomFileListBox.GetMask: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Mask', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomFileListBox.SetMask(const Value: string);
begin
  NCSet(Self, 'Mask', NCArgS(Value));
end;

function TCustomFileListBox.GetDirectory: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Directory', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomFileListBox.SetDirectory(const Value: string);
begin
  NCSet(Self, 'Directory', NCArgS(Value));
end;

function TCustomFileListBox.GetFileName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FileName', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomFileListBox.SetFileName(const Value: string);
begin
  NCSet(Self, 'FileName', NCArgS(Value));
end;

function TCustomFileListBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomFileListBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

procedure TCustomFileListBox.Refresh;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Refresh', @A[0], 0);
end;

