program Collections;
{ P6f: Generics.Collections and Generics.Defaults }

uses
  SysUtils, Generics.Defaults, Generics.Collections;

type
  TItem = class
    Name: string;
    constructor Create(const AName: string);
    destructor Destroy; override;
  end;

  TCity = record
    Name: string;
    People: Integer;
  end;

var
  Freed: Integer;

constructor TItem.Create(const AName: string);
begin
  Name := AName;
end;

destructor TItem.Destroy;
begin
  Inc(Freed);
  inherited;
end;

function City(const N: string; P: Integer): TCity;
begin
  Result.Name := N;
  Result.People := P;
end;

var
  L: TList<Integer>;
  S: TList<string>;
  O: TObjectList<TItem>;
  C: TList<TCity>;
  St: TStack<string>;
  Q: TQueue<Integer>;
  D: TDictionary<string, Integer>;
  P: TPair<string, Integer>;
  A: TArray<Integer>;
  W: TArray<string>;
  I, Idx: Integer;
  K: string;
begin
  L := TList<Integer>.Create;
  L.AddRange([5, 3, 9, 1]);
  L.Add(7);
  L.Insert(0, 4);
  WriteLn(L.Count, ' ', L[0], ' ', L.First, ' ', L.Last, ' ', L.IndexOf(9), ' ', L.Contains(2));
  L.Sort;
  for I in L do
    Write(I, ' ');
  WriteLn;
  WriteLn(L.BinarySearch(7, Idx), ' ', Idx, ' ', L.BinarySearch(6, Idx), ' ', Idx);
  L.Sort(TComparer<Integer>.Construct(
    function(const A, B: Integer): Integer
    begin
      Result := B - A;
    end));
  L.Remove(5);
  L.Delete(0);
  L.Reverse;
  A := L.ToArray;
  for I := 0 to High(A) do
    Write(A[I], ' ');
  WriteLn('| ', Length(A));
  L.Free;

  S := TList<string>.Create;
  S.AddRange(['pear', 'apple', 'fig']);
  S.Sort;
  for K in S do
    Write(K, ' ');
  WriteLn(S.IndexOf('fig'));
  S.Free;

  Freed := 0;
  O := TObjectList<TItem>.Create;
  O.Add(TItem.Create('a'));
  O.Add(TItem.Create('b'));
  O.Add(TItem.Create('c'));
  O.Delete(1);
  WriteLn(O.Count, ' ', O[1].Name, ' freed ', Freed);
  O.Free;
  WriteLn('freed ', Freed);

  C := TList<TCity>.Create;
  C.Add(City('Athens', 3));
  C.Add(City('Patras', 1));
  C.Add(City('Thessaloniki', 2));
  C.Sort(TComparer<TCity>.Construct(
    function(const A, B: TCity): Integer
    begin
      Result := A.People - B.People;
    end));
  for var Ct in C do
    Write(Ct.Name, ' ');
  WriteLn;
  C.Free;

  St := TStack<string>.Create;
  St.Push('x');
  St.Push('y');
  WriteLn(St.Peek, St.Pop, St.Pop, ' ', St.Count);
  St.Free;
  Q := TQueue<Integer>.Create;
  for I := 1 to 6 do
    Q.Enqueue(I * 10);
  Q.Dequeue;
  Q.Enqueue(70);
  for I in Q do
    Write(I, ' ');
  WriteLn(Q.Dequeue, ' ', Q.Count);
  Q.Free;

  D := TDictionary<string, Integer>.Create;
  D.Add('one', 1);
  D.Add('two', 2);
  D.Add('three', 3);
  D['two'] := 22;
  D.AddOrSetValue('four', 4);
  D.Remove('one');
  WriteLn(D.Count, ' ', D['two'], ' ', D.ContainsKey('one'), ' ', D.ContainsValue(3));
  if D.TryGetValue('four', I) then
    WriteLn('four ', I);
  for P in D do
    Write(P.Key, '=', P.Value, ' ');
  WriteLn;
  W := D.Keys;
  TArray.Sort<string>(W);
  for K in W do
    Write(K, ' ');
  WriteLn;
  try
    D.Add('two', 0);
  except
    on E: EListError do
      WriteLn(E.Message);
  end;
  try
    I := D['none'];
  except
    on E: EListError do
      WriteLn(E.Message);
  end;
  for I := 1 to 1000 do
    D.Add('k' + IntToStr(I), I);
  WriteLn(D.Count, ' ', D['k500']);
  D.Free;

  SetLength(A, 5);
  A[0] := 30; A[1] := 10; A[2] := 50; A[3] := 20; A[4] := 40;
  TArray.Sort<Integer>(A);
  WriteLn(A[0], ' ', A[4], ' ', TArray.BinarySearch<Integer>(A, 40, Idx), ' ', Idx, ' ', TArray.IndexOf<Integer>(A, 50));
end.
