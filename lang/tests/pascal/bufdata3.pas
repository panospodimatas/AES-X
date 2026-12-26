program bufdata3;
{ TBufDataset's order by a wide text }
{$MODE DELPHI}{$H+}
uses SysUtils, DB, BufDataset;
var D: TBufDataset; I: Integer;
procedure Show(const T: string);
begin
  Write(T, ': '); D.First; while not D.EOF do begin Write(D.Fields[0].AsString, D.Fields[1].AsString, ' '); D.Next; end; WriteLn;
end;
function Cmp(P, Q: PByte): Integer; begin Result := AnsiCompareStr(string(PWideChar(P)), string(PWideChar(Q))); end;
var X, Y: array[0..5] of WideChar;
begin
  X := 'w7'; Y := 'w1'; WriteLn(Cmp(@X, @Y) > 0, Cmp(@Y, @X) < 0, Cmp(@X, @X) = 0);
  D := TBufDataset.Create(nil); D.FieldDefs.Add('Id', ftInteger); D.FieldDefs.Add('Wide', ftWideString, 6); D.CreateDataset;
  for I := 1 to 4 do begin D.Append; D.Fields[0].AsInteger := I; D.Fields[1].AsWideString := 'w' + IntToStr((I * 3) mod 5); D.Post; end;
  Show('plain'); D.IndexFieldNames := 'Wide'; Show('up'); D.IndexFieldNames := 'Wide DESC'; Show('down'); D.IndexFieldNames := 'Wide'; Show('up');
  D.Free;
end.
