{ Registry's store elsewhere than on Windows: a tree of keys in memory, a text file's (registry.pas) }

type
  TRegValue = class
    Name: string;
    Kind: TRegDataType;
    Data: TBytes;
  end;

  { a key; its handle is its address.  A deleted one stays, out of the tree, while the program runs: it may be open }
  TRegNode = class
    Name: string;
    Parent: TRegNode;
    Keys, Values: TList;
    Gone: Boolean;
    constructor Create(AParent: TRegNode; const AName: string);
    destructor Destroy; override;
    function Find(const AName: string): TRegNode;
    function Value(const AName: string): TRegValue;
  end;

var
  Roots: array[0..5] of TRegNode;
  Removed: TList;
  Loaded, Changed: Boolean;

const
  ROOTNAMES: array[0..5] of string = ('HKEY_CLASSES_ROOT', 'HKEY_CURRENT_USER', 'HKEY_LOCAL_MACHINE', 'HKEY_USERS', '',
    'HKEY_CURRENT_CONFIG');

constructor TRegNode.Create(AParent: TRegNode; const AName: string);
begin
  inherited Create;
  Parent := AParent;
  Name := AName;
  Keys := TList.Create;
  Values := TList.Create;
  if AParent <> nil then
    AParent.Keys.Add(Self);
end;

destructor TRegNode.Destroy;
var
  I: Integer;
begin
  for I := 0 to Keys.Count - 1 do
    TRegNode(Keys[I]).Free;
  for I := 0 to Values.Count - 1 do
    TRegValue(Values[I]).Free;
  Keys.Free;
  Values.Free;
  inherited Destroy;
end;

function TRegNode.Find(const AName: string): TRegNode;
var
  I: Integer;
begin
  for I := 0 to Keys.Count - 1 do
  begin
    Result := TRegNode(Keys[I]);
    if SameText(Result.Name, AName) then
      Exit;
  end;
  Result := nil;
end;

function TRegNode.Value(const AName: string): TRegValue;
var
  I: Integer;
begin
  for I := 0 to Values.Count - 1 do
  begin
    Result := TRegValue(Values[I]);
    if SameText(Result.Name, AName) then
      Exit;
  end;
  Result := nil;
end;

{ ---- the file }

function StoreFile(Make: Boolean): string;
var
  Name: string;
  {$IFDEF ATARI}
  I: Integer;
  S: string;
  {$ENDIF}
begin
  Name := ChangeFileExt(ExtractFileName(ParamStr(0)), '');
  if Name = '' then
    Name := 'program';
  {$IFDEF ATARI}
  { eight letters of it, beside the program }
  S := '';
  for I := 1 to Length(Name) do
    if (Length(S) < 8) and (UpCase(Name[I]) in ['A'..'Z', '0'..'9', '_']) then
      S := S + UpCase(Name[I]);
  Result := ExtractFilePath(ParamStr(0)) + S + '.REG';
  {$ELSE}
  Result := GetEnvironmentVariable('XDG_CONFIG_HOME');
  if Result = '' then
    Result := GetEnvironmentVariable('HOME') + '/.config';
  Result := Result + '/gxpascal';
  if Make then
    ForceDirectories(Result);
  Result := Result + '/' + Name + '.reg';
  {$ENDIF}
end;

