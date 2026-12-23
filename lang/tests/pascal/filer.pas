program filer;
{ Classes' TWriter and TReader: components and their published properties in the binary format
  ('TPF0'), written (the bytes compared) and read back }
uses SysUtils, Classes;

type
  TColour = (clRed, clGreen, clBlue);
  TColours = set of TColour;

  TFont2 = class(TPersistent)
  private
    FSize: Integer;
    FName: string;
  published
    property Size: Integer read FSize write FSize default 10;
    property Name: string read FName write FName;
  end;

  TCell = class(TCollectionItem)
  private
    FValue: Integer;
  published
    property Value: Integer read FValue write FValue;
  end;

  TPart = class(TComponent)
  private
    FColour: TColour;
    FColours: TColours;
    FWidth: Integer;
    FRatio: Double;
    FOn: Boolean;
    FText: string;
    FKey: Char;
    FBig: Int64;
    FFont: TFont2;
    FCells: TCollection;
    FBuddy: TPart;
    FLoadedCalled: Boolean;
  protected
    procedure GetChildren(Proc: TGetChildProc; Root: TComponent); override;
    procedure Loaded; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    property LoadedCalled: Boolean read FLoadedCalled;
  published
    property Colour: TColour read FColour write FColour default clGreen;
    property Colours: TColours read FColours write FColours;
    property Width: Integer read FWidth write FWidth default 0;
    property Ratio: Double read FRatio write FRatio;
    property On: Boolean read FOn write FOn default False;
    property Text: string read FText write FText;
    property Key: Char read FKey write FKey;
    property Big: Int64 read FBig write FBig;
    property Font: TFont2 read FFont write FFont;
    property Cells: TCollection read FCells write FCells;
    property Buddy: TPart read FBuddy write FBuddy;
  end;

constructor TPart.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FColour := clGreen;
  FFont := TFont2.Create;
  FFont.Size := 10;
  FCells := TCollection.Create(TCell);
end;

destructor TPart.Destroy;
begin
  FFont.Free;
  FCells.Free;
  inherited Destroy;
end;

procedure TPart.GetChildren(Proc: TGetChildProc; Root: TComponent);
var
  I: Integer;
begin
  for I := 0 to ComponentCount - 1 do
    Proc(Components[I]);
end;

procedure TPart.Loaded;
begin
  inherited Loaded;
  FLoadedCalled := True;
end;

function Hex(S: TStream): string;
var
  B: Byte;
begin
  Result := '';
  S.Position := 0;
  while S.Read(B, 1) = 1 do
    Result := Result + IntToHex(B, 2);
end;

var
  Root, Child, R2: TPart;
  M: TMemoryStream;
  W: TWriter;
  Rd: TReader;
  H: string;
  I: Integer;
begin
  RegisterClasses([TPart]);
  Root := TPart.Create(nil);
  Root.Name := 'Root1';
  Root.Colour := clBlue;
  Root.Colours := [clRed, clBlue];
  Root.Width := 300;
  Root.Ratio := 2.5;
  Root.On := True;
  Root.Text := 'Hi there';
  Root.Key := 'k';
  Root.Big := 5000000000;
  Root.Tag := 7;
  Root.Font.Size := 12;
  Root.Font.Name := 'Mono';
  TCell(Root.Cells.Add).Value := 1;
  TCell(Root.Cells.Add).Value := -200;
  Child := TPart.Create(Root);
  Child.Name := 'Kid';
  Child.Width := 40000;
  Root.Buddy := Child;

  M := TMemoryStream.Create;
  M.WriteComponent(Root);
  H := Hex(M);
  for I := 0 to (Length(H) - 1) div 64 do
    WriteLn(Copy(H, I * 64 + 1, 64));
  WriteLn('size ', M.Size);

  M.Position := 0;
  R2 := TPart(M.ReadComponent(nil));
  WriteLn('read ', R2.ClassName, ' ', R2.Name, ' ', Ord(R2.Colour), ' ', R2.Colours = [clRed, clBlue], ' ',
    R2.Width, ' ', R2.Ratio:0:2, ' ', R2.On, ' ', R2.Text, ' ', R2.Key, ' ', R2.Big, ' ', R2.Tag);
  WriteLn('read ', R2.Font.Size, ' ', R2.Font.Name, ' ', R2.Cells.Count, ' ', TCell(R2.Cells.Items[1]).Value);
  WriteLn('read ', R2.ComponentCount, ' ', R2.Components[0].Name, ' ', TPart(R2.Components[0]).Width, ' ',
    R2.Buddy = R2.Components[0], ' ', R2.LoadedCalled, ' ', TPart(R2.Components[0]).LoadedCalled,
    ' ', csLoading in R2.ComponentState);
  R2.Free;

  { into an existing root }
  M.Position := 0;
  R2 := TPart.Create(nil);
  M.ReadComponent(R2);
  WriteLn('into ', R2.Name, ' ', R2.Width, ' ', R2.ComponentCount);
  R2.Free;

  { values by themselves (not Currency: Free Pascal 3.2.2 writes its integer part, Delphi its
    scaled 64-bit integer, gxPascal as Delphi) }
  M.Clear;
  W := TWriter.Create(M, 1024);
  W.WriteInteger(5);
  W.WriteInteger(-129);
  W.WriteInteger(70000);
  W.WriteInteger(Int64(1) shl 40);
  W.WriteString('abc');
  W.WriteString(StringOfChar('z', 300));
  W.WriteBoolean(False);
  W.WriteIdent('Hello');
  W.WriteIdent('nil');
  W.WriteFloat(-0.75);
  W.WriteSingle(1.5);
  W.WriteDate(EncodeDate(2000, 1, 1));
  W.WriteChar('Q');
  W.WriteListBegin;
  W.WriteListEnd;
  W.Free;
  WriteLn('values ', Hex(M));
  WriteLn('values size ', M.Size);
  M.Position := 0;
  Rd := TReader.Create(M, 1024);
  WriteLn('back ', Rd.ReadInteger, ' ', Rd.ReadInteger, ' ', Rd.ReadInteger, ' ', Rd.ReadInt64, ' ', Rd.ReadString, ' ',
    Length(Rd.ReadString), ' ', Rd.ReadBoolean, ' ', Rd.ReadIdent, ' ', Rd.ReadIdent);
  WriteLn('back ', Rd.ReadFloat:0:3, ' ', Rd.ReadSingle:0:2, ' ', FormatDateTime('yyyy-mm-dd', Rd.ReadDate), ' ',
    Rd.ReadChar, ' ', Ord(Rd.NextValue));
  Rd.ReadListBegin;
  WriteLn('back ', Rd.EndOfList);
  Rd.ReadListEnd;
  try
    Rd.ReadInteger;
  except
    on E: Exception do
      WriteLn('end: ', E.ClassName);
  end;
  Rd.Free;

  M.Clear;
  M.WriteBuffer('XXXX', 4);
  M.Position := 0;
  try
    M.ReadComponent(nil);
  except
    on E: Exception do
      WriteLn('bad: ', E.ClassName);
  end;
  M.Free;
  Root.Free;
end.
