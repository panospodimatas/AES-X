unit Types;
{ gxPascal's Types: Delphi's points, rectangles and sizes (a rectangle's Right and
  Bottom are outside it, as Delphi's) }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

const
  { a resource's type, FindResource's and TResourceStream's }
  RT_CURSOR = PChar(1);
  RT_BITMAP = PChar(2);
  RT_ICON = PChar(3);
  RT_MENU = PChar(4);
  RT_DIALOG = PChar(5);
  RT_STRING = PChar(6);
  RT_FONTDIR = PChar(7);
  RT_FONT = PChar(8);
  RT_ACCELERATOR = PChar(9);
  RT_RCDATA = PChar(10);
  RT_MESSAGETABLE = PChar(11);
  RT_GROUP_CURSOR = PChar(12);
  RT_GROUP_ICON = PChar(14);
  RT_VERSION = PChar(16);
  RT_HTML = PChar(23);
  RT_MANIFEST = PChar(24);

type
  TValueRelationship = -1..1;

const
  LessThanValue = Low(TValueRelationship);
  EqualsValue = 0;
  GreaterThanValue = High(TValueRelationship);

type
  TStringDynArray = array of string;
  TIntegerDynArray = array of Integer;
  TCardinalDynArray = array of Cardinal;
  TWordDynArray = array of Word;
  TSmallIntDynArray = array of SmallInt;
  TByteDynArray = array of Byte;
  TShortIntDynArray = array of ShortInt;
  TInt64DynArray = array of Int64;
  TSingleDynArray = array of Single;
  TDoubleDynArray = array of Double;
  TBooleanDynArray = array of Boolean;

  { a key's message, Forms' OnShortCut's: Messages' too }
  TWMKey = record
    Msg: LongWord;
    MsgFiller: array[0..3] of Byte;
    CharCode: Word;                         { VK_ }
    Unused: Word;
    WParamFiller: array[0..3] of Byte;
    KeyData: LongInt;                       { bit 29: Alt held }
    LParamFiller: array[0..3] of Byte;
    Result: PtrInt;
  end;

  TPoint = record
    X: Longint;
    Y: Longint;
  end;
  PPoint = ^TPoint;

  TRect = record
    Left: Longint;
    Top: Longint;
    Right: Longint;
    Bottom: Longint;
  end;
  PRect = ^TRect;

  TSize = record
    cx: Longint;
    cy: Longint;
  end;
  PSize = ^TSize;

  TSmallPoint = record
    X: SmallInt;
    Y: SmallInt;
  end;
  PSmallPoint = ^TSmallPoint;

function Point(AX, AY: Integer): TPoint;
function Rect(ALeft, ATop, ARight, ABottom: Integer): TRect;
function Bounds(ALeft, ATop, AWidth, AHeight: Integer): TRect;
function SmallPoint(AX, AY: SmallInt): TSmallPoint;
function PtInRect(const R: TRect; const P: TPoint): Boolean;
function IsRectEmpty(const R: TRect): Boolean;
function OffsetRect(var R: TRect; DX, DY: Integer): Boolean;
function InflateRect(var R: TRect; DX, DY: Integer): Boolean;
function IntersectRect(out R: TRect; const R1, R2: TRect): Boolean;
function UnionRect(out R: TRect; const R1, R2: TRect): Boolean;
function EqualRect(const R1, R2: TRect): Boolean;
function RectWidth(const R: TRect): Integer;
function RectHeight(const R: TRect): Integer;
function CenterPoint(const R: TRect): TPoint;

implementation

function Point(AX, AY: Integer): TPoint;
begin
  Result.X := AX;
  Result.Y := AY;
end;

function Rect(ALeft, ATop, ARight, ABottom: Integer): TRect;
begin
  Result.Left := ALeft;
  Result.Top := ATop;
  Result.Right := ARight;
  Result.Bottom := ABottom;
end;

function Bounds(ALeft, ATop, AWidth, AHeight: Integer): TRect;
begin
  Result := Rect(ALeft, ATop, ALeft + AWidth, ATop + AHeight);
end;

function SmallPoint(AX, AY: SmallInt): TSmallPoint;
begin
  Result.X := AX;
  Result.Y := AY;
end;

function PtInRect(const R: TRect; const P: TPoint): Boolean;
begin
  Result := (P.X >= R.Left) and (P.X < R.Right) and (P.Y >= R.Top) and (P.Y < R.Bottom);
end;

function IsRectEmpty(const R: TRect): Boolean;
begin
  Result := (R.Right <= R.Left) or (R.Bottom <= R.Top);
end;

function OffsetRect(var R: TRect; DX, DY: Integer): Boolean;
begin
  R.Left := R.Left + DX;
  R.Right := R.Right + DX;
  R.Top := R.Top + DY;
  R.Bottom := R.Bottom + DY;
  Result := True;
end;

function InflateRect(var R: TRect; DX, DY: Integer): Boolean;
begin
  R.Left := R.Left - DX;
  R.Right := R.Right + DX;
  R.Top := R.Top - DY;
  R.Bottom := R.Bottom + DY;
  Result := True;
end;

function IntersectRect(out R: TRect; const R1, R2: TRect): Boolean;
begin
  R.Left := R1.Left;
  if R2.Left > R.Left then R.Left := R2.Left;
  R.Top := R1.Top;
  if R2.Top > R.Top then R.Top := R2.Top;
  R.Right := R1.Right;
  if R2.Right < R.Right then R.Right := R2.Right;
  R.Bottom := R1.Bottom;
  if R2.Bottom < R.Bottom then R.Bottom := R2.Bottom;
  Result := not IsRectEmpty(R);
  if not Result then
    R := Rect(0, 0, 0, 0);
end;

function UnionRect(out R: TRect; const R1, R2: TRect): Boolean;
begin
  if IsRectEmpty(R1) then
    R := R2
  else if IsRectEmpty(R2) then
    R := R1
  else
  begin
    R.Left := R1.Left;
    if R2.Left < R.Left then R.Left := R2.Left;
    R.Top := R1.Top;
    if R2.Top < R.Top then R.Top := R2.Top;
    R.Right := R1.Right;
    if R2.Right > R.Right then R.Right := R2.Right;
    R.Bottom := R1.Bottom;
    if R2.Bottom > R.Bottom then R.Bottom := R2.Bottom;
  end;
  Result := not IsRectEmpty(R);
end;

function EqualRect(const R1, R2: TRect): Boolean;
begin
  Result := (R1.Left = R2.Left) and (R1.Top = R2.Top) and (R1.Right = R2.Right) and (R1.Bottom = R2.Bottom);
end;

function RectWidth(const R: TRect): Integer;
begin
  Result := R.Right - R.Left;
end;

function RectHeight(const R: TRect): Integer;
begin
  Result := R.Bottom - R.Top;
end;

function CenterPoint(const R: TRect): TPoint;
begin
  Result.X := (R.Left + R.Right) div 2;
  Result.Y := (R.Top + R.Bottom) div 2;
end;

end.
