program RttiDelphi;
{ P15 in Delphi's mode: TypeInfo's names as Delphi gives them (Integer, string), an
  enumeration's names, a published property set and read by name }

uses
  SysUtils, TypInfo;

type
  TFruit = (frApple, frPear, frPlum);

  TBasket = class
  private
    FOwner: string;
    FCount: Integer;
    FFruit: TFruit;
  published
    property Owner: string read FOwner write FOwner;
    property Count: Integer read FCount write FCount;
    property Fruit: TFruit read FFruit write FFruit;
  end;

var
  B: TBasket;
  F: TFruit;
  List: PPropList;
  I, N: Integer;
begin
  WriteLn(PTypeInfo(TypeInfo(Integer))^.Name, ' ', PTypeInfo(TypeInfo(string))^.Name, ' ', PTypeInfo(TypeInfo(TFruit))^.Name);
  for F := Low(TFruit) to High(TFruit) do
    Write(GetEnumName(TypeInfo(TFruit), Ord(F)), ' ');
  WriteLn;
  B := TBasket.Create;
  SetStrProp(B, 'Owner', 'Ann');
  SetOrdProp(B, 'Count', 3);
  SetEnumProp(B, 'Fruit', 'frPlum');
  WriteLn(B.Owner, ' ', B.Count, ' ', Ord(B.Fruit), ' ', GetEnumProp(B, 'Fruit'));
  N := GetPropList(B, List);
  for I := 0 to N - 1 do
    Write(List^[I]^.Name, ': ', List^[I]^.PropType^.Name, '; ');
  WriteLn;
  FreeMem(List);
  B.Free;
end.
