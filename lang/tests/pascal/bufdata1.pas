program bufdata1;
{ TBufDataset: records, edits, filters, indexes, bookmarks, changes undone and applied }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, Variants, DB, BufDataset, FmtBCD;
type
  TEv = class
    procedure Calc(DataSet: TDataSet);
    procedure Flt(DataSet: TDataSet; var Accept: Boolean);
    procedure Scroll(DataSet: TDataSet);
    procedure NewRec(DataSet: TDataSet);
  end;
  TBuf = class(TBufDataset)
  protected
    procedure ApplyRecUpdate(K: TUpdateKind); override;
  end;
var
  D: TBuf; Ev: TEv; Scrolls: Integer; FailOn: Integer = -1;
procedure TEv.Calc(DataSet: TDataSet);
begin
  DataSet.FieldByName('Twice').AsFloat := DataSet.FieldByName('Price').AsFloat * 2;
end;
procedure TEv.Flt(DataSet: TDataSet; var Accept: Boolean);
begin
  Accept := DataSet.FieldByName('Id').AsInteger mod 2 = 1;
end;
procedure TEv.Scroll(DataSet: TDataSet); begin Inc(Scrolls); end;
procedure TEv.NewRec(DataSet: TDataSet); begin DataSet.FieldByName('Flag').AsBoolean := True; end;
procedure TBuf.ApplyRecUpdate(K: TUpdateKind);
var S: string;
begin
  S := '  apply ' + IntToStr(Ord(K)) + ' id ' + VarToStr(FieldByName('Id').OldValue) + '->' + FieldByName('Id').AsString +
    ' ' + VarToStr(FieldByName('Name').OldValue) + '->' + FieldByName('Name').AsString;
  WriteLn(S);
  if FieldByName('Id').AsInteger = FailOn then DatabaseError('no way');
end;
procedure Dump(const T: string);
var S: string; B: TBookmark; I: Integer;
begin
  Write(T, ' [', D.RecordCount, ' ', D.RecNo, '/', D.FieldByName('Id').AsString, ' ', D.ChangeCount, ' ', D.IndexName, ' ', D.IndexFieldNames, ']: ');
  B := D.GetBookmark; D.DisableControls;
  S := ''; I := 0;
  D.First;
  while not D.EOF do
  begin
    S := S + D.FieldByName('Id').AsString + ':' + D.FieldByName('Name').AsString + '(' + IntToStr(Ord(D.UpdateStatus)) + ') ';
    Inc(I); if I > 30 then Break;
    D.Next;
  end;
  if D.BookmarkValid(B) then D.GotoBookmark(B); D.EnableControls;
  WriteLn(S);
end;
procedure Try_(const T: string; N: Integer);
begin
  Write(T, ': ');
  try
    case N of
      1: D.IndexName := 'nope';
      2: D.PacketRecords := 0;
      3: D.PacketRecords := 5;
      4: D.MaxIndexesCount := 9;
      5: D.RecNo := 99;
      6: D.FieldByName('Name').AsString := 'x';
      7: D.AddIndex('e', '', []);
      8: D.AddIndex('memo', 'Notes', []);
      9: D.Filter := 'Nope = 1';
      10: D.Locate('Notes', 'x', []);
      11: D.CreateDataset;
      12: D.ApplyUpdates;
    end;
    WriteLn('fine');
  except on E: Exception do WriteLn(E.ClassName, ' ', E.Message); end;
end;
procedure Fill;
const Names: array[1..7] of string = ('delta', 'alpha', 'charlie', 'bravo', 'echo', 'alpha', 'golf');
var I: Integer;
begin
  for I := 1 to 7 do
  begin
    D.Append;
    D.FieldByName('Id').AsInteger := I;
    D.FieldByName('Name').AsString := Names[I];
    D.FieldByName('Price').AsFloat := I * 1.5;
    if I <> 4 then D.FieldByName('Day').AsDateTime := EncodeDate(2026, I, 10) + 0.25;
    D.FieldByName('Big').AsLargeInt := Int64(I) * 10000000000;
    D.FieldByName('Money').AsCurrency := I + 0.1234;
    D.FieldByName('Bcd').AsBCD := StrToBCD('1234567.8901' + IntToStr(I));
    if Odd(I) then D.FieldByName('Notes').AsString := 'note ' + IntToStr(I);
    D.FieldByName('Wide').AsWideString := 'w' + IntToStr(8 - I);
    D.Post;
  end;
