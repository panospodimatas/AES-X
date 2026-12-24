program overnum;

{ Overloads for numbers of several sizes: the nearest type that holds the argument's values is taken }

uses
  SysUtils;

function A(V: Integer): string; overload;
begin
  A := 'Integer';
end;

function A(V: Int64): string; overload;
begin
  A := 'Int64';
end;

function B(V: SmallInt): string; overload;
begin
  B := 'SmallInt';
end;

function B(V: LongWord): string; overload;
begin
  B := 'LongWord';
end;

function B(V: Int64): string; overload;
begin
  B := 'Int64';
end;

function C(X, Y: Byte): string; overload;
begin
  C := 'Byte';
end;

function C(X, Y: Integer): string; overload;
begin
  C := 'Integer';
end;

type
  TBox = class
    function Put(V: Integer): string; overload;
    function Put(V: Int64): string; overload;
    function Put(const V: string): string; overload;
  end;

function TBox.Put(V: Integer): string;
begin
  Put := 'Integer';
end;

function TBox.Put(V: Int64): string;
begin
  Put := 'Int64';
end;

function TBox.Put(const V: string): string;
begin
  Put := 'string';
end;

var
  U8: Byte;
  S8: ShortInt;
  U16: Word;
  S16: SmallInt;
  U32: LongWord;
  S32: Integer;
  S64: Int64;
  U64: QWord;
  Box: TBox;
begin
  U8 := 200;
  S8 := -100;
  U16 := 60000;
  S16 := -30000;
  U32 := 4000000000;
  S32 := -2000000000;
  S64 := -5000000000;
  U64 := 5000000000;
  WriteLn(IntToStr(U8), ' ', IntToStr(S8), ' ', IntToStr(U16), ' ', IntToStr(S16));
  WriteLn(IntToStr(U32), ' ', IntToStr(S32), ' ', IntToStr(S64), ' ', IntToStr(U64));
  U64 := High(QWord);
  WriteLn(IntToStr(U64));
  WriteLn(A(U8), ' ', A(S8), ' ', A(U16), ' ', A(S16), ' ', A(U32), ' ', A(S32), ' ', A(S64));
  WriteLn(B(U8), ' ', B(S8), ' ', B(U16), ' ', B(S16), ' ', B(U32), ' ', B(S32), ' ', B(S64));
  WriteLn(C(U8, U8), ' ', C(U16, U16), ' ', C(S8, S8), ' ', C(U8, S32));
  Box := TBox.Create;
  WriteLn(Box.Put(U16), ' ', Box.Put(U32), ' ', Box.Put(S64), ' ', Box.Put('x'));
  Box.Free;
end.
