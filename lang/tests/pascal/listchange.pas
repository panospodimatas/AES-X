program listchange;
{ OnChange and OnChanging of a TStringList }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes;
type T = class procedure Ch(Sender: TObject); procedure Chg(Sender: TObject); end;
procedure T.Ch(Sender: TObject); begin WriteLn('ch ', TStrings(Sender).Count, ' [', StringReplace(TStrings(Sender).Text, sLineBreak, '/', [rfReplaceAll]), ']'); end;
procedure T.Chg(Sender: TObject); begin WriteLn('chg ', TStrings(Sender).Count); end;
var L, M: TStringList; S: TStrings; H: T;
begin
  H := T.Create; L := TStringList.Create; L.OnChange := H.Ch; L.OnChanging := H.Chg; S := L;
  WriteLn('text'); S.Text := 'a'; WriteLn('text2'); S.Text := 'b'#10'c'; WriteLn('add'); S.Add('d'); WriteLn('clear'); S.Clear; WriteLn('clear2'); S.Clear;
  WriteLn('assign'); M := TStringList.Create; M.Add('m'); M.Add('n'); S.Assign(M); S.AddStrings(M); M.Free; S.Objects[0] := H; S.Exchange(0, 1); L.Sort; S.Move(0, 1); WriteLn('comma'); S.CommaText := 'x,y'; WriteLn('del'); S.Delete(0); S[0] := 'q'; WriteLn('upd');
  S.BeginUpdate; S.Add('1'); S.Add('2'); S.EndUpdate; WriteLn('empty'); S.Text := ''; WriteLn('empty2'); S.Text := '';
  L.Free; H.Free;
end.
