unit IniFiles;
{ gxPascal's IniFiles: TMemIniFile keeps the file in memory until UpdateFile;
  TIniFile writes it after each change. From Delphi's and Free Pascal's documentation. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes;

type
  TCustomIniFile = class(TObject)
  private
    FFileName: string;
    FLines: TStringList;
    FModified: Boolean;
    function SectionLine(const Section: string): Integer;
    function KeyLine(const Section, Ident: string; var SecLine: Integer): Integer;
    function SectionEnd(SecLine: Integer): Integer;
  protected
    procedure Changed; virtual;
  public
    constructor Create(const FileName: string);
    destructor Destroy; override;
    function SectionExists(const Section: string): Boolean;
    function ValueExists(const Section, Ident: string): Boolean;
    function ReadString(const Section, Ident, Default: string): string;
    procedure WriteString(const Section, Ident, Value: string);
    function ReadInteger(const Section, Ident: string; Default: Integer): Integer;
    procedure WriteInteger(const Section, Ident: string; Value: Integer);
    function ReadInt64(const Section, Ident: string; Default: Int64): Int64;
    procedure WriteInt64(const Section, Ident: string; Value: Int64);
    function ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
    procedure WriteBool(const Section, Ident: string; Value: Boolean);
    function ReadFloat(const Section, Ident: string; Default: Double): Double;
    procedure WriteFloat(const Section, Ident: string; Value: Double);
    procedure ReadSection(const Section: string; Strings: TStrings);
    procedure ReadSections(Strings: TStrings);
    procedure ReadSectionValues(const Section: string; Strings: TStrings);
    procedure EraseSection(const Section: string);
    procedure DeleteKey(const Section, Ident: string);
    procedure UpdateFile; virtual;
    property FileName: string read FFileName;
  end;

  TMemIniFile = class(TCustomIniFile)
  public
    procedure Clear;
    procedure GetStrings(List: TStrings);
    procedure SetStrings(List: TStrings);
  end;

  TIniFile = class(TCustomIniFile)
  protected
    procedure Changed; override;
  end;

implementation

constructor TCustomIniFile.Create(const FileName: string);
begin
  inherited Create;
  FFileName := FileName;
  FLines := TStringList.Create;
  if (FileName <> '') and FileExists(FileName) then
    FLines.LoadFromFile(FileName);
end;

destructor TCustomIniFile.Destroy;
begin
  FLines.Free;
  inherited Destroy;
end;

procedure TCustomIniFile.Changed;
begin
  FModified := True;
end;

function IsSection(const S: string; var Name: string): Boolean;
var
  T: string;
begin
  T := Trim(S);
  Result := (Length(T) >= 2) and (T[1] = '[') and (T[Length(T)] = ']');
  if Result then
    Name := Trim(Copy(T, 2, Length(T) - 2));
end;

function TCustomIniFile.SectionLine(const Section: string): Integer;
var
  Name: string;
begin
  for Result := 0 to FLines.Count - 1 do
    if IsSection(FLines[Result], Name) and SameText(Name, Section) then
      Exit;
  Result := -1;
end;

function TCustomIniFile.SectionEnd(SecLine: Integer): Integer;
var
  Name: string;
begin
  Result := SecLine + 1;
  while (Result < FLines.Count) and not IsSection(FLines[Result], Name) do
    Inc(Result);
end;

function TCustomIniFile.KeyLine(const Section, Ident: string; var SecLine: Integer): Integer;
var
  I, P, E: Integer;
  S: string;
begin
  Result := -1;
  SecLine := SectionLine(Section);
  if SecLine < 0 then
    Exit;
  E := SectionEnd(SecLine);
  for I := SecLine + 1 to E - 1 do
  begin
    S := FLines[I];
    P := Pos('=', S);
    if (P > 0) and SameText(Trim(Copy(S, 1, P - 1)), Ident) then
      Exit(I);
  end;
end;

function TCustomIniFile.SectionExists(const Section: string): Boolean;
begin
  Result := SectionLine(Section) >= 0;
end;

function TCustomIniFile.ValueExists(const Section, Ident: string): Boolean;
var
  S: Integer;
begin
  Result := KeyLine(Section, Ident, S) >= 0;
end;

function TCustomIniFile.ReadString(const Section, Ident, Default: string): string;
var
  K, S: Integer;
  L: string;
begin
  K := KeyLine(Section, Ident, S);
  if K < 0 then
    Exit(Default);
  L := FLines[K];
  Result := Trim(Copy(L, Pos('=', L) + 1, MaxInt));
end;

procedure TCustomIniFile.WriteString(const Section, Ident, Value: string);
var
  K, S, E: Integer;
begin
  K := KeyLine(Section, Ident, S);
  if K >= 0 then
    FLines[K] := Ident + '=' + Value
  else if S >= 0 then
  begin
    E := SectionEnd(S);
    { before the blank lines at the section's end }
    while (E > S + 1) and (Trim(FLines[E - 1]) = '') do
      Dec(E);
    FLines.Insert(E, Ident + '=' + Value);
  end
  else
  begin
    if (FLines.Count > 0) and (Trim(FLines[FLines.Count - 1]) <> '') then
      FLines.Add('');
    FLines.Add('[' + Section + ']');
    FLines.Add(Ident + '=' + Value);
  end;
  Changed;
end;

function TCustomIniFile.ReadInteger(const Section, Ident: string; Default: Integer): Integer;
begin
  Result := StrToIntDef(ReadString(Section, Ident, ''), Default);
end;

procedure TCustomIniFile.WriteInteger(const Section, Ident: string; Value: Integer);
begin
  WriteString(Section, Ident, IntToStr(Value));
end;

function TCustomIniFile.ReadInt64(const Section, Ident: string; Default: Int64): Int64;
begin
  Result := StrToInt64Def(ReadString(Section, Ident, ''), Default);
end;

procedure TCustomIniFile.WriteInt64(const Section, Ident: string; Value: Int64);
begin
  WriteString(Section, Ident, IntToStr(Value));
end;

function TCustomIniFile.ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
begin
  Result := StrToBoolDef(ReadString(Section, Ident, ''), Default);
end;

procedure TCustomIniFile.WriteBool(const Section, Ident: string; Value: Boolean);
begin
  if Value then
    WriteString(Section, Ident, '1')
  else
    WriteString(Section, Ident, '0');
end;

function TCustomIniFile.ReadFloat(const Section, Ident: string; Default: Double): Double;
begin
  Result := StrToFloatDef(ReadString(Section, Ident, ''), Default);
end;

procedure TCustomIniFile.WriteFloat(const Section, Ident: string; Value: Double);
begin
  WriteString(Section, Ident, FloatToStr(Value));
end;

procedure TCustomIniFile.ReadSection(const Section: string; Strings: TStrings);
var
  I, S, E, P: Integer;
  L: string;
begin
  Strings.Clear;
  S := SectionLine(Section);
  if S < 0 then
    Exit;
  E := SectionEnd(S);
  for I := S + 1 to E - 1 do
  begin
    L := FLines[I];
    P := Pos('=', L);
    if (P > 0) and (Copy(Trim(L), 1, 1) <> ';') then
      Strings.Add(Trim(Copy(L, 1, P - 1)));
  end;
end;

procedure TCustomIniFile.ReadSections(Strings: TStrings);
var
  I: Integer;
  Name: string;
begin
  Strings.Clear;
  for I := 0 to FLines.Count - 1 do
    if IsSection(FLines[I], Name) then
      Strings.Add(Name);
end;

procedure TCustomIniFile.ReadSectionValues(const Section: string; Strings: TStrings);
var
  I, S, E: Integer;
  L: string;
begin
  Strings.Clear;
  S := SectionLine(Section);
  if S < 0 then
    Exit;
  E := SectionEnd(S);
  for I := S + 1 to E - 1 do
  begin
    L := Trim(FLines[I]);
    if (Pos('=', L) > 0) and (Copy(L, 1, 1) <> ';') then
      Strings.Add(L);
  end;
end;

procedure TCustomIniFile.EraseSection(const Section: string);
var
  S, E: Integer;
begin
  S := SectionLine(Section);
  if S < 0 then
    Exit;
  E := SectionEnd(S);
  while E > S do
  begin
    FLines.Delete(S);
    Dec(E);
  end;
  Changed;
end;

procedure TCustomIniFile.DeleteKey(const Section, Ident: string);
var
  K, S: Integer;
begin
  K := KeyLine(Section, Ident, S);
  if K >= 0 then
  begin
    FLines.Delete(K);
    Changed;
  end;
end;

procedure TCustomIniFile.UpdateFile;
begin
  if FFileName <> '' then
    FLines.SaveToFile(FFileName);
  FModified := False;
end;

procedure TMemIniFile.Clear;
begin
  FLines.Clear;
  Changed;
end;

procedure TMemIniFile.GetStrings(List: TStrings);
begin
  List.Assign(FLines);
end;

procedure TMemIniFile.SetStrings(List: TStrings);
begin
  FLines.Assign(List);
  Changed;
end;

procedure TIniFile.Changed;
begin
  inherited Changed;
  UpdateFile;
end;

end.
