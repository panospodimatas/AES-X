// error: 8: the class 'TThing' has no member 'Colour'
program NoMember;
type
  TThing = class
    Color: Integer;
  end;
var T: TThing;
begin T := TThing.Create; T.Colour := 1;
end.
