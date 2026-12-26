program msgmethods;

{ message methods: Dispatch, DispatchStr, inherited to the ancestor's one for the same message, the default handlers }

{$mode objfpc}{$H+}
type
  TM = record Msg: LongWord; w: Int64; end;
  TS = record Name: string[20]; n: Integer; end;
  TA = class
    procedure P1(var M: TM); message 1;
    procedure P2(var M: TM); message 2;
    procedure P3(var M: TM); message 3;
    procedure S1(var M: TS); message 'hello';
    procedure DefaultHandler(var M); override;
    procedure DefaultHandlerStr(var M); override;
  end;
  TB = class(TA)
    procedure Q1(var M: TM); message 1;
    procedure P2(var M: TM); message 2;
    procedure P3(var M: TM); message 3;
    procedure P4(var M: TM); message 4;
    procedure S2(var M: TS); message 'World';
  end;
procedure TA.P1(var M: TM); begin WriteLn('A1 ', M.w); inherited; end;
procedure TA.P2(var M: TM); begin WriteLn('A2 ', M.w); end;
procedure TA.P3(var M: TM); begin WriteLn('A3 ', M.w); M.w := M.w * 2; end;
procedure TA.S1(var M: TS); begin WriteLn('S1 ', M.n); end;
procedure TA.DefaultHandler(var M); begin if TM(M).Msg < 100 then WriteLn('def ', TM(M).Msg) else WriteLn('def text'); end;
procedure TA.DefaultHandlerStr(var M); begin WriteLn('defstr ', TS(M).Name); end;
procedure TB.Q1(var M: TM); begin WriteLn('B1 ', M.w); inherited; WriteLn('B1 end'); end;
procedure TB.P2(var M: TM); begin WriteLn('B2 ', M.w); inherited; end;
procedure TB.P3(var M: TM); begin inherited; WriteLn('B3 ', M.w); inherited P3(M); WriteLn(M.w); end;
procedure TB.P4(var M: TM); begin WriteLn('B4'); inherited; end;
procedure TB.S2(var M: TS); begin WriteLn('S2 ', M.n); inherited; end;
var o: TObject; m: TM; s: TS; i: Integer;
begin
  o := TB.Create;
  for i := 1 to 5 do begin m.Msg := i; m.w := i * 10; o.Dispatch(m); end;
  s.n := 9; s.Name := 'hello'; o.DispatchStr(s); s.Name := 'World'; o.DispatchStr(s); s.Name := 'world'; o.DispatchStr(s);
  o.Free;
end.
