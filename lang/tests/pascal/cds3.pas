program cds3;
{ Delphi's XML data packets, and what a filter can say }
uses SysUtils, Classes, DB, BufDataset, XMLDatapacketReader;
var A, B: TBufDataset; S: TStringStream; I: Integer;
procedure Show(D: TBufDataset);
var I: Integer; L: string;
begin
  D.First;
  while not D.EOF do begin
    L := '';
    for I := 0 to D.FieldCount - 1 do L := L + D.Fields[I].AsString + '|';
    WriteLn(L, Ord(D.UpdateStatus)); D.Next;
  end;
end;
procedure Filt(const F: string);
begin
  try
    A.Filter := F; A.Filtered := True; Write(F, ': '); A.First;
    while not A.EOF do begin Write(A.Fields[0].AsString, ' '); A.Next end; WriteLn;
  except on E: Exception do WriteLn(F, ' ! ', E.Message) end;
  A.Filtered := False;
end;
begin
  A := TBufDataset.Create(nil); B := TBufDataset.Create(nil); S := TStringStream.Create('');
  A.FieldDefs.Add('Id', ftInteger); A.FieldDefs.Add('Name', ftString, 20); A.FieldDefs.Add('a price', ftFloat);
  A.FieldDefs.Add('D', ftDateTime); A.FieldDefs.Add('M', ftMemo); A.FieldDefs.Add('B', ftBlob); A.FieldDefs.Add('C', ftCurrency); A.FieldDefs.Add('T', ftBoolean);
  A.CreateDataset;
  for I := 1 to 4 do begin
    A.AppendRecord([I, 'n<' + IntToStr(I) + '>"&é', I * 1.5, EncodeDate(2027, I, 1) + 0.5, 'memo'#13#10 + IntToStr(I), 'bin' + IntToStr(I), I * 2.25, Odd(I)]);
  end;
  A.AppendRecord([5]);
  A.MergeChangeLog;
  A.First; A.Edit; A.FieldByName('Name').AsString := 'changed'; A.Post;
  A.Next; A.Delete; A.AppendRecord([9, 'new']);
  A.SaveToStream(S, dfXML); WriteLn(S.DataString);
  S.Position := 0; B.LoadFromStream(S); Show(B); WriteLn(B.ChangeCount);
  S.Size := 0; B.SaveToStream(S, dfXMLUTF8); WriteLn(Copy(S.DataString, 1, 60), Pos('é', S.DataString) > 0);
  B.CancelUpdates; Show(B);
  Filt('Name LIKE ''n<%'''); Filt('Name not like ''n_3%'''); Filt('Id in (1, 3, 9)'); Filt('not (Id in (1, 3))'); Filt('Name is null'); Filt('Name is not null and Id > 3');
  Filt('Name = NULL'); Filt('Name <> blank'); Filt('Month(D) = 3'); Filt('Year(D) = 2027 and Day(D) = 1'); Filt('Substring(Name, 1, 2) = ''ch'''); Filt('Trim(Name) = ''new''');
  Filt('D < GetDate()'); Filt('Name like 5'); Filt('Id in 3'); Filt('5 is null'); Filt('Id is 5'); Filt('Id in (1, ''x'')');
  A.Free; B.Free; S.Free;
end.
