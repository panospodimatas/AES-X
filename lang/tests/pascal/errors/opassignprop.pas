// error: 15: '*=' cannot change the property 'Count'; write P := P * y
program OpAssignProp;
type
  TCounter = class
  private
    FCount: Integer;
  public
    property Count: Integer read FCount write FCount;
  end;

var
  C: TCounter;
begin
  C := TCounter.Create;
  C.Count *= 2;
  C.Free;
end.
