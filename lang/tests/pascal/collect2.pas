program collect2;
{ Classes' TCollection, TCollectionItem, TOwnedCollection, TBytesStream, TThreadList,
  TInterfacedPersistent, TThread.CreateAnonymousThread }
uses SysUtils, Classes;

type
  TPoint3 = class(TCollectionItem)
  private
    FX, FY: Integer;
    FLabel: string;
  protected
    function GetDisplayName: string; override;
  public
    procedure Assign(Source: TPersistent); override;
  published
    property X: Integer read FX write FX;
    property Y: Integer read FY write FY;
    property Caption: string read FLabel write FLabel;
  end;

  TPoints = class(TCollection)
  protected
    procedure Update(Item: TCollectionItem); override;
    procedure Notify(Item: TCollectionItem; Action: TCollectionNotification); override;
  end;

  THolder = class(TPersistent)
  private
    FPoints: TOwnedCollection;
  public
    constructor Create;
    destructor Destroy; override;
    function GetNamePath: string; override;
  published
    property Points: TOwnedCollection read FPoints write FPoints;
  end;

var
  Log: string;
  Done: Boolean;

function TPoint3.GetDisplayName: string;
begin
  Result := Format('(%d,%d)', [FX, FY]);
end;

procedure TPoint3.Assign(Source: TPersistent);
begin
  if Source is TPoint3 then
  begin
    FX := TPoint3(Source).FX;
    FY := TPoint3(Source).FY;
    FLabel := TPoint3(Source).FLabel;
  end
  else
    inherited Assign(Source);
end;

procedure TPoints.Update(Item: TCollectionItem);
begin
  if Item = nil then
    Log := Log + 'U'
  else
    Log := Log + 'u' + IntToStr(Item.Index);
end;

procedure TPoints.Notify(Item: TCollectionItem; Action: TCollectionNotification);
const
  N: array[TCollectionNotification] of Char = ('+', 'x', '-');
begin
  Log := Log + N[Action];
end;

constructor THolder.Create;
begin
  inherited Create;
  FPoints := TOwnedCollection.Create(Self, TPoint3);
end;

destructor THolder.Destroy;
begin
  FPoints.Free;
  inherited Destroy;
end;

function THolder.GetNamePath: string;
begin
  Result := 'Holder';
end;

function ByX(Item1, Item2: TCollectionItem): Integer;
begin
  Result := TPoint3(Item1).X - TPoint3(Item2).X;
end;

procedure Show(C: TCollection);
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to C.Count - 1 do
    S := S + TCollectionItem(C.Items[I]).DisplayName + ':' + IntToStr(C.Items[I].ID) + ' ';
  WriteLn(C.Count, ' ', S);
end;

procedure Background;
begin
  Done := True;
end;

var
  C, C2: TPoints;
  P: TPoint3;
  It: TCollectionItem;
  H: THolder;
  BS: TBytesStream;
  B: TBytes;
  TL: TThreadList;
  L: TList;
  IP: TInterfacedPersistent;
  Intf: IInterface;
  T: TThread;
  I: Integer;
begin
  C := TPoints.Create(TPoint3);
  P := TPoint3(C.Add);
  P.X := 3; P.Y := 4;
  P := C.Add as TPoint3;
  P.X := 1; P.Y := 2;
  P := TPoint3.Create(C);
  P.X := 2; P.Y := 9;
  WriteLn('log ', Log);
  Show(C);
  WriteLn('index ', P.Index, ' ', P.Collection = C, ' ', C.ItemClass.ClassName);
  P.Index := 0;
  Show(C);
  C.Exchange(0, 2);
  Show(C);
  C.Move(2, 0);
  Show(C);
  Log := '';
  C.Sort(ByX);
  WriteLn('sort log ', Log);
  Show(C);
  It := C.Insert(1);
  TPoint3(It).X := 7;
  Show(C);
  WriteLn('find ', C.FindItemID(1) <> nil, ' ', C.FindItemID(99) = nil, ' ', TPoint3(C.FindItemID(3)).X);
  Log := '';
  C.Delete(1);
  WriteLn('delete log ', Log);
  Show(C);
  Log := '';
  C.BeginUpdate;
  C.Add;
  C.Add;
  C.EndUpdate;
  WriteLn('update log ', Log);
  I := 0;
  for It in C do
    Inc(I, TPoint3(It).X);
  WriteLn('enum sum ', I);
  C2 := TPoints.Create(TPoint3);
  C2.Assign(C);
  Show(C2);
  WriteLn('assign ', C2.Count = C.Count, ' ', TPoint3(C2.Items[0]).X);
  Log := '';
  P := TPoint3(C2.Items[0]);
  P.Collection := C;
  WriteLn('moved log ', Log, ' ', C.Count, ' ', C2.Count);
  Log := '';
  C2.Clear;
  WriteLn('clear log ', Log, ' ', C2.Count);
  C2.Free;
  WriteLn('names ', C.GetNamePath, ' ', C.Items[0].GetNamePath);

  H := THolder.Create;
  H.Points.Add;
  H.Points.Add;
  WriteLn('owned ', H.Points.Owner = H, ' ', H.Points.GetNamePath, ' ', H.Points.Items[1].GetNamePath);
  H.Free;
  C.Free;

  B := BytesOf('hello');
  BS := TBytesStream.Create(B);
  WriteLn('bytes ', BS.Size, ' ', BS.Position);
  BS.Position := BS.Size;
  BS.WriteBuffer(B[0], 2);
  WriteLn('bytes ', BS.Size, ' ', Length(BS.Bytes) >= BS.Size, ' ', StringOf(Copy(BS.Bytes, 0, BS.Size)));
  BS.Free;
  BS := TBytesStream.Create;
  BS.WriteBuffer(B[0], 3);
  WriteLn('bytes ', BS.Size, ' ', Chr(BS.Bytes[2]));
  BS.Free;

  TL := TThreadList.Create;
  TL.Add(Pointer(1));
  TL.Add(Pointer(2));
  TL.Add(Pointer(1));
  L := TL.LockList;
  try
    WriteLn('threadlist ', L.Count);
  finally
    TL.UnlockList;
  end;
  TL.Duplicates := dupAccept;
  TL.Add(Pointer(1));
  TL.Remove(Pointer(2));
  L := TL.LockList;
  WriteLn('threadlist ', L.Count, ' ', NativeInt(L[0]), ' ', NativeInt(L[1]));
  TL.UnlockList;
  TL.Duplicates := dupError;
  try
    TL.Add(Pointer(1));
  except
    on E: EListError do
      WriteLn('threadlist dup');
  end;
  TL.Clear;
  WriteLn('threadlist ', TL.LockList.Count);
  TL.UnlockList;
  TL.Free;

  IP := TInterfacedPersistent.Create;
  Intf := IP;
  WriteLn('intfpersistent ', Intf._AddRef, ' ', Intf._Release);
  Intf := nil;
  IP.Free;

  Done := False;
  T := TThread.CreateAnonymousThread(Background);
  T.Start;
  for I := 1 to 500 do
    if not Done then
      Sleep(10);
  WriteLn('anonymous ', Done);
end.
