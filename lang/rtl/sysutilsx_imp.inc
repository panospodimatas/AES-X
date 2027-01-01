{ SysUtils' second part (the implementation): see sysutilsx.inc }

{ the run time's (nprt's npsysutl.c, npdos.c) }
function np_su_fileopen(Name: PChar; Mode: LongInt): NativeInt; external;
function np_su_filecreate(Name: PChar; Rights: LongInt): NativeInt; external;
function np_su_fileread(H: NativeInt; Buf: Pointer; Count: LongInt): LongInt; external;
function np_su_filewrite(H: NativeInt; Buf: Pointer; Count: LongInt): LongInt; external;
function np_su_fileseek(H: NativeInt; Offset: Int64; Origin: LongInt): Int64; external;
procedure np_su_fileclose(H: NativeInt); external;
function np_su_filetruncate(H: NativeInt; Size: Int64): LongInt; external;
function np_su_fileflush(H: NativeInt): LongInt; external;
function np_su_filegetdate(H: NativeInt): LongInt; external;
function np_su_lastoserror: LongInt; external;
procedure np_su_setlastoserror(Code: LongInt); external;
procedure np_su_randombytes(Buf: Pointer; N: LongInt); external;
procedure np_su_beep; external;
function np_dos_findfirst(Path: PChar; Attr: LongInt; var Handle: Pointer; var FAttr: Byte; var Time: LongInt; var Size: Int64; Name: PChar): LongInt; external;
function np_dos_findnext(var Handle: Pointer; var FAttr: Byte; var Time: LongInt; var Size: Int64; Name: PChar): LongInt; external;
procedure np_dos_findclose(var Handle: Pointer); external;
function np_dos_fexpand(Path: PChar; Output: PChar): LongInt; external;
function np_dos_getfattr(Path: PChar; var Attr: Word): LongInt; external;
function np_dos_getftime(Path: PChar; var Time: LongInt): LongInt; external;
function np_dos_exec(Path: PChar; Args: PChar; var Code: LongInt): LongInt; external;

{ ---- files by handle ---- }

function FileOpen(const FileName: string; Mode: Integer): THandle;
begin
  Result := THandle(np_su_fileopen(PChar(FileName), Mode));
end;

function FileCreate(const FileName: string): THandle;
begin
  Result := THandle(np_su_filecreate(PChar(FileName), 0));
end;

function FileCreate(const FileName: string; Rights: Integer): THandle;
begin
  Result := THandle(np_su_filecreate(PChar(FileName), Rights));
end;

function FileCreate(const FileName: string; ShareMode: Integer; Rights: Integer): THandle;
begin
  Result := THandle(np_su_filecreate(PChar(FileName), Rights));
end;

function FileRead(Handle: THandle; out Buffer; Count: LongInt): LongInt;
begin
  Result := np_su_fileread(NativeInt(Handle), @Buffer, Count);
end;

function FileWrite(Handle: THandle; const Buffer; Count: LongInt): LongInt;
begin
  Result := np_su_filewrite(NativeInt(Handle), @Buffer, Count);
end;

function FileSeek(Handle: THandle; FOffset, Origin: LongInt): LongInt;
begin
  Result := LongInt(np_su_fileseek(NativeInt(Handle), FOffset, Origin));
end;

function FileSeek(Handle: THandle; FOffset: Int64; Origin: LongInt): Int64;
begin
  Result := np_su_fileseek(NativeInt(Handle), FOffset, Origin);
end;

function FileFlush(Handle: THandle): Boolean;
begin
  Result := np_su_fileflush(NativeInt(Handle)) <> 0;
end;

procedure FileClose(Handle: THandle);
begin
  if Handle <> feInvalidHandle then
    np_su_fileclose(NativeInt(Handle));
end;

function FileTruncate(Handle: THandle; Size: Int64): Boolean;
begin
  Result := np_su_filetruncate(NativeInt(Handle), Size) <> 0;
end;

function FileGetDate(Handle: THandle): LongInt;
begin
  Result := np_su_filegetdate(NativeInt(Handle));
end;

{ ---- files by name ---- }

function FileAge(const FileName: string): LongInt;
var
  T: LongInt;
begin
  T := 0;
  if (FileName = '') or DirectoryExists(FileName) or (np_dos_getftime(PChar(FileName), T) <> 0) then
    Result := -1
  else
    Result := T;
end;

function FileAge(const FileName: string; out FileDateTime: TDateTime; FollowLink: Boolean = True): Boolean;
var
  T: LongInt;
begin
  T := FileAge(FileName);
  Result := T <> -1;
  if Result then
    FileDateTime := FileDateToDateTime(T)
  else
    FileDateTime := 0;
end;

function FileGetAttr(const FileName: string): LongInt;
var
  A: Word;
begin
  A := 0;
  if np_dos_getfattr(PChar(FileName), A) <> 0 then
    Result := -1
  else
    Result := A;
end;

function np_io_setattr(Name: PChar; Attr: LongInt): LongInt; external;
function np_io_settime(Name: PChar; Which: LongInt; Ms: Int64): LongInt; external;
function np_io_local(Ms: Int64; ToUtc: LongInt): Int64; external;

function AnsiCompareFileName(const S1, S2: string): Integer;
begin
{$IFDEF UNIX}
  Result := CompareStr(S1, S2);
{$ELSE}
  Result := AnsiCompareText(S1, S2);
{$ENDIF}
end;

function SameFileName(const S1, S2: string): Boolean;
begin
  Result := AnsiCompareFileName(S1, S2) = 0;
end;

function FileSetAttr(const FileName: string; Attr: LongInt): LongInt;
begin
  Result := np_io_setattr(PChar(FileName), Attr);
end;

function FileSetReadOnly(const FileName: string; ReadOnly: Boolean): Boolean;
var
  A: LongInt;
begin
  A := FileGetAttr(FileName);
  if A < 0 then
    Exit(False);
  if ReadOnly then
    A := A or faReadOnly
  else
    A := A and not faReadOnly;
  Result := FileSetAttr(FileName, A) = 0;
end;

function FileSetDate(const FileName: string; Age: LongInt): LongInt;
begin
  Result := np_io_settime(PChar(FileName), 2,
    np_io_local(Round((Double(FileDateToDateTime(Age)) - 25569.0) * 86400.0) * 1000, 1));
end;

function FileIsReadOnly(const FileName: string): Boolean;
var
  A: LongInt;
begin
  A := FileGetAttr(FileName);
  Result := (A <> -1) and (A and faReadOnly <> 0);
end;

function FileSearch(const Name, DirList: string): string;
var
  I, J: Integer;
  D: string;
begin
  Result := '';
  if Name = '' then
    Exit;
  if FileExists(Name) then
  begin
    Result := Name;
    Exit;
  end;
  I := 1;
  while I <= Length(DirList) do
  begin
    J := I;
    while (J <= Length(DirList)) and (DirList[J] <> PathSep) do
      Inc(J);
    D := Copy(DirList, I, J - I);
    I := J + 1;
    if D = '' then
      Continue;
    D := IncludeTrailingPathDelimiter(D) + Name;
    if FileExists(D) then
    begin
      Result := D;
      Exit;
    end;
  end;
end;

function FileDateToDateTime(Filedate: LongInt): TDateTime;
var
  D, T: Word;
  Dt, Tm: TDateTime;
begin
  D := Word(LongWord(Filedate) shr 16);
  T := Word(LongWord(Filedate) and $FFFF);
  if not TryEncodeDate((D shr 9) + 1980, (D shr 5) and 15, D and 31, Dt) then
    raise EConvertError.CreateFmt('%d is not a valid file date', [Filedate]);
  if not TryEncodeTime(T shr 11, (T shr 5) and 63, (T and 31) * 2, 0, Tm) then
    raise EConvertError.CreateFmt('%d is not a valid file date', [Filedate]);
  Result := Dt + Tm;
end;

function DateTimeToFileDate(DateTime: TDateTime): LongInt;
var
  Y, M, D, H, N, S, MS: Word;
begin
  DecodeDate(DateTime, Y, M, D);
  DecodeTime(DateTime, H, N, S, MS);
  if (Y < 1980) or (Y > 2107) then
    Result := 0
  else
    Result := LongInt((LongWord(((Y - 1980) shl 9) or (M shl 5) or D) shl 16) or
      LongWord((H shl 11) or (N shl 5) or (S div 2)));
end;

function FindTake(var Rslt: TSearchRec; Err: LongInt; Attr: Byte; Time: LongInt; Size: Int64; Name: PChar): LongInt;
begin
  Result := Err;
  if Err <> 0 then
  begin
    { DOS's "no more files" (18), the system's "not found" (2, 3): Free Pascal's -1 for Windows' }
    Exit;
  end;
  Rslt.Attr := Attr;
  Rslt.Time := Time;
  Rslt.Size := Size;
  Rslt.Name := StrPas(Name);
end;

