program winwide;
// not: linux freebsd netbsd gemx web tos

{ UTF-16 text beyond Latin letters, given to a W function and taken back }

{$mode objfpc}{$H+}{$codepage utf8}
uses SysUtils;
function lstrlenW(P: PWideChar): LongInt; stdcall; external 'kernel32';
var U: UnicodeString; C: WideChar; A: array[0..5] of WideChar; P: PWideChar;
begin
  U := 'αβγ😀';
  WriteLn(lstrlenW(PWideChar(U)), ' ', lstrlenW('αβγδ'), ' ', lstrlenW('😀'));
  C := 'α'; WriteLn(Ord(C)); U := C; WriteLn(U);
  A := 'δε'; WriteLn(Ord(A[1]), ' ', Ord(A[2])); U := A; WriteLn(U);
  P := 'ωψ'; WriteLn(Ord(P[1])); U := P; WriteLn(U);
  WriteLn(PWideChar(U)[1] = 'ψ', ' ', PWideChar(U)[1] = 'x');
end.
