program Anonymous;
{ P6d: anonymous methods: reference to, closures that keep what they capture, routines and methods as references }

uses
  SysUtils;

type
  TIntFunc = reference to function(X: Integer): Integer;
  TProc = reference to procedure;
  TStrProc = reference to procedure(const S: string);
  TCounter = reference to function: Integer;

  TGreeter = class
    Greeting: string;
    function Greet(X: Integer): Integer;
    procedure Say(const S: string); virtual;
  end;

  TLoudGreeter = class(TGreeter)
    procedure Say(const S: string); override;
  end;

function TGreeter.Greet(X: Integer): Integer;
begin
  WriteLn(Greeting, ' ', X);
  Result := X + 1;
end;

procedure TGreeter.Say(const S: string);
begin
  WriteLn(Greeting, ': ', S);
end;

procedure TLoudGreeter.Say(const S: string);
begin
  WriteLn(UpperCase(Greeting), ': ', UpperCase(S));
end;

function Square(X: Integer): Integer;
begin
  Result := X * X;
end;

{ a closure that keeps its own counter after the routine returns }
function MakeCounter(Start: Integer): TCounter;
var
  N: Integer;
begin
  N := Start;
  Result := function: Integer
    begin
      Inc(N);
      Result := N;
    end;
end;

{ one captured string, shared by two closures }
procedure MakePair(out Add: TStrProc; out Show: TProc);
var
  Text: string;
begin
  Text := '';
  Add := procedure(const S: string)
    begin
      Text := Text + S;
    end;
  Show := procedure
    begin
      WriteLn('text: ', Text);
    end;
end;

function Apply(F: TIntFunc; X: Integer): Integer;
begin
  Result := F(X);
end;

function Compose(F, G: TIntFunc): TIntFunc;
begin
  Result := function(X: Integer): Integer
    begin
      Result := F(G(X));
    end;
end;

procedure Twice(P: TProc);
begin
  P;
  P();
end;

var
  C1, C2: TCounter;
  F, G: TIntFunc;
  Add: TStrProc;
  Show: TProc;
  Gr: TGreeter;
  Say: TStrProc;
  Total: Integer;
begin
  C1 := MakeCounter(10);
  C2 := MakeCounter(100);
  WriteLn(C1, ' ', C1(), ' ', C2, ' ', C1);
  MakePair(Add, Show);
  Add('ab');
  Add('cd');
  Show;
  F := Square;
  WriteLn(F(7), ' ', Apply(Square, 3), ' ', Apply(function(X: Integer): Integer begin Result := X + 100 end, 1));
  G := Compose(F, function(X: Integer): Integer begin Result := X + 1 end);
  WriteLn(G(2));
  Gr := TLoudGreeter.Create;
  Gr.Greeting := 'hi';
  F := Gr.Greet;
  WriteLn(F(5));
  Say := Gr.Say;
  Say('virtual');
  Total := 0;
  Twice(procedure begin Inc(Total, 5) end);
  WriteLn('total ', Total);
  C1 := nil;
  WriteLn(Assigned(C1), ' ', Assigned(C2));
  Gr.Free;
end.
