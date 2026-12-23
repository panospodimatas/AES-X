program gensets;
{ Generics.Collections: THashSet<T>, TObjectStack<T>, TObjectQueue<T> }
uses SysUtils, Generics.Collections;

type
  TThing = class
    N: Integer;
    constructor Create(AN: Integer);
    destructor Destroy; override;
  end;

var
  Freed: string;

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

{ a set's values in order, whatever order it keeps them in }
function Sorted(S: THashSet<Integer>): string;
var
  I: Integer;
begin
  Result := '';
  for I := -10 to 100 do
    if S.Contains(I) then
      Result := Result + IntToStr(I) + ' ';
  Result := IntToStr(S.Count) + ': ' + Result;
end;

var
  A, B: THashSet<Integer>;
  SS: THashSet<string>;
  St: TObjectStack<TThing>;
  Q: TObjectQueue<TThing>;
  T: TThing;
  V, Sum: Integer;
begin
  A := THashSet<Integer>.Create;
  WriteLn('add ', A.Add(3), ' ', A.Add(5), ' ', A.Add(3), ' ', A.Count);
  WriteLn('range ', A.AddRange([1, 2, 3]), ' ', A.AddRange([7, 8]));
  WriteLn(Sorted(A));
  WriteLn('contains ', A.Contains(7), ' ', A.Contains(70));
  WriteLn('remove ', A.Remove(7), ' ', A.Remove(7), ' ', Sorted(A));
  WriteLn('extract ', A.Extract(8), ' ', A.Extract(80), ' ', Sorted(A));
  Sum := 0;
  for V in A do
    Inc(Sum, V);
  WriteLn('sum ', Sum);
  B := THashSet<Integer>.Create;
  B.AddRange([2, 3, 4, 9]);
  A.UnionWith(B);
  WriteLn('union ', Sorted(A));
  A.IntersectWith(B);
  WriteLn('intersect ', Sorted(A));
  B.Clear;
  B.AddRange([3, 4, 50]);
  A.ExceptWith(B);
  WriteLn('except ', Sorted(A));
  A.SymmetricExceptWith(B);
  WriteLn('symmetric ', Sorted(A));
  A.Clear;
  WriteLn('clear ', A.Count);
  A.Free;
  B.Free;

  SS := THashSet<string>.Create;
  SS.Add('one');
  SS.Add('two');
  WriteLn('strings ', SS.Add('one'), ' ', SS.Contains('two'), ' ', SS.Contains('TWO'), ' ', SS.Count);
  SS.Free;

  St := TObjectStack<TThing>.Create;
  WriteLn('owns ', St.OwnsObjects);
  St.Push(TThing.Create(1));
  St.Push(TThing.Create(2));
  St.Push(TThing.Create(3));
  WriteLn('peek ', St.Peek.N, ' ', St.Count);
  T := St.Extract;
  WriteLn('extract ', T.N, ' freed "', Freed, '"');
  T.Free;
  St.Pop;
  WriteLn('pop freed "', Freed, '" ', St.Count);
  St.Push(TThing.Create(4));
  St.Free;
  WriteLn('stack freed "', Freed, '"');

  Freed := '';
  Q := TObjectQueue<TThing>.Create;
  Q.Enqueue(TThing.Create(1));
  Q.Enqueue(TThing.Create(2));
  Q.Enqueue(TThing.Create(3));
  WriteLn('peek ', Q.Peek.N, ' ', Q.Count);
  Q.Dequeue;
  WriteLn('dequeue freed "', Freed, '"');
  T := Q.Extract;
  WriteLn('extract ', T.N);
  T.Free;
  Q.Clear;
  WriteLn('clear freed "', Freed, '" ', Q.Count);
  Q.Free;

  Freed := '';
  Q := TObjectQueue<TThing>.Create(False);
  T := TThing.Create(9);
  Q.Enqueue(T);
  Q.Free;
  WriteLn('not owned "', Freed, '"');
  T.Free;
  WriteLn('then "', Freed, '"');
end.
