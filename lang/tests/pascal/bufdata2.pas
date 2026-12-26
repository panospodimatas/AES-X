program bufdata2;
{ TBufDataset: streams, blobs of bytes, CopyFromDataset, lookup fields }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, Variants, DB, BufDataset;
var D, E: TBufDataset; I: Integer; M: TMemoryStream; Src: TDataSource; F: TField; B: TBytes;
procedure Show(X: TBufDataset; const T: string);
var J: Integer;
begin
  WriteLn(T, ' ', X.RecordCount, ' ', X.ChangeCount);
  X.First;
  while not X.EOF do
  begin
    Write('  ', Ord(X.UpdateStatus), ' ');
    for J := 0 to X.FieldCount - 1 do if X.Fields[J].IsNull then Write('null|') else Write(X.Fields[J].AsString, '|');
    WriteLn; X.Next;
  end;
end;
begin
  DefaultFormatSettings.DecimalSeparator := '.'; DefaultFormatSettings.DateSeparator := '-'; DefaultFormatSettings.TimeSeparator := ':';
  DefaultFormatSettings.ShortDateFormat := 'yyyy-mm-dd'; DefaultFormatSettings.LongTimeFormat := 'hh:nn:ss';
  D := TBufDataset.Create(nil);
  D.FieldDefs.Add('Id', ftInteger, 0, True); D.FieldDefs.Add('Name', ftString, 10); D.FieldDefs.Add('D', ftDate); D.FieldDefs.Add('T', ftTime);
  D.FieldDefs.Add('W', ftWord); D.FieldDefs.Add('C', ftCurrency); D.FieldDefs.Add('N', ftMemo); D.FieldDefs.Add('B', ftBlob); D.FieldDefs.Add('Wide', ftWideString, 8);
  D.CreateDataset;
  for I := 1 to 5 do
  begin
    D.AppendRecord([I, 'n' + IntToStr(I), EncodeDate(2026, 12, I), EncodeTime(I, 2, 3, 0), I * 10, I * 1.25]);
    D.Edit; if I <> 3 then D.FieldByName('N').AsString := 'memo ' + IntToStr(I);
    SetLength(B, 3); B[0] := I; B[1] := 0; B[2] := 255; D.FieldByName('B').AsBytes := B; D.FieldByName('Wide').AsWideString := 'ab' + IntToStr(I); D.Post;
  end;
  B := D.FieldByName('B').AsBytes; WriteLn(Length(B), ' ', B[0], B[1], B[2]);
  D.FieldByName('Name').Visible := False;
  D.MergeChangeLog; D.RecNo := 2; D.Edit; D.Fields[1].AsString := 'two'; D.Post; D.RecNo := 4; D.Delete;
  M := TMemoryStream.Create; D.SaveToStream(M, dfBinary);
  E := TBufDataset.Create(nil); M.Position := 0; E.LoadFromStream(M);
  WriteLn(E.FieldCount, ' ', E.ChangeCount, ' ', E.Fields[1].ClassName, ' ', E.Fields[1].Size, ' ', E.Fields[0].Required);
  for I := 0 to E.FieldCount - 1 do Write(E.Fields[I].FieldName, ' '); WriteLn;
  E.First; while not E.EOF do begin Write(Ord(E.UpdateStatus), E.Fields[0].AsString, E.Fields[1].AsString, ' ', E.FieldByName('N').AsString, ' ', E.FieldByName('Wide').AsString, ' ', Length(E.FieldByName('B').AsBytes), ' ', E.Fields[2].AsString, ' ', E.Fields[3].AsString, ' ', E.Fields[5].AsFloat:0:2, '; '); E.Next; end; WriteLn;
  E.CancelUpdates; E.First; while not E.EOF do begin Write(E.Fields[0].AsString, E.Fields[1].AsString, ' '); E.Next; end; WriteLn;
  E.Free;
  { a copy }
  E := TBufDataset.Create(nil); E.CopyFromDataset(D); WriteLn(E.RecordCount, ' ', E.FieldCount); E.First; WriteLn(E.Fields[1].AsString, E.FieldByName('N').AsString); E.Free;
  { a lookup field, and a data source }
  E := TBufDataset.Create(nil); E.FieldDefs.Add('Key', ftInteger); E.FieldDefs.Add('Qty', ftInteger);
  E.FieldDefs[0].CreateField(E); E.FieldDefs[1].CreateField(E);
  F := TStringField.Create(E); F.FieldName := 'What'; F.Size := 10; F.FieldKind := fkLookup; F.KeyFields := 'Key'; F.LookupDataSet := D; F.LookupKeyFields := 'Id'; F.LookupResultField := 'Name'; F.DataSet := E;
  E.CreateDataset; E.AppendRecord([2, 7]); E.AppendRecord([5, 8]); E.AppendRecord([9, 9]); Show(E, 'lookup');
  Src := TDataSource.Create(nil); Src.DataSet := E; WriteLn(Src.State = dsBrowse, ' ', Src.DataSet.Active); E.Cancel;
  try E.AppendRecord([1, 'x']); except on X: Exception do WriteLn(X.ClassName, ' ', X.Message); end; E.Cancel;
  try D.Append; D.Fields[1].AsString := 'no id'; D.Post; except on X: Exception do WriteLn(X.ClassName, ' ', X.Message); end; D.Cancel;
  Src.Free; E.Free; M.Free; D.Free;
end.