end;
procedure Defs;
var F: TField;
begin
  D.FieldDefs.Add('Id', ftInteger); D.FieldDefs.Add('Name', ftString, 12); D.FieldDefs.Add('Price', ftFloat);
  D.FieldDefs.Add('Day', ftDateTime); D.FieldDefs.Add('Flag', ftBoolean); D.FieldDefs.Add('Big', ftLargeint);
  D.FieldDefs.Add('Money', ftBCD, 4); D.FieldDefs.Add('Bcd', ftFMTBcd, 6); D.FieldDefs.Add('Notes', ftMemo);
  D.FieldDefs.Add('Wide', ftWideString, 6); D.FieldDefs.Add('Small', ftSmallint);

  D.FieldDefs[0].CreateField(D);
  D.FieldDefs[1].CreateField(D); D.FieldDefs[2].CreateField(D); D.FieldDefs[3].CreateField(D); D.FieldDefs[4].CreateField(D);
  D.FieldDefs[5].CreateField(D); D.FieldDefs[6].CreateField(D); D.FieldDefs[7].CreateField(D); D.FieldDefs[8].CreateField(D);
  D.FieldDefs[9].CreateField(D); D.FieldDefs[10].CreateField(D);
  D.FieldDefs.Clear;
  F := TFloatField.Create(D); F.FieldName := 'Twice'; F.FieldKind := fkCalculated; F.DataSet := D;
  D.OnCalcFields := Ev.Calc; D.OnNewRecord := Ev.NewRec; D.AfterScroll := Ev.Scroll;
  D.CreateDataset;
end;
procedure Row;
var I: Integer;
begin
  for I := 0 to D.FieldCount - 1 do Write(D.Fields[I].AsString, '|');
  WriteLn;
end;
procedure Moves;
var B: TBookmark; I: Integer;
begin
  D.First; Row; D.Last; Row; D.Prior; Write(D.RecNo, ' '); D.MoveBy(-3); WriteLn(D.RecNo, ' ', D.BOF, D.EOF);
  B := D.GetBookmark; D.Last; WriteLn(D.CompareBookmarks(B, D.GetBookmark), D.CompareBookmarks(D.GetBookmark, B), D.CompareBookmarks(B, B));
  D.GotoBookmark(B); WriteLn(D.RecNo); D.RecNo := 6; WriteLn(D.FieldByName('Name').AsString);
  WriteLn(D.Locate('Name', 'ALPHA', [loCaseInsensitive]), D.RecNo, D.Locate('Name', 'br', [loPartialKey]), D.RecNo, D.Locate('Name', 'zz', []), D.RecNo);
  WriteLn(D.Locate('Name;Id', VarArrayOf(['alpha', 6]), []), D.RecNo, D.Locate('Price', 4.5, []), D.RecNo, D.Locate('Big', 50000000000, []), D.RecNo, D.Locate('Wide', 'w3', []), D.RecNo);
  WriteLn(VarToStr(D.Lookup('Id', 3, 'Name')), ' ', VarToStr(D.Lookup('Id', 33, 'Name')), ' ', D.RecNo, ' ', VarToStr(D.Lookup('Name', 'golf', 'Id;Price')[1]));
  I := Scrolls; D.First; D.Next; WriteLn(Scrolls - I);
end;
procedure Indexes;
begin
  D.AddIndex('ByName', 'Name', []); D.IndexName := 'ByName'; Dump('ByName');
  D.IndexFieldNames := 'Name DESC;Id DESC'; D.First; Dump('custom');
  D.IndexFieldNames := 'Day DESC'; D.First; Dump('day');
  D.IndexFieldNames := 'Wide'; D.First; Dump('wide');
  D.IndexFieldNames := 'Bcd DESC'; D.First; Dump('bcd');
  D.Free; D := TBuf.Create(nil); Defs; Fill; D.MergeChangeLog; D.IndexFieldNames := ''; D.AddIndex('By', 'Name', []); D.IndexName := 'By'; D.Locate('Id', 5, []); D.Edit; D.FieldByName('Name').AsString := 'aaa'; D.Post; Dump('edited');
  D.Append; D.FieldByName('Id').AsInteger := 8; D.FieldByName('Name').AsString := 'cc'; D.Post; Dump('added');
  D.Insert; D.FieldByName('Id').AsInteger := 9; D.FieldByName('Name').AsString := 'zz'; D.Post; Dump('inserted');
  D.Locate('Id', 7, []); D.Delete; Dump('deleted');
  D.IndexName := ''; Dump('default');
