program Classes2;
{ the Classes unit: TList, TStringList, streams, TComponent }
uses
  SysUtils, Classes;

type
  TThing = class(TComponent)
  public
    destructor Destroy; override;
  end;

destructor TThing.Destroy;
begin
  WriteLn('freeing ', Name);
  inherited Destroy;
end;

function ByLength(List: TStringList; Index1, Index2: Integer): Integer;
begin
  Result := Length(List[Index1]) - Length(List[Index2]);
end;

var
  L: TList;
  SL, SL2: TStringList;
  I: Integer;
  MS: TMemoryStream;
  FS: TFileStream;
  SS: TStringStream;
  Owner: TComponent;
  T: TThing;
  N: Longint;
  S: string;
begin
  L := TList.Create;
  for I := 1 to 5 do
    L.Add(Pointer(I * 10));
  L.Delete(1);
  L.Insert(0, Pointer(99));
  L.Exchange(0, 1);
  for I := 0 to L.Count - 1 do
    Write(NativeInt(L[I]), ' ');
  WriteLn('| ', L.IndexOf(Pointer(40)), ' ', NativeInt(L.Last));
  L.Free;

  SL := TStringList.Create;
  SL.Add('pear');
  SL.Add('Apple');
  SL.Add('fig');
  SL.Values['colour'] := 'green';
  WriteLn(SL.Count, ' ', SL.IndexOf('APPLE'), ' ', SL.Values['colour'], ' ', SL.Names[3]);
  SL.Sort;
  WriteLn(SL.CommaText);
  SL.CustomSort(ByLength);
  WriteLn(SL[0], ' ', SL[SL.Count - 1]);
  SL.Clear;
  SL.Sorted := True;
  SL.Duplicates := dupIgnore;
  SL.Add('b');
  SL.Add('a');
  SL.Add('b');
  SL.Add('c');
  WriteLn(SL.CommaText, ' ', SL.IndexOf('c'));
  SL2 := TStringList.Create;
  SL2.CommaText := 'one,"two words",three';
  WriteLn(SL2.Count, ' [', SL2[1], ']');
  SL2.Delimiter := ';';
  SL2.DelimitedText := 'x;y;z';
  WriteLn(SL2.Count, ' ', SL2.Text = 'x' + sLineBreak + 'y' + sLineBreak + 'z' + sLineBreak);
  SL2.SaveToFile('npt_classes2.txt');
  SL.LoadFromFile('npt_classes2.txt');
  WriteLn(SL.CommaText);
  DeleteFile('npt_classes2.txt');
  try
    WriteLn(SL[10]);
  except
    on E: EStringListError do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
  SL.Free;
  SL2.Free;

  MS := TMemoryStream.Create;
  N := 12345;
  MS.WriteBuffer(N, SizeOf(N));
  MS.WriteAnsiString('hello stream');
  MS.Position := 0;
  N := 0;
  MS.ReadBuffer(N, SizeOf(N));
  WriteLn(N, ' ', MS.ReadAnsiString, ' ', MS.Size);
  MS.SaveToFile('npt_classes2.bin');
  MS.Free;
  FS := TFileStream.Create('npt_classes2.bin', fmOpenRead);
  WriteLn('file size ', FS.Size);
  FS.Position := SizeOf(N);
  WriteLn(FS.ReadAnsiString);
  FS.Free;
  DeleteFile('npt_classes2.bin');
  try
    FS := TFileStream.Create('npt_no_such_file.bin', fmOpenRead);
  except
    on E: EFOpenError do
      WriteLn(E.ClassName);
  end;
  SS := TStringStream.Create('abcdef');
  WriteLn(SS.ReadString(3), ' ', SS.DataString);
  SS.Free;

  Owner := TComponent.Create(nil);
  T := TThing.Create(Owner);
  T.Name := 'first';
  T := TThing.Create(Owner);
  T.Name := 'second';
  WriteLn(Owner.ComponentCount, ' ', Owner.FindComponent('SECOND') = T, ' ', T.ComponentIndex);
  Owner.Free;
  S := 'done';
  WriteLn(S);
end.
