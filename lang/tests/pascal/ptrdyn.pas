program ptrdyn;
{ Two PChars are compared by address, a PChar and a string by text; records that hold dynamic arrays of managed things }
{$APPTYPE CONSOLE}
{$MODE OBJFPC}
{$H+}
uses SysUtils;
type
  TPart = record IsRef: Boolean; Text: string; end;
  TParts = array of TPart;
  TStrs = array of string;
  TItem = record N: Integer; Parts: TParts; S: string; L: TStrs; I: array of Integer; end;
  TItems = array of TItem;
  THold = record F: array[0..2] of TStrs; It: TItem; end;

procedure Pointers;
var
  A, B: PChar; S, T: string; K: array[0..5] of Char; W, V: PWideChar;
begin
  S := 'abab'; A := PChar(S); B := A + 2;
  WriteLn(A = B, ' ', A < B, ' ', A > B, ' ', A <> B, ' ', B = A + 2, ' ', A <= B);
  T := 'xabab'; Delete(T, 1, 1); B := PChar(T);
  WriteLn(A = B, ' ', A = 'abab', ' ', 'abab' = A, ' ', A = T, ' ', A < 'b');
  K := 'ab'; A := @K[0];
  WriteLn(K = 'ab', ' ', A = K, ' ', A + 1 = K, ' ', K <> A);
  A := nil; WriteLn(A = nil, ' ', A = '', ' ', A = B);
  W := 'abab'; V := W + 2; WriteLn(W = V, ' ', W < V, ' ', V = W + 2);
end;

procedure Records;
var
  A, B: TItems; H, K: THold; I: Integer; X: TItem;
begin
  SetLength(A, 2);
  for I := 0 to 1 do
  begin
    SetLength(A[I].Parts, 3); A[I].Parts[2].Text := 'x' + IntToStr(I);
    SetLength(A[I].L, 2); A[I].L[1] := 'l' + IntToStr(I); SetLength(A[I].I, 4); A[I].I[3] := I * 7;
  end;
  B := Copy(A); B[1].S := 'q' + IntToStr(5);
  WriteLn(B[1].Parts[2].Text, Length(A[0].Parts), A[1].S, '|', B[0].L[1], B[1].I[3]);
  X := A[1]; A := nil; WriteLn(X.L[1], X.Parts[2].Text);
  SetLength(H.F[1], 2); H.F[1][0] := 'f' + IntToStr(1); H.It := X; K := H; H.F[1] := nil;
  WriteLn(K.F[1][0], K.It.L[1], Length(H.F[1]), ' ', BoolToStr(True, 'yes', 'no'), BoolToStr(False, 'yes', 'no'));
end;

begin
  Pointers;
  Records;
end.
