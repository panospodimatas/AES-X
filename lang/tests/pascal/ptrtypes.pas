program PtrTypes;
{ pointers to a record inside its own declaration, and pointers in a circle }
type
  TNode = record
    V: Integer;
    Next: ^TNode;
  end;
  PItem = ^TItem;
  TItem = record
    Name: string;
    Left, Right: PItem;
  end;
  P = ^P2;
  P2 = ^P;
var
  A, B, C: TNode;
  N: ^TNode;
  Root, It: PItem;
  X: P;
  X2: P2;
  Sum: Integer;
begin
  A.V := 1; B.V := 2; C.V := 3;
  A.Next := @B; B.Next := @C; C.Next := nil;
  Sum := 0;
  N := @A;
  while N <> nil do
  begin
    Sum := Sum + N^.V;
    N := N^.Next;
  end;
  WriteLn('Sum = ', Sum, ', A.Next^.Next^.V = ', A.Next^.Next^.V);
  New(Root);
  Root^.Name := 'root';
  New(Root^.Left);
  Root^.Left^.Name := 'left';
  Root^.Left^.Left := nil;
  Root^.Left^.Right := nil;
  Root^.Right := nil;
  It := Root^.Left;
  WriteLn(Root^.Name, ' > ', It^.Name);
  Dispose(Root^.Left);
  Dispose(Root);
  X := @X2;
  X2 := @X;
  X := X2^;
  WriteLn('circle: ', X = @X2);
end.
