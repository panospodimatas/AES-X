program regsettings;
{ Registry: a program's settings; Windows's registry there, a file elsewhere. All in one key of its own, which goes at the
  end; it is where gxBasic's settings are, a key that is there already: in a packaged app's own copy of the registry a new
  key in Software takes no others }
uses
  SysUtils, Classes, IniFiles, Registry;

const
  Path = 'Software\VB and VBA Program Settings\gxPascalTest';
  Base = '\' + Path;
  Kinds: array[TRegDataType] of string = ('unknown', 'string', 'expand', 'binary', 'integer', 'multi', 'int64');

procedure Show(const What: string; L: TStrings);
begin
  WriteLn(What, ': ', StringReplace(Trim(L.Text), LineEnding, ', ', [rfReplaceAll]));
end;

var
  R: TRegistry;
  L: TStringList;
  B: array[0..3] of Byte;
  I: TRegIniFile;
  C: TCustomIniFile;
  Info: TRegKeyInfo;
  D: TDateTime;
  V: TRegDataInfo;
begin
  L := TStringList.Create;
  R := TRegistry.Create;
  if R.KeyExists(Base) then
    R.DeleteKey(Base);
  WriteLn(R.OpenKey(Base, False), ' ', R.OpenKey(Base, True), ' ', R.CurrentPath);
  R.WriteString('Name', 'Ünal "Q" \ x');
  R.WriteExpandString('Where', '%HOME%\x');
  R.WriteInteger('Count', -5);
  R.WriteInt64('Big', 5000000000);
  R.WriteBool('On', True);
  R.WriteFloat('Half', 0.5);
  R.WriteCurrency('Price', 12.34);
  D := EncodeDate(2027, 1, 2) + EncodeTime(3, 4, 5, 0);
  R.WriteDateTime('When', D);
  B[0] := 1; B[1] := 2; B[2] := 254; B[3] := 0;
  R.WriteBinaryData('Bytes', B, 4);
  L.Add('one');
  L.Add('two words');
  R.WriteStringList('List', L);
  R.WriteString('', 'the key''s own');
  R.CreateKey('Sub\Deeper');
  R.CreateKey('Another');
  R.CloseKey;
  R.Free;

  R := TRegistry.Create(KEY_READ);
  WriteLn(R.OpenKeyReadOnly(Base), ' ', R.HasSubKeys);
  WriteLn(R.ReadString('name'), ' | ', R.ReadString('Where'), ' | ', R.ReadString(''), ' | [', R.ReadString('None'), ']');
  WriteLn(R.ReadInteger('Count'), ' ', R.ReadInt64('Big'), ' ', R.ReadBool('On'), ' ', R.ReadFloat('Half'):0:2, ' ',
    R.ReadCurrency('Price'):0:2);
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss', R.ReadDateTime('When')), ' ', FormatDateTime('hh:nn', R.ReadTime('When')));
  FillChar(B, 4, 0);
  WriteLn(R.ReadBinaryData('Bytes', B, 4), ' ', B[0], B[1], B[2], B[3]);
  R.ReadStringList('List', L);
  Show('list', L);
  L.Sorted := True;
  R.GetValueNames(L);
  Show('values', L);
  R.GetKeyNames(L);
  Show('keys', L);
  L.Sorted := False;
  WriteLn(Kinds[R.GetDataType('Where')], ' ', Kinds[R.GetDataType('Bytes')], ' ', Kinds[R.GetDataType('List')], ' ',
    Kinds[R.GetDataType('None')], ' ', R.GetDataSize('Bytes'), ' ', R.GetDataSize('None'));
  WriteLn(R.GetDataAsString('Count', True), ' ', R.GetDataAsString('Bytes', True), ' ', R.GetDataAsString('Big'));
  WriteLn(R.GetDataInfo('Count', V), ' ', V.DataSize, ' ', R.GetKeyInfo(Info), ' ', Info.NumSubKeys, ' ', Info.NumValues);
  try
    R.ReadInteger('Name');
  except
    on E: ERegistryException do WriteLn(E.Message);
  end;
  try
    R.ReadInteger('None');
  except
    on E: ERegistryException do WriteLn(E.Message);
  end;
  R.Free;

  R := TRegistry.Create;
  R.OpenKey(Base, False);
  R.RenameValue('Count', 'Number');
  WriteLn(R.ValueExists('Count'), ' ', R.ReadInteger('Number'), ' ', R.DeleteValue('Number'), ' ', R.DeleteValue('Number'));
  R.OpenKey('Sub', False);
  R.WriteString('In', 'moved');
  WriteLn(R.CurrentPath);
  R.MoveKey(Base + '\Sub', Base + '\Moved', True);
  R.CloseKey;
  WriteLn(R.KeyExists(Base + '\Sub'), ' ', R.OpenKey(Base + '\Moved', False), ' ', R.ReadString('In'), ' ', R.KeyExists('Deeper'));
  R.Free;

  I := TRegIniFile.Create(Path + '\Ini');
  I.WriteString('Window', 'Title', 'A title');
  I.WriteInteger('Window', 'Left', 20);
  I.WriteBool('Window', 'Max', True);
  WriteLn(I.ReadString('Window', 'Title', ''), ' ', I.ReadInteger('Window', 'Left', 0), ' ', I.ReadBool('Window', 'Max', False), ' ',
    I.ReadInteger('Window', 'Top', 7), ' ', I.ReadString('None', 'X', 'default'));
  I.DeleteKey('Window', 'Max');
  I.ReadSectionValues('Window', L);
  Show('section', L);
  I.Free;

  C := TRegistryIniFile.Create(Path + '\Ini');
  C.WriteFloat('Numbers', 'Pi', 3.25);
  WriteLn(C.ReadFloat('Numbers', 'Pi', 0):0:2, ' ', C.ValueExists('Window', 'Left'), ' ', C.ValueExists('Window', 'Max'), ' ',
    C.SectionExists('Numbers'));
  C.ReadSections(L);
  L.Sort;
  Show('sections', L);
  C.EraseSection('Window');
  WriteLn(C.SectionExists('Window'));
  C.Free;

  R := TRegistry.Create;
  WriteLn(R.DeleteKey(Base), ' ', R.KeyExists(Base), ' ', R.DeleteKey(Base));
  R.Free;
  L.Free;
end.
