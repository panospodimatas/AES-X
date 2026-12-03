program IniFile;
{ IniFiles: writing, reading back, sections, defaults }
uses
  SysUtils, Classes, IniFiles;

var
  Ini: TIniFile;
  M: TMemIniFile;
  L: TStringList;
begin
  Ini := TIniFile.Create('npt_inifile.ini');
  Ini.WriteString('Main', 'Name', 'gxPascal');
  Ini.WriteInteger('Main', 'Count', 3);
  Ini.WriteBool('Options', 'Fast', True);
  Ini.WriteFloat('Options', 'Ratio', 0.75);
  Ini.WriteString('Main', 'Name', 'gxPascal 1');
  Ini.Free;

  M := TMemIniFile.Create('npt_inifile.ini');
  WriteLn(M.ReadString('Main', 'Name', '?'), ' ', M.ReadInteger('Main', 'Count', 0), ' ', M.ReadBool('Options', 'Fast', False));
  WriteLn(M.ReadFloat('Options', 'Ratio', 0):0:2, ' ', M.ReadString('Main', 'Missing', 'default'), ' ', M.ReadInteger('Nowhere', 'X', -1));
  L := TStringList.Create;
  M.ReadSections(L);
  WriteLn(L.CommaText);
  M.ReadSection('Main', L);
  WriteLn(L.CommaText);
  M.DeleteKey('Main', 'Count');
  M.EraseSection('Options');
  M.GetStrings(L);
  WriteLn(L.CommaText, ' ', M.SectionExists('Options'), ' ', M.ValueExists('Main', 'Name'));
  L.Free;
  M.Free;
  DeleteFile('npt_inifile.ini');
end.
