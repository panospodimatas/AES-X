program Records;
type
  PNode = ^TNode;
  TNode = record
    Value: Integer;
    Next: PNode;
  end;
  TShape = record
    Name: string[20];
    case Kind: Integer of
      0: (Radius: Real);
      1: (W, H: Real);
  end;
  TInner = record
    A, B: Integer;
  end;
  TOuter = record
    In1: TInner;
    Label1: string;
  end;
var
  Head, P, Q: PNode;
  I: Integer;
  S: TShape;
  O, O2: TOuter;
begin
  Head := nil;
  for I := 1 to 4 do
  begin
    New(P);
    P^.Value := I * I;
    P^.Next := Head;
    Head := P;
  end;
  P := Head;
  while P <> nil do
  begin
    Write(P^.Value, ' ');
    P := P^.Next;
  end;
  WriteLn;
  while Head <> nil do
  begin
    Q := Head^.Next;
    Dispose(Head);
    Head := Q;
  end;
  S.Name := 'box';
  S.Kind := 1;
  S.W := 2;
  S.H := 3.5;
  with S do
    WriteLn(Name, ' ', W * H:0:2);
  O.In1.A := 1;
  O.In1.B := 2;
  O.Label1 := 'outer';
  O2 := O;
  O2.Label1 := O2.Label1 + '!';
  with O2, In1 do
    WriteLn(A + B, ' ', Label1, ' ', O.Label1);
  New(P);
  P.Value := 5;
  WriteLn(P.Value, ' ', Assigned(P));
  Dispose(P);
end.
