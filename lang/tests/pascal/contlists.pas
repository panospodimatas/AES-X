program contlists;
{ Contnrs: TObjectList, TComponentList, TClassList, TFPObjectList, TStack, TQueue, TObjectStack,
  TObjectQueue, TBucketList, TObjectBucketList; and TList.Notify }
uses SysUtils, Classes, Contnrs;

type
  TThing = class
    N: Integer;
    constructor Create(AN: Integer);
    destructor Destroy; override;
  end;
  TBigThing = class(TThing);

  TLogList = class(TList)
  protected
    procedure Notify(Ptr: Pointer; Action: TListNotification); override;
  end;

  TWalker = class
    Sum: Integer;
    procedure Visit(Data: TObject; Arg: Pointer);
    procedure Bucket(AItem, AData: Pointer; out AContinue: Boolean);
  end;

var
  Freed, Log: string;

constructor TThing.Create(AN: Integer);
begin
  inherited Create;
  N := AN;
end;

destructor TThing.Destroy;
begin
  Freed := Freed + IntToStr(N);
  inherited Destroy;
end;

procedure TLogList.Notify(Ptr: Pointer; Action: TListNotification);
const
  C: array[TListNotification] of Char = ('+', 'x', '-');
begin
  Log := Log + C[Action] + IntToStr(NativeInt(Ptr));
  inherited Notify(Ptr, Action);
end;

procedure TWalker.Visit(Data: TObject; Arg: Pointer);
begin
  Inc(Sum, TThing(Data).N * NativeInt(Arg));
end;

procedure TWalker.Bucket(AItem, AData: Pointer; out AContinue: Boolean);
begin
  Inc(Sum, NativeInt(AData));
  AContinue := Sum < 100;
end;

procedure StaticVisit(Data: TObject; Arg: Pointer);
begin
  Freed := Freed + '<' + IntToStr(TThing(Data).N) + '>';
end;

function ByN(A, B: Pointer): Integer;
begin
  Result := TThing(B).N - TThing(A).N;
end;

var
  LL: TLogList;
  OL: TObjectList;
  FL: TFPObjectList;
  CL: TComponentList;
  KL: TClassList;
  C1, C2, C3: TComponent;
  St: TStack;
  Q: TQueue;
  OS: TObjectStack;
  OQ: TObjectQueue;
  BL: TBucketList;
  OB: TObjectBucketList;
  T, T2: TThing;
  W: TWalker;
  P: Pointer;
  I: Integer;
