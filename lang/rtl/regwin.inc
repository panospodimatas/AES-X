{ Registry's store on Windows: its registry (registry.pas) }

const
  ERROR_MORE_DATA = 234;
  REG_KINDS: array[TRegDataType] of LongWord = (0, 1, 2, 3, 4, 7, 11);

function RegOpenKeyExW(Key: HKEY; SubKey: PWideChar; Options, Sam: LongWord; out Res: HKEY): LongInt; stdcall;
  external 'advapi32' name 'RegOpenKeyExW';
function RegCreateKeyExW(Key: HKEY; SubKey: PWideChar; Reserved: LongWord; AClass: PWideChar; Options, Sam: LongWord;
  Security: Pointer; out Res: HKEY; Disposition: Pointer): LongInt; stdcall; external 'advapi32' name 'RegCreateKeyExW';
function RegCloseKey(Key: HKEY): LongInt; stdcall; external 'advapi32' name 'RegCloseKey';
function RegFlushKey(Key: HKEY): LongInt; stdcall; external 'advapi32' name 'RegFlushKey';
function RegDeleteKeyExW(Key: HKEY; SubKey: PWideChar; Sam, Reserved: LongWord): LongInt; stdcall;
  external 'advapi32' name 'RegDeleteKeyExW';
function RegDeleteValueW(Key: HKEY; Name: PWideChar): LongInt; stdcall; external 'advapi32' name 'RegDeleteValueW';
function RegQueryValueExW(Key: HKEY; Name: PWideChar; Reserved: Pointer; Kind: Pointer; Data: Pointer;
  Size: Pointer): LongInt; stdcall; external 'advapi32' name 'RegQueryValueExW';
function RegSetValueExW(Key: HKEY; Name: PWideChar; Reserved, Kind: LongWord; Data: Pointer; Size: LongWord): LongInt; stdcall;
  external 'advapi32' name 'RegSetValueExW';
function RegEnumKeyExW(Key: HKEY; Index: LongWord; Name: PWideChar; var Size: LongWord; Reserved: Pointer; AClass: Pointer;
  ClassSize: Pointer; Time: Pointer): LongInt; stdcall; external 'advapi32' name 'RegEnumKeyExW';
function RegEnumValueW(Key: HKEY; Index: LongWord; Name: PWideChar; var Size: LongWord; Reserved: Pointer; Kind: Pointer;
  Data: Pointer; DataSize: Pointer): LongInt; stdcall; external 'advapi32' name 'RegEnumValueW';

function StoreOpen(Root: HKEY; const Path: string; CanCreate: Boolean; Access: LongWord): HKEY;
begin
  if RegOpenKeyExW(Root, PWideChar(Path), 0, Access, Result) = 0 then
    Exit;
  if not CanCreate or (RegCreateKeyExW(Root, PWideChar(Path), 0, nil, 0, Access, nil, Result, nil) <> 0) then
    Result := 0;
end;

procedure StoreClose(Key: HKEY; Now: Boolean);
begin
  if Now then
    RegFlushKey(Key);
  RegCloseKey(Key);
end;

function StoreKeyName(Key: HKEY; Index: Integer; out Name: string): Boolean;
var
  W: array[0..511] of WideChar;
  N: LongWord;
begin
  N := 512;
  Result := RegEnumKeyExW(Key, Index, @W[0], N, nil, nil, nil, nil) = 0;
  if Result then
    Name := WideCharLenToString(@W[0], N);
end;

function StoreValueName(Key: HKEY; Index: Integer; out Name: string): Boolean;
var
  W: array of WideChar;
  N: LongWord;
begin
  SetLength(W, 16384);
  N := 16384;
  Result := RegEnumValueW(Key, Index, @W[0], N, nil, nil, nil, nil) = 0;
  if Result then
    Name := WideCharLenToString(@W[0], N);
end;

function StoreDelete(Root: HKEY; const Path: string; Access: LongWord): Boolean;
var
  H: HKEY;
  S: string;
begin
  H := StoreOpen(Root, Path, False, Access);
  if H = 0 then
    Exit(False);
  while StoreKeyName(H, 0, S) do
    if not StoreDelete(H, S, Access) then
      Break;
  RegCloseKey(H);
  Result := RegDeleteKeyExW(Root, PWideChar(Path), Access and (KEY_WOW64_32KEY or KEY_WOW64_64KEY), 0) = 0;
end;

function StoreRemove(Key: HKEY; const Name: string): Boolean;
begin
  Result := RegDeleteValueW(Key, PWideChar(Name)) = 0;
end;

function StoreGet(Key: HKEY; const Name: string; out Kind: TRegDataType; out Data: TBytes): Boolean;
var
  K, N: LongWord;
  I: Integer;
  S: string;
  R: LongInt;
  P: PWideChar;
begin
  Kind := rdUnknown;
  Data := nil;
  N := 0;
  Result := RegQueryValueExW(Key, PWideChar(Name), nil, @K, nil, @N) = 0;
  if not Result then
    Exit;
  repeat
    { (two zeros after it: a text another program wrote may have none) }
    SetLength(Data, N + 2);
    FillChar(Data[0], N + 2, 0);
    R := RegQueryValueExW(Key, PWideChar(Name), nil, @K, @Data[0], @N);
  until R <> ERROR_MORE_DATA;
  if R <> 0 then
    Exit(False);
  case K of
    1: Kind := rdString;
    2: Kind := rdExpandString;
    3: Kind := rdBinary;
    4: Kind := rdInteger;
    7: Kind := rdMultiString;
    11: Kind := rdInt64;
  end;
  if Kind in [rdString, rdExpandString, rdMultiString] then
  begin
    P := PWideChar(@Data[0]);
    S := '';
    I := 0;
    { a text to its zero; a list's each, to the empty one after the last }
    while (I < Integer(N div 2)) and (P[I] <> WideChar(0)) do
    begin
      S := S + WideCharToString(@P[I]);
      if Kind <> rdMultiString then
        Break;
      S := S + #0;
      while P[I] <> WideChar(0) do
        Inc(I);
      Inc(I);
    end;
    SetLength(Data, Length(S));
    if S <> '' then
      Move(S[1], Data[0], Length(S));
  end
  else
    SetLength(Data, N);
end;

function StorePut(Key: HKEY; const Name: string; Kind: TRegDataType; const Data: TBytes): Boolean;
var
  S: string;
  P: Pointer;
  Q: PWideChar;
  W: array of WideChar;
  N: LongWord;
  I, K: Integer;
begin
  N := Length(Data);
  P := nil;
  if N > 0 then
    P := @Data[0];
  if Kind in [rdString, rdExpandString, rdMultiString] then
  begin
    SetLength(S, N);
    if N > 0 then
      Move(Data[0], S[1], N);
    SetLength(W, Length(S) + 2);
    N := 0;
    { (a list's each with its zero) }
    while S <> '' do
    begin
      K := Pos(#0, S);
      if K = 0 then
        K := Length(S) + 1;
      Q := PWideChar(Copy(S, 1, K - 1));
      I := 0;
      while Q[I] <> WideChar(0) do
      begin
        W[N] := Q[I];
        Inc(N);
        Inc(I);
      end;
      if K <= Length(S) then
      begin
        W[N] := WideChar(0);
        Inc(N);
      end;
      Delete(S, 1, K);
    end;
    W[N] := WideChar(0);
    N := (N + 1) * 2;
    P := @W[0];
  end;
  Result := RegSetValueExW(Key, PWideChar(Name), 0, REG_KINDS[Kind], P, N) = 0;
end;
