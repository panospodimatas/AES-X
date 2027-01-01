program classctor;
{ class constructors and destructors }
uses SysUtils;
type
  TReg = class
  private
    class var FList: string;
    class constructor Create;
    class destructor Destroy;
  public
    X: Integer;
    constructor Create;
    destructor Destroy; override;
    class function Get: string; static;
  end;
  TRec = record
    class var N: Integer;
    class constructor Init;
  end;
  TBox<T> = class
    class var Count: Integer;
    class constructor Create;
    class function C: Integer;
  end;
class constructor TReg.Create; begin FList := 'made ' + IntToStr(6 * 7); WriteLn('class starts'); end;
class destructor TReg.Destroy; begin WriteLn('class ends: ', FList); FList := ''; end;
constructor TReg.Create; begin X := 5; end;
destructor TReg.Destroy; begin WriteLn('one gone'); inherited; end;
class function TReg.Get: string; begin Result := FList; end;
class constructor TRec.Init; begin N := 9; end;
class constructor TBox<T>.Create; begin Count := 100 + SizeOf(T); end;
class function TBox<T>.C: Integer; begin Result := Count; end;
var R: TReg;
begin
  WriteLn('body');
  R := TReg.Create; WriteLn(R.X, ' ', TReg.Get, ' ', TRec.N, ' ', TBox<Byte>.C, ' ', TBox<Int64>.C); R.Free;
end.
