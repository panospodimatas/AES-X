program PP1;
{ Pure Pascal style: uses Gem and Tos only, Pascal strings, var integers }
{$MODE PUREPASCAL}
uses Gem, Tos;
var
  apID, vh, wh, x, y, w, h, b, i: integer;
  workIn: workin_Array;
  workOut: workout_Array;
  title: String;
  r: longint;
  pxy: ARRAY_4;
begin
  apID := appl_init;
  vh := graf_handle(x, y, w, h);
  for i := 0 to 9 do workIn[i] := 1;
  workIn[10] := 2;
  v_opnvwk(workIn, vh, workOut);
  wh := wind_create(NAME or CLOSER or MOVER, 0, 0, 500, 300);
  title := ' Pure Pascal on GemX ';
  WindSetTitle(wh, title, title);
  wind_open(wh, 100, 120, 420, 200);
  wind_get(wh, WF_WORKXYWH, x, y, w, h);
  wind_update(BEG_UPDATE);
  vsf_color(vh, WHITE);
  pxy[0] := x; pxy[1] := y; pxy[2] := x + w - 1; pxy[3] := y + h - 1;
  v_bar(vh, pxy);
  v_gtext(vh, x + 16, y + 30, 'Gem and Tos units, as Pure Pascal had them');
  wind_update(END_UPDATE);
  r := fsfirst('/System/GEM/lib/*', 0);
  WriteLn('ap ', apID > 0, ' window ', wh, ' ', w, 'x', h, ' fsfirst ', r);
  b := form_alert(1, '[2][Pure Pascal''s Gem unit|on GemX][ Yes | No ]');
  WriteLn('button ', b);
  wind_close(wh);
  wind_delete(wh);
  v_clsvwk(vh);
  appl_exit;
end.
