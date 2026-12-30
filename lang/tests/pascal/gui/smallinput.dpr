program SmallInput;
{ inject: wait:1500;clickw:91,16;clickw:91,16;clickw:91,28;key:4800;type:7x;clickw:60,50;type:ab;clickw:158,52;key:1C0D;clickw:21,82;clickw:158,82;clickw:80,112;clickw:20,112;key:0F09;key:1C0D;wait:300;tray:left;wait:200;tray:dbl;wait:200;pick:1;tray:right;wait:900;tray:balloon;wait:300;close }
{ The small controls clicked and typed in: a spin edit's arrows and keys, a search box's
  glass and Return, an edit's buttons, a link label's links, a tray icon and its menu }

uses
  SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ExtCtrls, Menus, Spin, WinXCtrls;

type
  TForm1 = class(TForm)
  public
    Menu: TPopupMenu;
    procedure Changed(Sender: TObject);
    procedure Linked(Sender: TObject; const Link: string; LinkType: TSysLinkType);
    procedure Searched(Sender: TObject);
    procedure LeftPressed(Sender: TObject);
    procedure RightPressed(Sender: TObject);
    procedure Left(Sender: TObject);
    procedure TrayClick(Sender: TObject);
    procedure TrayDblClick(Sender: TObject);
    procedure TrayDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure BalloonClick(Sender: TObject);
    procedure Picked(Sender: TObject);
  end;

procedure TForm1.Changed(Sender: TObject);
begin
  WriteLn(TComponent(Sender).Name, ' is "', TEdit(Sender).Text, '"');
end;

procedure TForm1.Left(Sender: TObject);
begin
  WriteLn('left ', TComponent(Sender).Name, ' at ', TSpinEdit(Sender).Value, ' "', TSpinEdit(Sender).Text, '"');
end;

procedure TForm1.Linked(Sender: TObject; const Link: string; LinkType: TSysLinkType);
begin
  WriteLn('link ', Link, ' ', Ord(LinkType));
end;

procedure TForm1.Searched(Sender: TObject);
begin
  WriteLn('search for "', TSearchBox(Sender).Text, '"');
end;

procedure TForm1.LeftPressed(Sender: TObject);
begin
  WriteLn('left button');
end;

procedure TForm1.RightPressed(Sender: TObject);
begin
  WriteLn('right button');
end;

procedure TForm1.TrayClick(Sender: TObject);
begin
  WriteLn('tray clicked');
end;

procedure TForm1.TrayDblClick(Sender: TObject);
begin
  WriteLn('tray clicked twice');
end;

procedure TForm1.TrayDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('tray pressed: ', Ord(Button));
end;

procedure TForm1.BalloonClick(Sender: TObject);
begin
  WriteLn('balloon clicked');
end;

procedure TForm1.Picked(Sender: TObject);
begin
  WriteLn('picked ', TMenuItem(Sender).Caption, ' of ', Menu.PopupComponent.Name);
end;

var
  Form1: TForm1;
  S: TSpinEdit;
  Q: TSearchBox;
  E: TButtonedEdit;
  L: TLinkLabel;
  T: TTrayIcon;
begin
  Application.Initialize;
  Application.CreateForm(TForm1, Form1);
  Form1.Caption := 'Small controls';
  Form1.SetBounds(200, 200, 320, 220);

  S := TSpinEdit.Create(Form1);
  S.Parent := Form1;
  S.Name := 'Spin1';
  S.SetBounds(10, 10, 90, 23);
  S.MaxValue := 50;
  S.Value := 5;
  S.OnChange := Form1.Changed;
  S.OnExit := Form1.Left;

  Q := TSearchBox.Create(Form1);
  Q.Parent := Form1;
  Q.Name := 'Search1';
  Q.SetBounds(10, 40, 160, 23);
  Q.OnInvokeSearch := Form1.Searched;

  E := TButtonedEdit.Create(Form1);
  E.Parent := Form1;
  E.Name := 'Edit1';
  E.SetBounds(10, 70, 160, 23);
  E.LeftButton.Visible := True;
  E.RightButton.Visible := True;
  E.OnLeftButtonClick := Form1.LeftPressed;
  E.OnRightButtonClick := Form1.RightPressed;

  L := TLinkLabel.Create(Form1);
  L.Parent := Form1;
  L.Name := 'Link1';
  L.SetBounds(10, 104, 5, 5);
  L.OnLinkClick := Form1.Linked;
  L.Caption := 'Read <a href="notes.html">the notes</a> or <a id="help">the help</a>.';

  Form1.Menu := TPopupMenu.Create(Form1);
  Form1.Menu.Items.Add(NewItem('Show', 0, False, True, Form1.Picked, 0, 'Show1'));
  Form1.Menu.Items.Add(NewItem('Quit', 0, False, True, Form1.Picked, 0, 'Quit1'));

  T := TTrayIcon.Create(Form1);
  T.Name := 'Tray1';
  T.Hint := 'Small controls';
  T.PopupMenu := Form1.Menu;
  T.OnClick := Form1.TrayClick;
  T.OnDblClick := Form1.TrayDblClick;
  T.OnMouseDown := Form1.TrayDown;
  T.OnBalloonClick := Form1.BalloonClick;
  T.Visible := True;
  Application.Run;
end.
