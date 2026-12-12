program Main;

uses Shapes;

var
  Shape: TShape;
  Count: Integer;

begin
  Shape := TShape.Create;
  Count := Twice(3);
  Shape.Grow(2.0, 'test');
  WriteLn(Shape.Area);
end.
