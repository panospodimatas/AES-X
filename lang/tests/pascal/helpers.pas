program Helpers;
{ P6c: class helpers and record helpers (for records, string, Integer) }

uses
  SysUtils, Classes;

type
  TShape = class
    Name: string;
    function Area: Double; virtual;
  end;

  TSquare = class(TShape)
    Side: Double;
    function Area: Double; override;
  end;

  TShapeHelper = class helper for TShape
    function Describe: string;
    class function Kind: string;
  end;

  TPoint2 = record
    X, Y: Integer;
  end;

  TPointHelper = record helper for TPoint2
  const
    Unit_ = 1;
    function Sum: Integer;
    procedure Swap;
    property Total: Integer read Sum;
  end;

  TStrHelper = record helper for string
    function Shout: string;
    function Words: Integer;
    procedure Append(const S: string);
  end;

  TIntHelper = record helper for Integer
    function Twice: Integer;
    function ToHex: string;
  end;

function TShape.Area: Double;
begin
  Result := 0;
end;

function TSquare.Area: Double;
begin
  Result := Side * Side;
end;

function TShapeHelper.Describe: string;
begin
  Result := Name + ' ' + FloatToStr(Area) + ' ' + Kind;
end;

class function TShapeHelper.Kind: string;
begin
  Result := 'shape';
end;

function TPointHelper.Sum: Integer;
begin
  Result := X + Y + Unit_;
end;

procedure TPointHelper.Swap;
var
  T: Integer;
begin
  T := X;
  X := Y;
  Y := T;
end;

function TStrHelper.Shout: string;
begin
  Result := UpperCase(Self) + '!';
end;

function TStrHelper.Words: Integer;
var
  I: Integer;
  InWord: Boolean;
begin
  Result := 0;
  InWord := False;
  for I := 1 to Length(Self) do
    if Self[I] = ' ' then
      InWord := False
    else if not InWord then
    begin
      Inc(Result);
      InWord := True;
    end;
end;

procedure TStrHelper.Append(const S: string);
begin
  Self := Self + S;
end;

function TIntHelper.Twice: Integer;
begin
  Result := Self * 2;
end;

function TIntHelper.ToHex: string;
begin
  Result := IntToHex(Self, 4);
end;

var
  Sq: TSquare;
  P: TPoint2;
  S: string;
  N: Integer;
begin
  Sq := TSquare.Create;
  Sq.Name := 'square';
  Sq.Side := 3;
  WriteLn(Sq.Describe);
  WriteLn(TShape(Sq).Describe);
  Sq.Free;
  P.X := 1;
  P.Y := 5;
  P.Swap;
  WriteLn(P.X, ' ', P.Y, ' ', P.Sum, ' ', P.Total);
  S := 'hello helpers';
  WriteLn(S.Shout, ' ', S.Words);
  S.Append(' again');
  WriteLn(S, ' ', S.Words);
  N := 21;
  WriteLn(N.Twice, ' ', N.ToHex, ' ', N.Twice.ToHex);
end.
