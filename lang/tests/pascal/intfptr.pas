program intfptr;
{ Interfaces kept as pointers, found by their GUID, held by components; where an exception was raised }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes;
const
  IID_Count: TGUID = '{6E1B0E52-3C0F-4F0A-9B77-00112233AABB}';
  IID_None: TGUID = '{00000000-0000-0000-0000-0000000000FF}';
type
  ICount = interface
    ['{6E1B0E52-3C0F-4F0A-9B77-00112233AABB}']
    function Next: Integer;
  end;
  IName = interface
    ['{A0A0A0A0-1111-2222-3333-444455556666}']
    function Name: string;
  end;
  TThing = class(TInterfacedObject, ICount, IName)
  private
    FN: Integer;
  public
    destructor Destroy; override;
    function Next: Integer;
    function Name: string;
  end;
  TPart = class(TComponent, IName)
    function Name: string;
  end;
  TChild = class
    FParent: IName;
    destructor Destroy; override;
  end;
  { a list of interfaces it does not count, as old Delphi code has them }
  TWatchers = class
  private
    FList: TFPList;
  public
    constructor Create;
    destructor Destroy; override;
    procedure Add(I: IName);
    procedure Remove(I: IName);
    procedure Show;
  end;

destructor TThing.Destroy;
begin
  WriteLn('thing freed at ', FN);
  inherited Destroy;
end;

function TThing.Next: Integer;
begin
  Inc(FN);
  Result := FN;
end;

function TThing.Name: string;
begin
  Result := 'thing ' + IntToStr(FN);
end;

function TPart.Name: string;
begin
  Result := 'part ' + IntToStr(Tag);
end;

destructor TChild.Destroy;
begin
  Pointer(FParent) := nil;
  inherited Destroy;
end;

constructor TWatchers.Create;
begin
  inherited Create;
  FList := TFPList.Create;
end;

destructor TWatchers.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

procedure TWatchers.Add(I: IName);
begin
  FList.Add(Pointer(I));
end;

procedure TWatchers.Remove(I: IName);
begin
  WriteLn('removed ', FList.Remove(Pointer(I)));
end;

procedure TWatchers.Show;
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
    WriteLn(I, ' ', IName(FList[I]).Name);
end;

procedure Lists;
var
  W: TWatchers;
  P: array[1..3] of TPart;
  I: Integer;
begin
  W := TWatchers.Create;
  for I := 1 to 3 do
  begin
    P[I] := TPart.Create(nil);
    P[I].Tag := I * 10;
    W.Add(P[I]);
  end;
  W.Show;
  W.Remove(P[2]);
  W.Show;
  W.Free;
  for I := 1 to 3 do
    P[I].Free;
end;

procedure ByGuid;
var
  T: TThing;
  C: ICount;
  N: IName;
  G: TGUID;
  Q: Pointer;
begin
  T := TThing.Create;
  WriteLn(T.GetInterface(IID_Count, C), ' ', C.Next, ' ', C.Next);
  WriteLn(T.GetInterface(IName, N), ' ', N.Name);
  WriteLn(T.GetInterface(IID_None, N), ' ', N = nil);
  G := IName;
  WriteLn(GUIDToString(G), ' ', IsEqualGUID(G, IName), ' ', IsEqualGUID(G, ICount));
  WriteLn(Supports(C, G, N), ' ', N.Name, ' ', Supports(T, IID_None));
  Q := Pointer(N);
  WriteLn(Q <> nil, ' ', Pointer(N) = Q, ' ', IName(Q).Name, ' ', T.RefCount);
  N := nil;
  WriteLn(Pointer(N) = nil, ' ', T.RefCount);
  N := IName(Q);
  WriteLn(T.RefCount);
  C := nil;
  WriteLn('one left');
  N := nil;
  WriteLn('none left');
end;

procedure Weak;
var
  T: TThing;
  Keep: IName;
  C: TChild;
begin
  T := TThing.Create;
  Keep := T;
  C := TChild.Create;
  Pointer(C.FParent) := Pointer(Keep);
  WriteLn('weak: ', C.FParent.Name, ', ', T.RefCount);
  C.Free;
  WriteLn(T.RefCount);
end;

procedure Raised;
var
  Here: Pointer;
begin
  try
    raise EConvertError.Create('there') at Pointer(4660);
  except
    on E: Exception do
      WriteLn(E.Message, ' ', PtrUInt(ExceptAddr));
  end;
  try
    try
      raise EConvertError.Create('again') at Pointer(77), nil;
    except
      raise;
    end;
  except
    on E: Exception do
      WriteLn(E.Message, ' ', PtrUInt(ExceptAddr));
  end;
  Here := nil;
  try
    raise EConvertError.Create('here');
  except
    Here := ExceptAddr;
  end;
{$IFNDEF WEB}
  WriteLn(Here <> nil);
{$ELSE}
  WriteLn(Here = nil);
{$ENDIF}
end;

var
  I, N: Integer;
  S: string;
begin
  Lists;
  ByGuid;
  Weak;
  Raised;
  N := 0;
  for I := 1 to GetEnvironmentVariableCount do
  begin
    S := GetEnvironmentString(I);
    if (Pos('=', S) > 1) and (GetEnvironmentVariable(Copy(S, 1, Pos('=', S) - 1)) = Copy(S, Pos('=', S) + 1, MaxInt)) then
      Inc(N);
  end;
  WriteLn((N > 0) or (GetEnvironmentVariableCount = 0), ' ', IsConsole);
end.
