unit IOUtils;
{ gxPascal's RTL: Delphi's System.IOUtils -- TFile, TDirectory and TPath: whole files read and written, files and folders
  copied, moved, deleted and listed, parts of paths and the system's folders.  Written from Delphi's documentation.
  A text file without a mark at its start (BOM) is read as UTF-8. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types;

type
{$SCOPEDENUMS ON}
  TSearchOption = (soTopDirectoryOnly, soAllDirectories);
  { (the last two only where a system has them: Unix's links) }
  TFileAttribute = (faReadOnly, faHidden, faSystem, faDirectory, faArchive, faDevice, faNormal, faTemporary, faSparseFile,
    faReparsePoint, faCompressed, faOffline, faNotContentIndexed, faEncrypted, faSymLink);
  TFileMode = (fmCreateNew, fmCreate, fmOpen, fmOpenOrCreate, fmTruncate, fmAppend);
  TFileAccess = (faRead, faWrite, faReadWrite);
  TFileShare = (fsNone, fsRead, fsWrite, fsReadWrite);
{$SCOPEDENUMS OFF}
  TFileAttributes = set of TFileAttribute;

  TFilterPredicate = reference to function(const Path: string; const SearchRec: TSearchRec): Boolean;
  { Delphi's name for it inside TDirectory }
  TDirectoryWalkProc = reference to function(const Path: string; const FileInfo: TSearchRec): Boolean;

  TDirectory = record
  public
    class procedure Copy(const SourceDirName, DestDirName: string); static;
    class procedure CreateDirectory(const Path: string); static;
    class procedure Delete(const Path: string); overload; static;
    class procedure Delete(const Path: string; const Recursive: Boolean); overload; static;
    class function Exists(const Path: string; FollowLink: Boolean = True): Boolean; static;
    class function GetAttributes(const Path: string; FollowLink: Boolean = True): TFileAttributes; static;
    class procedure SetAttributes(const Path: string; const Attributes: TFileAttributes); static;
    class function GetCreationTime(const Path: string): TDateTime; static;
    class function GetCreationTimeUtc(const Path: string): TDateTime; static;
    class procedure SetCreationTime(const Path: string; const CreationTime: TDateTime); static;
    class procedure SetCreationTimeUtc(const Path: string; const CreationTime: TDateTime); static;
    class function GetLastAccessTime(const Path: string): TDateTime; static;
    class function GetLastAccessTimeUtc(const Path: string): TDateTime; static;
    class procedure SetLastAccessTime(const Path: string; const LastAccessTime: TDateTime); static;
    class procedure SetLastAccessTimeUtc(const Path: string; const LastAccessTime: TDateTime); static;
    class function GetLastWriteTime(const Path: string): TDateTime; static;
    class function GetLastWriteTimeUtc(const Path: string): TDateTime; static;
    class procedure SetLastWriteTime(const Path: string; const LastWriteTime: TDateTime); static;
    class procedure SetLastWriteTimeUtc(const Path: string; const LastWriteTime: TDateTime); static;
    class function GetCurrentDirectory: string; static;
    class procedure SetCurrentDirectory(const Path: string); static;
    class function GetLogicalDrives: TStringDynArray; static;
    class function GetDirectories(const Path: string): TStringDynArray; overload; static;
    class function GetDirectories(const Path: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetDirectories(const Path, SearchPattern: string): TStringDynArray; overload; static;
    class function GetDirectories(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetDirectories(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray; overload; static;
    class function GetDirectories(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetDirectories(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFiles(const Path: string): TStringDynArray; overload; static;
    class function GetFiles(const Path: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFiles(const Path, SearchPattern: string): TStringDynArray; overload; static;
    class function GetFiles(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFiles(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray; overload; static;
    class function GetFiles(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFiles(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path: string): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path, SearchPattern: string): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetFileSystemEntries(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray; overload; static;
    class function GetDirectoryRoot(const Path: string): string; static;
    class function GetParent(const Path: string): string; static;
    class function IsEmpty(const Path: string): Boolean; static;
    class function IsRelativePath(const Path: string): Boolean; static;
    class procedure Move(const SourceDirName, DestDirName: string); static;
  end;

  TPath = record
  private
    class function GetAltDirectorySeparatorChar: Char; static;
    class function GetDirectorySeparatorChar: Char; static;
    class function GetExtensionSeparatorChar: Char; static;
    class function GetPathSeparator: Char; static;
    class function GetVolumeSeparatorChar: Char; static;
  public
    class function ChangeExtension(const Path, Extension: string): string; static;
    class function Combine(const Path1, Path2: string; const ValidateParams: Boolean = True): string; overload; static;
    class function Combine(const Path1, Path2, Path3: string; const ValidateParams: Boolean = True): string; overload; static;
    class function Combine(const Path1, Path2, Path3, Path4: string; const ValidateParams: Boolean = True): string; overload; static;
    class function Combine(const Paths: array of string; const ValidateParams: Boolean = True): string; overload; static;
    class function DriveExists(const Path: string): Boolean; static;
    class function GetAppPath: string; static;
    class function GetAttributes(const Path: string; FollowLink: Boolean = True): TFileAttributes; static;
    class procedure SetAttributes(const Path: string; const Attributes: TFileAttributes); static;
    class function GetDesktopPath: string; static;
    class function GetDirectoryName(FileName: string): string; static;
    class function GetExtendedPrefix(const Path: string): string; static;
    class function GetExtension(const FileName: string): string; static;
    class function GetFileName(const FileName: string): string; static;
    class function GetFileNameWithoutExtension(const FileName: string): string; static;
    class function GetFullPath(const Path: string): string; static;
    class function GetGUIDFileName(const UseSeparator: Boolean = False): string; static;
    class function GetInvalidFileNameChars: TCharArray; static;
    class function GetInvalidPathChars: TCharArray; static;
    class function GetLibraryPath: string; static;
    class function GetPathRoot(const Path: string): string; static;
    class function GetRandomFileName: string; static;
    class function GetTempFileName: string; static;
    class function GetTempPath: string; static;
    class function GetHomePath: string; static;
    class function GetDocumentsPath: string; static;
    class function GetSharedDocumentsPath: string; static;
    class function GetPicturesPath: string; static;
    class function GetSharedPicturesPath: string; static;
    class function GetCameraPath: string; static;
    class function GetMusicPath: string; static;
    class function GetSharedMusicPath: string; static;
    class function GetMoviesPath: string; static;
    class function GetSharedMoviesPath: string; static;
    class function GetDownloadsPath: string; static;
    class function GetSharedDownloadsPath: string; static;
    class function GetPublicPath: string; static;
    class function GetCachePath: string; static;
    class function HasExtension(const Path: string): Boolean; static;
    class function HasValidFileNameChars(const FileName: string; const UseWildcards: Boolean): Boolean; static;
    class function HasValidPathChars(const Path: string; const UseWildcards: Boolean): Boolean; static;
    class function IsDriveRooted(const Path: string): Boolean; static;
    class function IsExtendedPrefixed(const Path: string): Boolean; static;
    class function IsPathRooted(const Path: string): Boolean; static;
    class function IsRelativePath(const Path: string): Boolean; static;
    class function IsUNCPath(const Path: string): Boolean; static;
    class function IsUNCRooted(const Path: string): Boolean; static;
    class function IsValidFileNameChar(const AChar: Char): Boolean; static;
    class function IsValidPathChar(const AChar: Char): Boolean; static;
    class function MatchesPattern(const FileName, Pattern: string; const CaseSensitive: Boolean): Boolean; static;
    class property AltDirectorySeparatorChar: Char read GetAltDirectorySeparatorChar;
    class property DirectorySeparatorChar: Char read GetDirectorySeparatorChar;
    class property ExtensionSeparatorChar: Char read GetExtensionSeparatorChar;
    class property PathSeparator: Char read GetPathSeparator;
    class property VolumeSeparatorChar: Char read GetVolumeSeparatorChar;
  end;

  TFile = record
  public
    class procedure AppendAllText(const Path, Contents: string); overload; static;
    class procedure AppendAllText(const Path, Contents: string; const Encoding: TEncoding); overload; static;
    class function AppendText(const Path: string): TStreamWriter; static;
    class procedure Copy(const SourceFileName, DestFileName: string); overload; static;
    class procedure Copy(const SourceFileName, DestFileName: string; const Overwrite: Boolean); overload; static;
    class function Create(const Path: string): TFileStream; overload; static;
    class function Create(const Path: string; const BufferSize: Integer): TFileStream; overload; static;
    class function CreateText(const Path: string): TStreamWriter; static;
    class procedure Delete(const Path: string); static;
    class function Exists(const Path: string; FollowLink: Boolean = True): Boolean; static;
    class function FileAttributesToInteger(const Attributes: TFileAttributes): Integer; static;
    class function IntegerToFileAttributes(const Attributes: Integer): TFileAttributes; static;
    class function GetAttributes(const Path: string; FollowLink: Boolean = True): TFileAttributes; static;
    class procedure SetAttributes(const Path: string; const Attributes: TFileAttributes); static;
    class function GetCreationTime(const Path: string): TDateTime; static;
    class function GetCreationTimeUtc(const Path: string): TDateTime; static;
    class procedure SetCreationTime(const Path: string; const CreationTime: TDateTime); static;
    class procedure SetCreationTimeUtc(const Path: string; const CreationTime: TDateTime); static;
    class function GetLastAccessTime(const Path: string): TDateTime; static;
    class function GetLastAccessTimeUtc(const Path: string): TDateTime; static;
    class procedure SetLastAccessTime(const Path: string; const LastAccessTime: TDateTime); static;
    class procedure SetLastAccessTimeUtc(const Path: string; const LastAccessTime: TDateTime); static;
    class function GetLastWriteTime(const Path: string): TDateTime; static;
    class function GetLastWriteTimeUtc(const Path: string): TDateTime; static;
    class procedure SetLastWriteTime(const Path: string; const LastWriteTime: TDateTime); static;
    class procedure SetLastWriteTimeUtc(const Path: string; const LastWriteTime: TDateTime); static;
    class function GetSize(const Path: string): Int64; static;
    class procedure Move(SourceFileName, DestFileName: string); static;
    class function Open(const Path: string; const Mode: TFileMode): TFileStream; overload; static;
    class function Open(const Path: string; const Mode: TFileMode; const Access: TFileAccess): TFileStream; overload; static;
    class function Open(const Path: string; const Mode: TFileMode; const Access: TFileAccess; const Share: TFileShare): TFileStream; overload; static;
    class function OpenRead(const Path: string): TFileStream; static;
    class function OpenText(const Path: string): TStreamReader; static;
    class function OpenWrite(const Path: string): TFileStream; static;
    class function ReadAllBytes(const Path: string): TBytes; static;
    class function ReadAllLines(const Path: string): TStringDynArray; overload; static;
    class function ReadAllLines(const Path: string; const Encoding: TEncoding): TStringDynArray; overload; static;
    class function ReadAllText(const Path: string): string; overload; static;
    class function ReadAllText(const Path: string; const Encoding: TEncoding): string; overload; static;
    class procedure Replace(const SourceFileName, DestinationFileName, DestinationBackupFileName: string); overload; static;
    class procedure Replace(SourceFileName, DestinationFileName, DestinationBackupFileName: string; const IgnoreMetadataErrors: Boolean); overload; static;
    class procedure WriteAllBytes(const Path: string; const Bytes: TBytes); static;
    class procedure WriteAllLines(const Path: string; const Contents: TStringDynArray); overload; static;
    class procedure WriteAllLines(const Path: string; const Contents: TStringDynArray; const Encoding: TEncoding); overload; static;
    class procedure WriteAllText(const Path, Contents: string); overload; static;
    class procedure WriteAllText(const Path, Contents: string; const Encoding: TEncoding); overload; static;
  end;

implementation

uses
  Masks;

type
  TTimes = array[0..2] of Int64;

function np_io_info(Name: PChar; Times: Pointer; var Size: Int64; var Attr: LongInt): LongInt; external;
function np_io_settime(Name: PChar; Which: LongInt; Ms: Int64): LongInt; external;
function np_io_setattr(Name: PChar; Attr: LongInt): LongInt; external;
function np_io_local(Ms: Int64; ToUtc: LongInt): Int64; external;
function np_io_copy(Source, Dest: PChar; Overwrite: LongInt): LongInt; external;
function np_io_folder(Which: LongInt): string; external;

const
  LinkBit = $400;
  { the milliseconds of a day, and the days to 1 January 1970 }
  DayMs = 86400000.0;
  Day1970 = 25569.0;

{ what goes wrong }

procedure Needs(const Path: string);
begin
  if Trim(Path) = '' then
    raise EArgumentException.Create('Path is empty');
end;

procedure NoFile(const Path: string);
begin
  raise EFileNotFoundException.CreateFmt('The specified file was not found: %s', [Path]);
end;

procedure NoDirectory(const Path: string);
begin
  raise EDirectoryNotFoundException.CreateFmt('The specified path was not found: %s', [Path]);
end;

procedure Fail(Code: Integer; const Path: string);
var
  E: EInOutError;
begin
  E := EInOutError.CreateFmt('%s: %s', [SysErrorMessage(Code), Path]);
  E.ErrorCode := Code;
  raise E;
end;

{ a path without its separators at the end, for the system's calls }
function Bare(const Path: string): string;
begin
  Result := ExcludeTrailingPathDelimiter(Path);
{$IFDEF MSWINDOWS}
  if (Length(Result) = 2) and (Result[2] = ':') then
    Result := Path;
{$ENDIF}
end;

function Info(const Path: string; out Times: TTimes; out Size: Int64; out Attr: LongInt): Boolean;
var
  T: TTimes;
  S: Int64;
  A: LongInt;
begin
  S := 0;
  A := 0;
  T[0] := 0;
  T[1] := 0;
  T[2] := 0;
  Result := np_io_info(PChar(Bare(Path)), @T, S, A) = 0;
  Times := T;
  Size := S;
  Attr := A;
end;

function AttrOf(const Path: string): LongInt;
var
  T: TTimes;
  S: Int64;
begin
  if not Info(Path, T, S, Result) then
    Result := -1;
end;

function TimeOf(const Path: string; Which: Integer; Utc: Boolean): TDateTime;
var
  T: TTimes;
  S: Int64;
  A: LongInt;
begin
  Needs(Path);
  if not Info(Path, T, S, A) then
    NoFile(Path);
  if Utc then
    Result := T[Which] / DayMs + Day1970
  else
    Result := np_io_local(T[Which], 0) / DayMs + Day1970;
end;

procedure SetTimeOf(const Path: string; Which: Integer; const Value: TDateTime; Utc: Boolean);
var
  Ms: Int64;
  E: Integer;
begin
  Needs(Path);
  if AttrOf(Path) < 0 then
    NoFile(Path);
  Ms := Round((Double(Value) - Day1970) * DayMs);
  if not Utc then
    Ms := np_io_local(Ms, 1);
  E := np_io_settime(PChar(Bare(Path)), Which, Ms);
  if E <> 0 then
    Fail(E, Path);
end;

const
  Bits: array[TFileAttribute] of LongInt = ($1, $2, $4, $10, $20, $40, $80, $100, $200, $400, $800, $1000, $2000, $4000, $0);

function ToAttributes(A: LongInt): TFileAttributes;
var
  F: TFileAttribute;
begin
  Result := [];
  for F := Low(TFileAttribute) to High(TFileAttribute) do
    if A and Bits[F] <> 0 then
      Include(Result, F);
{$IFNDEF MSWINDOWS}
  if A and LinkBit <> 0 then
  begin
    Exclude(Result, TFileAttribute.faReparsePoint);
    Include(Result, TFileAttribute.faSymLink);
  end;
{$ENDIF}
end;

function FromAttributes(const A: TFileAttributes): LongInt;
var
  F: TFileAttribute;
begin
  Result := 0;
  for F := Low(TFileAttribute) to High(TFileAttribute) do
    if F in A then
      Result := Result or Bits[F];
end;

function AttributesOf(const Path: string): TFileAttributes;
var
  A: LongInt;
begin
  Needs(Path);
  A := AttrOf(Path);
  if A < 0 then
    NoFile(Path);
  Result := ToAttributes(A);
end;

procedure SetAttributesOf(const Path: string; const Attributes: TFileAttributes);
var
  E: Integer;
begin
  Needs(Path);
  if AttrOf(Path) < 0 then
    NoFile(Path);
  E := np_io_setattr(PChar(Bare(Path)), FromAttributes(Attributes));
  if E <> 0 then
    Fail(E, Path);
end;

{ paths }

function IsSep(C: Char): Boolean;
begin
{$IFDEF MSWINDOWS}
  Result := (C = '\') or (C = '/');
{$ELSE}
  Result := C = PathDelim;
{$ENDIF}
end;

function Joined(const Path1, Path2: string): string;
begin
  if (Path1 = '') or TPath.IsPathRooted(Path2) then
    Result := Path2
  else if Path2 = '' then
    Result := Path1
  else if IsSep(Path1[Length(Path1)])
{$IFDEF MSWINDOWS}
    or (Path1[Length(Path1)] = ':')
{$ENDIF}
  then
    Result := Path1 + Path2
  else
    Result := Path1 + PathDelim + Path2;
end;

{ how long the root of Path is: C:\, C:, \\server\share, / }
function RootLength(const Path: string): Integer;
{$IFDEF MSWINDOWS}
var
  N: Integer;
{$ENDIF}
begin
  Result := 0;
  if Path = '' then
    Exit;
{$IFDEF MSWINDOWS}
  if (Length(Path) >= 2) and (Path[2] = ':') and (Path[1] in ['A'..'Z', 'a'..'z']) then
  begin
    Result := 2;
    if (Length(Path) >= 3) and IsSep(Path[3]) then
      Result := 3;
    Exit;
  end;
  if (Length(Path) >= 2) and IsSep(Path[1]) and IsSep(Path[2]) then
  begin
    { server and share }
    Result := 2;
    N := 0;
    while Result < Length(Path) do
    begin
      if IsSep(Path[Result + 1]) then
      begin
        Inc(N);
        if N = 2 then
          Exit;
      end;
      Inc(Result);
    end;
    Exit;
  end;
{$ENDIF}
  if IsSep(Path[1]) then
    Result := 1;
end;

class function TPath.GetAltDirectorySeparatorChar: Char;
begin
  Result := '/';
end;

class function TPath.GetDirectorySeparatorChar: Char;
begin
  Result := PathDelim;
end;

class function TPath.GetExtensionSeparatorChar: Char;
begin
  Result := '.';
end;

class function TPath.GetPathSeparator: Char;
begin
{$IFDEF MSWINDOWS}
  Result := ';';
{$ELSE}
  Result := ':';
{$ENDIF}
end;

class function TPath.GetVolumeSeparatorChar: Char;
begin
{$IFDEF UNIX}
  Result := #0;
{$ELSE}
  Result := ':';
{$ENDIF}
end;

class function TPath.ChangeExtension(const Path, Extension: string): string;
var
  E: string;
  N: Integer;
begin
  if Path = '' then
    Exit('');
  N := Length(TPath.GetExtension(Path));
  if (N = 0) and (Path[Length(Path)] = '.') then
    N := 1;
  E := Extension;
  if (E <> '') and (E[1] <> '.') then
    E := '.' + E;
  Result := System.Copy(Path, 1, Length(Path) - N) + E;
end;

class function TPath.Combine(const Path1, Path2: string; const ValidateParams: Boolean): string;
begin
  if ValidateParams and (not HasValidPathChars(Path1, True) or not HasValidPathChars(Path2, True)) then
    raise EArgumentException.Create('Invalid characters in path');
  Result := Joined(Path1, Path2);
end;

class function TPath.Combine(const Path1, Path2, Path3: string; const ValidateParams: Boolean): string;
begin
  Result := Combine(Combine(Path1, Path2, ValidateParams), Path3, ValidateParams);
end;

class function TPath.Combine(const Path1, Path2, Path3, Path4: string; const ValidateParams: Boolean): string;
begin
  Result := Combine(Combine(Path1, Path2, Path3, ValidateParams), Path4, ValidateParams);
end;

class function TPath.Combine(const Paths: array of string; const ValidateParams: Boolean): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to High(Paths) do
    Result := Combine(Result, Paths[I], ValidateParams);
end;

class function TPath.DriveExists(const Path: string): Boolean;
begin
{$IFDEF MSWINDOWS}
  Result := IsDriveRooted(Path) and (AttrOf(System.Copy(Path, 1, 2) + '\') >= 0);
{$ELSE}
  Result := False;
{$ENDIF}
end;

class function TPath.GetAppPath: string;
begin
  Result := ExcludeTrailingPathDelimiter(ExtractFilePath(ParamStr(0)));
end;

class function TPath.GetLibraryPath: string;
begin
{$IFDEF MSWINDOWS}
  Result := GetAppPath;
{$ELSE}
  Result := np_io_folder(7);
{$ENDIF}
end;

class function TPath.GetDesktopPath: string;
begin
  Result := Joined(np_io_folder(8), 'Desktop');
end;

class function TPath.GetAttributes(const Path: string; FollowLink: Boolean): TFileAttributes;
begin
  Result := AttributesOf(Path);
end;

class procedure TPath.SetAttributes(const Path: string; const Attributes: TFileAttributes);
begin
  SetAttributesOf(Path, Attributes);
end;

class function TPath.GetDirectoryName(FileName: string): string;
var
  I, Root: Integer;
begin
  Root := RootLength(FileName);
  I := Length(FileName);
  while (I > Root) and not IsSep(FileName[I]) do
    Dec(I);
  while (I > Root) and IsSep(FileName[I]) do
    Dec(I);
  { a root has none }
  if Length(FileName) = Root then
    Result := ''
  else
    Result := System.Copy(FileName, 1, I);
end;

class function TPath.GetExtendedPrefix(const Path: string): string;
begin
  Result := '';
{$IFDEF MSWINDOWS}
  if Pos('\\?\UNC\', Path) = 1 then
    Result := '\\?\UNC\'
  else if Pos('\\?\', Path) = 1 then
    Result := '\\?\';
{$ENDIF}
end;

class function TPath.GetExtension(const FileName: string): string;
var
  I: Integer;
begin
  I := Length(FileName);
  while (I > 0) and (FileName[I] <> '.') and not IsSep(FileName[I]) and (FileName[I] <> VolumeSeparatorChar) do
    Dec(I);
  if (I > 0) and (FileName[I] = '.') and (I < Length(FileName)) then
    Result := System.Copy(FileName, I, MaxInt)
  else
    Result := '';
end;

class function TPath.GetFileName(const FileName: string): string;
var
  I: Integer;
begin
  I := Length(FileName);
  while (I > 0) and not IsSep(FileName[I]) and ((FileName[I] <> VolumeSeparatorChar) or (I <> 2)) do
    Dec(I);
  Result := System.Copy(FileName, I + 1, MaxInt);
end;

class function TPath.GetFileNameWithoutExtension(const FileName: string): string;
var
  I: Integer;
begin
  Result := GetFileName(FileName);
  I := Length(Result);
  while (I > 0) and (Result[I] <> '.') do
    Dec(I);
  if I > 0 then
    SetLength(Result, I - 1);
end;

class function TPath.GetFullPath(const Path: string): string;
begin
  Needs(Path);
  Result := ExpandFileName(Path);
end;

class function TPath.GetGUIDFileName(const UseSeparator: Boolean): string;
var
  G: TGUID;
begin
  CreateGUID(G);
  Result := System.Copy(GUIDToString(G), 2, 36);
  if not UseSeparator then
    Result := StringReplace(Result, '-', '', [rfReplaceAll]);
end;

{$IFDEF UNIX}
const
  BadPath = '';
  BadName = '/~';
{$ELSE}
const
  BadPath = '"<>|';
  BadName = '"*/:<>?\|';
{$ENDIF}

function WithControls(const S: string): TCharArray;
var
  I, N: Integer;
begin
{$IFDEF UNIX}
  N := 1;
{$ELSE}
  N := 32;
{$ENDIF}
  SetLength(Result, N + Length(S));
  for I := 0 to N - 1 do
    Result[I] := Chr(I);
  for I := 1 to Length(S) do
    Result[N + I - 1] := S[I];
end;

class function TPath.GetInvalidFileNameChars: TCharArray;
begin
{$IFDEF UNIX}
  Result := WithControls('/');
{$ELSE}
  Result := WithControls(BadName);
{$ENDIF}
end;

class function TPath.GetInvalidPathChars: TCharArray;
begin
  Result := WithControls(BadPath);
end;

class function TPath.GetPathRoot(const Path: string): string;
begin
  Result := System.Copy(Path, 1, RootLength(Path));
end;

class function TPath.GetRandomFileName: string;
const
  Signs = 'abcdefghijklmnopqrstuvwxyz0123456789';
var
  I, N: Integer;
  G: TGUID;
  B: array[0..15] of Byte;
begin
  CreateGUID(G);
  Move(G, B, 16);
  Result := '';
  N := 0;
  for I := 0 to 11 do
  begin
    if I = 8 then
      Result := Result + '.'
    else
      { (two of a GUID's bytes are not random) }
      Result := Result + Signs[(B[N] + B[15 - N] * 7) mod 36 + 1];
    Inc(N);
    if N = 6 then
      N := 9;
  end;
end;

class function TPath.GetTempPath: string;
begin
  Result := IncludeTrailingPathDelimiter(GetTempDir);
end;

class function TPath.GetTempFileName: string;
begin
  repeat
    Result := GetTempPath + 'tmp' + System.Copy(GetRandomFileName, 1, 5) + '.tmp';
  until AttrOf(Result) < 0;
  { it is there from now on, empty }
  TFile.WriteAllBytes(Result, nil);
end;

class function TPath.GetHomePath: string;
begin
{$IFDEF MSWINDOWS}
  Result := np_io_folder(5);
{$ELSE}
  Result := np_io_folder(8);
{$ENDIF}
end;

class function TPath.GetDocumentsPath: string;
begin
  Result := np_io_folder(0);
end;

class function TPath.GetSharedDocumentsPath: string;
begin
  Result := np_io_folder(0);
end;

class function TPath.GetPicturesPath: string;
begin
  Result := np_io_folder(1);
end;

class function TPath.GetSharedPicturesPath: string;
begin
  Result := np_io_folder(1);
end;

class function TPath.GetCameraPath: string;
begin
  Result := np_io_folder(1);
end;

class function TPath.GetMusicPath: string;
begin
  Result := np_io_folder(2);
end;

class function TPath.GetSharedMusicPath: string;
begin
  Result := np_io_folder(2);
end;

class function TPath.GetMoviesPath: string;
begin
  Result := np_io_folder(3);
end;

class function TPath.GetSharedMoviesPath: string;
begin
  Result := np_io_folder(3);
end;

class function TPath.GetDownloadsPath: string;
begin
  Result := np_io_folder(4);
end;

class function TPath.GetSharedDownloadsPath: string;
begin
  Result := np_io_folder(4);
end;

class function TPath.GetPublicPath: string;
begin
  Result := np_io_folder(6);
end;

class function TPath.GetCachePath: string;
begin
  Result := np_io_folder(9);
end;

class function TPath.HasExtension(const Path: string): Boolean;
begin
  Result := GetExtension(Path) <> '';
end;

class function TPath.HasValidFileNameChars(const FileName: string; const UseWildcards: Boolean): Boolean;
var
  I: Integer;
begin
  for I := 1 to Length(FileName) do
    if not IsValidFileNameChar(FileName[I]) and not (UseWildcards and (FileName[I] in ['*', '?'])) then
      Exit(False);
  Result := True;
end;

class function TPath.HasValidPathChars(const Path: string; const UseWildcards: Boolean): Boolean;
var
  I, From: Integer;
begin
  From := Length(GetExtendedPrefix(Path)) + 1;
  for I := From to Length(Path) do
    if not IsValidPathChar(Path[I]) or (not UseWildcards and (Path[I] in ['*', '?'])) then
      Exit(False);
  Result := True;
end;

class function TPath.IsDriveRooted(const Path: string): Boolean;
begin
{$IFDEF MSWINDOWS}
  Result := (Length(Path) >= 2) and (Path[2] = ':') and (Path[1] in ['A'..'Z', 'a'..'z']);
{$ELSE}
  Result := False;
{$ENDIF}
end;

class function TPath.IsExtendedPrefixed(const Path: string): Boolean;
begin
  Result := GetExtendedPrefix(Path) <> '';
end;

class function TPath.IsPathRooted(const Path: string): Boolean;
begin
  Result := RootLength(Path) > 0;
end;

class function TPath.IsRelativePath(const Path: string): Boolean;
begin
{$IFDEF MSWINDOWS}
  Result := (Path <> '') and not IsSep(Path[1]) and not ((Length(Path) > 1) and (Path[2] = ':'));
{$ELSE}
  Result := (Path <> '') and not IsSep(Path[1]);
{$ENDIF}
end;

class function TPath.IsUNCRooted(const Path: string): Boolean;
begin
{$IFDEF MSWINDOWS}
  Result := (Length(Path) >= 3) and IsSep(Path[1]) and IsSep(Path[2]) and not IsSep(Path[3]);
{$ELSE}
  Result := False;
{$ENDIF}
end;

class function TPath.IsUNCPath(const Path: string): Boolean;
begin
  Result := IsUNCRooted(Path);
end;

class function TPath.IsValidFileNameChar(const AChar: Char): Boolean;
begin
{$IFDEF UNIX}
  Result := (AChar <> #0) and (AChar <> '/');
{$ELSE}
  Result := (AChar >= ' ') and (Pos(AChar, BadName) = 0);
{$ENDIF}
end;

class function TPath.IsValidPathChar(const AChar: Char): Boolean;
begin
{$IFDEF UNIX}
  Result := AChar <> #0;
{$ELSE}
  Result := (AChar >= ' ') and (Pos(AChar, BadPath) = 0);
{$ENDIF}
end;

class function TPath.MatchesPattern(const FileName, Pattern: string; const CaseSensitive: Boolean): Boolean;
begin
  Result := (Pattern = '*') or (Pattern = '*.*') or MatchesMask(FileName, Pattern, CaseSensitive);
end;

{ folders }

{ what is in Path; What: 1 folders, 2 files }
function Listed(const Path, Pattern: string; Option: TSearchOption; const Predicate: TFilterPredicate; What: Integer): TStringDynArray;
var
  N: Integer;
  Found: TStringDynArray;
  Strict: Boolean;

  procedure Walk(const Dir: string);
  var
    R: TSearchRec;
    Full: string;
    IsDir, Want: Boolean;
  begin
    if FindFirst(Joined(Dir, {$IFDEF TOS}'*.*'{$ELSE}'*'{$ENDIF}), faAnyFile, R) <> 0 then
      Exit;
    try
      repeat
        if (R.Name = '.') or (R.Name = '..') or (R.Attr and faVolumeId <> 0) then
          Continue;
        Full := Joined(Dir, R.Name);
        IsDir := R.Attr and faDirectory <> 0;
        if IsDir then
          Want := What and 1 <> 0
        else
          Want := What and 2 <> 0;
        if Want and TPath.MatchesPattern(R.Name, Pattern, Strict) and (not Assigned(Predicate) or Predicate(Dir, R)) then
        begin
          if N = Length(Found) then
            SetLength(Found, N * 2 + 16);
          Found[N] := Full;
          Inc(N);
        end;
        { (a link to a folder is not followed: it could lead back) }
        if IsDir and (Option = TSearchOption.soAllDirectories) and (AttrOf(Full) and LinkBit = 0) then
          Walk(Full);
      until FindNext(R) <> 0;
    finally
      FindClose(R);
    end;
  end;

begin
  Needs(Path);
  if not DirectoryExists(Bare(Path)) then
    NoDirectory(Path);
{$IFDEF UNIX}
  Strict := True;
{$ELSE}
  Strict := False;
{$ENDIF}
  N := 0;
  Found := nil;
  Walk(Path);
  SetLength(Found, N);
  Result := Found;
end;

{ one file or link gone }
procedure Gone(const Path: string);
var
  A: LongInt;
begin
  A := AttrOf(Path);
{$IFDEF MSWINDOWS}
  if (A >= 0) and (A and faReadOnly <> 0) then
    np_io_setattr(PChar(Path), A and not faReadOnly);
  if (A >= 0) and (A and faDirectory <> 0) then
  begin
    { a link to a folder: the link }
    if not RemoveDir(Path) then
      Fail(GetLastOSError, Path);
    Exit;
  end;
{$ENDIF}
  if not DeleteFile(Path) then
    Fail(GetLastOSError, Path);
end;

procedure GoneWithAll(const Path: string);
var
  S: string;
  A: LongInt;
begin
  for S in Listed(Path, '*', TSearchOption.soTopDirectoryOnly, nil, 3) do
  begin
    A := AttrOf(S);
    if (A >= 0) and (A and faDirectory <> 0) and (A and LinkBit = 0) then
      GoneWithAll(S)
    else
      Gone(S);
  end;
  if not RemoveDir(Bare(Path)) then
    Fail(GetLastOSError, Path);
end;

procedure CopyAll(const Source, Dest: string);
var
  S, D: string;
  A, E: LongInt;
begin
  if not ForceDirectories(Bare(Dest)) then
    Fail(GetLastOSError, Dest);
  for S in Listed(Source, '*', TSearchOption.soTopDirectoryOnly, nil, 3) do
  begin
    D := Joined(Dest, TPath.GetFileName(S));
    A := AttrOf(S);
    if (A >= 0) and (A and faDirectory <> 0) then
    begin
      if A and LinkBit = 0 then
        CopyAll(S, D);
    end
    else
    begin
      E := np_io_copy(PChar(S), PChar(D), 1);
      if E <> 0 then
        Fail(E, S);
    end;
  end;
end;

class procedure TDirectory.Copy(const SourceDirName, DestDirName: string);
var
  S, D: string;
begin
  Needs(SourceDirName);
  Needs(DestDirName);
  if not DirectoryExists(Bare(SourceDirName)) then
    NoDirectory(SourceDirName);
  S := IncludeTrailingPathDelimiter(ExpandFileName(SourceDirName));
  D := IncludeTrailingPathDelimiter(ExpandFileName(DestDirName));
  if Pos(S, D) = 1 then
    raise EInOutError.Create('A folder cannot be copied into itself');
  CopyAll(SourceDirName, DestDirName);
end;

class procedure TDirectory.CreateDirectory(const Path: string);
begin
  Needs(Path);
  if not DirectoryExists(Bare(Path)) and not ForceDirectories(Bare(Path)) then
    Fail(GetLastOSError, Path);
end;

class procedure TDirectory.Delete(const Path: string);
begin
  TDirectory.Delete(Path, False);
end;

class procedure TDirectory.Delete(const Path: string; const Recursive: Boolean);
begin
  Needs(Path);
  if not DirectoryExists(Bare(Path)) then
    NoDirectory(Path);
  if Recursive and (AttrOf(Path) and LinkBit = 0) then
    GoneWithAll(Path)
  else if not IsEmpty(Path) and (AttrOf(Path) and LinkBit = 0) then
    raise EInOutError.Create('The specified directory is not empty')
  else if AttrOf(Path) and LinkBit <> 0 then
    Gone(Bare(Path))
  else if not RemoveDir(Bare(Path)) then
    Fail(GetLastOSError, Path);
end;

class function TDirectory.Exists(const Path: string; FollowLink: Boolean): Boolean;
begin
  Result := (Path <> '') and DirectoryExists(Bare(Path));
end;

class function TDirectory.GetAttributes(const Path: string; FollowLink: Boolean): TFileAttributes;
begin
  Result := AttributesOf(Path);
end;

class procedure TDirectory.SetAttributes(const Path: string; const Attributes: TFileAttributes);
begin
  SetAttributesOf(Path, Attributes);
end;

class function TDirectory.GetCreationTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 0, False);
end;

class function TDirectory.GetCreationTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 0, True);
end;

class procedure TDirectory.SetCreationTime(const Path: string; const CreationTime: TDateTime);
begin
  SetTimeOf(Path, 0, CreationTime, False);
end;

class procedure TDirectory.SetCreationTimeUtc(const Path: string; const CreationTime: TDateTime);
begin
  SetTimeOf(Path, 0, CreationTime, True);
end;

class function TDirectory.GetLastAccessTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 1, False);
end;

class function TDirectory.GetLastAccessTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 1, True);
end;

class procedure TDirectory.SetLastAccessTime(const Path: string; const LastAccessTime: TDateTime);
begin
  SetTimeOf(Path, 1, LastAccessTime, False);
end;

class procedure TDirectory.SetLastAccessTimeUtc(const Path: string; const LastAccessTime: TDateTime);
begin
  SetTimeOf(Path, 1, LastAccessTime, True);
end;

class function TDirectory.GetLastWriteTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 2, False);
end;

class function TDirectory.GetLastWriteTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 2, True);
end;

class procedure TDirectory.SetLastWriteTime(const Path: string; const LastWriteTime: TDateTime);
begin
  SetTimeOf(Path, 2, LastWriteTime, False);
end;

class procedure TDirectory.SetLastWriteTimeUtc(const Path: string; const LastWriteTime: TDateTime);
begin
  SetTimeOf(Path, 2, LastWriteTime, True);
end;

class function TDirectory.GetCurrentDirectory: string;
begin
  Result := GetCurrentDir;
end;

class procedure TDirectory.SetCurrentDirectory(const Path: string);
begin
  Needs(Path);
  if not SetCurrentDir(Path) then
    NoDirectory(Path);
end;

class function TDirectory.GetLogicalDrives: TStringDynArray;
{$IFDEF MSWINDOWS}
var
  C: Char;
{$ENDIF}
begin
  Result := nil;
{$IFDEF MSWINDOWS}
  for C := 'A' to 'Z' do
    if AttrOf(C + ':\') >= 0 then
    begin
      SetLength(Result, Length(Result) + 1);
      Result[High(Result)] := C + ':\';
    end;
{$ENDIF}
end;

class function TDirectory.GetDirectories(const Path: string): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, nil, 1);
end;

class function TDirectory.GetDirectories(const Path: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, Predicate, 1);
end;

class function TDirectory.GetDirectories(const Path, SearchPattern: string): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, nil, 1);
end;

class function TDirectory.GetDirectories(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, Predicate, 1);
end;

class function TDirectory.GetDirectories(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, nil, 1);
end;

class function TDirectory.GetDirectories(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, Predicate, 1);
end;

class function TDirectory.GetDirectories(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', SearchOption, Predicate, 1);
end;

class function TDirectory.GetFiles(const Path: string): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, nil, 2);
end;

class function TDirectory.GetFiles(const Path: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, Predicate, 2);
end;

class function TDirectory.GetFiles(const Path, SearchPattern: string): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, nil, 2);
end;

class function TDirectory.GetFiles(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, Predicate, 2);
end;

class function TDirectory.GetFiles(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, nil, 2);
end;

class function TDirectory.GetFiles(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, Predicate, 2);
end;

class function TDirectory.GetFiles(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', SearchOption, Predicate, 2);
end;

class function TDirectory.GetFileSystemEntries(const Path: string): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, nil, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', TSearchOption.soTopDirectoryOnly, Predicate, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path, SearchPattern: string): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, nil, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path, SearchPattern: string; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, TSearchOption.soTopDirectoryOnly, Predicate, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path, SearchPattern: string; const SearchOption: TSearchOption): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, nil, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path, SearchPattern: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, SearchPattern, SearchOption, Predicate, 3);
end;

class function TDirectory.GetFileSystemEntries(const Path: string; const SearchOption: TSearchOption; const Predicate: TFilterPredicate): TStringDynArray;
begin
  Result := Listed(Path, '*', SearchOption, Predicate, 3);
end;

class function TDirectory.GetDirectoryRoot(const Path: string): string;
begin
  Needs(Path);
  Result := TPath.GetPathRoot(ExpandFileName(Path));
end;

class function TDirectory.GetParent(const Path: string): string;
begin
  Needs(Path);
  Result := TPath.GetDirectoryName(Bare(Path));
end;

class function TDirectory.IsEmpty(const Path: string): Boolean;
var
  R: TSearchRec;
begin
  Result := True;
  if FindFirst(Joined(Path, {$IFDEF TOS}'*.*'{$ELSE}'*'{$ENDIF}), faAnyFile, R) = 0 then
  try
    repeat
      if (R.Name <> '.') and (R.Name <> '..') then
        Exit(False);
    until FindNext(R) <> 0;
  finally
    FindClose(R);
  end;
end;

class function TDirectory.IsRelativePath(const Path: string): Boolean;
begin
  Result := TPath.IsRelativePath(Path);
end;

class procedure TDirectory.Move(const SourceDirName, DestDirName: string);
begin
  Needs(SourceDirName);
  Needs(DestDirName);
  if not DirectoryExists(Bare(SourceDirName)) then
    NoDirectory(SourceDirName);
  if AttrOf(DestDirName) >= 0 then
    raise EInOutError.Create('The specified destination directory already exists');
  if not RenameFile(Bare(SourceDirName), Bare(DestDirName)) then
  begin
    { on another disk }
    TDirectory.Copy(SourceDirName, DestDirName);
    GoneWithAll(SourceDirName);
  end;
end;

{ files }

procedure HasFile(const Path: string);
begin
  Needs(Path);
  if not FileExists(Path) then
    NoFile(Path);
end;

procedure PutText(const Path, Contents: string; Encoding: TEncoding; Mark: Boolean);
var
  F: TFileStream;
  B: TBytes;
begin
  Needs(Path);
  F := TFileStream.Create(Path, fmCreate);
  try
    if Mark then
    begin
      B := Encoding.GetPreamble;
      if Length(B) > 0 then
        F.WriteBuffer(B[0], Length(B));
    end;
    B := Encoding.GetBytes(Contents);
    if Length(B) > 0 then
      F.WriteBuffer(B[0], Length(B));
  finally
    F.Free;
  end;
end;

function LinesText(const Contents: TStringDynArray): string;
var
  I: Integer;
  B: TStringBuilder;
begin
  B := TStringBuilder.Create;
  try
    for I := 0 to High(Contents) do
    begin
      B.Append(Contents[I]);
      B.Append(sLineBreak);
    end;
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

{ a line's end is CR LF, LF or CR }
function TextLines(const S: string): TStringDynArray;
var
  I, From, N: Integer;
begin
  Result := nil;
  N := 0;
  I := 1;
  From := 1;
  while From <= Length(S) do
  begin
    while (I <= Length(S)) and (S[I] <> #10) and (S[I] <> #13) do
      Inc(I);
    if N = Length(Result) then
      SetLength(Result, N * 2 + 16);
    Result[N] := Copy(S, From, I - From);
    Inc(N);
    if (I < Length(S)) and (S[I] = #13) and (S[I + 1] = #10) then
      Inc(I);
    Inc(I);
    From := I;
  end;
  SetLength(Result, N);
end;

class procedure TFile.AppendAllText(const Path, Contents: string);
begin
  AppendAllText(Path, Contents, TEncoding.UTF8);
end;

class procedure TFile.AppendAllText(const Path, Contents: string; const Encoding: TEncoding);
var
  F: TFileStream;
  B: TBytes;
  E: TEncoding;
begin
  Needs(Path);
  if not FileExists(Path) then
  begin
    PutText(Path, Contents, Encoding, Encoding <> TEncoding.UTF8);
    Exit;
  end;
  F := TFileStream.Create(Path, fmOpenReadWrite);
  try
    { in the file's own encoding, where it says which }
    SetLength(B, 4);
    SetLength(B, F.Read(B[0], 4));
    E := nil;
    TEncoding.GetBufferEncoding(B, E, Encoding);
    F.Seek(0, soEnd);
    B := E.GetBytes(Contents);
    if Length(B) > 0 then
      F.WriteBuffer(B[0], Length(B));
  finally
    F.Free;
  end;
end;

class function TFile.AppendText(const Path: string): TStreamWriter;
begin
  Needs(Path);
  Result := TStreamWriter.Create(Path, True);
end;

class procedure TFile.Copy(const SourceFileName, DestFileName: string);
begin
  TFile.Copy(SourceFileName, DestFileName, False);
end;

class procedure TFile.Copy(const SourceFileName, DestFileName: string; const Overwrite: Boolean);
var
  E: Integer;
begin
  HasFile(SourceFileName);
  Needs(DestFileName);
  if not Overwrite and FileExists(DestFileName) then
    raise EInOutError.CreateFmt('The specified file already exists: %s', [DestFileName]);
  E := np_io_copy(PChar(SourceFileName), PChar(DestFileName), Ord(Overwrite));
  if E <> 0 then
    Fail(E, DestFileName);
end;

class function TFile.Create(const Path: string): TFileStream;
begin
  Needs(Path);
  Result := TFileStream.Create(Path, fmCreate);
end;

class function TFile.Create(const Path: string; const BufferSize: Integer): TFileStream;
begin
  Needs(Path);
  Result := TFileStream.Create(Path, fmCreate);
end;

class function TFile.CreateText(const Path: string): TStreamWriter;
begin
  Needs(Path);
  Result := TStreamWriter.Create(Path, False);
end;

class procedure TFile.Delete(const Path: string);
begin
  Needs(Path);
  { (a file that is not there: nothing to do, as Delphi's) }
  if FileExists(Path) and not DeleteFile(Path) then
    Fail(GetLastOSError, Path);
end;

class function TFile.Exists(const Path: string; FollowLink: Boolean): Boolean;
begin
  Result := (Path <> '') and FileExists(Path);
end;

class function TFile.FileAttributesToInteger(const Attributes: TFileAttributes): Integer;
begin
  Result := FromAttributes(Attributes);
end;

class function TFile.IntegerToFileAttributes(const Attributes: Integer): TFileAttributes;
begin
  Result := ToAttributes(Attributes);
end;

class function TFile.GetAttributes(const Path: string; FollowLink: Boolean): TFileAttributes;
begin
  Result := AttributesOf(Path);
end;

class procedure TFile.SetAttributes(const Path: string; const Attributes: TFileAttributes);
begin
  SetAttributesOf(Path, Attributes);
end;

class function TFile.GetCreationTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 0, False);
end;

class function TFile.GetCreationTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 0, True);
end;

class procedure TFile.SetCreationTime(const Path: string; const CreationTime: TDateTime);
begin
  SetTimeOf(Path, 0, CreationTime, False);
end;

class procedure TFile.SetCreationTimeUtc(const Path: string; const CreationTime: TDateTime);
begin
  SetTimeOf(Path, 0, CreationTime, True);
end;

class function TFile.GetLastAccessTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 1, False);
end;

class function TFile.GetLastAccessTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 1, True);
end;

class procedure TFile.SetLastAccessTime(const Path: string; const LastAccessTime: TDateTime);
begin
  SetTimeOf(Path, 1, LastAccessTime, False);
end;

class procedure TFile.SetLastAccessTimeUtc(const Path: string; const LastAccessTime: TDateTime);
begin
  SetTimeOf(Path, 1, LastAccessTime, True);
end;

class function TFile.GetLastWriteTime(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 2, False);
end;

class function TFile.GetLastWriteTimeUtc(const Path: string): TDateTime;
begin
  Result := TimeOf(Path, 2, True);
end;

class procedure TFile.SetLastWriteTime(const Path: string; const LastWriteTime: TDateTime);
begin
  SetTimeOf(Path, 2, LastWriteTime, False);
end;

class procedure TFile.SetLastWriteTimeUtc(const Path: string; const LastWriteTime: TDateTime);
begin
  SetTimeOf(Path, 2, LastWriteTime, True);
end;

class function TFile.GetSize(const Path: string): Int64;
var
  T: TTimes;
  A: LongInt;
begin
  HasFile(Path);
  Info(Path, T, Result, A);
end;

class procedure TFile.Move(SourceFileName, DestFileName: string);
var
  E: Integer;
begin
  HasFile(SourceFileName);
  Needs(DestFileName);
  if SameFileName(SourceFileName, DestFileName) and (SourceFileName = DestFileName) then
    Exit;
  if FileExists(DestFileName) and not SameFileName(ExpandFileName(SourceFileName), ExpandFileName(DestFileName)) then
    raise EInOutError.CreateFmt('The specified file already exists: %s', [DestFileName]);
  if RenameFile(SourceFileName, DestFileName) then
    Exit;
  { to another disk }
  E := np_io_copy(PChar(SourceFileName), PChar(DestFileName), 0);
  if E <> 0 then
    Fail(E, DestFileName);
  Gone(SourceFileName);
end;

class function TFile.Open(const Path: string; const Mode: TFileMode): TFileStream;
begin
  if Mode = TFileMode.fmAppend then
    Result := TFile.Open(Path, Mode, TFileAccess.faWrite, TFileShare.fsNone)
  else
    Result := TFile.Open(Path, Mode, TFileAccess.faReadWrite, TFileShare.fsNone);
end;

class function TFile.Open(const Path: string; const Mode: TFileMode; const Access: TFileAccess): TFileStream;
begin
  Result := TFile.Open(Path, Mode, Access, TFileShare.fsNone);
end;

class function TFile.Open(const Path: string; const Mode: TFileMode; const Access: TFileAccess; const Share: TFileShare): TFileStream;
const
  Accesses: array[TFileAccess] of Word = (fmOpenRead, fmOpenWrite, fmOpenReadWrite);
  Shares: array[TFileShare] of Word = (fmShareExclusive, fmShareDenyWrite, fmShareDenyRead, fmShareDenyNone);
var
  There: Boolean;
begin
  Needs(Path);
  There := FileExists(Path);
  if There and (Mode = TFileMode.fmCreateNew) then
    raise EInOutError.CreateFmt('The specified file already exists: %s', [Path]);
  if not There and (Mode in [TFileMode.fmOpen, TFileMode.fmTruncate]) then
    NoFile(Path);
  if not There or (Mode in [TFileMode.fmCreate, TFileMode.fmTruncate]) then
    Exit(TFileStream.Create(Path, fmCreate or Shares[Share]));
  Result := TFileStream.Create(Path, Accesses[Access] or Shares[Share]);
  if Mode = TFileMode.fmAppend then
    Result.Seek(0, soEnd);
end;

class function TFile.OpenRead(const Path: string): TFileStream;
begin
  HasFile(Path);
  Result := TFileStream.Create(Path, fmOpenRead or fmShareDenyWrite);
end;

class function TFile.OpenText(const Path: string): TStreamReader;
begin
  HasFile(Path);
  Result := TStreamReader.Create(Path, True);
end;

class function TFile.OpenWrite(const Path: string): TFileStream;
begin
  HasFile(Path);
  Result := TFileStream.Create(Path, fmOpenWrite);
end;

class function TFile.ReadAllBytes(const Path: string): TBytes;
var
  F: TFileStream;
begin
  HasFile(Path);
  F := TFileStream.Create(Path, fmOpenRead or fmShareDenyWrite);
  try
    SetLength(Result, F.Size);
    if Length(Result) > 0 then
      F.ReadBuffer(Result[0], Length(Result));
  finally
    F.Free;
  end;
end;

class function TFile.ReadAllText(const Path: string): string;
begin
  Result := ReadAllText(Path, nil);
end;

class function TFile.ReadAllText(const Path: string; const Encoding: TEncoding): string;
var
  B: TBytes;
  E: TEncoding;
  N: Integer;
begin
  B := ReadAllBytes(Path);
  E := Encoding;
  N := TEncoding.GetBufferEncoding(B, E, TEncoding.UTF8);
  if Length(B) = N then
    Result := ''
  else
    Result := E.GetString(B, N, Length(B) - N);
end;

class function TFile.ReadAllLines(const Path: string): TStringDynArray;
begin
  Result := TextLines(ReadAllText(Path, nil));
end;

class function TFile.ReadAllLines(const Path: string; const Encoding: TEncoding): TStringDynArray;
begin
  Result := TextLines(ReadAllText(Path, Encoding));
end;

class procedure TFile.Replace(const SourceFileName, DestinationFileName, DestinationBackupFileName: string);
begin
  TFile.Replace(SourceFileName, DestinationFileName, DestinationBackupFileName, False);
end;

class procedure TFile.Replace(SourceFileName, DestinationFileName, DestinationBackupFileName: string; const IgnoreMetadataErrors: Boolean);
begin
  HasFile(SourceFileName);
  HasFile(DestinationFileName);
  if DestinationBackupFileName <> '' then
  begin
    if FileExists(DestinationBackupFileName) then
      Gone(DestinationBackupFileName);
    TFile.Move(DestinationFileName, DestinationBackupFileName);
  end
  else
    Gone(DestinationFileName);
  TFile.Move(SourceFileName, DestinationFileName);
end;

class procedure TFile.WriteAllBytes(const Path: string; const Bytes: TBytes);
var
  F: TFileStream;
begin
  Needs(Path);
  F := TFileStream.Create(Path, fmCreate);
  try
    if Length(Bytes) > 0 then
      F.WriteBuffer(Bytes[0], Length(Bytes));
  finally
    F.Free;
  end;
end;

class procedure TFile.WriteAllLines(const Path: string; const Contents: TStringDynArray);
begin
  PutText(Path, LinesText(Contents), TEncoding.UTF8, False);
end;

class procedure TFile.WriteAllLines(const Path: string; const Contents: TStringDynArray; const Encoding: TEncoding);
begin
  PutText(Path, LinesText(Contents), Encoding, True);
end;

class procedure TFile.WriteAllText(const Path, Contents: string);
begin
  PutText(Path, Contents, TEncoding.UTF8, False);
end;

class procedure TFile.WriteAllText(const Path, Contents: string; const Encoding: TEncoding);
begin
  PutText(Path, Contents, Encoding, True);
end;

end.
