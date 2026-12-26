program winextern;
// not: linux freebsd netbsd gemx web tos

{ external 'dll' name 'x' with and without an import library, var, const and constref records, UTF-16 arrays
  and pointers with Windows' W functions }

{$mode objfpc}{$H+}{$codepage utf8}
uses SysUtils;
const
  User = 'user32';
  Kern = 'kernel32.dll';
  LenName = 'lstrlenW';
type
  UINT = LongWord;
  TPt = record X, Y: LongInt; end;
  TRc = record Left, Top, Right, Bottom: LongInt; end;
  TFindW = record
    Attr: LongWord; T: array[0..5] of LongWord; S: array[0..3] of LongWord;
    cFileName: array[0..259] of WideChar; cAlt: array[0..13] of WideChar;
  end;
function lstrlenW(P: PWideChar): LongInt; stdcall; external Kern name LenName;
function LenAgain(P: PWideChar): LongInt; stdcall; external 'kernel32' name 'lstrlenW';
function LenRaw(P: Pointer): LongInt; stdcall; external 'kernel32' name 'lstrlenA';
function lstrlenA(P: PAnsiChar): LongInt; stdcall; external 'kernel32.dll';
function SetRect(var R: TRc; A, B, C, D: LongInt): LongBool; stdcall; external User name 'SetRect';
function IsRectEmpty(const R: TRc): LongBool; stdcall; external User;
function PtInRect(constref R: TRc; P: TPt): LongBool; stdcall; external User;
function PtInRect2(R: Pointer; P: TPt): LongBool; stdcall; external User name 'PtInRect';
{ no import library: msvcrt }
function toupper(C: LongInt): LongInt; cdecl; external 'msvcrt.dll' name 'toupper';
function CharUpperW(P: PWideChar): PWideChar; stdcall; external User name 'CharUpperW';
function lstrcpyW(D, S: PWideChar): PWideChar; stdcall; external 'kernel32' name 'lstrcpyW';
var
  S: string; P: PWideChar; A: array[0..9] of WideChar; R: TRc; Pt: TPt; F: TFindW; I: Integer;
  C: WideChar;
begin
  WriteLn(lstrlenA('hello'), ' ', LenRaw(PAnsiChar('abc')));
  S := 'abc';
  WriteLn(lstrlenW(PWideChar(UnicodeString(S))), ' ', lstrlenW('literal'), ' ', LenAgain('x'), ' ', lstrlenW(''));
  A[0] := 'x'; A[1] := 'y'; A[2] := #0;
  WriteLn(lstrlenW(A), ' ', lstrlenW(@A), ' ', Length(A));
  P := A; S := P; WriteLn(S, ' ', Length(P));
  S := A; WriteLn(S);
  WriteLn(string(P), '|');
  P := P + 1; WriteLn(string(P), ' ', P[0], ' ', P^);
  Inc(P); WriteLn(Ord(P^));
  A := 'words'; WriteLn(string(A), Ord(A[6]));
  SetRect(R, 1, 2, 30, 40); WriteLn(R.Left, R.Top, R.Right, R.Bottom, ' ', IsRectEmpty(R));
  Pt.X := 5; Pt.Y := 5; WriteLn(PtInRect(R, Pt), PtInRect2(@R, Pt));
  Pt.X := 50; WriteLn(PtInRect(R, Pt), PtInRect2(@R, Pt));
  WriteLn(Chr(toupper(Ord('q'))));
  FillChar(F, SizeOf(F), 0);
  lstrcpyW(F.cFileName, 'file.txt');
  S := 'name: ' + F.cFileName; WriteLn(S);
  S := F.cFileName; WriteLn(S, ' ', SizeOf(F));
  CharUpperW(F.cFileName);
  if F.cFileName = 'FILE.TXT' then WriteLn('upper');
  S := string(PWideChar(@F.cFileName[5])); WriteLn(S);
  C := 'k'; S := C; WriteLn(S, Ord(C));
  C := #$3B1; WriteLn(Ord(C));
  for I := 0 to 2 do Write(lstrlenW(PWideChar(UnicodeString(IntToStr(I * 50)))), ' ');
  WriteLn;
  WriteLn(Format('%s', [P]) = '');
end.
