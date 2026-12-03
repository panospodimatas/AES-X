// error: 8: 'Run' overrides no virtual method of the ancestors
program Override;
type
  TBase = class
    procedure Run;
  end;
  TDerived = class(TBase)
    procedure Run; override;
  end;
procedure TBase.Run; begin end;
procedure TDerived.Run; begin end;
begin
end.
