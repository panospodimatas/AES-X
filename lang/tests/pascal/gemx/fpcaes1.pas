program Gem1;
{ Free Pascal's aes and vdi units on GemX: a window, the VDI drawing in it, an alert }
{$MODE FPC}
uses aes, vdi;
var
  ap, gh, vh, cw, ch, bw, bh, win, x, y, w, h, i: smallint;
  wi: array[0..10] of smallint;
  wo: array[0..56] of smallint;
  box: ARRAY_4;
  title: array[0..31] of AnsiChar;
begin
  ap := appl_init;
  gh := graf_handle(cw, ch, bw, bh);
  for i := 0 to 9 do
    wi[i] := 1;
  wi[10] := 2;
  vh := gh;
  v_opnvwk(@wi[0], @vh, @wo[0]);
  win := wind_create(NAME or MOVER or CLOSER, 0, 0, 400, 240);
  title := ' gxPascal GEM ';
  wind_set(win, WF_NAME, @title[0]);
  wind_open(win, 60, 80, 400, 240);
  wind_get(win, WF_WORKXYWH, x, y, w, h);
  wind_update(1);
  vsf_interior(vh, 1);
  vsf_color(vh, 0);
  box[0] := x; box[1] := y; box[2] := x + w - 1; box[3] := y + h - 1;
  v_bar(vh, box);
  vsf_color(vh, 3);
  box[0] := x + 20; box[1] := y + 40; box[2] := x + 180; box[3] := y + 120;
  v_bar(vh, box);
  vst_color(vh, 2);
  v_gtext(vh, x + 20, y + 24, 'Hello from Free Pascal''s aes and vdi units');
  wind_update(0);
  WriteLn('ap ', ap > 0, ' window ', win, ' work ', w, ' x ', h, ' VDI handle ', vh <> 0);
  i := form_alert(1, '[1][gxPascal on GemX|an alert from the aes unit][ OK |Cancel]');
  WriteLn('alert button ', i);
  wind_close(win);
  wind_delete(win);
  v_clsvwk(vh);
  appl_exit;
end.
