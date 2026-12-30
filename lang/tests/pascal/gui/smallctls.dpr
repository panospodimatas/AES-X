{ hidden: 3000 }
program SmallCtls;
{ The small controls: a spin edit, a search box, an edit with buttons, a link label, a
  tray icon and the picture dialogs, made by the program }

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, Menus, Dialogs, Spin, ExtDlgs, WinXCtrls;

type
  TForm1 = class(TForm)
  public
    procedure Changed(Sender: TObject);
    procedure Linked(Sender: TObject; const Link: string; LinkType: TSysLinkType);
    procedure Searched(Sender: TObject);
    procedure Pressed(Sender: TObject);
    procedure TrayClick(Sender: TObject);
  end;

procedure TForm1.Changed(Sender: TObject);
begin
  WriteLn('changed ', TComponent(Sender).Name, ' to ', TSpinEdit(Sender).Text);
end;

procedure TForm1.Linked(Sender: TObject; const Link: string; LinkType: TSysLinkType);
begin
  WriteLn('link ', Link, ' ', Ord(LinkType));
end;

procedure TForm1.Searched(Sender: TObject);
begin
  WriteLn('search for "', TSearchBox(Sender).Text, '"');
end;

procedure TForm1.Pressed(Sender: TObject);
begin
  WriteLn('button of ', TComponent(Sender).Name);
end;

procedure TForm1.TrayClick(Sender: TObject);
begin
  WriteLn('tray');
end;

