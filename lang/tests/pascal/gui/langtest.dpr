{ hidden: 100 }
program LangTest;
{ A6d: LangPacks -- a pack folder as GemX's apps keep theirs (strings.msg, po/de.po; the program
  writes it), words by id and as Format strings, a form's .xfm words translated, the language
  changed while it runs (the form's OnLanguageChange sets what it made in code) }

uses
  SysUtils, Forms, LangPacks, LangForm;

procedure Put(const Path, Text: string);
var
  F: TextFile;
begin
  AssignFile(F, Path);
  Rewrite(F);
  Write(F, Text);
  CloseFile(F);
end;

begin
  CreateDir('pack');
  CreateDir('pack/po');
  Put('pack/strings.msg', '/* English */'#10'TXT_FILE    File'#10'TXT_LINES   Line %d of %d'#10);
  { (German from GemX Notepad's pack: GTK 3's translators) }
  Put('pack/po/de.po', 'msgid "TXT_FILE"'#10'msgstr "Datei"'#10#10'msgid "TXT_LINES"'#10'msgstr "%d / %d"'#10#10 +
    'msgid "Langs.FileButton.Caption"'#10'msgstr "Datei"'#10#10'msgid "Langs.EditLabel.Caption"'#10'msgstr "Bearbeiten"'#10);
  SetLanguage('en');
  WriteLn('words read: ', LoadLanguagePack('pack'));
  WriteLn('en: ', Tr('TXT_FILE'), ', ', Format(Tr('TXT_LINES'), [3, 12]), ', ', Tr('TXT_NONE'));
  Application.Initialize;
  Application.CreateForm(TLangs, Langs);
  WriteLn('form: ', Langs.FileButton.Caption, ', ', Langs.EditLabel.Caption);
  SetLanguage('de');
  WriteLn('de: ', GetLanguage, ', ', Tr('TXT_FILE'), ', ', Format(Tr('TXT_LINES'), [3, 12]));
  WriteLn('form: ', Langs.FileButton.Caption, ', ', Langs.EditLabel.Caption, ', ', Langs.CodeLabel.Caption);
  SetLanguage('en');
  WriteLn('form: ', Langs.FileButton.Caption, ', ', Langs.EditLabel.Caption, ', ', Langs.CodeLabel.Caption);
  Application.Run;
end.
