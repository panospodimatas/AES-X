unit LangPacks;
{ gxPascal's languages (AES Everywhere A6d): a program's words by id from a pack folder as
  GemX's apps keep theirs -- <Dir>/strings.msg the English ("TXT_OPEN_DOTS  Open..."),
  <Dir>/po/LL.po each language's, msgid the id (gettext's .po). A form's .xfm words are
  translated as it loads (their ids "Form1.Button1.Caption", in the same .po files). The
  language is the system's (LANG; else Windows's) or SetLanguage's, changed while the
  program runs: the forms' .xfm words again, then each form's OnLanguageChange. A word
  may be a Format string: a translation whose conversions differ from its English's is
  not used. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

{ the words of the pack folder Dir; how many (its English's, else its language's), -1 none }
function LoadLanguagePack(const Dir: string): Integer;
{ the word Id in the language, else its English, else Id }
function Tr(const Id: string): string;
{ the language in effect: 'en', 'el', 'pt_BR' }
function GetLanguage: string;
function SystemLanguage: string;
{ '': the system's }
procedure SetLanguage(const Lang: string);
{ an English word of the program's own }
procedure AddWord(const Id, English: string);

implementation

function npl_load(const Dir: string): Integer; external;
function npl_tr(const Id: string): string; external;
function npl_language: string; external;
function npl_system_language: string; external;
procedure npl_set_language(const Lang: string); external;
procedure npl_add(const Id, English: string); external;

function LoadLanguagePack(const Dir: string): Integer;
begin
  Result := npl_load(Dir);
end;

function Tr(const Id: string): string;
begin
  Result := npl_tr(Id);
end;

function GetLanguage: string;
begin
  Result := npl_language;
end;

function SystemLanguage: string;
begin
  Result := npl_system_language;
end;

procedure SetLanguage(const Lang: string);
begin
  npl_set_language(Lang);
end;

procedure AddWord(const Id, English: string);
begin
  npl_add(Id, English);
end;

end.