{ the files FindFirst's attributes take: as Free Pascal's (and Delphi's), directories, hidden and system
  files only when asked for }
function FindWanted(const Rslt: TSearchRec): Boolean;
begin
  Result := (Rslt.Attr and Rslt.ExcludeAttr) = 0;
end;

function FindFirst(const Path: string; Attr: LongInt; out Rslt: TSearchRec): LongInt;
var
  H: Pointer;
  A: Byte;
  T: LongInt;
  Sz: Int64;
  N: array[0..1023] of Char;
begin
  Rslt.Name := '';
  Rslt.Time := 0;
  Rslt.Size := 0;
  Rslt.Attr := 0;
  Rslt.ExcludeAttr := (not Attr) and (faHidden or faSysFile or faVolumeId or faDirectory);
  H := nil;
  A := 0;
  T := 0;
  Sz := 0;
  N[0] := #0;
  Result := np_dos_findfirst(PChar(Path), faAnyFile, H, A, T, Sz, @N[0]);
  Rslt.FindHandle := H;
  while Result = 0 do
  begin
    FindTake(Rslt, 0, A, T, Sz, @N[0]);
    if FindWanted(Rslt) then
      Exit;
    Result := np_dos_findnext(H, A, T, Sz, @N[0]);
    Rslt.FindHandle := H;
  end;
  np_su_setlastoserror(Result);
  Result := -1;
end;

function FindNext(var Rslt: TSearchRec): LongInt;
var
  H: Pointer;
  A: Byte;
  T: LongInt;
  Sz: Int64;
  N: array[0..1023] of Char;
begin
  H := Rslt.FindHandle;
  if H = nil then
  begin
    Result := -1;
    Exit;
  end;
  repeat
    A := 0;
    T := 0;
    Sz := 0;
    N[0] := #0;
    Result := np_dos_findnext(H, A, T, Sz, @N[0]);
    Rslt.FindHandle := H;
    if Result <> 0 then
    begin
      np_su_setlastoserror(Result);
      Result := -1;
      Exit;
    end;
    FindTake(Rslt, 0, A, T, Sz, @N[0]);
  until FindWanted(Rslt);
end;

procedure FindClose(var F: TSearchRec);
var
  H: Pointer;
begin
  H := F.FindHandle;
  if H <> nil then
    np_dos_findclose(H);
  F.FindHandle := nil;
end;

{ ---- paths ---- }

function ExpandFileName(const FileName: string): string;
var
  B: array[0..1023] of Char;
begin
  if FileName = '' then
    Result := IncludeTrailingPathDelimiter(GetCurrentDir)
  else
  begin
    B[0] := #0;
    np_dos_fexpand(PChar(FileName), @B[0]);
    Result := StrPas(@B[0]);
  end;
end;

function ExpandUNCFileName(const FileName: string): string;
begin
  Result := ExpandFileName(FileName);
end;

function IsDelim(C: Char): Boolean;
begin
{$IFDEF WINDOWS}
  Result := (C = '\') or (C = '/');
{$ELSE}
  Result := C = '/';
{$ENDIF}
end;

function SameName(const A, B: string): Boolean;
begin
{$IFDEF WINDOWS}
  Result := CompareText(A, B) = 0;
{$ELSE}
  Result := A = B;
{$ENDIF}
end;

{ the path's parts: its folders, its last one the file's name when it has one }
function PathParts(const S: string): TStringArray;
var
  I, St, N: Integer;
begin
  SetLength(Result, 0);
  N := 0;
  St := 1;
  for I := 1 to Length(S) + 1 do
    if (I > Length(S)) or IsDelim(S[I]) then
    begin
      if I > St then
      begin
        SetLength(Result, N + 1);
        Result[N] := Copy(S, St, I - St);
        Inc(N);
      end;
      St := I + 1;
    end;
end;

function ExtractRelativePath(const BaseName, DestName: string): string;
var
  SrcPath, DestPath: string;
  B, D: TStringArray;
  I, J, Same: Integer;
begin
  SrcPath := ExtractFilePath(BaseName);
  DestPath := ExtractFilePath(DestName);
  if not SameName(ExtractFileDrive(SrcPath), ExtractFileDrive(DestPath)) then
  begin
    Result := DestName;
    Exit;
  end;
  B := PathParts(Copy(SrcPath, Length(ExtractFileDrive(SrcPath)) + 1, MaxInt));
  D := PathParts(Copy(DestPath, Length(ExtractFileDrive(DestPath)) + 1, MaxInt));
  Same := 0;
  while (Same < Length(B)) and (Same < Length(D)) and SameName(B[Same], D[Same]) do
    Inc(Same);
  Result := '';
  for I := Same to High(B) do
    Result := Result + '..' + PathDelim;
  for J := Same to High(D) do
    Result := Result + D[J] + PathDelim;
  Result := Result + ExtractFileName(DestName);
end;

function ExtractFileDrive(const FileName: string): string;
{$IFDEF WINDOWS}
var
  I, N: Integer;
{$ENDIF}
begin
  Result := '';
{$IFDEF WINDOWS}
  if (Length(FileName) >= 2) and (FileName[2] = ':') then
    Result := Copy(FileName, 1, 2)
  else if (Length(FileName) >= 2) and IsDelim(FileName[1]) and IsDelim(FileName[2]) then
  begin
    { \\server\share }
    N := 0;
    I := 3;
    while I <= Length(FileName) do
    begin
      if IsDelim(FileName[I]) then
      begin
        Inc(N);
        if N = 2 then
          Break;
      end;
      Inc(I);
    end;
    Result := Copy(FileName, 1, I - 1);
  end;
{$ENDIF}
end;

function ExtractShortPathName(const FileName: string): string;
begin
  Result := FileName;
end;

function IncludeLeadingPathDelimiter(const Path: string): string;
begin
  if (Path <> '') and IsDelim(Path[1]) then
    Result := Path
  else
    Result := PathDelim + Path;
end;

function ExcludeLeadingPathDelimiter(const Path: string): string;
begin
  Result := Path;
  if (Result <> '') and IsDelim(Result[1]) then
    Delete(Result, 1, 1);
end;

function IsPathDelimiter(const Path: string; Index: Integer): Boolean;
begin
  Result := (Index > 0) and (Index <= Length(Path)) and IsDelim(Path[Index]);
end;

function SetDirSeparators(const FileName: string): string;
var
  I: Integer;
begin
  Result := FileName;
  for I := 1 to Length(Result) do
    if (Result[I] = '/') or (Result[I] = '\') then
      Result[I] := PathDelim;
end;

function ConcatPaths(const Paths: array of string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to High(Paths) do
    if Paths[I] <> '' then
    begin
      if Result = '' then
        Result := Paths[I]
      else
        Result := IncludeTrailingPathDelimiter(Result) + ExcludeLeadingPathDelimiter(Paths[I]);
    end;
end;

function GetTempDir(Global: Boolean): string;
begin
{$IFDEF WINDOWS}
  Result := GetEnvironmentVariable('TMP');
  if Result = '' then
    Result := GetEnvironmentVariable('TEMP');
  if Result = '' then
    Result := GetEnvironmentVariable('USERPROFILE');
  if Result = '' then
    Result := GetEnvironmentVariable('SystemRoot');
{$ELSE}
  Result := GetEnvironmentVariable('TMPDIR');
  if Result = '' then
    Result := GetEnvironmentVariable('TEMP');
  if Result = '' then
    Result := GetEnvironmentVariable('TMP');
  if Result = '' then
    Result := '/tmp';
{$ENDIF}
  if Result <> '' then
    Result := IncludeTrailingPathDelimiter(Result);
end;

function GetTempDir: string;
begin
  Result := GetTempDir(True);
end;

function GetTempFileName(const Dir, Prefix: string): string;
var
  I: Integer;
  P, D: string;
begin
  P := Prefix;
  if P = '' then
    P := 'TMP';
  D := Dir;
  if D <> '' then
    D := IncludeTrailingPathDelimiter(D);
  I := 0;
  repeat
    Result := Format('%s%s%.5d.tmp', [D, P, I]);
    Inc(I);
  until not FileExists(Result);
end;

function GetTempFileName: string;
begin
  Result := GetTempFileName(GetTempDir, 'TMP');
end;

function SetCurrentDir(const NewDir: string): Boolean;
begin
  Result := (NewDir <> '') and DirectoryExists(NewDir);
  if Result then
    ChDir(NewDir);
end;

{ the separator in a ShortDateFormat ('dd/mm/yyyy' its '/') }
function DateSepOf(const Fmt: string): Char;
var
  I: Integer;
begin
  Result := '/';
  for I := 1 to Length(Fmt) do
    if not (Fmt[I] in ['d', 'm', 'y', 'D', 'M', 'Y', ' ']) then
    begin
      Result := Fmt[I];
      Exit;
    end;
end;

{ ---- bytes, memory and text ---- }

function CompareMem(P1, P2: Pointer; Length: PtrUInt): Boolean;
var
  A, B: PByte;
  I: PtrUInt;
begin
  Result := True;
  if (P1 = P2) or (Length = 0) then
    Exit;
  A := P1;
  B := P2;
  I := 0;
  while I < Length do
  begin
    if A^ <> B^ then
    begin
      Result := False;
      Exit;
    end;
    Inc(A);
    Inc(B);
    Inc(I);
  end;
end;

function BytesOf(const Val: string): TBytes;
begin
  SetLength(Result, Length(Val));
  if Length(Val) > 0 then
    Move(Val[1], Result[0], Length(Val));
end;

function BytesOf(const Val: Char): TBytes;
begin
  SetLength(Result, 1);
  Result[0] := Byte(Val);
end;

function StringOf(const Bytes: TBytes): string;
begin
  SetLength(Result, Length(Bytes));
  if Length(Bytes) > 0 then
    Move(Bytes[0], Result[1], Length(Bytes));
end;

function WideBytesOf(const Value: string): TBytes;
begin
  Result := TEncoding.Unicode.GetBytes(Value);
end;

function WideStringOf(const Value: TBytes): string;
begin
  Result := TEncoding.Unicode.GetString(Value);
end;

{ strings are UTF-8 here, UTF-8's and UnicodeString's the same text }
function UTF8Encode(const S: string): string;
begin
  Result := S;
end;

function UTF8Decode(const S: string): string;
begin
  Result := S;
end;

function UTF8ToString(const S: string): string;
begin
  Result := S;
end;

function AnsiToUTF8(const S: string): string;
begin
  Result := S;
end;

function UTF8ToAnsi(const S: string): string;
begin
  Result := S;
end;

function HexVal(C: Char): Integer;
begin
  case C of
    '0'..'9': Result := Ord(C) - Ord('0');
    'a'..'f': Result := Ord(C) - Ord('a') + 10;
    'A'..'F': Result := Ord(C) - Ord('A') + 10;
  else
    Result := -1;
  end;
end;

function TryStringToGUID(const S: string; out Guid: TGUID): Boolean;
var
  Hex: string;
  I, V, H, L: Integer;
  B: array[0..15] of Byte;
begin
  Result := False;
  FillChar(Guid, SizeOf(Guid), 0);
  if (Length(S) <> 38) or (S[1] <> '{') or (S[38] <> '}') or (S[10] <> '-') or (S[15] <> '-') or
    (S[20] <> '-') or (S[25] <> '-') then
    Exit;
  Hex := Copy(S, 2, 8) + Copy(S, 11, 4) + Copy(S, 16, 4) + Copy(S, 21, 4) + Copy(S, 26, 12);
  for I := 0 to 15 do
  begin
    H := HexVal(Hex[I * 2 + 1]);
    L := HexVal(Hex[I * 2 + 2]);
    if (H < 0) or (L < 0) then
      Exit;
    B[I] := H * 16 + L;
  end;
  V := 0;
  Guid.D1 := (LongWord(B[0]) shl 24) or (LongWord(B[1]) shl 16) or (LongWord(B[2]) shl 8) or B[3];
  Guid.D2 := (Word(B[4]) shl 8) or B[5];
  Guid.D3 := (Word(B[6]) shl 8) or B[7];
  for I := 0 to 7 do
    Guid.D4[I] := B[8 + I];
  Result := V = 0;
end;

function StringToGUID(const S: string): TGUID;
begin
  if not TryStringToGUID(S, Result) then
    raise EConvertError.CreateFmt('%s is not a valid GUID value', [S]);
end;

function GUIDToString(const GUID: TGUID): string;
begin
  Result := Format('{%.8X-%.4X-%.4X-%.2X%.2X-%.2X%.2X%.2X%.2X%.2X%.2X}', [GUID.D1, GUID.D2, GUID.D3,
    GUID.D4[0], GUID.D4[1], GUID.D4[2], GUID.D4[3], GUID.D4[4], GUID.D4[5], GUID.D4[6], GUID.D4[7]]);
end;

function IsEqualGUID(const Guid1, Guid2: TGUID): Boolean;
begin
  Result := CompareMem(@Guid1, @Guid2, SizeOf(TGUID));
end;

{ a random GUID, as RFC 4122's version 4 }
function CreateGUID(out Guid: TGUID): Integer;
var
  B: array[0..15] of Byte;
  I: Integer;
begin
  np_su_randombytes(@B[0], 16);
  B[6] := (B[6] and $0F) or $40;
  B[8] := (B[8] and $3F) or $80;
  Guid.D1 := (LongWord(B[0]) shl 24) or (LongWord(B[1]) shl 16) or (LongWord(B[2]) shl 8) or B[3];
  Guid.D2 := (Word(B[4]) shl 8) or B[5];
  Guid.D3 := (Word(B[6]) shl 8) or B[7];
  for I := 0 to 7 do
    Guid.D4[I] := B[8 + I];
  Result := 0;
end;

{ ---- the string helper ---- }

function HelperLower(C: Char): Char;
begin
  if (C >= 'A') and (C <= 'Z') then
    Result := Chr(Ord(C) + 32)
  else
    Result := C;
end;

{ A[IA..] and B[IB..] (from 1), L characters, as CompareStr or CompareText }
function HelperCmp(const A: string; IA: SizeInt; const B: string; IB: SizeInt; L: SizeInt; IgnoreCase: Boolean): Integer;
var
  I: SizeInt;
  CA, CB: Char;
  HasA, HasB: Boolean;
begin
  Result := 0;
  for I := 0 to L - 1 do
  begin
    HasA := IA + I <= System.Length(A);
    HasB := IB + I <= System.Length(B);
    if not HasA and not HasB then
      Exit;
    if not HasA then
    begin
      Result := -1;
      Exit;
    end;
    if not HasB then
    begin
      Result := 1;
      Exit;
    end;
    CA := A[IA + I];
    CB := B[IB + I];
    if IgnoreCase then
    begin
      CA := HelperLower(CA);
      CB := HelperLower(CB);
    end;
    if CA <> CB then
    begin
      Result := Ord(CA) - Ord(CB);
      Exit;
    end;
  end;
end;

function TStringHelper.GetChar(AIndex: SizeInt): Char;
begin
  Result := Self[AIndex + 1];
end;

function TStringHelper.GetLength: SizeInt;
begin
  Result := System.Length(Self);
end;

class function TStringHelper.Compare(const A: string; const B: string): Integer;
begin
  Result := CompareStr(A, B);
end;

class function TStringHelper.Compare(const A: string; const B: string; IgnoreCase: Boolean): Integer;
begin
  if IgnoreCase then
    Result := SysUtils.CompareText(A, B)
  else
    Result := CompareStr(A, B);
end;

class function TStringHelper.Compare(const A: string; const B: string; Options: TCompareOptions): Integer;
begin
  Result := Compare(A, B, (coIgnoreCase in Options) or (coLingIgnoreCase in Options));
end;

class function TStringHelper.Compare(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt): Integer;
begin
  Result := HelperCmp(A, IndexA + 1, B, IndexB + 1, ALen, False);
end;

class function TStringHelper.Compare(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt; IgnoreCase: Boolean): Integer;
begin
  Result := HelperCmp(A, IndexA + 1, B, IndexB + 1, ALen, IgnoreCase);
end;

class function TStringHelper.CompareOrdinal(const A: string; const B: string): Integer;
var
  L: SizeInt;
begin
  L := System.Length(A);
  if System.Length(B) > L then
    L := System.Length(B);
  Result := HelperCmp(A, 1, B, 1, L, False);
end;

class function TStringHelper.CompareOrdinal(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt): Integer;
begin
  Result := HelperCmp(A, IndexA + 1, B, IndexB + 1, ALen, False);
end;

class function TStringHelper.CompareText(const A: string; const B: string): Integer;
begin
  Result := SysUtils.CompareText(A, B);
end;

class function TStringHelper.Copy(const Str: string): string;
begin
  Result := Str;
end;

class function TStringHelper.Create(AChar: Char; ACount: SizeInt): string;
begin
  Result := StringOfChar(AChar, ACount);
end;

class function TStringHelper.Create(const AValue: array of Char): string;
begin
  Result := Create(AValue, 0, System.Length(AValue));
end;

class function TStringHelper.Create(const AValue: array of Char; StartIndex: SizeInt; ALen: SizeInt): string;
var
  I: SizeInt;
begin
  System.SetLength(Result, ALen);
  for I := 0 to ALen - 1 do
    Result[I + 1] := AValue[StartIndex + I];
end;

class function TStringHelper.EndsText(const ASubText, AText: string): Boolean;
begin
  Result := (ASubText = '') or ((System.Length(ASubText) <= System.Length(AText)) and
    (SysUtils.CompareText(System.Copy(AText, System.Length(AText) - System.Length(ASubText) + 1, System.Length(ASubText)), ASubText) = 0));
end;

class function TStringHelper.Equals(const A: string; const B: string): Boolean;
begin
  Result := A = B;
end;

class function TStringHelper.Format(const AFormat: string; const Args: array of const): string;
begin
  Result := SysUtils.Format(AFormat, Args);
end;

class function TStringHelper.IsNullOrEmpty(const AValue: string): Boolean;
begin
  Result := AValue = '';
end;

class function TStringHelper.IsNullOrWhiteSpace(const AValue: string): Boolean;
begin
  Result := SysUtils.Trim(AValue) = '';
end;

class function TStringHelper.Join(const Separator: string; const Values: array of string): string;
begin
  Result := Join(Separator, Values, 0, System.Length(Values));
end;

class function TStringHelper.Join(const Separator: string; const Values: array of string; StartIndex: SizeInt; ACount: SizeInt): string;
var
  I: SizeInt;
begin
  Result := '';
  if (StartIndex < 0) or (ACount <= 0) or (StartIndex >= System.Length(Values)) then
    Exit;
  if StartIndex + ACount > System.Length(Values) then
    ACount := System.Length(Values) - StartIndex;
  for I := StartIndex to StartIndex + ACount - 1 do
  begin
    if I > StartIndex then
      Result := Result + Separator;
    Result := Result + Values[I];
  end;
end;

class function TStringHelper.LowerCase(const S: string): string;
begin
  Result := SysUtils.LowerCase(S);
end;

class function TStringHelper.UpperCase(const S: string): string;
begin
  Result := SysUtils.UpperCase(S);
end;

class function TStringHelper.Parse(const AValue: Boolean): string;
begin
  Result := BoolToStr(AValue);
end;

class function TStringHelper.Parse(const AValue: Integer): string;
begin
  Result := IntToStr(AValue);
end;

class function TStringHelper.Parse(const AValue: Int64): string;
begin
  Result := IntToStr(AValue);
end;

class function TStringHelper.Parse(const AValue: Double): string;
begin
  Result := FloatToStr(AValue);
end;

class function TStringHelper.ToBoolean(const S: string): Boolean;
begin
  Result := StrToBool(S);
end;

class function TStringHelper.ToDouble(const S: string): Double;
begin
  Result := StrToFloat(S);
end;

class function TStringHelper.ToExtended(const S: string): Extended;
begin
  Result := StrToFloat(S);
end;

class function TStringHelper.ToInt64(const S: string): Int64;
begin
  Result := StrToInt64(S);
end;

class function TStringHelper.ToInteger(const S: string): Integer;
begin
  Result := StrToInt(S);
end;

class function TStringHelper.ToSingle(const S: string): Single;
begin
  Result := StrToFloat(S);
end;

function TStringHelper.CompareTo(const B: string): Integer;
begin
  Result := CompareStr(Self, B);
end;

function TStringHelper.Contains(const AValue: string): Boolean;
begin
  Result := (AValue <> '') and (Pos(AValue, Self) > 0);
end;

procedure TStringHelper.CopyTo(SourceIndex: SizeInt; var Destination: array of Char; DestinationIndex: SizeInt; ACount: SizeInt);
var
  I: SizeInt;
begin
  for I := 0 to ACount - 1 do
    Destination[DestinationIndex + I] := Self[SourceIndex + I + 1];
end;

function TStringHelper.CountChar(const C: Char): SizeInt;
var
  I: SizeInt;
begin
  Result := 0;
  for I := 1 to System.Length(Self) do
    if Self[I] = C then
      Inc(Result);
end;

function TStringHelper.DeQuotedString: string;
begin
  Result := DeQuotedString('''');
end;

function TStringHelper.DeQuotedString(const AQuoteChar: Char): string;
var
  L, I, J: SizeInt;
begin
  L := System.Length(Self);
  if (L < 2) or (Self[1] <> AQuoteChar) or (Self[L] <> AQuoteChar) then
  begin
    Result := Self;
    Exit;
  end;
  System.SetLength(Result, L - 2);
  I := 2;
  J := 0;
  while I < L do
  begin
    Inc(J);
    Result[J] := Self[I];
    if (Self[I] = AQuoteChar) and (I + 1 < L) and (Self[I + 1] = AQuoteChar) then
      Inc(I);
    Inc(I);
  end;
  System.SetLength(Result, J);
end;

function TStringHelper.EndsWith(const AValue: string): Boolean;
begin
  Result := EndsWith(AValue, False);
end;

function TStringHelper.EndsWith(const AValue: string; IgnoreCase: Boolean): Boolean;
var
  L: SizeInt;
begin
  L := System.Length(AValue);
  Result := L = 0;
  if Result or (L > System.Length(Self)) then
    Exit;
  Result := HelperCmp(Self, System.Length(Self) - L + 1, AValue, 1, L, IgnoreCase) = 0;
end;

function TStringHelper.Equals(const AValue: string): Boolean;
begin
  Result := Self = AValue;
end;

function TStringHelper.Format(const Args: array of const): string;
begin
  Result := SysUtils.Format(Self, Args);
end;

function TStringHelper.GetHashCode: Integer;
var
  I: SizeInt;
  H: LongWord;
begin
  H := 0;
  for I := 1 to System.Length(Self) do
    H := (H shl 5) - H + Ord(Self[I]);
  Result := Integer(H);
end;

function TStringHelper.IndexOf(AValue: Char): SizeInt;
begin
  Result := IndexOf(AValue, 0, System.Length(Self));
end;

function TStringHelper.IndexOf(const AValue: string): SizeInt;
begin
  Result := IndexOf(AValue, 0, System.Length(Self));
end;

function TStringHelper.IndexOf(AValue: Char; StartIndex: SizeInt): SizeInt;
begin
  Result := IndexOf(AValue, StartIndex, System.Length(Self));
end;

function TStringHelper.IndexOf(const AValue: string; StartIndex: SizeInt): SizeInt;
begin
  Result := IndexOf(AValue, StartIndex, System.Length(Self));
end;

function TStringHelper.IndexOf(AValue: Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, Last: SizeInt;
begin
  Result := -1;
  if StartIndex < 0 then
    StartIndex := 0;
  Last := StartIndex + ACount;
  if Last > System.Length(Self) then
    Last := System.Length(Self);
  for I := StartIndex + 1 to Last do
    if Self[I] = AValue then
    begin
      Result := I - 1;
      Exit;
    end;
end;

function TStringHelper.IndexOf(const AValue: string; StartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, L, Last: SizeInt;
begin
  Result := -1;
  L := System.Length(AValue);
  if (L = 0) or (StartIndex < 0) then
    Exit;
  Last := StartIndex + ACount;
  if Last > System.Length(Self) then
    Last := System.Length(Self);
  for I := StartIndex + 1 to Last - L + 1 do
    if HelperCmp(Self, I, AValue, 1, L, False) = 0 then
    begin
      Result := I - 1;
      Exit;
    end;
end;

function TStringHelper.IndexOfUnQuoted(const AValue: string; StartQuote, EndQuote: Char; StartIndex: SizeInt = 0): SizeInt;
var
  I, L, Depth: SizeInt;
begin
  Result := -1;
  L := System.Length(AValue);
  if L = 0 then
    Exit;
  Depth := 0;
  I := StartIndex + 1;
  while I <= System.Length(Self) - L + 1 do
  begin
    if (Depth > 0) and (Self[I] = EndQuote) then
      Dec(Depth)
    else if Self[I] = StartQuote then
    begin
      if StartQuote = EndQuote then
        Depth := 1 - Depth
      else
        Inc(Depth);
    end
    else if (Depth = 0) and (HelperCmp(Self, I, AValue, 1, L, False) = 0) then
    begin
      Result := I - 1;
      Exit;
    end;
    Inc(I);
  end;
end;

function TStringHelper.IndexOfAny(const AnyOf: array of Char): SizeInt;
begin
  Result := IndexOfAny(AnyOf, 0, System.Length(Self));
end;

function TStringHelper.IndexOfAny(const AnyOf: array of Char; StartIndex: SizeInt): SizeInt;
begin
  Result := IndexOfAny(AnyOf, StartIndex, System.Length(Self));
end;

function TStringHelper.IndexOfAny(const AnyOf: array of Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, K, Last: SizeInt;
begin
  Result := -1;
  if StartIndex < 0 then
    StartIndex := 0;
  Last := StartIndex + ACount;
  if Last > System.Length(Self) then
    Last := System.Length(Self);
  for I := StartIndex + 1 to Last do
    for K := 0 to High(AnyOf) do
      if Self[I] = AnyOf[K] then
      begin
        Result := I - 1;
        Exit;
      end;
end;

function TStringHelper.IndexOfAny(const AnyOf: array of string): SizeInt;
var
  M: SizeInt;
begin
  Result := IndexOfAny(AnyOf, 0, System.Length(Self), M);
end;

function TStringHelper.IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt): SizeInt;
var
  M: SizeInt;
begin
  Result := IndexOfAny(AnyOf, StartIndex, System.Length(Self), M);
end;

function TStringHelper.IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  M: SizeInt;
begin
  Result := IndexOfAny(AnyOf, StartIndex, ACount, M);
end;

function TStringHelper.IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt; ACount: SizeInt; out AMatch: SizeInt): SizeInt;
var
  I, K, L, Last: SizeInt;
begin
  Result := -1;
  AMatch := -1;
  if StartIndex < 0 then
    StartIndex := 0;
  Last := StartIndex + ACount;
  if Last > System.Length(Self) then
    Last := System.Length(Self);
  for I := StartIndex + 1 to Last do
    for K := 0 to High(AnyOf) do
    begin
      L := System.Length(AnyOf[K]);
      if (L > 0) and (I + L - 1 <= Last) and (HelperCmp(Self, I, AnyOf[K], 1, L, False) = 0) then
      begin
        Result := I - 1;
        AMatch := K;
        Exit;
      end;
    end;
end;

function TStringHelper.IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char): SizeInt;
begin
  Result := IndexOfAnyUnquoted(AnyOf, StartQuote, EndQuote, 0, System.Length(Self));
end;

function TStringHelper.IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char; StartIndex: SizeInt): SizeInt;
begin
  Result := IndexOfAnyUnquoted(AnyOf, StartQuote, EndQuote, StartIndex, System.Length(Self));
end;

function TStringHelper.IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, K, Last, Depth: SizeInt;
  C: Char;
begin
  Result := -1;
  Depth := 0;
  if StartIndex < 0 then
    StartIndex := 0;
  Last := StartIndex + ACount;
  if Last > System.Length(Self) then
    Last := System.Length(Self);
  for I := StartIndex + 1 to Last do
  begin
    C := Self[I];
    if (Depth > 0) and (C = EndQuote) then
    begin
      Dec(Depth);
      Continue;
    end;
    if C = StartQuote then
    begin
      if StartQuote = EndQuote then
        Depth := 1 - Depth
      else
        Inc(Depth);
      Continue;
    end;
    if Depth = 0 then
      for K := 0 to High(AnyOf) do
        if C = AnyOf[K] then
        begin
          Result := I - 1;
          Exit;
        end;
  end;
end;

{ (as Delphi's and Free Pascal's: Self changed too) }
function TStringHelper.Insert(StartIndex: SizeInt; const AValue: string): string;
begin
  System.Insert(AValue, Self, StartIndex + 1);
  Result := Self;
end;

function TStringHelper.IsDelimiter(const Delimiters: string; Index: SizeInt): Boolean;
begin
  Result := SysUtils.IsDelimiter(Delimiters, Self, Index + 1);
end;

function TStringHelper.IsEmpty: Boolean;
begin
  Result := System.Length(Self) = 0;
end;

function TStringHelper.LastDelimiter(const Delims: string): SizeInt;
begin
  Result := SysUtils.LastDelimiter(Delims, Self) - 1;
end;

function TStringHelper.LastIndexOf(AValue: Char): SizeInt;
begin
  Result := LastIndexOf(AValue, System.Length(Self) - 1, System.Length(Self));
end;

function TStringHelper.LastIndexOf(const AValue: string): SizeInt;
begin
  Result := LastIndexOf(AValue, System.Length(Self) - 1, System.Length(Self));
end;

function TStringHelper.LastIndexOf(AValue: Char; AStartIndex: SizeInt): SizeInt;
begin
  Result := LastIndexOf(AValue, AStartIndex, System.Length(Self));
end;

function TStringHelper.LastIndexOf(const AValue: string; AStartIndex: SizeInt): SizeInt;
begin
  Result := LastIndexOf(AValue, AStartIndex, System.Length(Self));
end;

{ backwards from AStartIndex, ACount characters }
function TStringHelper.LastIndexOf(AValue: Char; AStartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, Lowest: SizeInt;
begin
  Result := -1;
  Lowest := AStartIndex - ACount + 2;
  if Lowest < 1 then
    Lowest := 1;
  I := AStartIndex + 1;
  if I > System.Length(Self) then
    I := System.Length(Self);
  while I >= Lowest do
  begin
    if Self[I] = AValue then
    begin
      Result := I - 1;
      Exit;
    end;
    Dec(I);
  end;
end;

function TStringHelper.LastIndexOf(const AValue: string; AStartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, L, Lowest: SizeInt;
begin
  Result := -1;
  L := System.Length(AValue);
  if (L = 0) or (L > System.Length(Self)) then
    Exit;
  I := AStartIndex + 1;
  if I > System.Length(Self) then
    I := System.Length(Self);
  I := I - L + 1;
  Lowest := AStartIndex - ACount + 2;
  if Lowest < 1 then
    Lowest := 1;
  while I >= Lowest do
  begin
    if HelperCmp(Self, I, AValue, 1, L, False) = 0 then
    begin
      Result := I - 1;
      Exit;
    end;
    Dec(I);
  end;
end;

function TStringHelper.LastIndexOfAny(const AnyOf: array of Char): SizeInt;
begin
  Result := LastIndexOfAny(AnyOf, System.Length(Self) - 1, System.Length(Self));
end;

function TStringHelper.LastIndexOfAny(const AnyOf: array of Char; AStartIndex: SizeInt): SizeInt;
begin
  Result := LastIndexOfAny(AnyOf, AStartIndex, System.Length(Self));
end;

function TStringHelper.LastIndexOfAny(const AnyOf: array of Char; AStartIndex: SizeInt; ACount: SizeInt): SizeInt;
var
  I, K, Lowest: SizeInt;
begin
  Result := -1;
  Lowest := AStartIndex - ACount + 2;
  if Lowest < 1 then
    Lowest := 1;
  I := AStartIndex + 1;
  if I > System.Length(Self) then
    I := System.Length(Self);
  while I >= Lowest do
  begin
    for K := 0 to High(AnyOf) do
      if Self[I] = AnyOf[K] then
      begin
        Result := I - 1;
        Exit;
      end;
    Dec(I);
  end;
end;

function TStringHelper.PadLeft(ATotalWidth: SizeInt): string;
begin
  Result := PadLeft(ATotalWidth, ' ');
end;

function TStringHelper.PadLeft(ATotalWidth: SizeInt; PaddingChar: Char): string;
begin
  Result := Self;
  if ATotalWidth > System.Length(Result) then
    Result := StringOfChar(PaddingChar, ATotalWidth - System.Length(Result)) + Result;
end;

function TStringHelper.PadRight(ATotalWidth: SizeInt): string;
begin
  Result := PadRight(ATotalWidth, ' ');
end;

function TStringHelper.PadRight(ATotalWidth: SizeInt; PaddingChar: Char): string;
begin
  Result := Self;
  if ATotalWidth > System.Length(Result) then
    Result := Result + StringOfChar(PaddingChar, ATotalWidth - System.Length(Result));
end;

function TStringHelper.QuotedString: string;
begin
  Result := QuotedStr(Self);
end;

function TStringHelper.QuotedString(const AQuoteChar: Char): string;
begin
  Result := AnsiQuotedStr(Self, AQuoteChar);
end;

function TStringHelper.Remove(StartIndex: SizeInt): string;
begin
  Result := Remove(StartIndex, System.Length(Self) - StartIndex);
end;

function TStringHelper.Remove(StartIndex: SizeInt; ACount: SizeInt): string;
begin
  Result := Self;
  System.Delete(Result, StartIndex + 1, ACount);
end;

function TStringHelper.Replace(OldChar: Char; NewChar: Char): string;
begin
  Result := Replace(OldChar, NewChar, [rfReplaceAll]);
end;

function TStringHelper.Replace(OldChar: Char; NewChar: Char; ReplaceFlags: TReplaceFlags): string;
var
  I: SizeInt;
begin
  Result := Self;
  for I := 1 to System.Length(Result) do
    if (Result[I] = OldChar) or ((rfIgnoreCase in ReplaceFlags) and (HelperLower(Result[I]) = HelperLower(OldChar))) then
    begin
      Result[I] := NewChar;
      if not (rfReplaceAll in ReplaceFlags) then
        Exit;
    end;
end;

function TStringHelper.Replace(const OldValue: string; const NewValue: string): string;
begin
  Result := StringReplace(Self, OldValue, NewValue, [rfReplaceAll]);
end;

function TStringHelper.Replace(const OldValue: string; const NewValue: string; ReplaceFlags: TReplaceFlags): string;
begin
  Result := StringReplace(Self, OldValue, NewValue, ReplaceFlags);
end;

{ the separators' places, Separators (characters) or SepStrs (strings), outside AQuoteStart .. AQuoteEnd if
  given: Free Pascal's Split -- an empty string's one empty part, a last separator's empty last part }
function HelperSplit(const S: string; const Seps: array of Char; const SepStrs: array of string; ByStr: Boolean;
  AQuoteStart, AQuoteEnd: Char; ACount: SizeInt; Options: TStringSplitOptions): TStringArray;
var
  N, Start, Sep, SepLen, M: SizeInt;
  T: string;

  function NextSep(From: SizeInt): SizeInt;
  begin
    SepLen := 1;
    if ByStr then
    begin
      Result := S.IndexOfAny(SepStrs, From, System.Length(S), M);
      if Result >= 0 then
        SepLen := System.Length(SepStrs[M]);
    end
    else if AQuoteStart <> #0 then
      Result := S.IndexOfAnyUnquoted(Seps, AQuoteStart, AQuoteEnd, From)
    else
      Result := S.IndexOfAny(Seps, From);
  end;

  procedure Add(const Part: string);
  begin
    if (Part = '') and (Options = ExcludeEmpty) then
      Exit;
    System.SetLength(Result, N + 1);
    Result[N] := Part;
    Inc(N);
  end;

begin
  System.SetLength(Result, 0);
  N := 0;
  Start := 0;
  Sep := NextSep(0);
  while (Sep <> -1) and ((ACount = 0) or (N < ACount)) do
  begin
    T := System.Copy(S, Start + 1, Sep - Start);
    Add(T);
    Start := Sep + SepLen;
    Sep := NextSep(Start);
  end;
  if (Start <= System.Length(S)) and ((ACount = 0) or (N < ACount)) then
    Add(System.Copy(S, Start + 1, MaxInt));
  if (Options = ExcludeLastEmpty) and (N > 0) and (Result[N - 1] = '') then
    System.SetLength(Result, N - 1);
end;

function TStringHelper.Split(const Separators: array of Char): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, #0, #0, 0, None);
end;

function TStringHelper.Split(const Separators: array of Char; ACount: SizeInt): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, #0, #0, ACount, None);
end;

function TStringHelper.Split(const Separators: array of Char; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, #0, #0, 0, Options);
end;

function TStringHelper.Split(const Separators: array of Char; ACount: SizeInt; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, #0, #0, ACount, Options);
end;

function TStringHelper.Split(const Separators: array of string): TStringArray;
begin
  Result := HelperSplit(Self, [], Separators, True, #0, #0, 0, None);
end;

function TStringHelper.Split(const Separators: array of string; ACount: SizeInt): TStringArray;
begin
  Result := HelperSplit(Self, [], Separators, True, #0, #0, ACount, None);
end;

function TStringHelper.Split(const Separators: array of string; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, [], Separators, True, #0, #0, 0, Options);
end;

function TStringHelper.Split(const Separators: array of string; ACount: SizeInt; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, [], Separators, True, #0, #0, ACount, Options);
end;

function TStringHelper.Split(const Separators: array of Char; AQuote: Char): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, AQuote, AQuote, 0, None);
end;

function TStringHelper.Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, AQuoteStart, AQuoteEnd, 0, None);
end;

function TStringHelper.Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, AQuoteStart, AQuoteEnd, 0, Options);
end;

function TStringHelper.Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; ACount: SizeInt): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, AQuoteStart, AQuoteEnd, ACount, None);
end;

function TStringHelper.Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; ACount: SizeInt; Options: TStringSplitOptions): TStringArray;
begin
  Result := HelperSplit(Self, Separators, [], False, AQuoteStart, AQuoteEnd, ACount, Options);
end;

function TStringHelper.StartsWith(const AValue: string): Boolean;
begin
  Result := StartsWith(AValue, False);
end;

function TStringHelper.StartsWith(const AValue: string; IgnoreCase: Boolean): Boolean;
var
  L: SizeInt;
begin
  L := System.Length(AValue);
  Result := L = 0;
  if Result or (L > System.Length(Self)) then
    Exit;
  Result := HelperCmp(Self, 1, AValue, 1, L, IgnoreCase) = 0;
end;

function TStringHelper.Substring(AStartIndex: SizeInt): string;
begin
  Result := System.Copy(Self, AStartIndex + 1, System.Length(Self) - AStartIndex);
end;

function TStringHelper.Substring(AStartIndex: SizeInt; ALen: SizeInt): string;
begin
  Result := System.Copy(Self, AStartIndex + 1, ALen);
end;

function TStringHelper.ToBoolean: Boolean;
begin
  Result := StrToBool(Self);
end;

function TStringHelper.ToInteger: Integer;
begin
  Result := StrToInt(Self);
end;

function TStringHelper.ToInt64: Int64;
begin
  Result := StrToInt64(Self);
end;

function TStringHelper.ToSingle: Single;
begin
  Result := StrToFloat(Self);
end;

function TStringHelper.ToDouble: Double;
begin
  Result := StrToFloat(Self);
end;

function TStringHelper.ToExtended: Extended;
begin
  Result := StrToFloat(Self);
end;

function TStringHelper.ToCharArray: TCharArray;
begin
  Result := ToCharArray(0, System.Length(Self));
end;

function TStringHelper.ToCharArray(AStartIndex: SizeInt; ALen: SizeInt): TCharArray;
var
  I: SizeInt;
begin
  System.SetLength(Result, ALen);
  for I := 0 to ALen - 1 do
    Result[I] := Self[AStartIndex + I + 1];
end;

function TStringHelper.ToLower: string;
begin
  Result := SysUtils.LowerCase(Self);
end;

function TStringHelper.ToLowerInvariant: string;
begin
  Result := SysUtils.LowerCase(Self);
end;

function TStringHelper.ToUpper: string;
begin
  Result := SysUtils.UpperCase(Self);
end;

function TStringHelper.ToUpperInvariant: string;
begin
  Result := SysUtils.UpperCase(Self);
end;

function TStringHelper.Trim: string;
begin
  Result := SysUtils.Trim(Self);
end;

function TStringHelper.TrimLeft: string;
begin
  Result := SysUtils.TrimLeft(Self);
end;

function TStringHelper.TrimRight: string;
begin
  Result := SysUtils.TrimRight(Self);
end;

function HelperIn(C: Char; const Chars: array of Char): Boolean;
var
  K: Integer;
begin
  Result := False;
  for K := 0 to High(Chars) do
    if C = Chars[K] then
    begin
      Result := True;
      Exit;
    end;
end;

function TStringHelper.Trim(const ATrimChars: array of Char): string;
begin
  Result := Self.TrimLeft(ATrimChars).TrimRight(ATrimChars);
end;

function TStringHelper.TrimLeft(const ATrimChars: array of Char): string;
var
  I: SizeInt;
begin
  I := 1;
  while (I <= System.Length(Self)) and HelperIn(Self[I], ATrimChars) do
    Inc(I);
  Result := System.Copy(Self, I, MaxInt);
end;

function TStringHelper.TrimRight(const ATrimChars: array of Char): string;
var
  I: SizeInt;
begin
  I := System.Length(Self);
  while (I > 0) and HelperIn(Self[I], ATrimChars) do
    Dec(I);
  Result := System.Copy(Self, 1, I);
end;

function TStringHelper.TrimEnd(const ATrimChars: array of Char): string;
begin
  Result := TrimRight(ATrimChars);
end;

function TStringHelper.TrimStart(const ATrimChars: array of Char): string;
begin
  Result := TrimLeft(ATrimChars);
end;

{ ---- encodings ---- }

type
  TCodePoints = array of LongWord;

  { UTF-8's bytes: the string's own }
  TUTF8Enc = class(TEncoding)
  protected
    function Encode(const S: string): TBytes; override;
    function Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string; override;
  public
    function GetMaxByteCount(CharCount: Integer): Integer; override;
    function GetMaxCharCount(ByteCount: Integer): Integer; override;
    function IsSingleByte: Boolean; override;
  end;

  { UTF-16's, little or big end first }
  TUTF16Enc = class(TEncoding)
  protected
    FBig: Boolean;
    function Encode(const S: string): TBytes; override;
    function Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string; override;
  public
    function GetMaxByteCount(CharCount: Integer): Integer; override;
    function GetMaxCharCount(ByteCount: Integer): Integer; override;
    function IsSingleByte: Boolean; override;
  end;

  { ASCII's: a character above 127 a '?' }
  TASCIIEnc = class(TEncoding)
  protected
    function Encode(const S: string): TBytes; override;
    function Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string; override;
  end;

var
  EncUTF8, EncUnicode, EncBigUnicode, EncASCII, EncSystem: TEncoding;

{ a string's code points (UTF-8's, a broken sequence U+FFFD) }
function CodePointsOf(const S: string): TCodePoints;
var
  I, L, N, K, Need: Integer;
  B: Byte;
  C: LongWord;
begin
  System.SetLength(Result, Length(S));
  N := 0;
  I := 1;
  L := Length(S);
  while I <= L do
  begin
    B := Byte(S[I]);
    Inc(I);
    if B < $80 then
    begin
      C := B;
      Need := 0;
    end
    else if (B and $E0) = $C0 then
    begin
      C := B and $1F;
      Need := 1;
    end
    else if (B and $F0) = $E0 then
    begin
      C := B and $0F;
      Need := 2;
    end
    else if (B and $F8) = $F0 then
    begin
      C := B and $07;
      Need := 3;
    end
    else
    begin
      C := $FFFD;
      Need := 0;
    end;
    for K := 1 to Need do
    begin
      if (I > L) or ((Byte(S[I]) and $C0) <> $80) then
      begin
        C := $FFFD;
        Break;
      end;
      C := (C shl 6) or (Byte(S[I]) and $3F);
      Inc(I);
    end;
    Result[N] := C;
    Inc(N);
  end;
  System.SetLength(Result, N);
end;

procedure PutUTF8(var S: string; var N: Integer; C: LongWord);
begin
  if N + 4 > Length(S) then
    System.SetLength(S, Length(S) * 2 + 8);
  if C < $80 then
  begin
    Inc(N);
    S[N] := Chr(C);
  end
  else if C < $800 then
  begin
    S[N + 1] := Chr($C0 or (C shr 6));
    S[N + 2] := Chr($80 or (C and $3F));
    Inc(N, 2);
  end
  else if C < $10000 then
  begin
    S[N + 1] := Chr($E0 or (C shr 12));
    S[N + 2] := Chr($80 or ((C shr 6) and $3F));
    S[N + 3] := Chr($80 or (C and $3F));
    Inc(N, 3);
  end
  else
  begin
    S[N + 1] := Chr($F0 or (C shr 18));
    S[N + 2] := Chr($80 or ((C shr 12) and $3F));
    S[N + 3] := Chr($80 or ((C shr 6) and $3F));
    S[N + 4] := Chr($80 or (C and $3F));
    Inc(N, 4);
  end;
end;

{ UTF-16's units of a string }
function UnitsOf(const S: string): TUnicodeCharArray;
var
  P: TCodePoints;
  I, N: Integer;
  C: LongWord;
begin
  P := CodePointsOf(S);
  System.SetLength(Result, Length(P) * 2);
  N := 0;
  for I := 0 to High(P) do
  begin
    C := P[I];
    if C >= $10000 then
    begin
      Dec(C, $10000);
      Result[N] := WideChar($D800 or (C shr 10));
      Result[N + 1] := WideChar($DC00 or (C and $3FF));
      Inc(N, 2);
    end
    else
    begin
      Result[N] := WideChar(C);
      Inc(N);
    end;
  end;
  System.SetLength(Result, N);
end;

{ a string of UTF-16's units }
function StringOfUnits(const U: TUnicodeCharArray): string;
var
  I, N: Integer;
  C, D: LongWord;
begin
  System.SetLength(Result, Length(U) + 8);
  N := 0;
  I := 0;
  while I < Length(U) do
  begin
    C := Ord(U[I]);
    Inc(I);
    if (C >= $D800) and (C < $DC00) and (I < Length(U)) then
    begin
      D := Ord(U[I]);
      if (D >= $DC00) and (D < $E000) then
      begin
        C := $10000 + ((C - $D800) shl 10) + (D - $DC00);
        Inc(I);
      end
      else
        C := $FFFD;
    end
    else if (C >= $D800) and (C < $E000) then
      C := $FFFD;
    PutUTF8(Result, N, C);
  end;
  System.SetLength(Result, N);
end;

function TUTF8Enc.Encode(const S: string): TBytes;
begin
  Result := BytesOf(S);
end;

function TUTF8Enc.Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string;
begin
  System.SetLength(Result, ByteCount);
  if ByteCount > 0 then
    Move(Bytes[ByteIndex], Result[1], ByteCount);
  { as Free Pascal's: broken sequences U+FFFD }
  Result := StringOfUnits(UnitsOf(Result));
end;

function TUTF8Enc.GetMaxByteCount(CharCount: Integer): Integer;
begin
  Result := (CharCount + 1) * 3;
end;

function TUTF8Enc.GetMaxCharCount(ByteCount: Integer): Integer;
begin
  Result := ByteCount + 1;
end;

function TUTF8Enc.IsSingleByte: Boolean;
begin
  Result := False;
end;

function TUTF16Enc.Encode(const S: string): TBytes;
var
  U: TUnicodeCharArray;
  I: Integer;
  W: Word;
begin
  U := UnitsOf(S);
  System.SetLength(Result, Length(U) * 2);
  for I := 0 to High(U) do
  begin
    W := Ord(U[I]);
    if FBig then
    begin
      Result[I * 2] := W shr 8;
      Result[I * 2 + 1] := W and $FF;
    end
    else
    begin
      Result[I * 2] := W and $FF;
      Result[I * 2 + 1] := W shr 8;
    end;
  end;
end;

function TUTF16Enc.Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string;
var
  U: TUnicodeCharArray;
  I: Integer;
begin
  System.SetLength(U, ByteCount div 2);
  for I := 0 to High(U) do
    if FBig then
      U[I] := WideChar((Word(Bytes[ByteIndex + I * 2]) shl 8) or Bytes[ByteIndex + I * 2 + 1])
    else
      U[I] := WideChar((Word(Bytes[ByteIndex + I * 2 + 1]) shl 8) or Bytes[ByteIndex + I * 2]);
  Result := StringOfUnits(U);
end;

function TUTF16Enc.GetMaxByteCount(CharCount: Integer): Integer;
begin
  Result := (CharCount + 1) * 2;
end;

function TUTF16Enc.GetMaxCharCount(ByteCount: Integer): Integer;
begin
  Result := ByteCount div 2 + (ByteCount and 1) + 1;
end;

function TUTF16Enc.IsSingleByte: Boolean;
begin
  Result := False;
end;

function TASCIIEnc.Encode(const S: string): TBytes;
var
  P: TCodePoints;
  I: Integer;
begin
  P := CodePointsOf(S);
  System.SetLength(Result, Length(P));
  for I := 0 to High(P) do
    if P[I] < $80 then
      Result[I] := P[I]
    else
      Result[I] := Ord('?');
end;

function TASCIIEnc.Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string;
var
  I: Integer;
begin
  System.SetLength(Result, ByteCount);
  for I := 0 to ByteCount - 1 do
    if Bytes[ByteIndex + I] < $80 then
      Result[I + 1] := Chr(Bytes[ByteIndex + I])
    else
      Result[I + 1] := '?';
end;

function MakeEnc(E: TEncoding; CP: Cardinal; const Name: string; const Pre: array of Byte): TEncoding;
var
  I: Integer;
begin
  E.FCodePage := CP;
  E.FName := Name;
  E.FStandard := True;
  System.SetLength(E.FPreamble, Length(Pre));
  for I := 0 to High(Pre) do
    E.FPreamble[I] := Pre[I];
  Result := E;
end;

class function TEncoding.UTF8: TEncoding;
begin
  if EncUTF8 = nil then
    EncUTF8 := MakeEnc(TUTF8Enc.Create, CP_UTF8, 'Unicode (UTF-8)', [$EF, $BB, $BF]);
  Result := EncUTF8;
end;

class function TEncoding.Unicode: TEncoding;
begin
  if EncUnicode = nil then
    EncUnicode := MakeEnc(TUTF16Enc.Create, CP_UTF16, 'Unicode (UTF-16LE)', [$FF, $FE]);
  Result := EncUnicode;
end;

class function TEncoding.BigEndianUnicode: TEncoding;
var
  E: TUTF16Enc;
begin
  if EncBigUnicode = nil then
  begin
    E := TUTF16Enc.Create;
    E.FBig := True;
    EncBigUnicode := MakeEnc(E, CP_UTF16BE, 'Unicode (UTF-16BE)', [$FE, $FF]);
  end;
  Result := EncBigUnicode;
end;

class function TEncoding.ASCII: TEncoding;
begin
  if EncASCII = nil then
    EncASCII := MakeEnc(TASCIIEnc.Create, CP_ASCII, 'US-ASCII', []);
  Result := EncASCII;
end;

{ the system's code page is UTF-8's here: ANSI, Default and the system's encoding are UTF-8 without its mark }
class function TEncoding.SystemEncoding: TEncoding;
begin
  if EncSystem = nil then
    EncSystem := MakeEnc(TUTF8Enc.Create, CP_UTF8, 'Unicode (UTF-8)', []);
  Result := EncSystem;
end;

class function TEncoding.ANSI: TEncoding;
begin
  Result := SystemEncoding;
end;

class function TEncoding.Default: TEncoding;
begin
  Result := SystemEncoding;
end;

class function TEncoding.GetEncoding(CodePage: Integer): TEncoding;
begin
  case CodePage of
    CP_UTF8: Result := UTF8;
    CP_UTF16: Result := Unicode;
    CP_UTF16BE: Result := BigEndianUnicode;
    CP_ASCII: Result := ASCII;
    0: Result := SystemEncoding;
  else
    raise EEncodingError.CreateFmt('Invalid code page: %d', [CodePage]);
  end;
  Result := Result.Clone;
end;

class function TEncoding.GetEncoding(const EncodingName: string): TEncoding;
var
  N: string;
begin
  N := LowerCase(EncodingName);
  if (N = 'utf-8') or (N = 'utf8') then
    Result := GetEncoding(CP_UTF8)
  else if (N = 'utf-16') or (N = 'utf-16le') or (N = 'unicode') then
    Result := GetEncoding(CP_UTF16)
  else if N = 'utf-16be' then
    Result := GetEncoding(CP_UTF16BE)
  else if (N = 'us-ascii') or (N = 'ascii') then
    Result := GetEncoding(CP_ASCII)
  else
    raise EEncodingError.CreateFmt('Invalid encoding name: %s', [EncodingName]);
end;

class function TEncoding.IsStandardEncoding(AEncoding: TEncoding): Boolean;
begin
  Result := (AEncoding <> nil) and AEncoding.FStandard;
end;

class function TEncoding.GetBufferEncoding(const Buffer: TBytes; var AEncoding: TEncoding): Integer;
begin
  Result := GetBufferEncoding(Buffer, AEncoding, Default);
end;

class function TEncoding.GetBufferEncoding(const Buffer: TBytes; var AEncoding: TEncoding; ADefaultEncoding: TEncoding): Integer;

  function Starts(E: TEncoding): Boolean;
  var
    P: TBytes;
    I: Integer;
  begin
    P := E.GetPreamble;
    Result := (Length(P) > 0) and (Length(Buffer) >= Length(P));
    if Result then
      for I := 0 to High(P) do
        if Buffer[I] <> P[I] then
          Result := False;
  end;

begin
  Result := 0;
  if AEncoding = nil then
  begin
    if Starts(UTF8) then
      AEncoding := UTF8
    else if Starts(Unicode) then
      AEncoding := Unicode
    else if Starts(BigEndianUnicode) then
      AEncoding := BigEndianUnicode
    else
    begin
      AEncoding := ADefaultEncoding;
      Exit;
    end;
    Result := Length(AEncoding.GetPreamble);
  end
  else if Starts(AEncoding) then
    Result := Length(AEncoding.GetPreamble);
end;

class function TEncoding.Convert(Source, Destination: TEncoding; const Bytes: TBytes): TBytes;
begin
  Result := Destination.GetBytes(Source.GetString(Bytes));
end;

class function TEncoding.Convert(Source, Destination: TEncoding; const Bytes: TBytes; StartIndex, Count: Integer): TBytes;
begin
  Result := Destination.GetBytes(Source.GetString(Bytes, StartIndex, Count));
end;

class procedure TEncoding.FreeEncodings;
begin
  FreeAndNil(EncUTF8);
  FreeAndNil(EncUnicode);
  FreeAndNil(EncBigUnicode);
  FreeAndNil(EncASCII);
  FreeAndNil(EncSystem);
end;

function TEncoding.Clone: TEncoding;
begin
  { the standard encodings are shared, as Delphi's }
  Result := Self;
end;

function TEncoding.GetByteCount(const S: string): Integer;
begin
  Result := Length(Encode(S));
end;

function TEncoding.GetByteCount(const S: string; CharIndex, CharCount: Integer): Integer;
var
  U: TUnicodeCharArray;
begin
  U := System.Copy(UnitsOf(S), CharIndex - 1, CharCount);
  Result := Length(Encode(StringOfUnits(U)));
end;

function TEncoding.GetByteCount(const Chars: TUnicodeCharArray): Integer;
begin
  Result := Length(Encode(StringOfUnits(Chars)));
end;

function TEncoding.GetBytes(const S: string): TBytes;
begin
  Result := Encode(S);
end;

function TEncoding.GetBytes(const S: string; CharIndex, CharCount: Integer; var Bytes: TBytes; ByteIndex: Integer): Integer;
var
  B: TBytes;
  U: TUnicodeCharArray;
begin
  U := System.Copy(UnitsOf(S), CharIndex - 1, CharCount);
  B := Encode(StringOfUnits(U));
  Result := Length(B);
  if ByteIndex + Result > Length(Bytes) then
    raise EEncodingError.Create('Destination array is not long enough');
  if Result > 0 then
    Move(B[0], Bytes[ByteIndex], Result);
end;

function TEncoding.GetBytes(const Chars: TUnicodeCharArray): TBytes;
begin
  Result := Encode(StringOfUnits(Chars));
end;

function TEncoding.GetCharCount(const Bytes: TBytes): Integer;
begin
  Result := GetCharCount(Bytes, 0, Length(Bytes));
end;

function TEncoding.GetCharCount(const Bytes: TBytes; ByteIndex, ByteCount: Integer): Integer;
begin
  Result := Length(UnitsOf(Decode(Bytes, ByteIndex, ByteCount)));
end;

function TEncoding.GetChars(const Bytes: TBytes): TUnicodeCharArray;
begin
  Result := UnitsOf(Decode(Bytes, 0, Length(Bytes)));
end;

function TEncoding.GetChars(const Bytes: TBytes; ByteIndex, ByteCount: Integer): TUnicodeCharArray;
begin
  Result := UnitsOf(Decode(Bytes, ByteIndex, ByteCount));
end;

function TEncoding.GetString(const Bytes: TBytes): string;
begin
  Result := Decode(Bytes, 0, Length(Bytes));
end;

function TEncoding.GetString(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string;
begin
  if (ByteIndex < 0) or (ByteCount < 0) or (ByteIndex + ByteCount > Length(Bytes)) then
    raise EEncodingError.Create('Index out of bounds');
  Result := Decode(Bytes, ByteIndex, ByteCount);
end;

function TEncoding.GetAnsiBytes(const S: string): TBytes;
begin
  Result := Encode(S);
end;

function TEncoding.GetAnsiString(const Bytes: TBytes): string;
begin
  Result := Decode(Bytes, 0, Length(Bytes));
end;

function TEncoding.GetMaxByteCount(CharCount: Integer): Integer;
begin
  Result := CharCount;
end;

function TEncoding.GetMaxCharCount(ByteCount: Integer): Integer;
begin
  Result := ByteCount;
end;

function TEncoding.GetPreamble: TBytes;
begin
  Result := System.Copy(FPreamble, 0, Length(FPreamble));
end;

function TEncoding.IsSingleByte: Boolean;
begin
  Result := True;
end;

{ ---- TStringBuilder ---- }

constructor TStringBuilder.Create;
begin
  Create(64, MaxInt);
end;

constructor TStringBuilder.Create(ACapacity: Integer);
begin
  Create(ACapacity, MaxInt);
end;

constructor TStringBuilder.Create(const AValue: string);
begin
  Create(AValue, 64);
end;

constructor TStringBuilder.Create(ACapacity: Integer; AMaxCapacity: Integer);
begin
  inherited Create;
  FMaxCapacity := AMaxCapacity;
  if ACapacity < 0 then
    ACapacity := 0;
  System.SetLength(FData, ACapacity);
  FLength := 0;
end;

constructor TStringBuilder.Create(const AValue: string; ACapacity: Integer);
begin
  Create(ACapacity, MaxInt);
  DoAppend(AValue);
end;

constructor TStringBuilder.Create(const AValue: string; StartIndex: Integer; ALength: Integer; ACapacity: Integer);
begin
  Create(System.Copy(AValue, StartIndex + 1, ALength), ACapacity);
end;

function TStringBuilder.GetCapacity: Integer;
begin
  Result := System.Length(FData);
end;

procedure TStringBuilder.SetCapacity(AValue: Integer);
begin
  if AValue > FMaxCapacity then
    raise ERangeError.CreateFmt('Capacity %d exceeds the maximum %d', [AValue, FMaxCapacity]);
  if AValue < FLength then
    raise ERangeError.CreateFmt('Capacity %d is less than the length %d', [AValue, FLength]);
  System.SetLength(FData, AValue);
end;

function TStringBuilder.EnsureCapacity(ACapacity: Integer): Integer;
begin
  if Capacity < ACapacity then
    Capacity := ACapacity;
  Result := Capacity;
end;

procedure TStringBuilder.CheckRange(Idx, Count, MaxLen: Integer);
begin
  if (Idx < 0) or (Idx + Count > MaxLen) then
    raise ERangeError.CreateFmt('Index %d (count %d) out of bounds (0..%d)', [Idx, Count, MaxLen]);
end;

function TStringBuilder.GetC(Index: Integer): Char;
begin
  CheckRange(Index, 0, FLength - 1);
  Result := FData[Index + 1];
end;

procedure TStringBuilder.SetC(Index: Integer; AValue: Char);
begin
  CheckRange(Index, 0, FLength - 1);
  FData[Index + 1] := AValue;
end;

procedure TStringBuilder.SetLength(AValue: Integer);
var
  I: Integer;
begin
  if AValue < 0 then
    raise ERangeError.CreateFmt('Length %d is negative', [AValue]);
  if AValue > Capacity then
    Capacity := AValue;
  for I := FLength + 1 to AValue do
    FData[I] := #0;
  FLength := AValue;
end;

procedure TStringBuilder.DoAppend(const S: string);
var
  L, C: Integer;
begin
  L := System.Length(S);
  if L = 0 then
    Exit;
  if FLength + L > Capacity then
  begin
    C := Capacity * 2;
    if C < FLength + L then
      C := FLength + L;
    if C > FMaxCapacity then
      C := FMaxCapacity;
    if C < FLength + L then
      raise ERangeError.CreateFmt('Capacity %d exceeds the maximum %d', [FLength + L, FMaxCapacity]);
    System.SetLength(FData, C);
  end;
  Move(S[1], FData[FLength + 1], L);
  Inc(FLength, L);
end;

procedure TStringBuilder.DoInsert(Index: Integer; const S: string);
var
  L, Old: Integer;
begin
  CheckRange(Index, 0, FLength);
  L := System.Length(S);
  if L = 0 then
    Exit;
  Old := FLength;
  DoAppend(S);
  if Old - Index > 0 then
    Move(FData[Index + 1], FData[Index + L + 1], Old - Index);
  Move(S[1], FData[Index + 1], L);
end;

function TStringBuilder.Append(const AValue: Boolean): TStringBuilder;
begin
  DoAppend(BoolToStr(AValue, True));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Char): TStringBuilder;
begin
  DoAppend(AValue);
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Double): TStringBuilder;
begin
  DoAppend(FloatToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Integer): TStringBuilder;
begin
  DoAppend(IntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Int64): TStringBuilder;
begin
  DoAppend(IntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Cardinal): TStringBuilder;
begin
  DoAppend(UIntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: QWord): TStringBuilder;
begin
  DoAppend(UIntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: TObject): TStringBuilder;
begin
  DoAppend(AValue.ToString);
  Result := Self;
end;

function TStringBuilder.Append(const AValue: string): TStringBuilder;
begin
  DoAppend(AValue);
  Result := Self;
end;

function TStringBuilder.Append(const AValue: PChar): TStringBuilder;
begin
  DoAppend(StrPas(AValue));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: TCharArray): TStringBuilder;
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to High(AValue) do
  begin
    if AValue[I] = #0 then
      Break;
    S := S + AValue[I];
  end;
  DoAppend(S);
  Result := Self;
end;

function TStringBuilder.Append(const AValue: Char; RepeatCount: Integer): TStringBuilder;
begin
  DoAppend(StringOfChar(AValue, RepeatCount));
  Result := Self;
end;

function TStringBuilder.Append(const AValue: TCharArray; StartIndex: Integer; ACharCount: Integer): TStringBuilder;
var
  I: Integer;
  S: string;
begin
  CheckRange(StartIndex, ACharCount, System.Length(AValue));
  System.SetLength(S, ACharCount);
  for I := 0 to ACharCount - 1 do
    S[I + 1] := AValue[StartIndex + I];
  DoAppend(S);
  Result := Self;
end;

function TStringBuilder.Append(const AValue: string; StartIndex: Integer; Count: Integer): TStringBuilder;
begin
  CheckRange(StartIndex, Count, System.Length(AValue));
  DoAppend(System.Copy(AValue, StartIndex + 1, Count));
  Result := Self;
end;

function TStringBuilder.Append(const Fmt: string; const Args: array of const): TStringBuilder;
begin
  DoAppend(Format(Fmt, Args));
  Result := Self;
end;

function TStringBuilder.AppendFormat(const Fmt: string; const Args: array of const): TStringBuilder;
begin
  DoAppend(Format(Fmt, Args));
  Result := Self;
end;

function TStringBuilder.AppendLine: TStringBuilder;
begin
  DoAppend(sLineBreak);
  Result := Self;
end;

function TStringBuilder.AppendLine(const AValue: string): TStringBuilder;
begin
  DoAppend(AValue);
  DoAppend(sLineBreak);
  Result := Self;
end;

procedure TStringBuilder.Clear;
begin
  FLength := 0;
end;

procedure TStringBuilder.CopyTo(SourceIndex: Integer; var Destination: TCharArray; DestinationIndex: Integer; Count: Integer);
var
  I: Integer;
begin
  CheckRange(SourceIndex, Count, FLength);
  CheckRange(DestinationIndex, Count, System.Length(Destination));
  for I := 0 to Count - 1 do
    Destination[DestinationIndex + I] := FData[SourceIndex + I + 1];
end;

function TStringBuilder.Equals(StringBuilder: TStringBuilder): Boolean;
begin
  Result := (StringBuilder <> nil) and (StringBuilder.ToString = ToString) and (StringBuilder.MaxCapacity = MaxCapacity);
end;

function TStringBuilder.Insert(Index: Integer; const AValue: Boolean): TStringBuilder;
begin
  DoInsert(Index, BoolToStr(AValue, True));
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: Char): TStringBuilder;
begin
  DoInsert(Index, AValue);
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: Double): TStringBuilder;
begin
  DoInsert(Index, FloatToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: Integer): TStringBuilder;
begin
  DoInsert(Index, IntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: Int64): TStringBuilder;
begin
  DoInsert(Index, IntToStr(AValue));
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: TObject): TStringBuilder;
begin
  DoInsert(Index, AValue.ToString);
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: string): TStringBuilder;
begin
  DoInsert(Index, AValue);
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: TCharArray): TStringBuilder;
var
  I: Integer;
  S: string;
begin
  System.SetLength(S, System.Length(AValue));
  for I := 0 to High(AValue) do
    S[I + 1] := AValue[I];
  DoInsert(Index, S);
  Result := Self;
end;

function TStringBuilder.Insert(Index: Integer; const AValue: string; const ARepeatCount: Integer): TStringBuilder;
var
  I: Integer;
begin
  for I := 1 to ARepeatCount do
    DoInsert(Index, AValue);
  Result := Self;
end;

function TStringBuilder.Remove(StartIndex: Integer; RemLength: Integer): TStringBuilder;
begin
  CheckRange(StartIndex, RemLength, FLength);
  if RemLength > 0 then
  begin
    if FLength - StartIndex - RemLength > 0 then
      Move(FData[StartIndex + RemLength + 1], FData[StartIndex + 1], FLength - StartIndex - RemLength);
    Dec(FLength, RemLength);
  end;
  Result := Self;
end;

function TStringBuilder.Replace(const OldChar, NewChar: Char): TStringBuilder;
begin
  Result := Replace(OldChar, NewChar, 0, FLength);
end;

function TStringBuilder.Replace(const OldChar, NewChar: Char; StartIndex: Integer; Count: Integer): TStringBuilder;
var
  I: Integer;
begin
  CheckRange(StartIndex, Count, FLength);
  for I := StartIndex + 1 to StartIndex + Count do
    if FData[I] = OldChar then
      FData[I] := NewChar;
  Result := Self;
end;

function TStringBuilder.Replace(const OldValue, NewValue: string): TStringBuilder;
begin
  Result := Replace(OldValue, NewValue, 0, FLength);
end;

function TStringBuilder.Replace(const OldValue, NewValue: string; StartIndex: Integer; Count: Integer): TStringBuilder;
var
  S, Part: string;
begin
  CheckRange(StartIndex, Count, FLength);
  if OldValue = '' then
    raise EArgumentException.Create('The old value of Replace is empty');
  S := ToString;
  Part := StringReplace(System.Copy(S, StartIndex + 1, Count), OldValue, NewValue, [rfReplaceAll]);
  S := System.Copy(S, 1, StartIndex) + Part + System.Copy(S, StartIndex + Count + 1, MaxInt);
  FLength := 0;
  DoAppend(S);
  Result := Self;
end;

function TStringBuilder.ToString: string;
begin
  Result := System.Copy(FData, 1, FLength);
end;

function TStringBuilder.ToString(AStartIndex: Integer; ALength: Integer): string;
begin
  CheckRange(AStartIndex, ALength, FLength);
  Result := System.Copy(FData, AStartIndex + 1, ALength);
end;

{ ---- dates and times from text ---- }

function TryEncodeDate(Year, Month, Day: Word; out Date: TDateTime): Boolean;
const
  Days: array[1..12] of Word = (31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);
var
  Max: Word;
begin
  Result := False;
  Date := 0;
  if (Year < 1) or (Year > 9999) or (Month < 1) or (Month > 12) or (Day < 1) then
    Exit;
  Max := Days[Month];
  if (Month = 2) and IsLeapYear(Year) then
    Max := 29;
  if Day > Max then
    Exit;
  Date := EncodeDate(Year, Month, Day);
  Result := True;
end;

function TryEncodeTime(Hour, Min, Sec, MSec: Word; out Time: TDateTime): Boolean;
begin
  Result := (Hour < 24) and (Min < 60) and (Sec < 60) and (MSec < 1000);
  if Result then
    Time := (Hour * 3600000.0 + Min * 60000.0 + Sec * 1000.0 + MSec) / MSecsPerDay
  else
    Time := 0;
end;

{ a date in S: up to three numbers between separators, in ShortDateFormat's order of D, M and Y (a year
  left out this year's, a two-digit year the nearest century's within TwoDigitYearCenturyWindow); '' when
  it is one, else the error's message }
function DateFromText(const S: string; const UseFormat: string; Separator: Char; Window: Word; out Value: TDateTime): string;
var
  Df, Num: string;
  I, N, L, Which, Code: Integer;
  YP, MP, DP: Integer;
  V: array[1..3] of Integer;
  Y, M, D: Integer;
  CY, CM, CD: Word;
  Long: Boolean;
begin
  Result := '';
  Value := 0;
  L := Length(S);
  while (L > 0) and ((S[L] = ' ') or (S[L] = #8) or (S[L] = #9) or (S[L] = #10) or (S[L] = #12) or (S[L] = #13)) do
    Dec(L);
  if L = 0 then
  begin
    Result := Format('"%s" is not a valid date format', ['']);
    Exit;
  end;
  Df := UpperCase(UseFormat);
  YP := 0;
  MP := 0;
  DP := 0;
  Which := 0;
  I := 0;
  while (I < Length(Df)) and (Which < 3) do
  begin
    Inc(I);
    case Df[I] of
      'Y': if YP = 0 then begin Inc(Which); YP := Which; end;
      'M': if MP = 0 then begin Inc(Which); MP := Which; end;
      'D': if DP = 0 then begin Inc(Which); DP := Which; end;
    end;
  end;
  V[1] := 0;
  V[2] := 0;
  V[3] := 0;
  Long := False;
  Num := '';
  N := 0;
  for I := 1 to L do
  begin
    if (S[I] >= '0') and (S[I] <= '9') then
      Num := Num + S[I];
    if (Separator <> ' ') and (S[I] = ' ') then
      Continue;
    if (S[I] = Separator) or ((I = L) and (S[I] >= '0') and (S[I] <= '9')) then
    begin
      Inc(N);
      if N > 3 then
      begin
        Result := Format('"%s" is not a valid date format', [S]);
        Exit;
      end;
      if (N = YP) and (Length(Num) > 2) then
        Long := True;
      Val(Num, V[N], Code);
      if Code <> 0 then
      begin
        Result := Format('"%s" is not a valid date format', [S]);
        Exit;
      end;
      Num := '';
    end
    else if not ((S[I] >= '0') and (S[I] <= '9')) then
    begin
      Result := Format('"%s" is not a valid date format', [S]);
      Exit;
    end;
  end;
  if (Which < 3) and (N > Which) then
  begin
    Result := Format('"%s" is not a valid date format', [S]);
    Exit;
  end;
  DecodeDate(Date, CY, CM, CD);
  for I := 1 to 3 do
    if V[I] > High(Word) then
    begin
      Result := 'Invalid date';
      Exit;
    end;
  if N = 3 then
  begin
    Y := V[YP];
    M := V[MP];
    D := V[DP];
  end
  else
  begin
    Y := CY;
    if N < 2 then
    begin
      D := V[1];
      M := CM;
    end
    else if DP < MP then
    begin
      D := V[1];
      M := V[2];
    end
    else
    begin
      D := V[2];
      M := V[1];
    end;
  end;
  if (Y >= 0) and (Y < 100) and not Long then
  begin
    { the century of this year less TwoDigitYearCenturyWindow, as Free Pascal's }
    I := CY - Window;
    Inc(Y, I div 100 * 100);
    if (Window > 0) and (Y < I) then
      Inc(Y, 100);
  end;
  if (Y < 0) or (M < 0) or (D < 0) or not TryEncodeDate(Y, M, D, Value) then
    Result := 'Invalid date';
end;

{ a time in S: hours, minutes, seconds and milliseconds between TimeSeparator (and DecimalSeparator before the
  milliseconds), AM or PM after them; '' when it is one }
function TimeFromText(const S: string; const FS: TFormatSettings; out Value: TDateTime): string;
var
  T, Num: string;
  I, N, Code, Hour, Pm: Integer;
  V: array[0..3] of Integer;
  U: string;
begin
  Result := '';
  Value := 0;
  T := Trim(S);
  Pm := 0;
  U := UpperCase(T);
  if (Length(U) >= 2) and ((Copy(U, Length(U) - 1, 2) = 'AM') or (Copy(U, Length(U) - 1, 2) = 'PM')) then
  begin
    if U[Length(U) - 1] = 'P' then
      Pm := 2
    else
      Pm := 1;
    T := Trim(Copy(T, 1, Length(T) - 2));
  end
  else if (Length(U) >= 1) and ((U[Length(U)] = 'A') or (U[Length(U)] = 'P')) then
  begin
    if U[Length(U)] = 'P' then
      Pm := 2
    else
      Pm := 1;
    T := Trim(Copy(T, 1, Length(T) - 1));
  end;
  V[0] := 0;
  V[1] := 0;
  V[2] := 0;
  V[3] := 0;
  N := 0;
  Num := '';
  for I := 1 to Length(T) + 1 do
  begin
    if (I <= Length(T)) and (T[I] >= '0') and (T[I] <= '9') then
      Num := Num + T[I]
    else if (I > Length(T)) or (T[I] = FS.TimeSeparator) or ((N = 2) and (T[I] = FS.DecimalSeparator)) then
    begin
      if (Num = '') or (N > 3) then
      begin
        Result := Format('"%s" is not a valid time', [S]);
        Exit;
      end;
      Val(Num, V[N], Code);
      Inc(N);
      Num := '';
    end
    else
    begin
      Result := Format('"%s" is not a valid time', [S]);
      Exit;
    end;
  end;
  Hour := V[0];
  if Pm <> 0 then
  begin
    if (Hour < 1) or (Hour > 12) then
    begin
      Result := Format('"%s" is not a valid time', [S]);
      Exit;
    end;
    if Hour = 12 then
      Hour := 0;
    if Pm = 2 then
      Inc(Hour, 12);
  end;
  if not TryEncodeTime(Hour, V[1], V[2], V[3], Value) then
    Result := Format('"%s" is not a valid time', [S]);
end;

function StrToDate(const S: string; const AFormatSettings: TFormatSettings): TDateTime;
var
  Msg: string;
begin
  Msg := DateFromText(S, AFormatSettings.ShortDateFormat, AFormatSettings.DateSeparator, AFormatSettings.TwoDigitYearCenturyWindow, Result);
  if Msg <> '' then
    raise EConvertError.Create(Msg);
end;

function StrToDate(const S: string): TDateTime;
begin
  Result := StrToDate(S, FormatSettings);
end;

function StrToDate(const S: string; const UseFormat: string; Separator: Char): TDateTime;
var
  Msg: string;
begin
  if Separator = #0 then
    Separator := FormatSettings.DateSeparator;
  Msg := DateFromText(S, UseFormat, Separator, FormatSettings.TwoDigitYearCenturyWindow, Result);
  if Msg <> '' then
    raise EConvertError.Create(Msg);
end;

function StrToTime(const S: string; const AFormatSettings: TFormatSettings): TDateTime;
var
  Msg: string;
begin
  Msg := TimeFromText(S, AFormatSettings, Result);
  if Msg <> '' then
    raise EConvertError.Create(Msg);
end;

function StrToTime(const S: string): TDateTime;
begin
  Result := StrToTime(S, FormatSettings);
end;

{ a date, then a time after a blank (or only one of them) }
function DateTimeFromText(const S: string; const FS: TFormatSettings; out Value: TDateTime): Boolean;
var
  T: string;
  P: Integer;
  D, Tm: TDateTime;
begin
  Value := 0;
  T := Trim(S);
  P := Pos(' ', T);
  if P = 0 then
  begin
    if Pos(FS.TimeSeparator, T) > 0 then
    begin
      Result := TimeFromText(T, FS, Value) = '';
      Exit;
    end;
    Result := DateFromText(T, FS.ShortDateFormat, FS.DateSeparator, FS.TwoDigitYearCenturyWindow, Value) = '';
    Exit;
  end;
  Result := (DateFromText(Copy(T, 1, P - 1), FS.ShortDateFormat, FS.DateSeparator, FS.TwoDigitYearCenturyWindow, D) = '') and
    (TimeFromText(Copy(T, P + 1, MaxInt), FS, Tm) = '');
  if Result then
  begin
    if D < 0 then
      Value := D - Tm
    else
      Value := D + Tm;
  end;
end;

{ (the date's or the time's own error, as Free Pascal's) }
function StrToDateTime(const S: string; const AFormatSettings: TFormatSettings): TDateTime;
var
  T: string;
  P: Integer;
  D, Tm: TDateTime;
begin
  T := Trim(S);
  P := Pos(' ', T);
  if P = 0 then
  begin
    if (T <> '') and (Pos(AFormatSettings.TimeSeparator, T) > 0) then
      Result := StrToTime(T, AFormatSettings)
    else
      Result := StrToDate(T, AFormatSettings);
    Exit;
  end;
  D := StrToDate(Copy(T, 1, P - 1), AFormatSettings);
  Tm := StrToTime(Copy(T, P + 1, MaxInt), AFormatSettings);
  if D < 0 then
    Result := D - Tm
  else
    Result := D + Tm;
end;

function StrToDateTime(const S: string): TDateTime;
begin
  Result := StrToDateTime(S, FormatSettings);
end;

function TryStrToDate(const S: string; out Value: TDateTime): Boolean;
begin
  Result := TryStrToDate(S, Value, FormatSettings);
end;

function TryStrToDate(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean;
begin
  Result := DateFromText(S, AFormatSettings.ShortDateFormat, AFormatSettings.DateSeparator, AFormatSettings.TwoDigitYearCenturyWindow, Value) = '';
end;

function TryStrToTime(const S: string; out Value: TDateTime): Boolean;
begin
  Result := TryStrToTime(S, Value, FormatSettings);
end;

function TryStrToTime(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean;
begin
  Result := TimeFromText(S, AFormatSettings, Value) = '';
end;

function TryStrToDateTime(const S: string; out Value: TDateTime): Boolean;
begin
  Result := DateTimeFromText(S, FormatSettings, Value);
end;

function TryStrToDateTime(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean;
begin
  Result := DateTimeFromText(S, AFormatSettings, Value);
end;

function StrToDateDef(const S: string; const Defvalue: TDateTime): TDateTime;
begin
  if not TryStrToDate(S, Result) then
    Result := Defvalue;
end;

function StrToTimeDef(const S: string; const Defvalue: TDateTime): TDateTime;
begin
  if not TryStrToTime(S, Result) then
    Result := Defvalue;
end;

function StrToDateTimeDef(const S: string; const Defvalue: TDateTime): TDateTime;
begin
  if not TryStrToDateTime(S, Result) then
    Result := Defvalue;
end;

{ ---- the system ---- }

function GetLastOSError: Integer;
begin
  Result := np_su_lastoserror;
end;

function CurrentYear: Word;
var
  M, D: Word;
begin
  DecodeDate(Date, Result, M, D);
end;

{ Path run with ComLine, waited for: its exit code; EOSError if it can't be run }
function ExecuteProcess(const Path: string; const ComLine: string): Integer;
var
  Code, Err: LongInt;
  E: EOSError;
begin
  Code := 0;
  Err := np_dos_exec(PChar(Path), PChar(ComLine), Code);
  if Err <> 0 then
  begin
    E := EOSError.CreateFmt('Failed to execute "%s", error code: %d', [Path, Err]);
    E.ErrorCode := Err;
    raise E;
  end;
  Result := Code;
end;

function ExecuteProcess(const Path: string; const ComLine: array of string): Integer;
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to High(ComLine) do
  begin
    if I > 0 then
      S := S + ' ';
    if (Pos(' ', ComLine[I]) > 0) or (ComLine[I] = '') then
      S := S + '"' + ComLine[I] + '"'
    else
      S := S + ComLine[I];
  end;
  Result := ExecuteProcess(Path, S);
end;

procedure Beep;
begin
  np_su_beep;
end;

{ Numbers and dates by the FormatSettings given }

function Format(const Fmt: string; const Args: array of const; const AFormatSettings: TFormatSettings): string;
var
  Old: Pointer;
begin
  Old := np_usesettings(@AFormatSettings);
  try
    Result := Format(Fmt, Args);
  finally
    np_usesettings(Old);
  end;
end;

function FloatToStr(Value: Double; const AFormatSettings: TFormatSettings): string;
var
  Old: Pointer;
begin
  Old := np_usesettings(@AFormatSettings);
  Result := np_floattostr(Value);
  np_usesettings(Old);
end;

function FloatToStrF(Value: Double; Format: TFloatFormat; Precision, Digits: Integer; const AFormatSettings: TFormatSettings): string;
var
  Old: Pointer;
begin
  Old := np_usesettings(@AFormatSettings);
  if Format = ffCurrency then
    Result := AFormatSettings.CurrencyString + np_floattostrf(Value, Ord(ffNumber), Precision, Digits)
  else
    Result := np_floattostrf(Value, Ord(Format), Precision, Digits);
  np_usesettings(Old);
end;

function FormatFloat(const Fmt: string; Value: Double; const AFormatSettings: TFormatSettings): string;
var
  Old: Pointer;
begin
  Old := np_usesettings(@AFormatSettings);
  Result := np_formatfloat(Fmt, Value);
  np_usesettings(Old);
end;

function TryStrToFloat(const S: string; out Value: Double; const AFormatSettings: TFormatSettings): Boolean;
var
  Old: Pointer;
  V: Double;
begin
  Old := np_usesettings(@AFormatSettings);
  V := 0;
  Result := np_trystrtofloat(S, V) <> 0;
  Value := V;
  np_usesettings(Old);
end;

function StrToFloat(const S: string; const AFormatSettings: TFormatSettings): Double;
begin
  if not TryStrToFloat(S, Result, AFormatSettings) then
    ConvertError(S, 'floating point value');
end;

function StrToFloatDef(const S: string; const Default: Double; const AFormatSettings: TFormatSettings): Double;
begin
  if not TryStrToFloat(S, Result, AFormatSettings) then
    Result := Default;
end;

function CurrToStr(Value: Currency): string;
begin
  Result := CurrToStr(Value, FormatSettings);
end;

function CurrToStr(Value: Currency; const AFormatSettings: TFormatSettings): string;
begin
  { four decimals at most }
  Result := FloatToStrF(Value, ffFixed, 19, 4, AFormatSettings);
  while Result[Length(Result)] = '0' do
    SetLength(Result, Length(Result) - 1);
  if Result[Length(Result)] = AFormatSettings.DecimalSeparator then
    SetLength(Result, Length(Result) - 1);
  if Result = '-0' then
    Result := '0';
end;

function CurrToStrF(Value: Currency; Format: TFloatFormat; Digits: Integer): string;
begin
  Result := FloatToStrF(Value, Format, 19, Digits);
end;

function CurrToStrF(Value: Currency; Format: TFloatFormat; Digits: Integer; const AFormatSettings: TFormatSettings): string;
begin
  Result := FloatToStrF(Value, Format, 19, Digits, AFormatSettings);
end;

function FormatCurr(const Format: string; Value: Currency): string;
begin
  Result := FormatFloat(Format, Value);
end;

function FormatCurr(const Format: string; Value: Currency; const AFormatSettings: TFormatSettings): string;
begin
  Result := FormatFloat(Format, Value, AFormatSettings);
end;

function TryStrToCurr(const S: string; out Value: Currency; const AFormatSettings: TFormatSettings): Boolean;
var
  V: Double;
begin
  Result := TryStrToFloat(S, V, AFormatSettings);
  { Currency's four decimals }
  if Abs(V) < 922337203685477.0 then
    V := Round(V * 10000) / 10000;
  Value := V;
end;

function TryStrToCurr(const S: string; out Value: Currency): Boolean;
begin
  Result := TryStrToCurr(S, Value, FormatSettings);
end;

function StrToCurr(const S: string; const AFormatSettings: TFormatSettings): Currency;
begin
  if not TryStrToCurr(S, Result, AFormatSettings) then
    ConvertError(S, 'floating point value');
end;

function StrToCurr(const S: string): Currency;
begin
  Result := StrToCurr(S, FormatSettings);
end;

function StrToCurrDef(const S: string; Default: Currency): Currency;
begin
  if not TryStrToCurr(S, Result, FormatSettings) then
    Result := Default;
end;

function TryStrToBool(const S: string; out Value: Boolean): Boolean;
var
  V: Double;
begin
  Result := True;
  if TryStrToFloat(S, V) then
    Value := V <> 0
  else if SameText(S, 'True') then
    Value := True
  else
  begin
    Value := False;
    Result := SameText(S, 'False');
  end;
end;

{ A date's picture with AFormatSettings' own pictures and separators written into it }
function DatePicture(const Fmt: string; const FS: TFormatSettings; Depth: Integer): string;
var
  I, J: Integer;
  C: Char;
  P: string;
begin
  Result := '';
  I := 1;
  while I <= Length(Fmt) do
  begin
    C := Fmt[I];
    J := I;
    if (C = '"') or (C = '''') then
    begin
      Inc(J);
      while (J <= Length(Fmt)) and (Fmt[J] <> C) do
        Inc(J);
      Result := Result + Copy(Fmt, I, J - I + 1);
      I := J + 1;
      Continue;
    end;
    { am/pm, a/p and ampm: as they are }
    if SameText(Copy(Fmt, I, 5), 'am/pm') then
    begin
      Result := Result + Copy(Fmt, I, 5);
      Inc(I, 5);
      Continue;
    end;
    if SameText(Copy(Fmt, I, 3), 'a/p') then
    begin
      Result := Result + Copy(Fmt, I, 3);
      Inc(I, 3);
      Continue;
    end;
    while (J <= Length(Fmt)) and (UpCase(Fmt[J]) = UpCase(C)) do
      Inc(J);
    P := Copy(Fmt, I, J - I);
    if Depth < 3 then
      case UpCase(C) of
        'C': P := DatePicture(FS.ShortDateFormat + '" "' + FS.LongTimeFormat, FS, Depth + 1);
        'D':
          if Length(P) = 5 then
            P := DatePicture(FS.ShortDateFormat, FS, Depth + 1)
          else if Length(P) > 5 then
            P := DatePicture(FS.LongDateFormat, FS, Depth + 1);
        'T':
          if Length(P) = 1 then
            P := DatePicture(FS.ShortTimeFormat, FS, Depth + 1)
          else
            P := DatePicture(FS.LongTimeFormat, FS, Depth + 1);
      end;
    if C = '/' then
      P := '"' + StringOfChar(FS.DateSeparator, J - I) + '"'
    else if C = ':' then
      P := '"' + StringOfChar(FS.TimeSeparator, J - I) + '"';
    Result := Result + P;
    I := J;
  end;
end;

function FormatDateTime(const Fmt: string; DateTime: TDateTime; const AFormatSettings: TFormatSettings): string;
var
  P: string;
begin
  P := DatePicture(Fmt, AFormatSettings, 0);
  if P = '' then
    P := DatePicture('c', AFormatSettings, 0);
  Result := np_formatdatetime(P, DateTime);
end;

function DateToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings): string;
begin
  Result := FormatDateTime('ddddd', DateTime, AFormatSettings);
end;

function TimeToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings): string;
begin
  Result := FormatDateTime('tt', DateTime, AFormatSettings);
end;

function DateTimeToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings; ForceTimeIfZero: Boolean = False): string;
begin
  if (Frac(DateTime) = 0) and not ForceTimeIfZero then
    Result := DateToStr(DateTime, AFormatSettings)
  else
    Result := DateToStr(DateTime, AFormatSettings) + ' ' + TimeToStr(DateTime, AFormatSettings);
end;

procedure DateTimeToString(out Result: string; const FormatStr: string; const DateTime: TDateTime);
begin
  Result := FormatDateTime(FormatStr, DateTime);
end;

procedure DateTimeToString(out Result: string; const FormatStr: string; const DateTime: TDateTime; const AFormatSettings: TFormatSettings);
begin
  Result := FormatDateTime(FormatStr, DateTime, AFormatSettings);
end;

{ Time stamps }

function DateTimeToTimeStamp(DateTime: TDateTime): TTimeStamp;
var
  D: Double;
begin
  if DateTime < 0 then
    D := DateTime * MSecsPerDay - 0.5
  else
    D := DateTime * MSecsPerDay + 0.5;
  Result.Time := Abs(Trunc(D)) mod MSecsPerDay;
  Result.Date := DateDelta + Trunc(D) div MSecsPerDay;
end;

function TimeStampToDateTime(const TimeStamp: TTimeStamp): TDateTime;
begin
  Result := ComposeDateTime(TimeStamp.Date - DateDelta, TimeStamp.Time / MSecsPerDay);
end;

function MSecsToTimeStamp(MSecs: Comp): TTimeStamp;
var
  M: Int64;
begin
  M := Trunc(MSecs);
  Result.Date := M div MSecsPerDay;
  Result.Time := M - Int64(Result.Date) * MSecsPerDay;
end;

function TimeStampToMSecs(const TimeStamp: TTimeStamp): Comp;
begin
  Result := TimeStamp.Time + Int64(TimeStamp.Date) * MSecsPerDay;
end;

procedure ShowException(ExceptObject: TObject; ExceptAddr: Pointer);
var
  S: string;
  Msg: ShortString;
begin
  S := Format('Exception at %p: %s', [ExceptAddr, ExceptObject.ClassName]);
  if ExceptObject is Exception then
    S := S + ':'#10 + Exception(ExceptObject).Message;
  if S[Length(S)] <> '.' then
    S := S + '.';
  if IsConsole then
    WriteLn(S)
  else if Assigned(OnShowException) then
  begin
    Msg := S;
    OnShowException(Msg);
  end;
end;

function ComposeDateTime(Date, Time: TDateTime): TDateTime;
begin
  if Date < 0 then
    Result := Trunc(Date) - Abs(Frac(Time))
  else
    Result := Trunc(Date) + Abs(Frac(Time));
end;

{ TSimpleRWSync: one at a time, readers too }

procedure TSimpleRWSync.BeginRead;
begin
  MonitorEnter(Self);
end;

procedure TSimpleRWSync.EndRead;
begin
  MonitorExit(Self);
end;

function TSimpleRWSync.BeginWrite: Boolean;
begin
  MonitorEnter(Self);
  Result := True;
end;

procedure TSimpleRWSync.EndWrite;
begin
  MonitorExit(Self);
end;

{ TMultiReadExclusiveWriteSynchronizer }

function TMultiReadExclusiveWriteSynchronizer.FindReader: Integer;
var
  Me: TThreadID;
begin
  Me := GetCurrentThreadId;
  Result := High(FReaders);
  while (Result >= 0) and (FReaders[Result].Id <> Me) do
    Dec(Result);
end;

{ N more reads of this thread's (fewer: N below 0) }
procedure TMultiReadExclusiveWriteSynchronizer.AddReads(N: Integer);
var
  I: Integer;
begin
  I := FindReader;
  if I < 0 then
  begin
    I := Length(FReaders);
    SetLength(FReaders, I + 1);
    FReaders[I].Id := GetCurrentThreadId;
    FReaders[I].Count := 0;
  end;
  Inc(FReaders[I].Count, N);
  if FReaders[I].Count <= 0 then
  begin
    FReaders[I] := FReaders[High(FReaders)];
    SetLength(FReaders, Length(FReaders) - 1);
  end;
end;

procedure TMultiReadExclusiveWriteSynchronizer.BeginRead;
begin
  MonitorEnter(Self);
  { (one that reads or writes already goes on; else writers come first) }
  if (FWriter <> GetCurrentThreadId) and (FindReader < 0) then
    while (FWrites > 0) or (FWaiting > 0) do
      MonitorWait(Self, INFINITE);
  AddReads(1);
  MonitorExit(Self);
end;

procedure TMultiReadExclusiveWriteSynchronizer.EndRead;
begin
  MonitorEnter(Self);
  if FindReader >= 0 then
    AddReads(-1);
  MonitorPulseAll(Self);
  MonitorExit(Self);
end;

function TMultiReadExclusiveWriteSynchronizer.BeginWrite: Boolean;
var
  Mine, I, Was: Integer;
begin
  Result := True;
  MonitorEnter(Self);
  if (FWrites = 0) or (FWriter <> GetCurrentThreadId) then
  begin
    { this thread's reads let go of meanwhile: two readers who would write do not wait for each other }
    Mine := 0;
    I := FindReader;
    if I >= 0 then
    begin
      Mine := FReaders[I].Count;
      AddReads(-Mine);
      MonitorPulseAll(Self);
    end;
    Was := FRevision;
    Inc(FWaiting);
    while (FWrites > 0) or (Length(FReaders) > 0) do
      MonitorWait(Self, INFINITE);
    Dec(FWaiting);
    FWriter := GetCurrentThreadId;
    if Mine > 0 then
    begin
      AddReads(Mine);
      Result := Was = FRevision;
    end;
    Inc(FRevision);
  end;
  Inc(FWrites);
  MonitorExit(Self);
end;

procedure TMultiReadExclusiveWriteSynchronizer.EndWrite;
begin
  MonitorEnter(Self);
  if (FWrites > 0) and (FWriter = GetCurrentThreadId) then
  begin
    Dec(FWrites);
    if FWrites = 0 then
    begin
      FWriter := 0;
      MonitorPulseAll(Self);
    end;
  end;
  MonitorExit(Self);
end;
