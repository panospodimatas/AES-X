program GeomTest;
{ P7: a C library (geom.c) through the unit chimport makes of its header (geom.h) }

uses
  SysUtils, geom;

function Twice(x: Integer): Integer; cdecl;
begin
  Result := x * 2;
end;

function Visit(p: Ppoint_t; user: Pointer): Integer; cdecl;
begin
  PInteger(user)^ := PInteger(user)^ + Round(p^.x);
  Result := 1;
end;

var
  a, b: point_t;
  v: value;
  vals: array[0..3] of Integer;
  ctx: Pgeom_ctx;
  total: Integer;
begin
  WriteLn('version ', GEOM_VERSION, ' magic ', IntToHex(GEOM_MAGIC, 8), ' flags ', GEOM_FLAGS);
  WriteLn('pi ', GEOM_PI:0:5, ' name ', GEOM_NAME);
  WriteLn('kinds ', SHAPE_POINT, ' ', SHAPE_LINE, ' ', SHAPE_POLY, ' colors ', RED, ' ', GREEN, ' ', BLUE);
  WriteLn('add ', geom_add(2, 3));
  a.x := 0;
  a.y := 0;
  b.x := 3;
  b.y := 4;
  WriteLn('dist ', geom_dist(@a, @b):0:1);
  geom_scale(@b, 2);
  WriteLn('scaled ', b.x:0:1, ' ', b.y:0:1);
  WriteLn('name ', string(geom_name_));
  vals[0] := 1;
  vals[1] := 2;
  vals[2] := 3;
  vals[3] := 4;
  WriteLn('sum ', geom_sum(@vals[0], 4));
  WriteLn('apply ', geom_apply(Twice, 5));
  WriteLn('type ', geom_type(7));
  v.i := 42;
  WriteLn('value ', geom_value(v, 1):0:0);
  v.d := 2.5;
  WriteLn('value ', geom_value(v, 0):0:1);
  ctx := geom_open(PAnsiChar('pts'));
  b.x := 10;
  geom_add_point(ctx, b);
  b.x := 20;
  geom_add_point(ctx, b);
  total := 0;
  WriteLn('each ', geom_each(ctx, Visit, @total), ' total ', total);
  geom_close(ctx);
  WriteLn('sizes ', SizeOf(segment) = geom_sizeof(0), ' ', SizeOf(value) = geom_sizeof(1), ' ', SizeOf(flags) = geom_sizeof(2), ' ', SizeOf(shape) = geom_sizeof(3));
end.