{ Path's key from Node, '' itself; nil: none, and it is not to be made }
function Walk(Node: TRegNode; const Path: string; Make: Boolean): TRegNode;
var
  P: Integer;
  Part, Rest: string;
begin
  Result := Node;
  Rest := Path;
  while (Rest <> '') and (Result <> nil) do
  begin
    P := Pos('\', Rest);
    if P = 0 then
      P := Length(Rest) + 1;
    Part := Copy(Rest, 1, P - 1);
    Delete(Rest, 1, P);
    if Part = '' then
      Continue;
    Node := Result.Find(Part);
    if (Node = nil) and Make then
    begin
      Node := TRegNode.Create(Result, Part);
      Changed := True;
    end;
    Result := Node;
  end;
end;

function Quoted(const S: string): string;
var
  I: Integer;
begin
  Result := '"';
  for I := 1 to Length(S) do
    case S[I] of
      '"', '\': Result := Result + '\' + S[I];
      #10: Result := Result + '\n';
      #13: Result := Result + '\r';
      #0: Result := Result + '\0';
    else
      Result := Result + S[I];
    end;
  Result := Result + '"';
end;

{ the text in quotes at At, which goes past it }
function Unquoted(const L: string; var At: Integer): string;
begin
  Result := '';
  Inc(At);
  while (At <= Length(L)) and (L[At] <> '"') do
  begin
    if (L[At] = '\') and (At < Length(L)) then
    begin
      Inc(At);
      case L[At] of
        'n': Result := Result + #10;
        'r': Result := Result + #13;
        '0': Result := Result + #0;
      else
        Result := Result + L[At];
      end;
    end
    else
      Result := Result + L[At];
    Inc(At);
  end;
  Inc(At);
end;

function HexOf(const S: string): TBytes;
var
  I, N: Integer;
begin
  N := 0;
  SetLength(Result, (Length(S) + 1) div 3);
  I := 1;
  while (I < Length(S)) and (N < Length(Result)) do
  begin
    Result[N] := Byte(StrToIntDef('$' + Copy(S, I, 2), 0));
    Inc(N);
    Inc(I, 3);
  end;
end;

procedure StoreLoad;
var
  L: TStringList;
  I, P, At: Integer;
  S, Name: string;
  Node: TRegNode;
  V: TRegValue;
  C: LongWord;
  Q: Int64;
begin
  if Loaded then
    Exit;
  Loaded := True;
  Removed := TList.Create;
  for I := 0 to 5 do
    Roots[I] := TRegNode.Create(nil, ROOTNAMES[I]);
  if not FileExists(StoreFile(False)) then
    Exit;
  L := TStringList.Create;
  try
    L.LoadFromFile(StoreFile(False));
    Node := nil;
    for I := 0 to L.Count - 1 do
    begin
      S := Trim(L[I]);
      if S = '' then
        Continue;
      if S[1] = '[' then
      begin
        S := Copy(S, 2, Length(S) - 2);
        P := Pos('\', S);
        if P = 0 then
          P := Length(S) + 1;
        Node := nil;
        for At := 0 to 5 do
          if (ROOTNAMES[At] <> '') and SameText(Copy(S, 1, P - 1), ROOTNAMES[At]) then
            Node := Walk(Roots[At], Copy(S, P + 1, MaxInt), True);
        Continue;
      end;
      if (Node = nil) or not (S[1] in ['"', '@']) then
        Continue;
      At := 1;
      if S[1] = '@' then
      begin
        Name := '';
        At := 2;
      end
      else
        Name := Unquoted(S, At);
      if Copy(S, At, 1) <> '=' then
        Continue;
      Delete(S, 1, At);
      V := Node.Value(Name);
      if V = nil then
      begin
        V := TRegValue.Create;
        V.Name := Name;
        Node.Values.Add(V);
      end;
      P := Pos(':', S);
      if Copy(S, 1, 1) = '"' then
      begin
        V.Kind := rdString;
        At := 1;
        V.Data := BytesOf(Unquoted(S, At));
      end
      else
      begin
        Name := Copy(S, 1, P - 1);
        Delete(S, 1, P);
        At := 1;
        V.Kind := rdBinary;
        if Name = 'expand' then
          V.Kind := rdExpandString
        else if Name = 'multi' then
          V.Kind := rdMultiString
        else if Name = 'dword' then
          V.Kind := rdInteger
        else if Name = 'qword' then
          V.Kind := rdInt64
        else if Name = 'unknown' then
          V.Kind := rdUnknown;
        case V.Kind of
          rdExpandString, rdMultiString: V.Data := BytesOf(Unquoted(S, At));
          rdInteger:
            begin
              C := LongWord(StrToInt64Def('$' + S, 0));
              SetLength(V.Data, 4);
              Move(C, V.Data[0], 4);
            end;
          rdInt64:
            begin
              Q := StrToInt64Def('$' + S, 0);
              SetLength(V.Data, 8);
              Move(Q, V.Data[0], 8);
            end;
        else
          V.Data := HexOf(S);
        end;
      end;
    end;
  finally
    L.Free;
  end;
  Changed := False;
end;

procedure SaveNode(Node: TRegNode; const Path: string; L: TStrings);
var
  I, K: Integer;
  V: TRegValue;
  S: string;
  C: LongWord;
  Q: Int64;
begin
  if (Node.Values.Count > 0) or ((Node.Keys.Count = 0) and (Node.Parent <> nil)) then
  begin
    if L.Count > 0 then
      L.Add('');
    L.Add('[' + Path + ']');
  end;
  for I := 0 to Node.Values.Count - 1 do
  begin
    V := TRegValue(Node.Values[I]);
    SetString(S, PChar(Pointer(V.Data)), Length(V.Data));
    case V.Kind of
      rdString: S := Quoted(S);
      rdExpandString: S := 'expand:' + Quoted(S);
      rdMultiString: S := 'multi:' + Quoted(S);
      rdInteger:
        begin
          Move(V.Data[0], C, 4);
          S := 'dword:' + LowerCase(IntToHex(C, 8));
        end;
      rdInt64:
        begin
          Move(V.Data[0], Q, 8);
          S := 'qword:' + LowerCase(IntToHex(Q, 16));
        end;
    else
      S := 'hex:';
      if V.Kind = rdUnknown then
        S := 'unknown:';
      for K := 0 to High(V.Data) do
      begin
        if K > 0 then
          S := S + ',';
        S := S + LowerCase(IntToHex(V.Data[K], 2));
      end;
    end;
    if V.Name = '' then
      L.Add('@=' + S)
    else
      L.Add(Quoted(V.Name) + '=' + S);
  end;
  for I := 0 to Node.Keys.Count - 1 do
    SaveNode(TRegNode(Node.Keys[I]), Path + '\' + TRegNode(Node.Keys[I]).Name, L);
end;

procedure StoreSave;
var
  L: TStringList;
  I: Integer;
begin
  if not Changed then
    Exit;
  L := TStringList.Create;
  try
    for I := 0 to 5 do
      SaveNode(Roots[I], ROOTNAMES[I], L);
    try
      if L.Count = 0 then
        DeleteFile(StoreFile(False))
      else
        L.SaveToFile(StoreFile(True));
      Changed := False;
    except
      { (no place to write to: the settings last as long as the program) }
      on E: Exception do
        ;
    end;
  finally
    L.Free;
  end;
end;

{ ---- what registry.pas calls }

function NodeOf(Key: HKEY): TRegNode;
var
  I: Integer;
begin
  StoreLoad;
  for I := 0 to 5 do
    if Key = HKEY_CLASSES_ROOT + HKEY(I) then
      Exit(Roots[I]);
  Result := TRegNode(Pointer(Key));
end;

function StoreOpen(Root: HKEY; const Path: string; CanCreate: Boolean; Access: LongWord): HKEY;
var
  Node: TRegNode;
begin
  Node := NodeOf(Root);
  if Node.Gone then
    Exit(0);
  Result := HKEY(PtrUInt(Pointer(Walk(Node, Path, CanCreate))));
end;

procedure StoreClose(Key: HKEY; Now: Boolean);
begin
  StoreSave;
end;

function StoreKeyName(Key: HKEY; Index: Integer; out Name: string): Boolean;
var
  Node: TRegNode;
begin
  Node := NodeOf(Key);
  Result := Index < Node.Keys.Count;
  if Result then
    Name := TRegNode(Node.Keys[Index]).Name;
end;

function StoreValueName(Key: HKEY; Index: Integer; out Name: string): Boolean;
var
  Node: TRegNode;
begin
  Node := NodeOf(Key);
  Result := Index < Node.Values.Count;
  if Result then
    Name := TRegValue(Node.Values[Index]).Name;
end;

procedure MarkGone(Node: TRegNode);
var
  I: Integer;
begin
  Node.Gone := True;
  for I := 0 to Node.Keys.Count - 1 do
    MarkGone(TRegNode(Node.Keys[I]));
end;

function StoreDelete(Root: HKEY; const Path: string; Access: LongWord): Boolean;
var
  Node: TRegNode;
begin
  Node := Walk(NodeOf(Root), Path, False);
  Result := (Node <> nil) and (Node.Parent <> nil);
  if not Result then
    Exit;
  Node.Parent.Keys.Remove(Node);
  MarkGone(Node);
  Removed.Add(Node);
  Changed := True;
  StoreSave;
end;

function StoreRemove(Key: HKEY; const Name: string): Boolean;
var
  Node: TRegNode;
  V: TRegValue;
begin
  Node := NodeOf(Key);
  V := Node.Value(Name);
  Result := V <> nil;
  if not Result then
    Exit;
  Node.Values.Remove(V);
  V.Free;
  Changed := True;
end;

function StoreGet(Key: HKEY; const Name: string; out Kind: TRegDataType; out Data: TBytes): Boolean;
var
  V: TRegValue;
begin
  Kind := rdUnknown;
  Data := nil;
  V := NodeOf(Key).Value(Name);
  Result := V <> nil;
  if not Result then
    Exit;
  Kind := V.Kind;
  Data := Copy(V.Data, 0, Length(V.Data));
end;

function StorePut(Key: HKEY; const Name: string; Kind: TRegDataType; const Data: TBytes): Boolean;
var
  Node: TRegNode;
  V: TRegValue;
begin
  Node := NodeOf(Key);
  if Node.Gone then
    Exit(False);
  V := Node.Value(Name);
  if V = nil then
  begin
    V := TRegValue.Create;
    V.Name := Name;
    Node.Values.Add(V);
  end;
  V.Kind := Kind;
  V.Data := Copy(Data, 0, Length(Data));
  Changed := True;
  Result := True;
end;

procedure StoreDone;
var
  I: Integer;
begin
  if not Loaded then
    Exit;
  StoreSave;
  for I := 0 to 5 do
    FreeAndNil(Roots[I]);
  for I := 0 to Removed.Count - 1 do
    TRegNode(Removed[I]).Free;
  FreeAndNil(Removed);
  Loaded := False;
end;
