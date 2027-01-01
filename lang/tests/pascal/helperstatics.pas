program helperstatics;
{ a class helper's class methods by the class's name }
type
  TA = class
    procedure M; virtual;
  end;
  TH = class helper for TA
    class function Make: TA; static;
    class function Nam: string;
    class property One: TA read Make;
    const K = 5;
  end;
procedure TA.M; begin end;
class function TH.Make: TA; begin Result := TA.Create; end;
class function TH.Nam: string; begin Result := ClassName; end;
var X: TA;
begin
  WriteLn(TA.Nam, ' ', TA.K);
  X := TA.One; X.M; X.Free;
  X := TA.Make; WriteLn(X.Nam, X.K); X.Free;
end.
