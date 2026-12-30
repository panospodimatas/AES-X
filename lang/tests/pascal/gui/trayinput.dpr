program TrayInput;
{ inject: wait:1200;tray:dbl;wait:500;clickw:60,30;wait:500;tray:left;wait:500;close }
{ A program that begins as an icon in the notification area: with its form hidden it
  goes on, until the form is closed }

uses
  SysUtils, Classes, Controls, Forms, StdCtrls, ExtCtrls;

type
  TForm1 = class(TForm)
  public
    procedure Hides(Sender: TObject);
    procedure Shows(Sender: TObject);
    procedure Clicked(Sender: TObject);
  end;

var
  Form1: TForm1;
  T: TTrayIcon;
  B: TButton;

procedure TForm1.Hides(Sender: TObject);
begin
  Hide;
  WriteLn('hidden: ', not Visible);
end;

procedure TForm1.Shows(Sender: TObject);
begin
  Show;
  WriteLn('shown: ', Visible);
end;

procedure TForm1.Clicked(Sender: TObject);
begin
  WriteLn('clicked while hidden: ', not Visible);
  Show;
end;

begin
  Application.Initialize;
  Application.ShowMainForm := False;
  Application.CreateForm(TForm1, Form1);
  Form1.SetBounds(200, 200, 240, 120);
  B := TButton.Create(Form1);
  B.Parent := Form1;
  B.SetBounds(10, 16, 100, 28);
  B.Caption := 'To the tray';
  B.OnClick := Form1.Hides;
  T := TTrayIcon.Create(Form1);
  T.OnDblClick := Form1.Shows;
  T.OnClick := Form1.Clicked;
  T.Visible := True;
  Application.Run;
end.
