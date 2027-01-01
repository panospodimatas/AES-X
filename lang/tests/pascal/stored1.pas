program stored1;
{$MODE DELPHI}
uses Classes, SysUtils, TypInfo;
type
  TA = class(TPersistent)
  private
    FX, FY, FZ: Integer;
    function Want: Boolean;
  public
    property Z: Integer read FZ write FZ;
  published
    property X: Integer read FX write FX stored Want default 3;
    property Y: Integer read FY write FY stored Want;
  end;
  TB = class(TA)
  published
    property Z stored Want default 4;
    property X stored False;
  end;
function TA.Want: Boolean; begin Result := FY > 0 end;
var B: TB; A: TA; I: Integer;
begin
  A := TA.Create; B := TB.Create;
  for I := 0 to 1 do begin
    A.Y := I; B.Y := I;
    WriteLn(IsStoredProp(A, 'X'), ' ', IsStoredProp(A, 'Y'), ' ', IsStoredProp(B, 'X'), ' ', IsStoredProp(B, 'Y'), ' ', IsStoredProp(B, 'Z')) end;
  A.Free; B.Free;
end.