end;
procedure Filters;
  procedure F(const S: string);
  begin
    Try_('', 0);
    try D.Filter := S; Dump(S); except on E: Exception do WriteLn(S, ' -> ', E.ClassName); end;
  end;
begin
  D.Filtered := True;
  F('Id > 3'); F('Name = ''alpha'''); F('Name = ''*a'''); F('Name = ''*ph*'''); F('Name = ''a*'''); F('(Id=1 or Id=2) and not (Price > 2)');
  F('Price * 2 > 6 + 1'); F('Upper(Name) = ''ALPHA'''); F('SubStr(Name,2,2) = ''lp'''); F('Left(Name, 1) = ''g''');
  F('DTOS(Day) = ''20260310'''); F('Str(Id) = ''3'''); F('Id <> 3 and Id <= 5'); F('Flag'); F('-Id = -4');
  D.FilterOptions := [foCaseInsensitive]; F('Name = "ALPHA"'); D.FilterOptions := [foNoPartialCompare]; F('Name = ''a*''');
  D.FilterOptions := []; D.Filter := ''; D.OnFilterRecord := Ev.Flt; D.First; Dump('odd'); WriteLn(D.Locate('Id', 2, []), D.Locate('Id', 5, []));
  D.Filter := 'Id < 5'; Dump('odd below 5'); D.OnFilterRecord := nil; D.Filtered := False; D.Filter := ''; Dump('all');
end;
procedure Blobs;
var S: TStream; T: string;
begin
  D.First;
  WriteLn(D.FieldByName('Notes').AsString, ' ', D.FieldByName('Notes').IsNull, ' ', TBlobField(D.FieldByName('Notes')).BlobSize);
  D.Edit; D.FieldByName('Notes').AsString := 'changed'; WriteLn(D.FieldByName('Notes').AsString); D.Cancel; WriteLn(D.FieldByName('Notes').AsString);
  D.Edit; S := D.CreateBlobStream(D.FieldByName('Notes'), bmWrite); T := 'one two'; S.Write(T[1], 7); S.Free; D.Post;
  WriteLn(D.FieldByName('Notes').AsString, ' was ', VarToStr(D.FieldByName('Notes').OldValue));
  D.Next; WriteLn(D.FieldByName('Notes').IsNull, D.CreateBlobStream(D.FieldByName('Notes'), bmRead) = nil);
  D.Edit; D.FieldByName('Notes').AsString := 'new'; D.Post; WriteLn(D.FieldByName('Notes').AsString);
  D.Edit; D.FieldByName('Notes').Clear; D.Post; WriteLn(D.FieldByName('Notes').IsNull);
end;
begin
  DefaultFormatSettings.DecimalSeparator := '.'; DefaultFormatSettings.ThousandSeparator := ','; DefaultFormatSettings.DateSeparator := '-';
  DefaultFormatSettings.ShortDateFormat := 'yyyy-mm-dd'; DefaultFormatSettings.LongTimeFormat := 'hh:nn:ss'; DefaultFormatSettings.TimeSeparator := ':';
  Ev := TEv.Create; D := TBuf.Create(nil);
  Try_('no fields', 11);
  Defs; WriteLn(D.IsEmpty, D.BOF, D.EOF, D.RecordCount, D.RecNo); Fill; Dump('filled'); Moves;
  Try_('index', 1); Try_('packets 0', 2); Try_('max', 4); Try_('recno', 5); Try_('not editing', 6); Try_('no name', 7); Try_('memo index', 8); Try_('filter', 9); Try_('memo key', 10);
  Filters;
  D.MergeChangeLog; Dump('merged'); Blobs; Indexes;
  D.CancelUpdates; Dump('cancelled');
  D.Locate('Id', 3, []); D.Delete; D.Locate('Id', 6, []); D.Edit; D.FieldByName('Name').AsString := 'six'; D.Post; D.Append; D.FieldByName('Id').AsInteger := 10; D.FieldByName('Name').AsString := 'ten'; D.Post;
  D.Append; D.FieldByName('Id').AsInteger := 11; D.Post; D.Delete; Dump('changes');
  FailOn := 6; Try_('apply', 12); Dump('after failure'); WriteLn(D.ChangeCount);
  D.Locate('Id', 6, []); D.RevertRecord; Dump('reverted'); FailOn := -1; Try_('apply', 12); Dump('applied');
  D.Last; D.Delete; Dump('last deleted'); while not D.IsEmpty do D.Delete; WriteLn(D.RecordCount, D.BOF, D.EOF, D.RecNo); D.CancelUpdates; Dump('back');
  D.Free;
end.
