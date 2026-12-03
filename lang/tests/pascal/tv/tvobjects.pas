{$MODE FPC}
{ Free Pascal's Objects unit: a collection of objects, ForEach and FirstThat with nested routines, stored and loaded through a memory stream and a file }
program tvobjects;
uses Objects;

type
  PPoint = ^TPoint;
  TPoint = object(TObject)
    X, Y: LongInt;
    constructor Init(AX, AY: LongInt);
    constructor Load(var S: TStream);
    procedure Store(var S: TStream);
    function Sum: LongInt; virtual;
  end;

const
  RPoint: TStreamRec = (
    ObjType: 1000;
    VmtLink: Ofs(TypeOf(TPoint)^);
    Load: @TPoint.Load;
    Store: @TPoint.Store);

constructor TPoint.Init(AX, AY: LongInt);
begin
  inherited Init;
  X := AX;
  Y := AY;
end;

constructor TPoint.Load(var S: TStream);
begin
  S.Read(X, SizeOf(X));
  S.Read(Y, SizeOf(Y));
end;

procedure TPoint.Store(var S: TStream);
begin
  S.Write(X, SizeOf(X));
  S.Write(Y, SizeOf(Y));
end;

function TPoint.Sum: LongInt;
begin
  Sum := X + Y;
end;

procedure Show(C: PCollection);
var Total: LongInt;

  procedure Add(P: PPoint);
  begin
    Inc(Total, P^.Sum);
    Write(' ', P^.X, ',', P^.Y);
  end;

  function Big(P: PPoint): Boolean;
  begin
    Big := P^.Sum > 10;
  end;

var B: PPoint;
begin
  Total := 0;
  C^.ForEach(@Add);
  WriteLn('  total ', Total);
  B := C^.FirstThat(@Big);
  if B <> nil then WriteLn('first big: ', B^.X, ',', B^.Y) else WriteLn('none big');
end;

var
  C, D: PCollection;
  S: TMemoryStream;
  F: TDosStream;
  P: PPoint;
begin
  RegisterType(RCollection);
  RegisterType(RPoint);
  C := New(PCollection, Init(4, 4));
  C^.Insert(New(PPoint, Init(1, 2)));
  C^.Insert(New(PPoint, Init(5, 9)));
  C^.Insert(New(PPoint, Init(3, 4)));
  Write('made:');
  Show(C);
  WriteLn('TypeOf same: ', TypeOf(PPoint(C^.At(0))^) = TypeOf(TPoint));

  { through a memory stream }
  S.Init(64, 64);
  S.Put(C);
  WriteLn('stream size ', S.GetSize, ', status ', S.Status);
  S.Seek(0);
  D := PCollection(S.Get);
  Write('loaded:');
  Show(D);
  S.Done;
  Dispose(D, Done);

  { through a file }
  F.Init('tvobjects.dat', stCreate);
  F.Put(C);
  F.Done;
  F.Init('tvobjects.dat', stOpenRead);
  D := PCollection(F.Get);
  WriteLn('file status ', F.Status);
  Write('from file:');
  Show(D);
  F.Done;
  Dispose(D, Done);
  Dispose(C, Done);
end.