begin
  LL := TLogList.Create;
  LL.Add(Pointer(1));
  LL.Add(nil);
  LL.Insert(0, Pointer(2));
  LL[1] := Pointer(3);
  LL.Extract(Pointer(2));
  LL.Move(0, 1);
  LL.Exchange(0, 1);
  LL.Remove(Pointer(3));
  LL.Add(Pointer(4));
  LL.Count := 1;
  LL.Add(Pointer(5));
  LL.Clear;
  WriteLn('notify ', Log);
  LL.Free;

  OL := TObjectList.Create;
  WriteLn('owns ', OL.OwnsObjects);
  OL.Add(TThing.Create(1));
  OL.Add(TThing.Create(2));
  OL.Add(TBigThing.Create(3));
  OL.Insert(0, TThing.Create(4));
  WriteLn('items ', TThing(OL[0]).N, ' ', TThing(OL.First).N, ' ', TThing(OL.Last).N, ' ', OL.IndexOf(OL[2]));
  WriteLn('instance ', OL.FindInstanceOf(TBigThing, True, 0), ' ', OL.FindInstanceOf(TThing, False, 1), ' ',
    OL.FindInstanceOf(TThing, True, 3));
  OL.Delete(0);
  WriteLn('delete freed "', Freed, '"');
  T := TThing(OL.Extract(OL[0]));
  WriteLn('extract freed "', Freed, '" ', T.N);
  OL[0] := T;
  WriteLn('replace freed "', Freed, '"');
  OL.Remove(T);
  WriteLn('remove freed "', Freed, '" ', OL.Count);
  OL.Add(TThing.Create(5));
  OL.Sort(ByN);
  WriteLn('sorted ', TThing(OL[0]).N, ' ', TThing(OL[1]).N);
  OL.Free;
  WriteLn('free freed "', Freed, '"');
  Freed := '';
  OL := TObjectList.Create(False);
  T := TThing.Create(6);
  OL.Add(T);
  OL.Free;
  WriteLn('not owned "', Freed, '"');
  T.Free;

  Freed := '';
  FL := TFPObjectList.Create;
  FL.Add(TThing.Create(1));
  FL.Add(TThing.Create(2));
  FL.Add(TThing.Create(3));
  W := TWalker.Create;
  FL.ForEachCall(W.Visit, Pointer(10));
  FL.ForEachCall(StaticVisit, nil);
  WriteLn('fp each ', W.Sum, ' ', Freed);
  Freed := '';
  FL.Delete(1);
  FL.Move(0, 1);
  WriteLn('fp ', FL.Count, ' ', TThing(FL[0]).N, ' ', Freed, ' ', FL.List.ClassName);
  T := TThing(FL.Extract(FL[0]));
  T.Free;
  FL.Free;
  WriteLn('fp freed ', Freed);

  CL := TComponentList.Create;
  C1 := TComponent.Create(nil);
  C1.Name := 'C1';
  C2 := TComponent.Create(nil);
  C2.Name := 'C2';
  C3 := TComponent.Create(nil);
  C3.Name := 'C3';
  CL.Add(C1);
  CL.Add(C2);
  CL.Add(C3);
  C2.Free;
  WriteLn('components ', CL.Count, ' ', CL[0].Name, ' ', CL[1].Name);
  CL.Extract(C3);
  C3.Free;
  WriteLn('components ', CL.Count, ' ', CL.First.Name);
  CL.Free;

  KL := TClassList.Create;
  KL.Add(TThing);
  KL.Add(TBigThing);
  KL.Insert(0, TComponent);
  WriteLn('classes ', KL.Count, ' ', KL[0].ClassName, ' ', KL.Last.ClassName, ' ', KL.IndexOf(TThing));
  KL.Remove(TThing);
  WriteLn('classes ', KL.Count, ' ', KL.First.ClassName, ' ', KL.Extract(TBigThing).ClassName, ' ', KL.Count);
  KL.Free;

  St := TStack.Create;
  St.Push(Pointer(1));
  St.Push(Pointer(2));
  St.Push(Pointer(3));
  WriteLn('stack ', St.Count, ' ', NativeInt(St.Peek), ' ', NativeInt(St.Pop), ' ', NativeInt(St.Pop), ' ',
    St.AtLeast(1), ' ', St.AtLeast(2));
  St.Pop;
  WriteLn('stack ', St.Pop = nil, ' ', St.Peek = nil);
  St.Free;
  Q := TQueue.Create;
  Q.Push(Pointer(1));
  Q.Push(Pointer(2));
  Q.Push(Pointer(3));
  WriteLn('queue ', NativeInt(Q.Peek), ' ', NativeInt(Q.Pop), ' ', NativeInt(Q.Pop), ' ', Q.Count);
  Q.Free;
  Freed := '';
  OS := TObjectStack.Create;
  T := TThing.Create(7);
  WriteLn('ostack ', OS.Push(T) = T, ' ', OS.Push(TThing.Create(8)).ClassName, ' ', TThing(OS.Peek).N);
  T2 := TThing(OS.Pop);
  T2.Free;
  OS.Free;
  WriteLn('ostack "', Freed, '"');
  T.Free;
  OQ := TObjectQueue.Create;
  OQ.Push(TThing.Create(1));
  OQ.Push(TThing.Create(2));
  T := TThing(OQ.Pop);
  WriteLn('oqueue ', T.N, ' ', TThing(OQ.Peek).N);
  T.Free;
  TThing(OQ.Pop).Free;
  OQ.Free;

  BL := TBucketList.Create(bl8);
  for I := 1 to 20 do
    BL.Add(Pointer(I * 16), Pointer(I));
  WriteLn('bucket ', BL.Exists(Pointer(32)), ' ', BL.Exists(Pointer(33)), ' ', NativeInt(BL[Pointer(48)]));
  BL[Pointer(48)] := Pointer(300);
  WriteLn('bucket ', BL.Find(Pointer(48), P), ' ', NativeInt(P), ' ', BL.Find(Pointer(49), P));
  WriteLn('bucket remove ', NativeInt(BL.Remove(Pointer(48))), ' ', BL.Remove(Pointer(48)) = nil);
  try
    BL.Add(Pointer(32), nil);
  except
    on E: EListError do
      WriteLn('bucket dup');
  end;
  try
    P := BL[Pointer(7)];
  except
    on E: EListError do
      WriteLn('bucket missing');
  end;
  W.Sum := 0;
  WriteLn('bucket each ', BL.ForEach(W.Bucket), ' ', W.Sum >= 100);
  BL.Free;
  OB := TObjectBucketList.Create;
  T := TThing.Create(1);
  T2 := TThing.Create(2);
  OB.Add(T, T2);
  WriteLn('obucket ', TThing(OB[T]).N, ' ', OB.Remove(T) = T2, ' ', OB.Exists(T));
  OB.Free;
  T.Free;
  T2.Free;
  W.Free;
end.
