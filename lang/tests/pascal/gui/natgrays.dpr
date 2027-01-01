program natgrays;
{ inject: wait:1500;wshot:natgrays.png;wait:3000;close }
{ a tool bar's disabled button looks disabled: its picture gray and half there.  Looked at in the window's picture }

uses
  SysUtils, Classes, Graphics, Controls, ExtCtrls, ComCtrls, Forms;

type
  TMain = class(TForm)
    procedure Tick(Sender: TObject);
  end;

var
  Main: TMain;
  Timer: TTimer;
  Bar: TToolBar;
  Images: TImageList;

procedure TMain.Tick(Sender: TObject);
var
  P: TPicture;
  B: TBitmap;
  I, Left, Top: Integer;
  C: TColor;
begin
  if not FileExists('natgrays.png') then
    Exit;
  Timer.Enabled := False;
  P := TPicture.Create;
  P.LoadFromFile('natgrays.png');
  B := TBitmap.Create;
  B.SetSize(P.Width, P.Height);
  B.Canvas.Draw(0, 0, P.Graphic);
  Left := (B.Width - Main.ClientWidth) div 2;
  Top := B.Height - Left - Main.ClientHeight;
  for I := 0 to 3 do
  begin
    C := B.Canvas.Pixels[Left + Bar.Left + Bar.Buttons[I].Left + Bar.Buttons[I].Width div 2,
      Top + Bar.Top + Bar.Buttons[I].Top + Bar.Buttons[I].Height div 2];
    WriteLn(I, ' enabled ', Bar.Buttons[I].Enabled, ': gray ', (C and $FF = C shr 8 and $FF) and (C and $FF = C shr 16 and $FF),
      ', dark ', C and $FF + C shr 8 and $FF + C shr 16 and $FF < 300);
  end;
  B.Free;
  P.Free;
  DeleteFile('natgrays.png');
  Main.Close;
end;

var
  B: TBitmap;
  T: TToolButton;
  I: Integer;
begin
  DeleteFile('natgrays.png');
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.ClientWidth := 300;
  Main.ClientHeight := 120;
  Images := TImageList.Create(Main);
  B := TBitmap.Create;
  B.SetSize(16, 16);
  B.Canvas.Brush.Color := $303030;
  B.Canvas.FillRect(Rect(0, 0, 16, 16));
  Images.Add(B, nil);
  B.Canvas.Brush.Color := clNavy;
  B.Canvas.FillRect(Rect(0, 0, 16, 16));
  Images.Add(B, nil);
  B.Free;
  Bar := TToolBar.Create(Main);
  Bar.Parent := Main;
  Bar.Images := Images;
  for I := 3 downto 0 do
  begin
    T := TToolButton.Create(Main);
    T.ImageIndex := I div 2;
    T.Enabled := not Odd(I);
    T.Parent := Bar;
  end;
  Timer := TTimer.Create(Main);
  Timer.Interval := 200;
  Timer.OnTimer := Main.Tick;
  Application.Run;
end.
