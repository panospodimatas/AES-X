program VarDelphi;
{ P17 in Delphi's mode: Variant without "uses Variants" (a System type in Delphi), in a record,
  a parameter and a result; GetPropValue/SetPropValue and a published Variant property }

uses
  SysUtils, TypInfo;

type
  TSize = (szSmall, szLarge);

  TItem = class
  private
    FName: string;
    FCount: Integer;
    FSize: TSize;
    FPrice: Double;
    FExtra: Variant;
  published
    property Name: string read FName write FName;
    property Count: Integer read FCount write FCount;
    property Size: TSize read FSize write FSize;
    property Price: Double read FPrice write FPrice;
    property Extra: Variant read FExtra write FExtra;
  end;

  TPair = record
    Key: string;
    Value: Variant;
  end;

function Total(const A, B: Variant): Variant;
begin
  Result := A + B;
end;

var
  P: TPair;
  Item: TItem;
  S: string;
  N: Integer;
begin
  P.Key := 'answer';
  P.Value := 40;
  P.Value := Total(P.Value, 2);
  S := P.Value;
  WriteLn(P.Key, ' = ', S);
  N := Total('1', 2);
  WriteLn('total: ', N);
  Item := TItem.Create;
  SetPropValue(Item, 'Name', 'pear');
  SetPropValue(Item, 'Count', '12');
  SetPropValue(Item, 'Size', 'szLarge');
  SetPropValue(Item, 'Price', 2.5);
  SetPropValue(Item, 'Extra', 'anything');
  WriteLn(Item.Name, ' ', Item.Count, ' ', Ord(Item.Size), ' ', Item.Price:0:1);
  S := GetPropValue(Item, 'Size');
  WriteLn('size: ', S);
  N := GetPropValue(Item, 'Size', False);
  WriteLn('size as a number: ', N);
  S := GetPropValue(Item, 'Extra');
  WriteLn('extra: ', S);
  WriteLn('write: ', P.Value, ' ', GetPropValue(Item, 'Count'));
  Item.Free;
end.
