// error: 14: TKennel's T must descend from TAnimal (it is TStringList)
program GenCons;

uses
  Classes;

type
  TAnimal = class
  end;
  TKennel<T: TAnimal> = class
    Pet: T;
  end;
var
  K: TKennel<TStringList>;
begin
end.
