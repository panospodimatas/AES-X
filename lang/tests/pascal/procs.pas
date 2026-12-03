program Procs;
type
  TIntFunc = function(X: Integer): Integer;

var
  F: TIntFunc;

function Dbl(X: Integer): Integer;
begin
  Result := X * 2;
end;

function Apply(Fn: TIntFunc; V: Integer): Integer;
begin
  Apply := Fn(V);
end;

procedure Outer(N: Integer);
var
  Total: Integer;

  procedure Add(K: Integer);
  begin
    Total := Total + K * N;
  end;

  procedure Twice;

    procedure Deep;
    begin
      Add(100);
    end;

  begin
    Add(1);
    Deep;
  end;

begin
  Total := 0;
  Add(2);
  Twice;
  WriteLn('Total ', Total);
end;

procedure Info(const S: string; N: Integer = 7);
begin
  WriteLn(S, ' ', N);
end;

function Max(A, B: Integer): Integer; overload;
begin
  if A > B then Result := A else Result := B;
end;

function Max(A, B: Double): Double; overload;
begin
  if A > B then Result := A else Result := B;
end;

procedure Later(X: Integer); forward;

procedure First;
begin
  Later(3);
end;

procedure Later(X: Integer);
begin
  WriteLn('later ', X);
end;

procedure Get(out A: Integer; var B: string);
begin
  A := 42;
  B := B + '+';
end;

function Fib(N: Integer): Integer;
begin
  if N < 2 then Fib := N else Fib := Fib(N - 1) + Fib(N - 2);
end;

var
  X: Integer;
  S: string;
begin
  Outer(3);
  Info('default');
  Info('given', 1);
  WriteLn(Max(3, 9), ' ', Max(2.5, 1.5):0:1);
  First;
  S := 'b';
  Get(X, S);
  WriteLn(X, ' ', S);
  F := Dbl;
  WriteLn(F(21), ' ', Apply(Dbl, 5), ' ', Apply(@Dbl, 6));
  WriteLn(Fib(20));
end.
