unit LangForm;
{ A6d: a form whose .xfm words are translated as it loads and when the language changes, and
  a label OnLanguageChange sets (what the program made in code) }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms, LangPacks;

type
  TLangs = class(TForm)
    FileButton: TButton;
    EditLabel: TLabel;
    CodeLabel: TLabel;
    procedure FormLanguageChange(Sender: TObject);
  end;

var
  Langs: TLangs;

implementation

{$R *.xfm}

procedure TLangs.FormLanguageChange(Sender: TObject);
begin
  CodeLabel.Caption := Format(Tr('TXT_LINES'), [3, 12]);
  WriteLn('language changed: ', GetLanguage);
end;

end.
