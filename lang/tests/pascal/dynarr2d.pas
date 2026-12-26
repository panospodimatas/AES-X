program dynarr2d;
{ Arrays of arrays: SetLength with more lengths, sharing, copies, strings and interfaces in them }
{$MODE DELPHI}{$H+}
uses SysUtils;
type
  TRow = array of Integer;
  TGrid = array of TRow;
  TNames = array of array of string;
  TShort = array of array of string[7];
  TCube = array of array of array of Double;
  TRec = record Name: string; G: TNames; end;
  TObj = class
    FGrid: TGrid;
    FRecs: array of TRec;
    FTwo: array[0..1] of TGrid;
  end;
  TIntf = array of array of IInterface;
  TProbe = class(TInterfacedObject)
    destructor Destroy; override;
  end;
var
  Alive: Integer = 0;
destructor TProbe.Destroy; begin Dec(Alive); inherited; end;
procedure ShowGrid(const G: TGrid);
var I, J: Integer; R: TRow;
begin
  for I := 0 to High(G) do begin Write(Length(G[I]), ':'); for J := 0 to High(G[I]) do Write(' ', G[I, J]); WriteLn; end;
  for R in G do Write(Length(R), ' ');
  WriteLn;
end;
function Make(N: Integer): TGrid;
var I, J: Integer;
begin
  SetLength(Result, N);
  for I := 0 to N - 1 do begin SetLength(Result[I], I + 1); for J := 0 to I do Result[I][J] := I * 10 + J; end;
end;
procedure Change(G: TGrid; var H: TGrid);
begin
  SetLength(G, 1); SetLength(G[0], 1); G[0] := nil; SetLength(H[1], 5); H[1, 4] := 77;
end;
procedure Names;
var N, M: TNames; R, R2: TRec; I, J: Integer; S: TShort;
begin
  SetLength(N, 2, 3);
  for I := 0 to 1 do for J := 0 to 2 do N[I, J] := 'n' + IntToStr(I) + IntToStr(J);
  M := N; M[0][0] := 'shared'; WriteLn(N[0, 0], ' ', Length(N), ' ', Length(N[1]));
  M := Copy(N); SetLength(M[0], 1); WriteLn(Length(N[0]), ' ', Length(M[0]));
  M := Copy(N, 1, 1); WriteLn(M[0][2], ' ', Length(M));
  R.Name := 'r'; R.G := N; N := nil; R2 := R; R.G := nil; WriteLn(R2.G[1][1], ' ', Length(R.G));
  SetLength(S, 2, 2); S[1][1] := 'short st'; WriteLn(S[1, 1], '|', S[0, 0], '|');
end;
procedure Cube;
var C: TCube; I: Integer;
begin
  I := 2; SetLength(C, I, I + 1, I + 2); C[1, 2, 3] := 1.5; C[0][0][0] := 2;
  WriteLn(Length(C), Length(C[1]), Length(C[1, 2]), ' ', C[1][2][3]:0:1, C[0, 0, 0]:0:1, C[1, 1, 1]:0:1);
  SetLength(C, 3); WriteLn(Length(C[2]), ' ', C[1, 2, 3]:0:1);
  SetLength(C, 0); WriteLn(Length(C), ' ', C = nil);
end;
procedure Intfs;
var A, B: TIntf; I: Integer;
begin
  SetLength(A, 2, 2);
  for I := 0 to 3 do begin A[I div 2, I mod 2] := TProbe.Create; Inc(Alive); end;
  B := Copy(A); A := nil; WriteLn('alive ', Alive); SetLength(B, 1); WriteLn('alive ', Alive); B[0][1] := nil; WriteLn('alive ', Alive);
end;
var G, H: TGrid; O: TObj;
begin
  G := Make(4); ShowGrid(G); H := G; Change(G, H); ShowGrid(H); WriteLn(Length(G[1]));
  O := TObj.Create; O.FGrid := G; O.FTwo[1] := G; SetLength(O.FRecs, 2); SetLength(O.FRecs[1].G, 1, 1); O.FRecs[1].G[0, 0] := 'deep';
  WriteLn(O.FRecs[1].G[0][0], ' ', O.FTwo[1][3, 3]); O.Free;
  ShowGrid(Make(2)); Names; Cube; Intfs; WriteLn('alive ', Alive);
end.
