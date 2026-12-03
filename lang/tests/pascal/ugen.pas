unit UGen;
{ P6e: generic types in a unit, used by the program gentypes.pas }

interface

type
  TArr<T> = array of T;

  TPair<K, V> = record
    Key: K;
    Value: V;
    constructor Create(const AKey: K; const AValue: V);
    function Swap: TPair<V, K>;
  end;

  TStack<T> = class
  private
    FItems: TArr<T>;
    FCount: Integer;
    function GetItem(Index: Integer): T;
  public
    procedure Push(const Item: T);
    function Pop: T;
    function Peek: T;
    function Clone: TStack<T>;
    property Count: Integer read FCount;
    property Items[Index: Integer]: T read GetItem; default;
  end;

  TNamedStack<T> = class(TStack<T>)
    Name: string;
    function Describe: string;
  end;

{ an instance the unit makes itself }
function Countdown(N: Integer): TStack<Integer>;

implementation

uses
  SysUtils;

constructor TPair<K, V>.Create(const AKey: K; const AValue: V);
begin
  Key := AKey;
  Value := AValue;
end;

function TPair<K, V>.Swap: TPair<V, K>;
begin
  Result.Key := Value;
  Result.Value := Key;
end;

function TStack<T>.GetItem(Index: Integer): T;
begin
  Result := FItems[Index];
end;

procedure TStack<T>.Push(const Item: T);
begin
  if FCount = Length(FItems) then
    SetLength(FItems, FCount * 2 + 4);
  FItems[FCount] := Item;
  Inc(FCount);
end;

function TStack<T>.Pop: T;
begin
  Dec(FCount);
  Result := FItems[FCount];
  FItems[FCount] := Default(T);
end;

function TStack<T>.Peek: T;
begin
  Result := FItems[FCount - 1];
end;

function TStack<T>.Clone: TStack<T>;
var
  I: Integer;
begin
  Result := TStack<T>.Create;
  for I := 0 to FCount - 1 do
    Result.Push(FItems[I]);
end;

function TNamedStack<T>.Describe: string;
begin
  Result := Name + ' (' + IntToStr(Count) + ')';
end;

function Countdown(N: Integer): TStack<Integer>;
var
  I: Integer;
begin
  Result := TStack<Integer>.Create;
  for I := N downto 1 do
    Result.Push(I);
end;

end.
