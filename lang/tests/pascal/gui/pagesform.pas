unit PagesForm;
{ A13 V7: what an .xfm has, seen as controls: Parent, Controls, a page control's pages; and one more made on a page }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, ComCtrls, Forms;

type
  TPaged = class(TForm)
    tabs: TPageControl;
    first: TButton;
    second: TEdit;
    side: TPanel;
    inside: TLabel;
    procedure FormCreate(Sender: TObject);
    procedure Pressed(Sender: TObject);
  end;

var
  Paged: TPaged;

implementation

{$R *.xfm}

procedure TPaged.Pressed(Sender: TObject);
begin
  WriteLn(TButton(Sender).Caption, ' on ', (TButton(Sender).Parent as TTabSheet).Caption);
end;

procedure TPaged.FormCreate(Sender: TObject);
var
  I: Integer;
  B: TButton;
begin
  WriteLn(ControlCount, ' controls, ', ComponentCount, ' components');
  for I := 0 to ControlCount - 1 do
    WriteLn(Controls[I].Name, ' ', Controls[I].Left, ' ', Controls[I].Top, ' ', Controls[I].Parent = Self);
  { (its page is no object yet: the page control holds it) }
  WriteLn(inside.Parent.Name, ' ', first.Parent.Name, ' ', side.ControlCount);
  for I := 0 to tabs.PageCount - 1 do
    WriteLn(tabs.Pages[I].Caption, ' ', tabs.Pages[I].ControlCount);
  WriteLn(first.Parent = tabs.Pages[0], ' ', second.Parent.ClassName, ' ', tabs.ControlCount);
  B := TButton.Create(Self);
  B.Parent := tabs.Pages[1];
  B.Caption := 'New';
  B.OnClick := first.OnClick;
  B.Click;
  B.Parent := tabs.Pages[0];
  first.Click;
  B.Click;
  first.Free;
  WriteLn(tabs.Pages[0].ControlCount, ' ', ComponentCount);
end;

end.
