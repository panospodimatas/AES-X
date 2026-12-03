{
  AESBuilder
  Dos: Turbo Pascal's Dos unit (and Free Pascal's additions), on Windows, Linux and
  GemX: files and folders, the date and time, the environment, running programs.
  nprt's npdos.c does the system's part. No interrupts or registers: there is no DOS.
}
unit Dos;

{$MODE FPC}

interface

const
  { file attributes }
  ReadOnly = $01;
  Hidden = $02;
  SysFile = $04;
  VolumeID = $08;
  Directory = $10;
  Archive = $20;
  AnyFile = $3F;

  { FileRec and TextRec's modes, as Turbo Pascal names them }
  fmClosed = $D7B0;
  fmInput = $D7B1;
  fmOutput = $D7B2;
  fmInOut = $D7B3;

type
  ComStr = string[255];
  PathStr = string[255];
  DirStr = string[255];
  NameStr = string[255];
  ExtStr = string[255];

  SearchRec = record
    FindHandle: Pointer;
    FindAttr: Byte;
    Attr: Byte;
    Time: LongInt;
    Size: Int64;
    Name: string[255];
  end;

  DateTime = record
    Year, Month, Day, Hour, Min, Sec: Word;
  end;

var
  DosError: Integer;

function DosVersion: Word;
procedure GetDate(var Year, Month, Day, DayOfWeek: Word);
procedure GetTime(var Hour, Minute, Second, Sec100: Word);
procedure SetDate(Year, Month, Day: Word);
procedure SetTime(Hour, Minute, Second, Sec100: Word);
procedure GetCBreak(var Break: Boolean);
procedure SetCBreak(Break: Boolean);
procedure GetVerify(var Verify: Boolean);
procedure SetVerify(Verify: Boolean);
function GetMsCount: Int64;

function DiskFree(Drive: Byte): Int64;
function DiskSize(Drive: Byte): Int64;
procedure FindFirst(const Path: PathStr; Attr: Word; var F: SearchRec);
procedure FindNext(var F: SearchRec);
procedure FindClose(var F: SearchRec);
function FSearch(Path: PathStr; DirList: string): PathStr;
function FExpand(const Path: PathStr): PathStr;
procedure FSplit(Path: PathStr; var Dir: DirStr; var Name: NameStr; var Ext: ExtStr);
procedure GetFAttr(var F; var Attr: Word);
procedure SetFAttr(var F; Attr: Word);
procedure GetFTime(var F; var Time: LongInt);
procedure SetFTime(var F; Time: LongInt);
procedure UnpackTime(P: LongInt; var T: DateTime);
procedure PackTime(var T: DateTime; var P: LongInt);

procedure Exec(const Path: PathStr; const ComLine: ComStr);
function DosExitCode: Word;
procedure SwapVectors;
function GetEnv(EnvVar: string): string;
function EnvCount: LongInt;
function EnvStr(Index: LongInt): string;

implementation

function np_dos_findfirst(Path: PChar; Attr: LongInt; var Handle: Pointer; var FAttr: Byte; var Time: LongInt; var Size: Int64; Name: PChar): LongInt; external name 'np_dos_findfirst';
function np_dos_findnext(var Handle: Pointer; var FAttr: Byte; var Time: LongInt; var Size: Int64; Name: PChar): LongInt; external name 'np_dos_findnext';
procedure np_dos_findclose(var Handle: Pointer); external name 'np_dos_findclose';
function np_dos_fexpand(Path: PChar; Output: PChar): LongInt; external name 'np_dos_fexpand';
function np_dos_getfattr(Path: PChar; var Attr: Word): LongInt; external name 'np_dos_getfattr';
function np_dos_getftime(Path: PChar; var Time: LongInt): LongInt; external name 'np_dos_getftime';
function np_dos_diskspace(Drive: LongInt; Total: LongInt): Int64; external name 'np_dos_diskspace';
function np_dos_mscount: Int64; external name 'np_dos_mscount';
function np_dos_getenv(Name: PChar; Output: PChar): LongInt; external name 'np_dos_getenv';
function np_dos_envcount: LongInt; external name 'np_dos_envcount';
function np_dos_envstr(Index: LongInt; Output: PChar): LongInt; external name 'np_dos_envstr';
function np_dos_exec(Path: PChar; Args: PChar; var Code: LongInt): LongInt; external name 'np_dos_exec';
procedure np_dos_getdate(var Year, Month, Day, DayOfWeek: Word); external name 'np_dos_getdate';
procedure np_dos_gettime(var Hour, Minute, Second, Sec100: Word); external name 'np_dos_gettime';

type
  TCBuf = array[0..1023] of Char;

var
  LastExitCode: LongInt;

{ a short string as a C string }
procedure ToC(const S: string; var B: TCBuf);
var
  I: Integer;
begin
  for I := 1 to Length(S) do
    B[I - 1] := S[I];
  B[Length(S)] := #0;
end;

{ a C string as a short string }
function FromC(const B: TCBuf): string;
var
  I: Integer;
  S: string;
begin
  S := '';
  I := 0;
  while (I < 255) and (B[I] <> #0) do
  begin
    S := S + B[I];
    Inc(I);
  end;
  FromC := S;
end;

function DosVersion: Word;
begin
  { DOS 7.0, as a Windows console said }
  DosVersion := $0007;
end;

procedure GetDate(var Year, Month, Day, DayOfWeek: Word);
begin
  np_dos_getdate(Year, Month, Day, DayOfWeek);
end;

procedure GetTime(var Hour, Minute, Second, Sec100: Word);
begin
  np_dos_gettime(Hour, Minute, Second, Sec100);
end;

procedure SetDate(Year, Month, Day: Word);
begin
  { the system's clock is not the program's to set }
end;

procedure SetTime(Hour, Minute, Second, Sec100: Word);
begin
end;

procedure GetCBreak(var Break: Boolean);
begin
  Break := False;
end;

procedure SetCBreak(Break: Boolean);
begin
end;

procedure GetVerify(var Verify: Boolean);
begin
  Verify := False;
end;

procedure SetVerify(Verify: Boolean);
begin
end;

function GetMsCount: Int64;
begin
  GetMsCount := np_dos_mscount;
end;

function DiskFree(Drive: Byte): Int64;
begin
  DiskFree := np_dos_diskspace(Drive, 0);
end;

function DiskSize(Drive: Byte): Int64;
begin
  DiskSize := np_dos_diskspace(Drive, 1);
end;

procedure FindFirst(const Path: PathStr; Attr: Word; var F: SearchRec);
var
  P, N: TCBuf;
begin
  ToC(Path, P);
  F.FindAttr := Attr;
  DosError := np_dos_findfirst(@P[0], Attr, F.FindHandle, F.Attr, F.Time, F.Size, @N[0]);
  if DosError = 0 then
    F.Name := FromC(N)
  else
    F.Name := '';
end;

procedure FindNext(var F: SearchRec);
var
  N: TCBuf;
begin
  DosError := np_dos_findnext(F.FindHandle, F.Attr, F.Time, F.Size, @N[0]);
  if DosError = 0 then
    F.Name := FromC(N)
  else
    F.Name := '';
end;

procedure FindClose(var F: SearchRec);
begin
  np_dos_findclose(F.FindHandle);
end;

function FExpand(const Path: PathStr): PathStr;
var
  P, R: TCBuf;
begin
  ToC(Path, P);
  np_dos_fexpand(@P[0], @R[0]);
  FExpand := FromC(R);
end;

procedure FSplit(Path: PathStr; var Dir: DirStr; var Name: NameStr; var Ext: ExtStr);
var
  I, DirEnd, DotPos: Integer;
begin
  DirEnd := 0;
  for I := Length(Path) downto 1 do
    if (Path[I] = '/') or (Path[I] = '\') or ((Path[I] = ':') and (I = 2)) then
    begin
      DirEnd := I;
      Break;
    end;
  Dir := Copy(Path, 1, DirEnd);
  Path := Copy(Path, DirEnd + 1, 255);
  DotPos := 0;
  for I := Length(Path) downto 1 do
    if Path[I] = '.' then
    begin
      DotPos := I;
      Break;
    end;
  if DotPos > 0 then
  begin
    Name := Copy(Path, 1, DotPos - 1);
    Ext := Copy(Path, DotPos, 255);
  end
  else
  begin
    Name := Path;
    Ext := '';
  end;
end;

function FSearch(Path: PathStr; DirList: string): PathStr;
var
  F: SearchRec;
  Dir: string;
  I: Integer;
begin
  FSearch := '';
  { the file itself first, then each folder of the list }
  FindFirst(Path, AnyFile and not Directory and not VolumeID, F);
  FindClose(F);
  if DosError = 0 then
  begin
    FSearch := Path;
    Exit;
  end;
  while DirList <> '' do
  begin
    I := Pos(PathSeparator, DirList);
    if I = 0 then
      I := Length(DirList) + 1;
    Dir := Copy(DirList, 1, I - 1);
    Delete(DirList, 1, I);
    if Dir = '' then
      Continue;
    if (Dir[Length(Dir)] <> '/') and (Dir[Length(Dir)] <> '\') then
      Dir := Dir + DirectorySeparator;
    FindFirst(Dir + Path, AnyFile and not Directory and not VolumeID, F);
    FindClose(F);
    if DosError = 0 then
    begin
      FSearch := Dir + Path;
      Exit;
    end;
  end;
end;

procedure GetFAttr(var F; var Attr: Word);
begin
  DosError := np_dos_getfattr(@FileRec(F).Name[0], Attr);
end;

procedure SetFAttr(var F; Attr: Word);
begin
  DosError := 0;
end;

procedure GetFTime(var F; var Time: LongInt);
begin
  DosError := np_dos_getftime(@FileRec(F).Name[0], Time);
end;

procedure SetFTime(var F; Time: LongInt);
begin
  DosError := 0;
end;

procedure UnpackTime(P: LongInt; var T: DateTime);
begin
  T.Year := ((P shr 25) and 127) + 1980;
  T.Month := (P shr 21) and 15;
  T.Day := (P shr 16) and 31;
  T.Hour := (P shr 11) and 31;
  T.Min := (P shr 5) and 63;
  T.Sec := (P and 31) * 2;
end;

procedure PackTime(var T: DateTime; var P: LongInt);
begin
  P := ((LongInt(T.Year) - 1980) and 127) shl 25 or (LongInt(T.Month) and 15) shl 21 or (LongInt(T.Day) and 31) shl 16 or
       (LongInt(T.Hour) and 31) shl 11 or (LongInt(T.Min) and 63) shl 5 or ((LongInt(T.Sec) div 2) and 31);
end;

procedure Exec(const Path: PathStr; const ComLine: ComStr);
var
  P, A: TCBuf;
begin
  ToC(Path, P);
  ToC(ComLine, A);
  DosError := np_dos_exec(@P[0], @A[0], LastExitCode);
end;

function DosExitCode: Word;
begin
  DosExitCode := LastExitCode and $FF;
end;

procedure SwapVectors;
begin
end;

function GetEnv(EnvVar: string): string;
var
  N, R: TCBuf;
begin
  ToC(EnvVar, N);
  np_dos_getenv(@N[0], @R[0]);
  GetEnv := FromC(R);
end;

function EnvCount: LongInt;
begin
  EnvCount := np_dos_envcount;
end;

function EnvStr(Index: LongInt): string;
var
  R: TCBuf;
begin
  np_dos_envstr(Index, @R[0]);
  EnvStr := FromC(R);
end;

end.
