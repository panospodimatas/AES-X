program FpcBits;
{ P14: Free Pascal's objfpc generics (generic, specialize, a generic class's methods implemented
  without their parameters), a class's nested types and constants, System's sized integer names,
  WideString, TGUID, the bit routines, ErrorAddr, StdErr; Math's rounding mode }

{$mode objfpc}

uses
  SysUtils, Math;

type
  generic TStack<T> = class
  private
    FItems: array of T;
  public
    procedure Push(const V: T);
    function Pop: T;
    function Count: Integer;
  end;

  TIntStack = specialize TStack<Integer>;

  TShape = class
  public
    type
      TKind = (skCircle, skSquare);
      TPair = record
        A, B: Integer;
      end;
    const
      Sides = 4;
      Name = 'shape';
  var
    Kind: TKind;
    function Describe: string;
  end;

  { nested classes of one name in two classes, one descending from the other's }
  TBag = class
  type
    TItem = class
      function Tag: string; virtual;
    end;
  end;

  TCase = class
  type
    TItem = class(TBag.TItem)
      function Tag: string; override;
    end;
  end;

procedure TStack.Push(const V: T);
begin
  SetLength(FItems, Length(FItems) + 1);
  FItems[High(FItems)] := V;
end;

function TStack.Pop: T;
begin
  Result := FItems[High(FItems)];
  SetLength(FItems, Length(FItems) - 1);
end;

function TStack.Count: Integer;
begin
  Result := Length(FItems);
end;

function TShape.Describe: string;
begin
  if Kind = skSquare then
    Result := Name + ' with ' + IntToStr(Sides) + ' sides'
  else
    Result := Name + ', round';
end;

function TBag.TItem.Tag: string;
begin
  Result := 'bag item';
end;

function TCase.TItem.Tag: string;
begin
  Result := 'case item, ' + inherited Tag;
end;

generic function Twice<T>(const V: T): T;
begin
  Result := V + V;
end;

var
  S: TIntStack;
  SS: specialize TStack<string>;
  Sh: TShape;
  P: TShape.TPair;
  W: WideString;
  U: UnicodeString;
  B: UInt8;
  I16: Int16;
  G: TGUID;
  E: ^Text;
  R: TFPURoundingMode;
  It: TBag.TItem;
begin
  S := TIntStack.Create;
  S.Push(1);
  S.Push(2);
  WriteLn('stack: ', S.Count, ' ', S.Pop, ' ', S.Pop, ' ', S.Count);
  S.Free;
  SS := specialize TStack<string>.Create;
  SS.Push('top');
  WriteLn('strings: ', SS.Pop);
  SS.Free;
  WriteLn('twice: ', specialize Twice<Integer>(21), ' ', specialize Twice<string>('ab'));
  Sh := TShape.Create;
  Sh.Kind := skSquare;
  P.A := 3;
  P.B := 4;
  WriteLn('nested: ', Sh.Describe, ' ', TShape.Sides, ' ', P.A + P.B, ' ', Ord(skSquare));
  Sh.Free;
  It := TCase.TItem.Create;
  WriteLn('nested classes: ', It.Tag, ' ', It.ClassName);
  It.Free;
  W := 'wide';
  U := W + 'r';
  B := 255;
  I16 := -2;
  WriteLn('names: ', U, ' ', B, ' ', I16, ' ', SizeOf(UInt8), SizeOf(Int16), SizeOf(UInt32), SizeOf(Comp), ' ', SizeOf(G));
  WriteLn('bits: ', PopCnt(Byte(7)), ' ', RolByte(Byte($81)), ' ', RorByte(Byte(1)), ' ', IntToHex(SwapEndian(Word($1234)), 4), ' ',
    IntToHex(SwapEndian(LongWord($12345678)), 8), ' ', BsfByte(Byte(8)), ' ', BsrByte(Byte(8)), ' ', BsfByte(Byte(0)));
  WriteLn('system: ', ErrorAddr = nil, ' ', ErrorCode);
  E := @StdErr;
  WriteLn('stderr: ', E <> nil, ' ', @ErrOutput = E);
  R := SetRoundMode(rmUp);
  WriteLn('round: ', Ord(R), ' ', Ord(GetRoundMode), ' ', Round(2.5), ' ', Trunc(2.7));
  SetRoundMode(rmNearest);
  WriteLn('round back: ', Ord(GetRoundMode), ' ', Round(2.5), ' ', Round(3.5));
end.
