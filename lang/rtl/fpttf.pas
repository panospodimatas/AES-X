{
  gxPascal: the fpTTF unit (Free Pascal's names, our own code): the computer's TrueType fonts, found by name, and how
  wide a text is in one.

  gTTFontCache is the list; SearchPath and BuildFontCache, ReadStandardFonts or Add fill it. A font's file is read
  when something of it is first asked for: a search by name reads them until it has found one. A file that cannot be
  read raises its error then, or with BuildFontCacheIgnoresErrors is passed over.
  ReadStandardFonts: Windows's own folder and the user's; elsewhere the folders of fontconfig's fonts.conf, or without
  one the usual ones. The web and Atari TOS have none.
}
unit fpTTF;

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, contnrs, fpParseTTF;

type
  TTrueTypeFontStyle = (fsRegular, fsItalic, fsBold, fsCondensed, fsExtraLight, fsLight, fsSemibold, fsMedium, fsBlack,
    fsFixedWidth);
  TTrueTypeFontStyles = set of TTrueTypeFontStyle;

  TFPFontCacheList = class;

  TFPFontCacheItem = class(TObject)
  private
    FFileName: string;
    FFileInfo: TTFFileInfo;
    FOwner: TFPFontCacheList;
    FStyleFlags: TTrueTypeFontStyles;
    function Has(AStyle: TTrueTypeFontStyle): Boolean;
    procedure FindStyles;
    function InPixels(AUnits: Double; APointSize: Single): Single;
    function GetFamilyName: string;
    function GetPostScriptName: string;
    function GetHumanFriendlyName: string;
    function GetFileInfo: TTFFileInfo;
    function GetIsBold: Boolean;
    function GetIsFixedWidth: Boolean;
    function GetIsItalic: Boolean;
    function GetIsRegular: Boolean;
  public
    constructor Create(const AFilename: string);
    destructor Destroy; override;
    { in pixels, of the list's DPI; APointSize 0: in the font's units }
    function TextWidth(const AStr: UTF8String; const APointSize: Single): Single;
    { a capital's height, and how far below the line letters go, in pixels }
    function TextHeight(const AText: UTF8String; const APointSize: Single; out ADescender: Single): Single;
    property FileName: string read FFileName;
    property FamilyName: string read GetFamilyName;
    property PostScriptName: string read GetPostScriptName;
    property HumanFriendlyName: string read GetHumanFriendlyName;
    property FontData: TTFFileInfo read GetFileInfo;
    property StyleFlags: TTrueTypeFontStyles read FStyleFlags; { once the font has been read }
    property IsFixedWidth: Boolean read GetIsFixedWidth;
    property IsRegular: Boolean read GetIsRegular;
    property IsItalic: Boolean read GetIsItalic;
    property IsBold: Boolean read GetIsBold;
  end;
  TFPFontCacheItemArray = array of TFPFontCacheItem;

  EFontNotFound = class(Exception);

  TFPFontCacheList = class(TObject)
  private type
    TNameKind = (nkPostScript, nkHuman, nkFamily);
  private
    FBuildFontCacheIgnoresErrors: Boolean;
    FList: TObjectList;
    FSearchPath: TStringList;
    FDPI: Integer;
    procedure SearchForFonts(const AFolder: string);
    function Readable(AItem: TFPFontCacheItem): Boolean;
    function Named(AIndex: Integer; AKind: TNameKind; const AName: string): Boolean;
    function FindNamed(AKind: TNameKind; const AName: string): TFPFontCacheItem;
    procedure SetDPI(AValue: Integer);
  protected
    function DoFindPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean;
      out aBaseFont: TFPFontCacheItem): string;
    function GetCount: Integer; virtual;
    function GetItem(AIndex: Integer): TFPFontCacheItem; virtual;
    procedure SetItem(AIndex: Integer; AValue: TFPFontCacheItem); virtual;
  public
    constructor Create;
    destructor Destroy; override;
    { adds the .ttf and .otf files in SearchPath's folders and the folders in those }
    procedure BuildFontCache;
    { the item is then the list's }
    function Add(const AObject: TFPFontCacheItem): Integer;
    { the fonts' PostScript names }
    procedure AssignFontList(const AStrings: TStrings);
    procedure Clear;
    { a text file with a font file's name on each line }
    procedure LoadFromFile(const AFilename: string);
    procedure ReadStandardFonts;
    property Count: Integer read GetCount;
    function IndexOf(const AObject: TFPFontCacheItem): Integer;
    { the PostScript name of a font's bold or italic one; where there is none AFontName itself, or an EFontNotFound }
    function FindPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean): string;
    function GetPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean): string;
    { names in any case; nil (or -1): none }
    function Find(const AFontCacheItem: TFPFontCacheItem): Integer; overload;
    function Find(const AFamilyName: string; ABold: Boolean; AItalic: Boolean): TFPFontCacheItem; overload;
    function Find(const APostScriptName: string): TFPFontCacheItem; overload;
    function FindHumanFriendly(const AName: string): TFPFontCacheItem; overload;
    function FindFamily(const AFamilyName: string): TFPFontCacheItemArray; overload;
    { by any of its names }
    function FindFont(const AName: string): TFPFontCacheItem; overload;
    function PointSizeInPixels(const APointSize: Single): Single;
    property Items[AIndex: Integer]: TFPFontCacheItem read GetItem write SetItem; default;
    property SearchPath: TStringList read FSearchPath;
    property DPI: Integer read FDPI write SetDPI; { 96 }
    property BuildFontCacheIgnoresErrors: Boolean read FBuildFontCacheIgnoresErrors write FBuildFontCacheIgnoresErrors;
  end;

{ the program's list, made when first asked for }
function gTTFontCache: TFPFontCacheList;

implementation

resourcestring
  SNoSearchPath = 'No search path was defined';
  SNoFileName = 'The FileName property is empty, so we can''t load font data.';
  SMissingFile = 'The font file <%s> can''t be found.';
  SFontNotFound = 'The font <%s> can''t be found';

var
  TheCache: TFPFontCacheList;

function gTTFontCache: TFPFontCacheList;
begin
  if TheCache = nil then
    TheCache := TFPFontCacheList.Create;
  Result := TheCache;
end;

{ TFPFontCacheItem }

constructor TFPFontCacheItem.Create(const AFilename: string);
begin
  inherited Create;
  if AFilename = '' then
    raise ETTF.Create(SNoFileName);
  FFileName := AFilename;
  FStyleFlags := [fsRegular];
end;

destructor TFPFontCacheItem.Destroy;
begin
  FFileInfo.Free;
  inherited Destroy;
end;

function TFPFontCacheItem.GetFileInfo: TTFFileInfo;
begin
  if FFileInfo = nil then
  begin
    if not FileExists(FFileName) then
      raise ETTF.CreateFmt(SMissingFile, [FFileName]);
    Result := TTFFileInfo.Create;
    try
      Result.LoadFromFile(FFileName);
    except
      Result.Free;
      raise;
    end;
    FFileInfo := Result;
    FindStyles;
  end;
  Result := FFileInfo;
end;

{ A font's styles: its slant and fixed width as its tables say, the rest from its PostScript name. }
procedure TFPFontCacheItem.FindStyles;
const
  { (ExtraLight before the Light in it) }
  Names: array[0..7] of string = ('Bold', 'Condensed', 'ExtraLight', 'Light', 'Semibold', 'Medium', 'Black', 'Oblique');
  Styles: array[0..7] of TTrueTypeFontStyle = (fsBold, fsCondensed, fsExtraLight, fsLight, fsSemibold, fsMedium, fsBlack,
    fsItalic);
var
  S: string;
  I, P: Integer;
begin
  FStyleFlags := [fsRegular];
  if FFileInfo.PostScript.isFixedPitch > 0 then
    FStyleFlags := [fsFixedWidth];
  if FFileInfo.PostScript.ItalicAngle <> 0 then
    Include(FStyleFlags, fsItalic);
  S := FFileInfo.PostScriptName;
  for I := 0 to High(Names) do
  begin
    P := Pos(Names[I], S);
    if P > 0 then
    begin
      Include(FStyleFlags, Styles[I]);
      Delete(S, P, Length(Names[I]));
    end;
  end;
end;

function TFPFontCacheItem.Has(AStyle: TTrueTypeFontStyle): Boolean;
begin
  GetFileInfo;
  Result := AStyle in FStyleFlags;
end;

function TFPFontCacheItem.GetIsBold: Boolean;
begin
  Result := Has(fsBold);
end;

function TFPFontCacheItem.GetIsFixedWidth: Boolean;
begin
  Result := Has(fsFixedWidth);
end;

function TFPFontCacheItem.GetIsItalic: Boolean;
begin
  Result := Has(fsItalic);
end;

function TFPFontCacheItem.GetIsRegular: Boolean;
begin
  Result := Has(fsRegular);
end;

function TFPFontCacheItem.GetFamilyName: string;
begin
  Result := GetFileInfo.FamilyName;
end;

function TFPFontCacheItem.GetPostScriptName: string;
begin
  Result := GetFileInfo.PostScriptName;
end;

function TFPFontCacheItem.GetHumanFriendlyName: string;
begin
  Result := GetFileInfo.HumanFriendlyName;
end;

{ a point is a 72nd of an inch }
function TFPFontCacheItem.InPixels(AUnits: Double; APointSize: Single): Single;
var
  L: TFPFontCacheList;
begin
  L := FOwner;
  if L = nil then
    L := gTTFontCache;
  Result := 0;
  if FFileInfo.Head.UnitsPerEm > 0 then
    Result := AUnits * APointSize * L.DPI / (72 * FFileInfo.Head.UnitsPerEm);
end;

function TFPFontCacheItem.TextWidth(const AStr: UTF8String; const APointSize: Single): Single;
var
  B: TBytes;
  I, W: Integer;
begin
  GetFileInfo;
  W := 0;
  B := TEncoding.BigEndianUnicode.GetBytes(AStr);
  for I := 0 to Length(B) div 2 - 1 do
    Inc(W, FFileInfo.GetAdvanceWidth(FFileInfo.GetGlyphIndex(B[2 * I] * 256 + B[2 * I + 1])));
  if APointSize = 0 then
    Result := W
  else
    Result := InPixels(W, APointSize);
end;

function TFPFontCacheItem.TextHeight(const AText: UTF8String; const APointSize: Single; out ADescender: Single): Single;
begin
  GetFileInfo;
  Result := InPixels(FFileInfo.CapHeight, APointSize);
  ADescender := InPixels(Abs(FFileInfo.Descender), APointSize);
end;

{ TFPFontCacheList }

constructor TFPFontCacheList.Create;
begin
  inherited Create;
  FList := TObjectList.Create(True);
  FSearchPath := TStringList.Create;
  FDPI := 96;
end;

destructor TFPFontCacheList.Destroy;
begin
  FList.Free;
  FSearchPath.Free;
  inherited Destroy;
end;

function TFPFontCacheList.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TFPFontCacheList.GetItem(AIndex: Integer): TFPFontCacheItem;
begin
  Result := TFPFontCacheItem(FList[AIndex]);
end;

procedure TFPFontCacheList.SetItem(AIndex: Integer; AValue: TFPFontCacheItem);
begin
  FList[AIndex] := AValue;
end;

procedure TFPFontCacheList.SetDPI(AValue: Integer);
begin
  FDPI := AValue;
end;

function TFPFontCacheList.Add(const AObject: TFPFontCacheItem): Integer;
begin
  Result := FList.Add(AObject);
  AObject.FOwner := Self;
end;

procedure TFPFontCacheList.Clear;
begin
  FList.Clear;
end;

function TFPFontCacheList.IndexOf(const AObject: TFPFontCacheItem): Integer;
begin
  Result := FList.IndexOf(AObject);
end;

procedure TFPFontCacheList.AssignFontList(const AStrings: TStrings);
var
  I: Integer;
begin
  if AStrings = nil then
    Exit;
  AStrings.Clear;
  for I := 0 to Count - 1 do
    if Readable(Items[I]) then
      AStrings.Add(Items[I].PostScriptName);
end;

procedure TFPFontCacheList.LoadFromFile(const AFilename: string);
var
  L: TStringList;
  I: Integer;
begin
  L := TStringList.Create;
  try
    L.LoadFromFile(AFilename);
    for I := 0 to L.Count - 1 do
      Add(TFPFontCacheItem.Create(L[I]));
  finally
    L.Free;
  end;
end;

{ AFolder ends with a separator }
procedure TFPFontCacheList.SearchForFonts(const AFolder: string);
var
  R: TSearchRec;
  Ext: string;
begin
  if FindFirst(AFolder + AllFilesMask, faAnyFile, R) = 0 then
    try
      repeat
        if (R.Name = '.') or (R.Name = '..') then
          Continue;
        Ext := LowerCase(ExtractFileExt(R.Name));
        if R.Attr and faDirectory <> 0 then
          SearchForFonts(AFolder + R.Name + PathDelim)
        else if (Ext = '.ttf') or (Ext = '.otf') then
          Add(TFPFontCacheItem.Create(AFolder + R.Name));
      until FindNext(R) <> 0;
    finally
      FindClose(R);
    end;
end;

procedure TFPFontCacheList.BuildFontCache;
var
  I: Integer;
begin
  if FSearchPath.Count = 0 then
    raise ETTF.Create(SNoSearchPath);
  for I := 0 to FSearchPath.Count - 1 do
  begin
    FSearchPath[I] := SetDirSeparators(FSearchPath[I]);
    if DirectoryExists(FSearchPath[I]) then
      SearchForFonts(IncludeTrailingPathDelimiter(FSearchPath[I]));
  end;
end;

{$IFDEF UNIX}
{ fontconfig's folders: <dir>...</dir>, whose prefix may say what the folder is in }
procedure ReadFontsConf(const AFileName: string; AList: TStrings);
var
  L: TStringList;
  S, Tag, Dir: string;
  P, Q, E: Integer;
begin
  L := TStringList.Create;
  try
    L.LoadFromFile(AFileName);
    S := L.Text;
  finally
    L.Free;
  end;
  { without the comments }
  P := Pos('<!--', S);
  while P > 0 do
  begin
    Q := Pos('-->', S, P);
    if Q = 0 then
      Q := Length(S);
    Delete(S, P, Q + 3 - P);
    P := Pos('<!--', S);
  end;
  P := Pos('<dir', S);
  while P > 0 do
  begin
    Q := Pos('>', S, P);
    E := Pos('</dir>', S, P);
    if (Q = 0) or (E = 0) then
      Break;
    if (Q < E) and (S[P + 4] in ['>', ' ', #9, #10, #13]) then
    begin
      Tag := Copy(S, P, Q - P);
      Dir := Trim(Copy(S, Q + 1, E - Q - 1));
      if Pos('"xdg"', Tag) > 0 then
      begin
        if GetEnvironmentVariable('XDG_DATA_HOME') <> '' then
          Dir := IncludeTrailingPathDelimiter(GetEnvironmentVariable('XDG_DATA_HOME')) + Dir
        else
          Dir := '~/.local/share/' + Dir;
      end;
      if Copy(Dir, 1, 2) = '~/' then
        Dir := IncludeTrailingPathDelimiter(GetEnvironmentVariable('HOME')) + Copy(Dir, 3, MaxInt);
      if Dir <> '' then
        AList.Add(Dir);
    end;
    P := Pos('<dir', S, E);
  end;
end;
{$ENDIF}

procedure TFPFontCacheList.ReadStandardFonts;
{$IFDEF MSWINDOWS}
begin
  FSearchPath.Add(IncludeTrailingPathDelimiter(GetEnvironmentVariable('WINDIR')) + 'Fonts');
  if GetEnvironmentVariable('LOCALAPPDATA') <> '' then
    FSearchPath.Add(IncludeTrailingPathDelimiter(GetEnvironmentVariable('LOCALAPPDATA')) + 'Microsoft\Windows\Fonts');
  BuildFontCache;
end;
{$ELSE}
{$IFDEF UNIX}
const
  Conf: array[0..2] of string = ('/etc/fonts/fonts.conf', '/usr/local/etc/fonts/fonts.conf',
    '/usr/pkg/etc/fontconfig/fonts.conf');
var
  I, Before: Integer;
begin
  Before := FSearchPath.Count;
  for I := 0 to High(Conf) do
    if FileExists(Conf[I]) then
    begin
      ReadFontsConf(Conf[I], FSearchPath);
      Break;
    end;
  if FSearchPath.Count = Before then
  begin
    FSearchPath.Add('/usr/share/fonts');
    FSearchPath.Add('/usr/local/share/fonts');
    if GetEnvironmentVariable('HOME') <> '' then
      FSearchPath.Add(IncludeTrailingPathDelimiter(GetEnvironmentVariable('HOME')) + '.fonts');
  end;
  BuildFontCache;
end;
{$ELSE}
begin
  if FSearchPath.Count > 0 then
    BuildFontCache;
end;
{$ENDIF}
{$ENDIF}

{ reads the item's file; not Readable: it cannot be, and errors are to be ignored }
function TFPFontCacheList.Readable(AItem: TFPFontCacheItem): Boolean;
begin
  Result := True;
  if FBuildFontCacheIgnoresErrors then
    try
      AItem.GetFileInfo;
    except
      Result := False;
    end;
end;

function TFPFontCacheList.Named(AIndex: Integer; AKind: TNameKind; const AName: string): Boolean;
var
  Item: TFPFontCacheItem;
begin
  Item := Items[AIndex];
  Result := False;
  if Readable(Item) then
    case AKind of
      nkPostScript: Result := SameText(Item.PostScriptName, AName);
      nkHuman: Result := SameText(Item.HumanFriendlyName, AName);
      nkFamily: Result := SameText(Item.FamilyName, AName);
    end;
end;

function TFPFontCacheList.FindNamed(AKind: TNameKind; const AName: string): TFPFontCacheItem;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if Named(I, AKind, AName) then
      Exit(Items[I]);
  Result := nil;
end;

function TFPFontCacheList.Find(const APostScriptName: string): TFPFontCacheItem;
begin
  Result := FindNamed(nkPostScript, APostScriptName);
end;

function TFPFontCacheList.FindHumanFriendly(const AName: string): TFPFontCacheItem;
begin
  Result := FindNamed(nkHuman, AName);
end;

function TFPFontCacheList.FindFamily(const AFamilyName: string): TFPFontCacheItemArray;
var
  I, N: Integer;
begin
  N := 0;
  Result := nil;
  SetLength(Result, Count);
  for I := 0 to Count - 1 do
    if Named(I, nkFamily, AFamilyName) then
    begin
      Result[N] := Items[I];
      Inc(N);
    end;
  SetLength(Result, N);
end;

function TFPFontCacheList.Find(const AFamilyName: string; ABold: Boolean; AItalic: Boolean): TFPFontCacheItem;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if Named(I, nkFamily, AFamilyName) and (Items[I].IsBold = ABold) and (Items[I].IsItalic = AItalic) then
      Exit(Items[I]);
  Result := nil;
end;

{ the first one with that one's family and styles }
function TFPFontCacheList.Find(const AFontCacheItem: TFPFontCacheItem): Integer;
var
  Family: string;
begin
  Family := AFontCacheItem.FamilyName;
  for Result := 0 to Count - 1 do
    if Readable(Items[Result]) and (Items[Result].FamilyName = Family)
      and (Items[Result].StyleFlags = AFontCacheItem.StyleFlags) then
      Exit;
  Result := -1;
end;

function TFPFontCacheList.FindFont(const AName: string): TFPFontCacheItem;
begin
  Result := Find(AName);
  if Result = nil then
    Result := Find(AName, False, False);
  if Result = nil then
    Result := FindHumanFriendly(AName);
  if Result = nil then
    Result := FindNamed(nkFamily, AName);
end;

function TFPFontCacheList.DoFindPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean;
  out aBaseFont: TFPFontCacheItem): string;
var
  Item: TFPFontCacheItem;
begin
  Result := AFontName;
  aBaseFont := FindFont(AFontName);
  if aBaseFont = nil then
    Exit;
  Item := Find(aBaseFont.FamilyName, ABold, AItalic);
  if Item <> nil then
    Result := Item.PostScriptName;
end;

function TFPFontCacheList.FindPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean): string;
var
  Base: TFPFontCacheItem;
begin
  Result := DoFindPostScriptFontName(AFontName, ABold, AItalic, Base);
end;

function TFPFontCacheList.GetPostScriptFontName(const AFontName: string; ABold: Boolean; AItalic: Boolean): string;
var
  Base: TFPFontCacheItem;
  Missing: string;
begin
  Result := DoFindPostScriptFontName(AFontName, ABold, AItalic, Base);
  if (Result <> AFontName) or not (ABold or AItalic) then
    Exit;
  { AFontName may be the bold or italic one's own name }
  if (Base <> nil) and (Base.IsBold = ABold) and (Base.IsItalic = AItalic) then
    Exit;
  Missing := AFontName;
  if Base <> nil then
    Missing := Base.FamilyName;
  Missing := Missing + '-';
  if ABold then
    Missing := Missing + 'Bold';
  if AItalic then
    Missing := Missing + 'Italic';
  raise EFontNotFound.CreateFmt(SFontNotFound, [Missing]);
end;

function TFPFontCacheList.PointSizeInPixels(const APointSize: Single): Single;
begin
  Result := APointSize * DPI / 72;
end;

finalization
  TheCache.Free;
end.
