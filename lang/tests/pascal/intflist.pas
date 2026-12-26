program intflist;
{ TInterfaceList; interfaces and nil where a Pointer is wanted, and which overload takes them }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes;
type
  INumber = interface
    ['{6E1B0E52-3C0F-4F0A-9B77-00112233AABB}']
    function Value: Integer;
  end;
  TNumber = class(TInterfacedObject, INumber)
  private
    FValue: Integer;
  public
    constructor Create(AValue: Integer);
    destructor Destroy; override;
    function Value: Integer;
  end;

constructor TNumber.Create(AValue: Integer); begin inherited Create; FValue := AValue; end;
destructor TNumber.Destroy; begin Write('(', FValue, ' freed) '); inherited Destroy; end;
function TNumber.Value: Integer; begin Result := FValue; end;

procedure P(O: TObject); overload; begin WriteLn('object ', O <> nil); end;
procedure P(O: Pointer); overload; begin WriteLn('pointer ', O <> nil); end;
procedure P(const S: string); overload; begin WriteLn('string ', S); end;
procedure Q(O: Pointer); overload; begin WriteLn('untyped ', O <> nil); end;
procedure Q(O: PInteger); overload; begin WriteLn('typed ', O <> nil); end;
procedure R(O: TObject); overload; begin WriteLn('object'); end;
procedure R(O: TClass); overload; begin WriteLn('class'); end;
procedure R(O: Pointer); overload; begin WriteLn('pointer'); end;
procedure U(I: INumber); overload; begin WriteLn('interface'); end;
procedure U(I: Pointer); overload; begin WriteLn('pointer'); end;

{ (in a routine of its own: what it holds meanwhile is let go when it ends) }
function At(L: TInterfaceList; I: Integer): Integer;
begin
  if I < 0 then
    Result := (L.Last as INumber).Value
  else if I = 0 then
    Result := (L.First as INumber).Value
  else
    Result := (L[I] as INumber).Value;
end;

function IsNil(L: TInterfaceList; I: Integer): Boolean;
begin
  Result := L[I] = nil;
end;

procedure Each(L: TInterfaceList);
var
  U: IUnknown;
begin
  for U in L do
    Write(U <> nil, ' ');
  WriteLn;
end;

procedure Show(L: TInterfaceList);
var
  I: Integer;
begin
  Write(L.Count, ':');
  for I := 0 to L.Count - 1 do
    if IsNil(L, I) then
      Write(' nil')
    else
      Write(' ', At(L, I));
  WriteLn;
end;

procedure Lists;
var
  L: TInterfaceList;
  Keep, U: IUnknown;
  I: Integer;
begin
  L := TInterfaceList.Create;
  for I := 1 to 5 do
    WriteLn(L.Add(TNumber.Create(I)));
  Keep := L[2];
  WriteLn(Keep <> nil);
  Show(L);
  L.Delete(0);
  WriteLn;
  L.Insert(1, TNumber.Create(10));
  L.Exchange(0, 4);
  Show(L);
  WriteLn(L.IndexOf(Keep), ' ', L.Remove(Keep), ' ', L.IndexOf(Keep), ' ', At(L, 0), ' ', At(L, -1));
  L[0] := nil;
  WriteLn;
  L.Count := 6;
  Show(L);
  Each(L);
  try
    U := L[6];
  except
    on E: EListError do
      WriteLn(E.ClassName);
  end;
  U := nil;
  L.Count := 2;
  WriteLn;
  L.Capacity := 20;
  WriteLn(L.Capacity, ' ', (Keep as INumber).Value);
  L.Free;
  WriteLn;
  Keep := nil;
  WriteLn;
end;

procedure Pointers;
var
  A: INumber;
  O: TNumber;
  V: Pointer;
begin
  P(nil);
  Q(nil);
  R(nil);
  U(nil);
  A := nil;
  P(A);
  O := TNumber.Create(7);
  A := O;
  P(A);
  P(O);
  U(A);
  R(TNumber);
  R(O);
  V := A;
  WriteLn(V <> nil, ' ', V = Pointer(A), ' ', INumber(V).Value, ' ', O.RefCount);
end;

begin
  Lists;
  Pointers;
end.
