program RuntimeUser;
{ inject: wait:1200;clickw:60,20;wait:200;clickw:60,20;wait:200;clickw:180,20;wait:300;clickw:20,59;wait:200;clickw:20,59;wait:300;grow:60,40;wait:300;close }
{ A13 V7: the user at controls made while the program runs: a button that makes others, one that frees itself in
  its own click, a check box on a panel, a panel aligned to the window's size }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Forms;

type
  TMain = class(TForm)
    More: TButton;
    Box: TPanel;
    N: Integer;
    procedure MakeOne(Sender: TObject);
    procedure Once(Sender: TObject);
    procedure Checked(Sender: TObject);
    procedure Entered(Sender: TObject);
    procedure Sized(Sender: TObject);
    constructor Create(AOwner: TComponent); override;
  end;

var
  Main: TMain;

constructor TMain.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  Caption := 'Made as it runs';
  ClientWidth := 300;
  ClientHeight := 160;
  More := TButton.Create(Self);
  More.Parent := Self;
  More.Caption := 'More';
  More.SetBounds(10, 8, 100, 25);
  More.OnClick := MakeOne;
  More.OnEnter := Entered;
  Box := TPanel.Create(Self);
  Box.Parent := Self;
  Box.Height := 40;
  Box.Align := alBottom;
  Box.OnResize := Sized;
end;

procedure TMain.MakeOne(Sender: TObject);
var
  C: TCheckBox;
  B: TButton;
begin
  Inc(N);
  WriteLn('made ', N);
  if N = 1 then
  begin
    B := TButton.Create(Self);
    B.Parent := Self;
    B.Caption := 'Once';
    B.SetBounds(130, 8, 100, 25);
    B.OnClick := Once;
    B.OnEnter := Entered;
    B.OnExit := Entered;
  end
  else
  begin
    C := TCheckBox.Create(Self);
    C.Parent := Self;
    C.Caption := 'Checked';
    C.SetBounds(10, 48, 120, 22);
    C.Font.Style := [fsBold];
    C.OnClick := Checked;
  end;
end;

procedure TMain.Once(Sender: TObject);
begin
  WriteLn('once, focused ', (Sender as TButton).Focused);
  Sender.Free;
  WriteLn(ControlCount, ' controls');
end;

procedure TMain.Checked(Sender: TObject);
begin
  WriteLn('checked ', TCheckBox(Sender).Checked);
end;

procedure TMain.Entered(Sender: TObject);
begin
  WriteLn(TButton(Sender).Caption, ' ', TButton(Sender).Focused);
end;

procedure TMain.Sized(Sender: TObject);
begin
  WriteLn('panel ', Box.Top, ' ', Box.Width);
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Application.Run;
end.
