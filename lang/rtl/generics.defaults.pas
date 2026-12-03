unit Generics.Defaults;

{ gxPascal's RTL: comparers for the generic collections. The default ones
  compare strings by their text, numbers, characters, enumerations, pointers
  and objects by value, records and the rest by their bytes (DefaultCompare,
  DefaultEquals, DefaultHash, which the compiler gives any type). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

type
  IComparer<T> = interface
    function Compare(const Left, Right: T): Integer;
  end;

  IEqualityComparer<T> = interface
    function Equals(const Left, Right: T): Boolean;
    function GetHashCode(const Value: T): Integer;
  end;

  TComparison<T> = reference to function(const Left, Right: T): Integer;

  TEqualityComparison<T> = reference to function(const Left, Right: T): Boolean;

  THasher<T> = reference to function(const Value: T): Integer;

  { Compare's default: DefaultCompare; Construct makes one of a function }
  TComparer<T> = class(TInterfacedObject, IComparer<T>)
  public
    function Compare(const Left, Right: T): Integer; virtual;
    class function Default: IComparer<T>;
    class function Construct(const Comparison: TComparison<T>): IComparer<T>;
  end;

  TDelegatedComparer<T> = class(TComparer<T>)
  private
    FCompare: TComparison<T>;
  public
    constructor Create(const ACompare: TComparison<T>);
    function Compare(const Left, Right: T): Integer; override;
  end;

  TEqualityComparer<T> = class(TInterfacedObject, IEqualityComparer<T>)
  public
    function Equals(const Left, Right: T): Boolean; virtual;
    function GetHashCode(const Value: T): Integer; virtual;
    class function Default: IEqualityComparer<T>;
    class function Construct(const EqualityComparison: TEqualityComparison<T>; const Hasher: THasher<T>): IEqualityComparer<T>;
  end;

  TDelegatedEqualityComparer<T> = class(TEqualityComparer<T>)
  private
    FEquals: TEqualityComparison<T>;
    FHasher: THasher<T>;
  public
    constructor Create(const AEquals: TEqualityComparison<T>; const AHasher: THasher<T>);
    function Equals(const Left, Right: T): Boolean; override;
    function GetHashCode(const Value: T): Integer; override;
  end;

implementation

function TComparer<T>.Compare(const Left, Right: T): Integer;
begin
  Result := DefaultCompare(Left, Right);
end;

class function TComparer<T>.Default: IComparer<T>;
begin
  Result := TComparer<T>.Create;
end;

class function TComparer<T>.Construct(const Comparison: TComparison<T>): IComparer<T>;
begin
  Result := TDelegatedComparer<T>.Create(Comparison);
end;

constructor TDelegatedComparer<T>.Create(const ACompare: TComparison<T>);
begin
  inherited Create;
  FCompare := ACompare;
end;

function TDelegatedComparer<T>.Compare(const Left, Right: T): Integer;
begin
  Result := FCompare(Left, Right);
end;

function TEqualityComparer<T>.Equals(const Left, Right: T): Boolean;
begin
  Result := DefaultEquals(Left, Right);
end;

function TEqualityComparer<T>.GetHashCode(const Value: T): Integer;
begin
  Result := DefaultHash(Value);
end;

class function TEqualityComparer<T>.Default: IEqualityComparer<T>;
begin
  Result := TEqualityComparer<T>.Create;
end;

class function TEqualityComparer<T>.Construct(const EqualityComparison: TEqualityComparison<T>; const Hasher: THasher<T>): IEqualityComparer<T>;
begin
  Result := TDelegatedEqualityComparer<T>.Create(EqualityComparison, Hasher);
end;

constructor TDelegatedEqualityComparer<T>.Create(const AEquals: TEqualityComparison<T>; const AHasher: THasher<T>);
begin
  inherited Create;
  FEquals := AEquals;
  FHasher := AHasher;
end;

function TDelegatedEqualityComparer<T>.Equals(const Left, Right: T): Boolean;
begin
  Result := FEquals(Left, Right);
end;

function TDelegatedEqualityComparer<T>.GetHashCode(const Value: T): Integer;
begin
  Result := FHasher(Value);
end;

end.
