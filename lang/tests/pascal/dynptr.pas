program dynptr;
{ a dynamic array seen as a pointer, and that as another one: PChar(Pointer(D)) }
type
  TBytes = array of Byte;
  TRec = class
    Data: TBytes;
  end;

procedure Show(const A: TBytes; P: Pointer);
begin
  WriteLn(PByte(Pointer(A))^, ' ', P = Pointer(A), ' ', PChar(Pointer(A))^);
end;

var
  D: TBytes;
  S: string;
  R: TRec;
  P: PByte;
begin
  SetLength(D, 3);
  D[0] := 65; D[1] := 66; D[2] := 67;
  SetString(S, PChar(Pointer(D)), Length(D));
  WriteLn(S);
  R := TRec.Create;
  R.Data := D;
  SetString(S, PChar(Pointer(R.Data)), 2);
  WriteLn(S, ' ', Pointer(D) = Pointer(R.Data));
  P := PByte(Pointer(D));
  Inc(P);
  WriteLn(P^, ' ', PtrUInt(Pointer(D)) = PtrUInt(@D[0]));
  Show(D, Pointer(D));
  D := nil;
  WriteLn(Pointer(D) = nil, ' ', R.Data[2]);
  R.Free;
end.