{ an icon file of one picture, 4 by 2, of 16 colours: red, green, clear, blue; white under them }
function IconFile: TMemoryStream;
const
  Head: array[0..61] of Byte = (0, 0, 1, 0, 1, 0, 4, 2, 0, 0, 1, 0, 4, 0, 120, 0, 0, 0, 22, 0, 0, 0,
    40, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 1, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
  { blue, green, red, 0: bytes, the same on a big-endian machine }
  Colors: array[0..3, 0..3] of Byte = ((0, 0, 255, 0), (0, 255, 0, 0), (255, 0, 0, 0), (255, 255, 255, 0));
var
  I, Z: LongInt;
  B: array[0..3] of Byte;
begin
  Result := TMemoryStream.Create;
  Result.WriteBuffer(Head, SizeOf(Head));
  Z := 0;
  for I := 0 to 15 do
    if I < 4 then
      Result.WriteBuffer(Colors[I], 4)
    else
      Result.WriteBuffer(Z, 4);
  B[0] := $33; B[1] := $33; B[2] := 0; B[3] := 0;       { the lower row: white }
  Result.WriteBuffer(B, 4);
  B[0] := $01; B[1] := $02;                             { the upper one }
  Result.WriteBuffer(B, 4);
  Result.WriteBuffer(Z, 4);
  B[0] := $20; B[1] := 0;                               { its third is clear }
  Result.WriteBuffer(B, 4);
  Result.Position := 0;
end;

var
  Form1: TForm1;
  S: TSpinEdit;
  Q: TSearchBox;
  E: TButtonedEdit;
  L: TLinkLabel;
  T: TTrayIcon;
  Pics: TImageList;
  F: TMemoryStream;
  Icon: TIcon;
  D: TOpenPictureDialog;
  P: TSavePictureDialog;
  N, W: Integer;
  K: Char;
begin
  Application.Initialize;
  Form1 := TForm1.CreateNew(nil);
  Form1.SetBounds(100, 100, 420, 260);

  S := TSpinEdit.Create(Form1);
  S.Parent := Form1;
  S.Name := 'Spin1';
  S.SetBounds(10, 10, 90, 23);
  WriteLn('a new one: ', S.Value, ' "', S.Text, '"');
  S.OnChange := Form1.Changed;
  S.MinValue := -5;
  S.MaxValue := 20;
  S.Increment := 5;
  S.Value := 12;
  S.Value := 12;
  S.Value := 99;
  S.Value := -99;
  S.Text := 'none';
  WriteLn('not a number: ', S.Value);
  S.MinValue := 0;
  S.MaxValue := 0;
  S.Value := 1000000;
  WriteLn('no limits: ', S.Value, ', typing ', S.EditorEnabled, ', step ', S.Increment);
  S.EditorEnabled := False;
  WriteLn('arrows alone: read only ', S.ReadOnly);
  WriteLn('the form has ', Form1.ControlCount, ' control');

  Q := TSearchBox.Create(Form1);
  Q.Parent := Form1;
  Q.Name := 'Search1';
  Q.SetBounds(10, 40, 160, 23);
  Q.TextHint := 'Find a name';
  WriteLn('hint: ', Q.TextHint);
  Q.OnInvokeSearch := Form1.Searched;
  Q.Text := 'Anna';
  K := #13;
  Q.KeyPress(K);
  WriteLn('the key is taken: ', K = #0);

  F := IconFile;
  Icon := TIcon.Create;
  Icon.LoadFromStream(F);
  F.Free;
  WriteLn('icon ', Icon.Width, ' x ', Icon.Height, ': ', IntToHex(Icon.Canvas.Pixels[0, 0], 6), ' ',
    IntToHex(Icon.Canvas.Pixels[1, 0], 6), ' ', IntToHex(Icon.Canvas.Pixels[3, 0], 6), ' ',
    IntToHex(Icon.Canvas.Pixels[0, 1], 6));

  Pics := TImageList.Create(Form1);
  E := TButtonedEdit.Create(Form1);
  E.Parent := Form1;
  E.Name := 'Edit1';
  E.SetBounds(10, 70, 160, 23);
  E.Images := Pics;
  E.LeftButton.ImageIndex := 0;
  E.LeftButton.Visible := True;
  E.RightButton.Visible := True;
  E.RightButton.Enabled := False;
  E.OnLeftButtonClick := Form1.Pressed;
  E.LeftButtonClick;
  WriteLn('still as wide: ', E.Width, ', and ', Form1.ControlCount, ' controls');

  L := TLinkLabel.Create(Form1);
  L.Parent := Form1;
  L.Name := 'Link1';
  L.SetBounds(10, 100, 5, 5);
  L.OnLinkClick := Form1.Linked;
  L.Caption := 'Read <a href="notes.html">the notes</a> or <a id="help">the help</a>.';
  N := L.Height;
  W := L.Width;
  WriteLn('it takes its size: ', (W > 100) and (N > 8));
  L.Caption := 'One <a href="x">line</a>'#13#10'and another';
  WriteLn('two lines: ', L.Height = 2 * N);
  L.Caption := 'Read <a href="notes.html">the notes</a> or <a id="help">the help</a>.';
  WriteLn(L.Caption);

  T := TTrayIcon.Create(Form1);
  T.Name := 'Tray1';
  T.Hint := 'Small controls';
  T.Icon := Icon;
  T.OnClick := Form1.TrayClick;
  T.Visible := True;
  WriteLn('tray icon: ', T.Visible, ' ', T.Icon.Width, ' ', T.BalloonTimeout, ' ', T.AnimateInterval);
  T.BalloonTitle := 'Hello';
  T.BalloonHint := 'From here';
  T.BalloonFlags := bfInfo;
  T.ShowBalloonHint;
  T.Icon := nil;
  WriteLn('no picture of its own: ', T.Icon.Empty);
  T.Visible := False;
  Icon.Free;

  D := TOpenPictureDialog.Create(Form1);
  WriteLn(Pos('*.png', D.Filter) > 0, ' ', Pos('*.ico', D.Filter) > 0);
  P := TSavePictureDialog.Create(Form1);
  P.Filter := 'Mine|*.png';
  WriteLn(P.Filter);

  E.Free;
  Q.Free;
  WriteLn('left: ', Form1.ControlCount);
  Pics.Free;
  Form1.Free;
end.
