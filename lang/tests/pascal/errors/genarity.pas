// error: 10: no generic type 'TBox' of 2 parameters
program GenArity;

type
  TBox<T> = class
    Value: T;
  end;

var
  B: TBox<Integer, string>;
begin
end.
