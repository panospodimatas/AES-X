// error: 7: the class 'TThing' does not have IShow's method 'Show'
program NoImpl;
type
  IShow = interface
    procedure Show;
  end;
  TThing = class(TInterfacedObject, IShow)
    procedure Hide;
  end;
procedure TThing.Hide; begin end;
begin
end.
