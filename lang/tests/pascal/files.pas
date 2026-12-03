program Files;
type
  TRec = record
    Id: Integer;
    Score: Double;
  end;
var
  T: Text;
  F: file of TRec;
  R: TRec;
  Line: string;
  N, I: Integer;
begin
  Assign(T, 'npt_files.txt');
  Rewrite(T);
  WriteLn(T, 'first line');
  WriteLn(T, 42, ' ', 7);
  Close(T);
  Reset(T);
  ReadLn(T, Line);
  ReadLn(T, N, I);
  Close(T);
  WriteLn(Line, ' / ', N + I);
  Assign(F, 'npt_files.dat');
  Rewrite(F);
  for I := 1 to 3 do
  begin
    R.Id := I;
    R.Score := I * 1.5;
    Write(F, R);
  end;
  Close(F);
  Reset(F);
  WriteLn(FileSize(F));
  Seek(F, 1);
  Read(F, R);
  WriteLn(R.Id, ' ', R.Score:0:1);
  Close(F);
  Erase(F);
  Erase(T);
  {$I-}
  Assign(T, 'npt_no_such_file.txt');
  Reset(T);
  {$I+}
  N := IOResult;
  WriteLn('IOResult ', N, ' ', IOResult);
end.
