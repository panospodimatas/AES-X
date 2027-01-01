program natbtns;
{ inject: wait:1000;wshot:natbtns0.png;clickw:60,28;wait:200;clickw:60,70;wait:200;clickw:60,112;wait:200;clickw:30,162;wait:200;clickw:30,190;wait:100;clickw:30,190;wait:100;clickw:30,190;wait:200;clickw:250,62;wait:200;nkey:28,0,5000;wait:200;clickw:250,136;wait:200;clickw:262,232;wait:200;clickw:400,174;wait:200;key:1C0D;wait:200;clickw:400,205;wait:200;wshot:natbtns.png;close }
{ Windows's own buttons, check boxes, radio buttons, group boxes and link label (elsewhere AESXCL's) }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Buttons, Forms;

type
  TMain = class(TForm)
    procedure Press(Sender: TObject);
    procedure Check(Sender: TObject);
    procedure Radio(Sender: TObject);
    procedure Down(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure Up(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure Link(Sender: TObject; const Link: string; LinkType: TSysLinkType);
  end;

var
  Main: TMain;
  Pictures: TImageList;
  Picture: TBitmap;
  Group, Inner: TGroupBox;
  Coloured: TPanel;
  Third: TCheckBox;
  R: TRadioButton;
  L: TLinkLabel;

procedure TMain.Press(Sender: TObject);
begin
  WriteLn('button ', TButton(Sender).Caption);
end;

procedure TMain.Check(Sender: TObject);
begin
  WriteLn('check ', TCheckBox(Sender).Caption, ' ', Ord(TCheckBox(Sender).State));
end;

procedure TMain.Radio(Sender: TObject);
begin
  WriteLn('radio ', TRadioButton(Sender).Caption, ' ', TRadioButton(Sender).Checked);
end;

procedure TMain.Down(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('down');
end;

procedure TMain.Up(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('up');
end;

procedure TMain.Link(Sender: TObject; const Link: string; LinkType: TSysLinkType);
begin
  WriteLn('link ', Link, ' ', Ord(LinkType));
end;

function NewButton(const ACaption: string; X, Y, W, H: Integer): TButton;
begin
  Result := TButton.Create(Main);
  Result.Parent := Main;
  Result.SetBounds(X, Y, W, H);
  Result.Caption := ACaption;
  Result.OnClick := Main.Press;
end;

function NewCheck(AParent: TWinControl; const ACaption: string; X, Y, W: Integer): TCheckBox;
begin
  Result := TCheckBox.Create(Main);
  Result.Parent := AParent;
  Result.SetBounds(X, Y, W, 20);
  Result.Caption := ACaption;
  Result.OnClick := Main.Check;
end;

function NewRadio(AParent: TWinControl; const ACaption: string; X, Y: Integer): TRadioButton;
begin
  Result := TRadioButton.Create(Main);
  Result.Parent := AParent;
  Result.SetBounds(X, Y, 100, 20);
  Result.Caption := ACaption;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Buttons';
  Main.ClientWidth := 560;
  Main.ClientHeight := 330;
  Pictures := TImageList.Create(Main);
  Picture := TBitmap.Create;
  Picture.SetSize(16, 16);
  Picture.Canvas.Brush.Color := clRed;
  Picture.Canvas.FillRect(Rect(0, 0, 16, 16));
  Pictures.Add(Picture, nil);
  Picture.Free;

  with NewButton('&First', 10, 12, 110, 30) do
  begin
    Default := True;
    OnMouseDown := Main.Down;
    OnMouseUp := Main.Up;
  end;
  with NewButton('With picture', 10, 54, 110, 30) do
  begin
    Images := Pictures;
    ImageIndex := 0;
  end;
  with NewButton('A caption of two lines', 10, 92, 110, 40) do
    WordWrap := True;
  NewButton('Off', 10, 290, 110, 30).Enabled := False;

  NewCheck(Main, '&Plain', 10, 152, 120);
  Third := NewCheck(Main, 'Three states', 10, 180, 120);
  Third.AllowGrayed := True;
  NewCheck(Main, 'On the left', 10, 208, 120).Alignment := taLeftJustify;
  with NewCheck(Main, 'Off', 10, 236, 120) do
  begin
    State := cbGrayed;
    Enabled := False;
  end;
  with NewCheck(Main, 'Blue words', 10, 264, 120) do
    Font.Color := clBlue;

  Group := TGroupBox.Create(Main);
  Group.Parent := Main;
  Group.SetBounds(150, 12, 190, 150);
  Group.Caption := 'A group';
  R := NewRadio(Group, 'One', 12, 24);
  R.Checked := True;
  R := NewRadio(Group, 'Two', 12, 48);
  R.OnClick := Main.Radio;
  R := NewRadio(Group, 'Three', 12, 72);
  R.OnClick := Main.Radio;
  Inner := TGroupBox.Create(Main);
  Inner.Parent := Group;
  Inner.SetBounds(8, 96, 174, 46);
  Inner.Caption := 'Inside it';
  NewCheck(Inner, 'Inner', 12, 18, 100);

  Coloured := TPanel.Create(Main);
  Coloured.Parent := Main;
  Coloured.SetBounds(360, 12, 180, 150);
  Coloured.Color := clYellow;
  NewCheck(Coloured, 'On yellow', 10, 10, 120);
  NewRadio(Coloured, 'This too', 10, 36);
  with TGroupBox.Create(Main) do
  begin
    Parent := Coloured;
    SetBounds(10, 62, 160, 40);
    Caption := 'And this';
  end;
  with NewButton('On it', 10, 110, 80, 28) do
    Parent := Coloured;

  L := TLinkLabel.Create(Main);
  L.Parent := Main;
  L.SetBounds(150, 224, 300, 20);
  L.Caption := 'Read <a href="notes.html">the notes</a> or <a id="7">call us</a>.';
  L.OnLinkClick := Main.Link;
  L := TLinkLabel.Create(Main);
  L.Parent := Main;
  L.AutoSize := False;
  L.SetBounds(150, 250, 150, 50);
  L.Caption := 'A longer text with <a href="x">one link</a> that ends at its width.';
  with TBitBtn.Create(Main) do
  begin
    Parent := Main;
    SetBounds(360, 190, 90, 30);
    Caption := 'Bit';
    OnClick := Main.Press;
  end;
  Application.Run;
  WriteLn(Ord(Third.State), ' ', R.Checked);
end.
