program singles;
{ A Single or a Double is rounded when it is assigned, whatever the CPU computes it in: an x87 keeps 80 bits
  (NetBSD x32 did, before its programs had SSE2) }
var
  A, B, S, T: Single;
  D, E: Double;
  I, N: Integer;
  H, G: Int64;
function Same(X, Y: Single): Boolean;
begin
  Result := X = Y;
end;
begin
  H := 0; N := 0; G := 0;
  for I := 1 to 20000 do
  begin
    A := I / 65535; B := 1 / I;
    S := A * (I * 3); T := B * (I * 7 + 1);
    S := S + T;
    H := (H * 7 + Round(S * 64)) mod 1000000007;
    D := I / 7; E := D * D; E := E / 3; D := E - D * 11.1;
    G := (G * 7 + Round(D * 1048576)) mod 1000000007;
    T := A * (I * 3); if not Same(T, A * (I * 3)) then Inc(N);
  end;
  WriteLn(H, ' ', G, ' ', N);
end.
