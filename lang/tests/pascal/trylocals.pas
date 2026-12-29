program TryLocals;
{ what a try's block gave a local, a parameter or the Result is there after an exception: setjmp's registers are not }
{$mode objfpc}{$H+}

uses
  SysUtils;

type
  PInt = ^Integer;
  TThing = class
    Id: Integer;
    constructor Create(AId: Integer);
    destructor Destroy; override;
  end;

constructor TThing.Create(AId: Integer);
begin
  Id := AId;
end;

destructor TThing.Destroy;
begin
  WriteLn('gone ', Id);
  inherited Destroy;
end;

procedure Fail(N: Integer);
begin
  if N > 0 then
    raise Exception.Create('no ' + IntToStr(N));
end;

procedure Locals;
var
  B, C: TThing;
  P: PInt;
  X, Y: Integer;
  Q: PChar;
begin
  X := 1; Y := 2;
  P := @X;
  Q := 'before';
  B := TThing.Create(1);
  C := B;
  WriteLn(B.Id, ' ', P^, ' ', Q);
  try
    B := TThing.Create(2);
    P := @Y;
    Q := 'inside';
    Fail(3);
    B := nil;
  except
    on E: Exception do
      WriteLn(E.Message);
  end;
  WriteLn(B <> C, ' ', B.Id, ' ', P^, ' ', Q);
  C.Free;
  B.Free;
end;

procedure Params(N: Integer; T: TThing; P: PInt; D: Double; S: string; Z: ShortString; W: Word);
var
  Other: Integer;
begin
  Other := 40;
  WriteLn(N, ' ', T.Id, ' ', P^, ' ', D:0:1, ' ', S, ' ', Z, ' ', W);
  try
    N := N + 1;
    T := TThing.Create(12);
    P := @Other;
    D := D * 2;
    S := S + '!';
    Z := Z + '?';
    W := W + 7;
    Fail(N);
  except
    WriteLn('caught');
  end;
  WriteLn(N, ' ', T.Id, ' ', P^, ' ', D:0:1, ' ', S, ' ', Z, ' ', W);
  T.Free;
end;

function Made(N: Integer): TThing;
begin
  Result := nil;
  try
    Result := TThing.Create(N);
    Fail(N);
  except
    if Result = nil then
      WriteLn('no Result')
    else
      WriteLn('Result ', Result.Id);
  end;
end;

var
  T: TThing;
  K: Integer;
begin
  Locals;
  K := 5;
  T := TThing.Create(11);
  Params(1, T, @K, 1.5, 'text', 'short', 3);
  T.Free;
  T := Made(21);
  WriteLn(T.Id);
  T.Free;
end.
