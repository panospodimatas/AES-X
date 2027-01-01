unit XMLDatapacketReader;
{ gxPascal's XMLDatapacketReader: BufDataset's records as XML, in the format of Delphi's TClientDataSet
  (DATAPACKET 2.0), with the changes. It is registered for dfXML (characters other than ASCII's as &#nnn;)
  and dfXMLUTF8. Files that Free Pascal's unit of that name made are read too, where dates and numbers
  aren't in a local format. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, DB, BufDataset, DOM;

type
  { what LoadFieldDefs and InitLoadRecords found: one record, or the two of a changed one }
  TXMLRow = record
    Node: TDOMElement;
    State: TRowState;
    Order: Integer;
    Status: TUpdateStatus;
  end;

  TXMLDatapacketReader = class(TDataPacketReader)
  private
    FDocument: TXMLDocument;
    FRows: array of TXMLRow;
    FRow: Integer;
    FNames: array of string;
    FLog: string;
    FHead, FBody: TStringBuilder;
    { the change log that is being written: entries by their order }
    FEntries: array of string;
    FEntry, FOriginal: Integer;
    FDelta: Boolean;
    { the fields as they were, in the record before a changed one }
    FOld: array of string;
    procedure ReadField(Node: TDOMElement);
    procedure AddRow(Node: TDOMElement; State: TRowState; Order: Integer; Status: TUpdateStatus);
    procedure RowsByLog(const Nodes: array of TDOMElement);
    procedure SetField(Field: TField; const S: string);
    function FieldText(Field: TField): string;
  protected
    { the characters after ASCII's as they are }
    FPlain: Boolean;
    function Escaped(const S: string): string;
  public
    destructor Destroy; override;
    { Changes alone are written: no change log, and of a changed record only what is different }
    property Delta: Boolean read FDelta write FDelta;
    procedure StoreFieldDefs(AnAutoIncValue: Integer); override;
    procedure StoreRecord(ARowState: TRowState; AUpdOrder: Integer = 0); override;
    procedure FinalizeStoreRecords; override;
    procedure LoadFieldDefs(var AnAutoIncValue: Integer); override;
    procedure InitLoadRecords; override;
    function GetCurrentRecord: Boolean; override;
    function GetRecordRowState(out AUpdOrder: Integer): TRowState; override;
    function GetRowStatus: TUpdateStatus; override;
    procedure RestoreRecord; override;
    procedure GotoNextRecord; override;
    class function RecognizeStream(AStream: TStream): Boolean; override;
  end;

  TXMLUTF8DatapacketReader = class(TXMLDatapacketReader)
  public
    constructor Create(ADataSet: TCustomBufDataset; AStream: TStream); override;
  end;

implementation

uses
  XMLRead, Base64, DBConst, DateUtils;

const
  SNotXMLDataset = 'This XML has no dataset (DATAPACKET)';
  SBadXMLValue = 'Field "%s": "%s" is not a value of its type';
  { field types as they are written, with the subtype after the colon; several names for one are read, the first
    is written }
  TypeNames: array[0..38] of record
    Name: string;
    DataType: TFieldType;
  end = (
    (Name: 'string'; DataType: ftString), (Name: 'string:FixedChar'; DataType: ftFixedChar),
    (Name: 'string:Guid'; DataType: ftGuid), (Name: 'string.uni'; DataType: ftWideString),
    (Name: 'string.uni:FixedChar'; DataType: ftFixedWideChar), (Name: 'i2'; DataType: ftSmallint),
    (Name: 'i4'; DataType: ftInteger), (Name: 'ui2'; DataType: ftWord), (Name: 'i4:Autoinc'; DataType: ftAutoInc),
    (Name: 'i8'; DataType: ftLargeint), (Name: 'i1'; DataType: ftSmallint), (Name: 'ui1'; DataType: ftWord),
    (Name: 'ui4'; DataType: ftLargeint), (Name: 'ui8'; DataType: ftLargeint), (Name: 'boolean'; DataType: ftBoolean),
    (Name: 'r8'; DataType: ftFloat), (Name: 'r4'; DataType: ftFloat), (Name: 'r10'; DataType: ftFloat),
    (Name: 'r8:Money'; DataType: ftCurrency), (Name: 'fixed'; DataType: ftBCD), (Name: 'fixedFMT'; DataType: ftFMTBcd),
    (Name: 'date'; DataType: ftDate), (Name: 'time'; DataType: ftTime), (Name: 'dateTime'; DataType: ftDateTime),
    (Name: 'SQLdateTime'; DataType: ftDateTime), (Name: 'bin.hex:Binary'; DataType: ftBlob),
    (Name: 'bin.hex:Text'; DataType: ftMemo), (Name: 'bin.hex:WideText'; DataType: ftWideMemo),
    (Name: 'bin.hex:Graphics'; DataType: ftGraphic), (Name: 'bin.hex:Formatted'; DataType: ftFmtMemo),
    (Name: 'bin.hex:Ole'; DataType: ftParadoxOle), (Name: 'bin.hex:DBaseOle'; DataType: ftDBaseOle),
    (Name: 'bin.hex:TypedBinary'; DataType: ftTypedBinary), (Name: 'bin.hex:HBinary'; DataType: ftOraBlob),
    (Name: 'bin.hex:HMemo'; DataType: ftOraClob), (Name: 'bin.hex:VarBytes'; DataType: ftVarBytes),
    (Name: 'bin.hex'; DataType: ftBytes), (Name: 'i4:AutoInc'; DataType: ftAutoInc),
    (Name: 'bin.hex:FMTMemo'; DataType: ftFmtMemo));

  SizedTypes = [ftString, ftFixedChar, ftGuid, ftWideString, ftFixedWideChar, ftBytes, ftVarBytes];
  BinaryTypes = [ftBlob, ftGraphic, ftFmtMemo, ftParadoxOle, ftDBaseOle, ftTypedBinary, ftOraBlob, ftBytes,
    ftVarBytes];

{ --- small helpers --- }

{ An attribute, however its name is written; '' without it }
function Attribute(Node: TDOMElement; const Name: string): string;
var
  I: Integer;
begin
  for I := 0 to Integer(Node.Attributes.Length) - 1 do
    if SameText(string(Node.Attributes[I].NodeName), Name) then
      Exit(string(Node.Attributes[I].NodeValue));
  Result := '';
end;

function ChildNamed(Node: TDOMNode; const Name: string): TDOMElement;
var
  N: TDOMNode;
begin
  N := Node.FirstChild;
  while N <> nil do
  begin
    if (N.NodeType = ELEMENT_NODE) and SameText(string(N.NodeName), Name) then
      Exit(TDOMElement(N));
    N := N.NextSibling;
  end;
  Result := nil;
end;

function IsXMLName(const S: string): Boolean;
var
  I: Integer;
begin
  Result := (S <> '') and (S[1] in ['A'..'Z', 'a'..'z', '_', #$80..#$FF]) and not SameText(S, 'RowState');
  for I := 2 to Length(S) do
    if not (S[I] in ['A'..'Z', 'a'..'z', '0'..'9', '_', '-', '.', #$80..#$FF]) then
      Exit(False);
end;

{ hh:mm:ss with Delphi's three digits right after it, or one of the usual ways }
function ReadTime(S: string; out T: TDateTime): Boolean;
var
  H, M, Sec, MS: Integer;
  P: Integer;
begin
  MS := 0;
  P := Pos('.', S);
  if P > 0 then
  begin
    MS := StrToIntDef(Copy(Copy(S, P + 1, 3) + '00', 1, 3), -1);
    S := Copy(S, 1, P - 1);
  end
  else if Length(S) = 11 then
  begin
    MS := StrToIntDef(Copy(S, 9, 3), -1);
    S := Copy(S, 1, 8);
  end;
  if (Length(S) = 5) and (S[3] = ':') then
    S := S + ':00';
  Result := (Length(S) = 8) and (S[3] = ':') and (S[6] = ':');
  if not Result then
    Exit;
  H := StrToIntDef(Copy(S, 1, 2), -1);
  M := StrToIntDef(Copy(S, 4, 2), -1);
  Sec := StrToIntDef(Copy(S, 7, 2), -1);
  Result := (H >= 0) and (M >= 0) and (Sec >= 0) and (MS >= 0) and TryEncodeTime(H, M, Sec, MS, T);
end;

{ yyyymmdd or yyyy-mm-dd }
function ReadDate(S: string; out D: TDateTime): Boolean;
var
  Y, M, Day: Integer;
begin
  S := StringReplace(S, '-', '', [rfReplaceAll]);
  Result := Length(S) = 8;
  if not Result then
    Exit;
  Y := StrToIntDef(Copy(S, 1, 4), -1);
  M := StrToIntDef(Copy(S, 5, 2), -1);
  Day := StrToIntDef(Copy(S, 7, 2), -1);
  Result := (Y > 0) and (M > 0) and (Day > 0) and TryEncodeDate(Y, M, Day, D);
end;

function ReadDateTime(const S: string; out V: TDateTime): Boolean;
var
  P: Integer;
  D, T: TDateTime;
begin
  P := Pos('T', S);
  if P = 0 then
    P := Pos(' ', S);
  if P = 0 then
  begin
    Result := ReadDate(S, V) or ReadTime(S, V);
    if not Result then
      Result := TryStrToDateTime(S, V);
    Exit;
  end;
  Result := ReadDate(Copy(S, 1, P - 1), D) and ReadTime(Copy(S, P + 1, Length(S)), T);
  if Result then
    V := D + T
  else
    Result := TryStrToDateTime(S, V);
end;

{ --- writing --- }

constructor TXMLUTF8DatapacketReader.Create(ADataSet: TCustomBufDataset; AStream: TStream);
begin
  inherited Create(ADataSet, AStream);
  FPlain := True;
end;

destructor TXMLDatapacketReader.Destroy;
begin
  FDocument.Free;
  FHead.Free;
  FBody.Free;
  inherited Destroy;
end;

{ S for an attribute }
function TXMLDatapacketReader.Escaped(const S: string): string;
var
  I, N, Start: Integer;
  C: Cardinal;
  B: TStringBuilder;
begin
  I := 1;
  while (I <= Length(S)) and not (S[I] in [#0..#31, '&', '<', '>', '"', #127..#255]) do
    Inc(I);
  if I > Length(S) then
    Exit(S);
  B := TStringBuilder.Create(Length(S) + 32);
  try
    I := 1;
    while I <= Length(S) do
    begin
      case S[I] of
        '&': B.Append('&amp;');
        '<': B.Append('&lt;');
        '>': B.Append('&gt;');
        '"': B.Append('&quot;');
        #9, #10, #13: B.Append('&#' + IntToStr(Ord(S[I])) + ';');
        #0..#8, #11, #12, #14..#31: B.Append(' ');
        #$C0..#$FF:
          begin
            Start := I;
            N := 1 + Ord(S[I] >= #$E0) + Ord(S[I] >= #$F0);
            C := Ord(S[I]) and ($3F shr N);
            while (N > 0) and (I < Length(S)) do
            begin
              Inc(I);
              C := C shl 6 or Cardinal(Ord(S[I]) and $3F);
              Dec(N);
            end;
            if FPlain then
              B.Append(Copy(S, Start, I - Start + 1))
            else
              B.Append('&#' + IntToStr(C) + ';');
          end;
      else
        B.Append(S[I]);
      end;
      Inc(I);
    end;
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

procedure TXMLDatapacketReader.StoreFieldDefs(AnAutoIncValue: Integer);
var
  I, J, P: Integer;
  Def: TFieldDef;
  Kind, Name: string;
  Params: string;
  HasAuto: Boolean;
begin
  FHead := TStringBuilder.Create;
  FBody := TStringBuilder.Create;
  FHead.Append('<METADATA><FIELDS>');
  SetLength(FNames, DataSet.FieldDefs.Count);
  HasAuto := False;
  for I := 0 to DataSet.FieldDefs.Count - 1 do
  begin
    Def := DataSet.FieldDefs[I];
    Name := Def.Name;
    Kind := '';
    for J := High(TypeNames) downto 0 do
      if TypeNames[J].DataType = Def.DataType then
        Kind := TypeNames[J].Name;
    if Kind = '' then
      DatabaseErrorFmt(SUnsupportedFieldType, [Fieldtypenames[Def.DataType]], DataSet);
    HasAuto := HasAuto or (Def.DataType = ftAutoInc);
    FNames[I] := Name;
    FHead.Append('<FIELD ');
    if not IsXMLName(Name) then
    begin
      { the name that the records have for it }
      FNames[I] := 'Field' + IntToStr(I + 1);
      FHead.Append('fieldname="' + Escaped(Name) + '" ');
    end;
    FHead.Append('attrname="' + FNames[I] + '" fieldtype="');
    P := Pos(':', Kind);
    if P = 0 then
      FHead.Append(Kind + '"')
    else
      FHead.Append(Copy(Kind, 1, P - 1) + '" SUBTYPE="' + Copy(Kind, P + 1, 99) + '"');
    if Def.DataType in [ftBCD, ftFMTBcd] then
    begin
      FHead.Append(' DECIMALS="' + IntToStr(Def.Size) + '"');
      FHead.Append(' WIDTH="' + IntToStr(if Def.Precision > 0 then Def.Precision else 18) + '"');
    end
    else if Def.DataType in [ftWideString, ftFixedWideChar] then
      FHead.Append(' WIDTH="' + IntToStr(Def.Size * 2) + '"')
    else if Def.DataType in SizedTypes then
      FHead.Append(' WIDTH="' + IntToStr(Def.Size) + '"');
    if faReadOnly in Def.Attributes then
      FHead.Append(' readonly="true"');
    if (faRequired in Def.Attributes) or Def.Required then
      FHead.Append(' required="true"');
    FHead.Append('/>');
  end;
  FHead.Append('</FIELDS><PARAMS');
  if HasAuto and (AnAutoIncValue >= 0) then
    FHead.Append(' AUTOINCVALUE="' + IntToStr(AnAutoIncValue) + '"');
  for I := 0 to DataSet.PacketParams.Count - 1 do
  begin
    Params := DataSet.PacketParams.Names[I];
    if IsXMLName(Params) then
      FHead.Append(' ' + Params + '="' + Escaped(DataSet.PacketParams.ValueFromIndex[I]) + '"');
  end;
end;

function TXMLDatapacketReader.FieldText(Field: TField): string;
var
  F: TFormatSettings;
  B: TBytes;
begin
  case Field.DataType of
    ftBoolean: Result := if Field.AsBoolean then 'TRUE' else 'FALSE';
    ftFloat:
      begin
        F := DefaultFormatSettings;
        F.DecimalSeparator := '.';
        Result := FloatToStr(Field.AsFloat, F);
      end;
    ftCurrency, ftBCD:
      begin
        F := DefaultFormatSettings;
        F.DecimalSeparator := '.';
        Result := CurrToStr(Field.AsCurrency, F);
      end;
    ftFMTBcd: Result := StringReplace(Field.AsString, DefaultFormatSettings.DecimalSeparator, '.', []);
    ftDate: Result := FormatDateTime('yyyymmdd', Field.AsDateTime);
    ftTime: Result := FormatDateTime('hh":"nn":"sszzz', Field.AsDateTime);
    ftDateTime, ftTimeStamp: Result := FormatDateTime('yyyymmdd"T"hh":"nn":"sszzz', Field.AsDateTime);
  else
    if not (Field.DataType in BinaryTypes) then
      Exit(Field.AsString);
    B := Field.AsBytes;
    Result := '';
    SetLength(Result, Length(B));
    if Length(B) > 0 then
      Move(B[0], Result[1], Length(B));
    Result := EncodeStringBase64(Result);
  end;
end;

procedure TXMLDatapacketReader.StoreRecord(ARowState: TRowState; AUpdOrder: Integer);
var
  I: Integer;
  F: TField;
  Entry, Value: string;
begin
  Inc(FEntry);
  SetLength(FOld, DataSet.FieldDefs.Count);
  FBody.Append('<ROW');
  if ARowState <> [] then
  begin
    FBody.Append(' RowState="' + IntToStr(RowStateToByte(ARowState)) + '"');
    while AUpdOrder > High(FEntries) do
      SetLength(FEntries, AUpdOrder + 1);
    Entry := '';
    if rsvOriginal in ARowState then
      FOriginal := FEntry
    else if rsvUpdated in ARowState then
      Entry := Format('%d %d 8', [FEntry, FOriginal])
    else if rsvInserted in ARowState then
      Entry := Format('%d 0 4', [FEntry])
    else
      Entry := Format('%d 0 2', [FEntry]);
    FEntries[AUpdOrder] := Entry;
  end;
  for I := 0 to DataSet.FieldDefs.Count - 1 do
  begin
    F := DataSet.Fields.FieldByNumber(DataSet.FieldDefs[I].FieldNo);
    Value := '';
    if (F <> nil) and not F.IsNull then
    begin
      Value := Escaped(FieldText(F));
      if not FDelta or not (rsvUpdated in ARowState) or (Value <> FOld[I]) then
        FBody.Append(' ' + FNames[I] + '="' + Value + '"');
    end;
    FOld[I] := Value;
  end;
  FBody.Append('/>');
end;

procedure TXMLDatapacketReader.FinalizeStoreRecords;
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to High(FEntries) do
    if (FEntries[I] <> '') and not FDelta then
      S := S + ' ' + FEntries[I];
  if S <> '' then
    FHead.Append(' CHANGE_LOG="' + Copy(S, 2, Length(S)) + '"');
  FHead.Append('/></METADATA>');
  S := '<?xml version="1.0" ' + (if FPlain then 'encoding="UTF-8" ' else '') + 'standalone="yes"?>  <DATAPACKET Version="2.0">' +
    FHead.ToString + '<ROWDATA>';
  Stream.WriteBuffer(S[1], Length(S));
  S := FBody.ToString + '</ROWDATA></DATAPACKET>'#13#10;
  Stream.WriteBuffer(S[1], Length(S));
end;

{ --- reading --- }

class function TXMLDatapacketReader.RecognizeStream(AStream: TStream): Boolean;
var
  Buf: array[0..63] of AnsiChar;
  N: Integer;
  S: string;
begin
  N := AStream.Read(Buf, SizeOf(Buf));
  SetString(S, PAnsiChar(@Buf[0]), N);
  if Copy(S, 1, 3) = #$EF#$BB#$BF then
    System.Delete(S, 1, 3);
  S := TrimLeft(S);
  Result := (Copy(S, 1, 5) = '<?xml') or (Copy(S, 1, 11) = '<DATAPACKET');
end;

procedure TXMLDatapacketReader.ReadField(Node: TDOMElement);
var
  Def: TFieldDef;
  Kind, Sub: string;
  I, Width: Integer;
begin
  Kind := Attribute(Node, 'fieldtype');
  Sub := Attribute(Node, 'subtype');
  if Sub <> '' then
    Kind := Kind + ':' + Sub;
  Def := DataSet.FieldDefs.AddFieldDef;
  Def.Name := Attribute(Node, 'fieldname');
  if Def.Name = '' then
    Def.Name := Attribute(Node, 'attrname');
  Def.DisplayName := Def.Name;
  SetLength(FNames, Length(FNames) + 1);
  FNames[High(FNames)] := Attribute(Node, 'attrname');
  Width := StrToIntDef(Attribute(Node, 'width'), 0);
  Def.DataType := ftUnknown;
  for I := 0 to High(TypeNames) do
    if SameText(TypeNames[I].Name, Kind) then
    begin
      Def.DataType := TypeNames[I].DataType;
      Break;
    end;
  if (Def.DataType = ftUnknown) and (Sub <> '') then
    { a subtype that isn't known: the type alone }
    for I := 0 to High(TypeNames) do
      if SameText(TypeNames[I].Name, Copy(Kind, 1, Pos(':', Kind) - 1)) then
      begin
        Def.DataType := TypeNames[I].DataType;
        Break;
      end;
  if Def.DataType = ftUnknown then
    DatabaseErrorFmt(SUnsupportedFieldType, [Kind], DataSet);
  if (Def.DataType = ftBytes) and (Width = 0) then
    Def.DataType := ftBlob;
  if Def.DataType in [ftWideString, ftFixedWideChar] then
    Width := (Width + 1) div 2;
  if Def.DataType in [ftBCD, ftFMTBcd] then
  begin
    Def.Size := StrToIntDef(Attribute(Node, 'decimals'), 4);
    Def.Precision := Width;
  end
  else if Def.DataType in SizedTypes then
    Def.Size := Width;
  if SameText(Attribute(Node, 'readonly'), 'true') then
    Def.Attributes := Def.Attributes + [faReadOnly];
  if SameText(Attribute(Node, 'required'), 'true') then
  begin
    Def.Attributes := Def.Attributes + [faRequired];
    Def.Required := True;
  end;
end;

procedure TXMLDatapacketReader.LoadFieldDefs(var AnAutoIncValue: Integer);
var
  Meta, Fields, Params: TDOMElement;
  N: TDOMNode;
  I: Integer;
  Name: string;
begin
  FreeAndNil(FDocument);
  ReadXMLFile(FDocument, Stream);
  if (FDocument.DocumentElement = nil) or not SameText(string(FDocument.DocumentElement.NodeName), 'DATAPACKET') then
    DatabaseError(SNotXMLDataset, DataSet);
  Meta := ChildNamed(FDocument.DocumentElement, 'METADATA');
  Fields := nil;
  if Meta <> nil then
    Fields := ChildNamed(Meta, 'FIELDS');
  if Fields = nil then
    DatabaseError(SNotXMLDataset, DataSet);
  DataSet.FieldDefs.Clear;
  FNames := nil;
  N := Fields.FirstChild;
  while N <> nil do
  begin
    if (N.NodeType = ELEMENT_NODE) and SameText(string(N.NodeName), 'FIELD') then
      ReadField(TDOMElement(N));
    N := N.NextSibling;
  end;
  FLog := '';
  DataSet.PacketParams.Clear;
  AnAutoIncValue := 1;
  Params := ChildNamed(Meta, 'PARAMS');
  if Params = nil then
    Exit;
  for I := 0 to Integer(Params.Attributes.Length) - 1 do
  begin
    Name := string(Params.Attributes[I].NodeName);
    if SameText(Name, 'CHANGE_LOG') then
      FLog := string(Params.Attributes[I].NodeValue)
    else if SameText(Name, 'AUTOINCVALUE') then
      AnAutoIncValue := StrToIntDef(string(Params.Attributes[I].NodeValue), 1)
    else
      DataSet.PacketParams.Values[Name] := string(Params.Attributes[I].NodeValue);
  end;
end;

procedure TXMLDatapacketReader.AddRow(Node: TDOMElement; State: TRowState; Order: Integer; Status: TUpdateStatus);
begin
  if FRow > High(FRows) then
    SetLength(FRows, FRow + FRow div 2 + 16);
  FRows[FRow].Node := Node;
  FRows[FRow].State := State;
  FRows[FRow].Order := Order;
  FRows[FRow].Status := Status;
  Inc(FRow);
end;

{ The change log: for each change the number of its record, that of the record it was made from (0: none)
  and the kind, 4 a new one, 8 a changed one and 2 a deleted one. A record that was changed more than once
  is there as often; only its first and its last state matter here }
procedure TXMLDatapacketReader.RowsByLog(const Nodes: array of TDOMElement);
var
  Numbers: array of Integer;
  Next, Order: array of Integer;
  HasPrior, IsNew, IsDeleted: array of Boolean;
  I, N, A, B, Last, First: Integer;
  Gone: Boolean;
  Parts: TStringList;
begin
  Parts := TStringList.Create;
  try
    Parts.Delimiter := ' ';
    Parts.DelimitedText := Trim(FLog);
    SetLength(Numbers, Parts.Count);
    for I := 0 to Parts.Count - 1 do
      Numbers[I] := StrToIntDef(Parts[I], -1);
  finally
    Parts.Free;
  end;
  N := Length(Nodes);
  SetLength(Next, N + 1);
  SetLength(Order, N + 1);
  SetLength(HasPrior, N + 1);
  SetLength(IsNew, N + 1);
  SetLength(IsDeleted, N + 1);
  for I := 0 to N do
    Order[I] := -1;
  for I := 0 to Length(Numbers) div 3 - 1 do
  begin
    A := Numbers[I * 3];
    B := Numbers[I * 3 + 1];
    if (A < 1) or (A > N) or (B < 0) or (B > N) then
      DatabaseError(SStreamNotRecognised, DataSet);
    if Order[A] < 0 then
      Order[A] := I;
    case Numbers[I * 3 + 2] of
      2: IsDeleted[A] := True;
      4: IsNew[A] := True;
      8:
        if (B > 0) and (B <> A) then
        begin
          Next[B] := A;
          HasPrior[A] := True;
          if Order[B] < 0 then
            Order[B] := I;
        end;
    else
      DatabaseError(SStreamNotRecognised, DataSet);
    end;
  end;
  for First := 1 to N do
  begin
    if HasPrior[First] then
      Continue;
    Last := First;
    Gone := IsDeleted[First];
    I := 0;
    while (Next[Last] > 0) and (I < N) do
    begin
      Last := Next[Last];
      Gone := Gone or IsDeleted[Last];
      Inc(I);
    end;
    if IsNew[First] then
    begin
      if not Gone then
        AddRow(Nodes[Last - 1], [rsvInserted], Order[First], usUnmodified);
    end
    else if Gone then
      AddRow(Nodes[First - 1], [rsvDeleted], Order[First], usUnmodified)
    else if Last <> First then
    begin
      AddRow(Nodes[First - 1], [rsvOriginal], Order[First], usUnmodified);
      AddRow(Nodes[Last - 1], [rsvUpdated], Order[First], usUnmodified);
    end
    else
      AddRow(Nodes[First - 1], [], 0, usUnmodified);
  end;
end;

procedure TXMLDatapacketReader.InitLoadRecords;
var
  Data: TDOMElement;
  N: TDOMNode;
  Nodes: array of TDOMElement;
  Count, I: Integer;
  Status: TUpdateStatus;
begin
  FRow := 0;
  FRows := nil;
  Count := 0;
  Data := ChildNamed(FDocument.DocumentElement, 'ROWDATA');
  if Data <> nil then
  begin
    N := Data.FirstChild;
    while N <> nil do
    begin
      if (N.NodeType = ELEMENT_NODE) and SameText(string(N.NodeName), 'ROW') then
      begin
        if Count > High(Nodes) then
          SetLength(Nodes, Count + Count div 2 + 16);
        Nodes[Count] := TDOMElement(N);
        Inc(Count);
      end;
      N := N.NextSibling;
    end;
  end;
  SetLength(Nodes, Count);
  if FLog <> '' then
    RowsByLog(Nodes)
  else
    for I := 0 to Count - 1 do
    begin
      { a delta: each record is what UpdateStatus says }
      case StrToIntDef(Attribute(Nodes[I], 'RowState'), 0) and 14 of
        2: Status := usDeleted;
        4: Status := usInserted;
        8: Status := usModified;
      else
        Status := usUnmodified;
      end;
      AddRow(Nodes[I], [], 0, Status);
    end;
  SetLength(FRows, FRow);
  FRow := 0;
end;

function TXMLDatapacketReader.GetCurrentRecord: Boolean;
begin
  Result := FRow <= High(FRows);
end;

function TXMLDatapacketReader.GetRecordRowState(out AUpdOrder: Integer): TRowState;
begin
  Result := FRows[FRow].State;
  AUpdOrder := FRows[FRow].Order;
end;

function TXMLDatapacketReader.GetRowStatus: TUpdateStatus;
begin
  Result := FRows[FRow].Status;
end;

procedure TXMLDatapacketReader.GotoNextRecord;
begin
  Inc(FRow);
end;

procedure TXMLDatapacketReader.SetField(Field: TField; const S: string);
var
  F: TFormatSettings;
  D: TDateTime;
  X: Double;
  B: TBytes;
  Text: string;
begin
  case Field.DataType of
    ftBoolean: Field.AsBoolean := SameText(S, 'TRUE') or (S = '1') or (S = '-1');
    ftFloat, ftCurrency, ftBCD:
      begin
        F := DefaultFormatSettings;
        F.DecimalSeparator := '.';
        F.ThousandSeparator := #0;
        if not TryStrToFloat(S, X, F) and not TryStrToFloat(S, X) then
          DatabaseErrorFmt(SBadXMLValue, [Field.FieldName, S], DataSet);
        Field.AsFloat := X;
      end;
    ftFMTBcd: Field.AsString := StringReplace(S, '.', DefaultFormatSettings.DecimalSeparator, []);
    ftDate, ftTime, ftDateTime, ftTimeStamp:
      begin
        if not ReadDateTime(S, D) then
          DatabaseErrorFmt(SBadXMLValue, [Field.FieldName, S], DataSet);
        Field.AsDateTime := D;
      end;
  else
    if Field.DataType in BinaryTypes then
    begin
      Text := DecodeStringBase64(S);
      if Field.IsBlob then
        RestoreBlobField(Field, PAnsiChar(Text), Length(Text))
      else
      begin
        SetLength(B, Length(Text));
        if Text <> '' then
          Move(Text[1], B[0], Length(Text));
        Field.AsBytes := B;
      end;
    end
    else
      Field.AsString := S;
  end;
end;

procedure TXMLDatapacketReader.RestoreRecord;
var
  I: Integer;
  F: TField;
  A: TDOMNode;
  Node: TDOMElement;
begin
  Node := FRows[FRow].Node;
  for I := 0 to DataSet.FieldDefs.Count - 1 do
  begin
    F := DataSet.Fields.FieldByNumber(DataSet.FieldDefs[I].FieldNo);
    if F = nil then
      Continue;
    A := Node.Attributes.GetNamedItem(FNames[I]);
    if A = nil then
      F.SetData(nil)
    else
      SetField(F, string(A.NodeValue));
  end;
end;

initialization
  RegisterDatapacketReader(TXMLDatapacketReader, dfXML);
  RegisterDatapacketReader(TXMLUTF8DatapacketReader, dfXMLUTF8);
end.
