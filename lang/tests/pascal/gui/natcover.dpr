program natcover;
{ inject: wait:1500;wshot:natcover1.png;wait:3000;wshot:natcover2.png;wait:3000;wshot:natcover3.png;wait:2000;close }
{ controls under another component (a label with nothing in it): Windows's own are cut away there, so AESXCL draws them;
  Windows's again without it.  Looked at in the window's picture }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Buttons, ComCtrls, Forms;

type
  TMain = class(TForm)
    procedure Tick(Sender: TObject);
  end;

var
  Main: TMain;
  Cover: TLabel;
  Timer: TTimer;
  C: array[0..8] of TControl;
  Shot: Integer;

{ a picture of the window: in each control's place more than one colour }
procedure Look(const Name, What: string);
var
  P: TPicture;
  B: TBitmap;
  I, X, Y, Left, Top: Integer;
  First: TColor;
  Seen: Boolean;
begin
  P := TPicture.Create;
  P.LoadFromFile(Name);
  B := TBitmap.Create;
  B.SetSize(P.Width, P.Height);
  B.Canvas.Draw(0, 0, P.Graphic);
  Left := (B.Width - Main.ClientWidth) div 2;
  Top := B.Height - Left - Main.ClientHeight;
  Write(What, ':');
  for I := 0 to High(C) do
  begin
    Seen := False;
    First := B.Canvas.Pixels[Left + C[I].Left + 40, Top + C[I].Top + 2];
    for Y := 4 to 18 do
      for X := 3 to 60 do
        if B.Canvas.Pixels[Left + C[I].Left + X, Top + C[I].Top + Y] <> First then
          Seen := True;
    Write(' ', Seen);
  end;
  WriteLn;
  B.Free;
  P.Free;
  DeleteFile(Name);
end;

procedure TMain.Tick(Sender: TObject);
var
  Name: string;
begin
  Name := 'natcover' + IntToStr(Shot + 1) + '.png';
  if not FileExists(Name) then
    Exit;
  Inc(Shot);
  case Shot of
    1: Look(Name, 'under it');
    2: Look(Name, 'without it');
    3: Look(Name, 'under it again');
  end;
  Cover.Visible := not Cover.Visible;
end;

function Put(A: TControl; X, Y, W, H: Integer): TControl;
begin
  A.Parent := Main;
  A.SetBounds(X, Y, W, H);
  Result := A;
end;

var
  I: Integer;
  Tabs: TTabControl;
  Bar: TToolBar;
  Tool: TToolButton;
begin
  for I := 1 to 3 do
    DeleteFile('natcover' + IntToStr(I) + '.png');
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.ClientWidth := 420;
  Main.ClientHeight := 330;

  C[0] := Put(TButton.Create(Main), 10, 10, 90, 26);
  TButton(C[0]).Caption := 'Button';
  C[1] := Put(TCheckBox.Create(Main), 10, 50, 110, 20);
  TCheckBox(C[1]).Caption := 'Check box';
  C[2] := Put(TRadioButton.Create(Main), 10, 80, 110, 20);
  TRadioButton(C[2]).Caption := 'Radio button';
  C[3] := Put(TGroupBox.Create(Main), 10, 110, 150, 60);
  TGroupBox(C[3]).Caption := 'Group';
  C[4] := Put(TBitBtn.Create(Main), 10, 180, 90, 26);
  TBitBtn(C[4]).Caption := 'Bitmap';
  Tabs := TTabControl.Create(Main);
  C[5] := Put(Tabs, 200, 10, 200, 60);
  Tabs.Tabs.Add('One');
  Tabs.Tabs.Add('Two');
  C[6] := Put(TTrackBar.Create(Main), 200, 110, 150, 30);
  C[7] := Put(TLinkLabel.Create(Main), 200, 160, 150, 20);
  TLinkLabel(C[7]).Caption := 'See <a href="x">this</a>';
  Bar := TToolBar.Create(Main);
  Bar.Align := alNone;
  Bar.ShowCaptions := True;
  C[8] := Put(Bar, 200, 200, 200, 30);
  Tool := TToolButton.Create(Main);
  Tool.Parent := Bar;
  Tool.Caption := 'Tool';

  Cover := TLabel.Create(Main);
  Cover.AutoSize := False;
  Put(Cover, 0, 0, 420, 330);
  Timer := TTimer.Create(Main);
  Timer.Interval := 200;
  Timer.OnTimer := Main.Tick;
  Application.Run;
end.
