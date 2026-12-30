unit framesmain;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Menus, ActnList, Forms, framespart, framesouter;

type
  TMainForm = class(TForm)
    MainMenu1: TMainMenu;
    File1: TMenuItem;
    miSave: TMenuItem;
    N1: TMenuItem;
    miWrap: TMenuItem;
    First: TPart;
    Second: TPart;
    Big: TOuter;
    SaveButton: TButton;
    OwnButton: TButton;
    BoldCheck: TCheckBox;
    procedure SecondButton1Click(Sender: TObject);
    procedure miWrapClick(Sender: TObject);
    procedure FirstResize(Sender: TObject);
  public
    procedure Report;
  end;

var
  MainForm: TMainForm;

implementation

uses framesdata;

{$R *.xfm}

procedure TMainForm.SecondButton1Click(Sender: TObject);
begin
  WriteLn('the form''s: ', Second.Edit1.Text);
  Second.Button1Click(Sender);
end;

procedure TMainForm.miWrapClick(Sender: TObject);
begin
  WriteLn('wrap: ', miWrap.Checked);
end;

procedure TMainForm.FirstResize(Sender: TObject);
begin
  WriteLn('first: ', First.Width);
end;

procedure TMainForm.Report;
var
  P: TPart;
  I: Integer;
begin
  First.Button1.Click;
  Second.Button1.Click;
  Big.Inner.Button1.Click;
  WriteLn(First.Edit1.Width, ' ', Second.Edit1.Width, ' ', Second.Edit1.Left, ' ', Second.Label1.Caption, ' ',
    Big.Check1.Caption, ' ', Big.Check1.Checked, ' ', Big.Inner.Edit1.Text);
  WriteLn(First.Parent = Self, ' ', First.Edit1.Parent = First, ' ', First.Owner.Name, ' ', First.Edit1.Owner = First, ' ',
    First.ComponentCount, ' ', First.FindComponent('Edit1') = First.Edit1, ' ', First.ControlCount);
  P := TPart.Create(Self);
  WriteLn(P.Width, 'x', P.Height);
  P.Name := 'Third';
  P.Parent := Self;
  P.SetBounds(10, 300, 260, 60);
  WriteLn(P.Edit1.Width, ' ', P.Edit1.Text);
  P.Button1.Click;
  P.Free;
  WriteLn(FindComponent('Third') = nil);
  { the data module's actions }
  SaveButton.Click;
  miSave.Click;
  WriteLn(SaveButton.Caption, ' / ', OwnButton.Caption, ' / ', miSave.Caption, ' ', ShortCutToText(miSave.ShortCut));
  Data.actSave.Enabled := False;
  WriteLn(SaveButton.Enabled, ' ', OwnButton.Enabled, ' ', miSave.Enabled);
  Data.actSave.Enabled := True;
  Data.actBold.Execute;
  WriteLn(BoldCheck.Checked);
  WriteLn(SaveButton.PopupMenu = Data.Popup);
  { the menu }
  WriteLn(Menu = MainMenu1, ' ', MainMenu1.Items.Count, ' ', File1.Count, ' ', N1.IsLine, ' ', File1[2] = N1);
  miWrap.Click;
  miWrap.Click;
  for I := 0 to ComponentCount - 1 do
    Write(Components[I].Name, ' ');
  WriteLn;
end;

end.
