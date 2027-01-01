program natbars;
{ inject: wait:1000;clickw:22,24;wait:200;clickw:126,24;wait:200;nclickw:180,160;wait:300;nkey:27,0,4D00;wait:200;nclickw:21,251;wait:200;nclickw:39,251;wait:300;clickw:150,309;wait:200;clickw:238,325;wait:200;clickw:377,104;wait:300;clickw:397,235;wait:300;nkey:27,0,4D00;wait:300;wshot:natbars.png;close }
{ Windows's own tool bar, tabs, status bar, track bar, progress bar, up-down and scroll bar (elsewhere AESXCL's) }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, ComCtrls, Forms;

type
  TMain = class(TForm)
    procedure Tool(Sender: TObject);
    procedure Track(Sender: TObject);
    procedure Ask(Sender: TObject; var AllowChange: Boolean);
    procedure Scrolled(Sender: TObject);
    procedure Tab(Sender: TObject);
    procedure Panel(StatusBar: TStatusBar; Panel: TStatusPanel; const Rect: TRect);
  end;

var
  Main: TMain;
  Pictures: TImageList;
  Bar: TToolBar;
  Bold: TToolButton;
  Ed: TEdit;
  Track1, Track2: TTrackBar;
  Prog1, Prog2: TProgressBar;
  Ups: TUpDown;
  HBar, VBar: TScrollBar;
  Pages: TPageControl;
  Tabs2: TTabControl;
  Status: TStatusBar;
  Picture: TBitmap;
  I: Integer;

procedure TMain.Tool(Sender: TObject);
begin
  WriteLn('tool ', TToolButton(Sender).Caption, ' ', TToolButton(Sender).Down);
end;

procedure TMain.Track(Sender: TObject);
begin
  WriteLn('track ', Track1.Position);
  Prog1.Position := Track1.Position * 10;
end;

procedure TMain.Ask(Sender: TObject; var AllowChange: Boolean);
begin
  AllowChange := Ups.Position < 2;
  WriteLn('asked ', AllowChange);
end;

procedure TMain.Scrolled(Sender: TObject);
begin
  WriteLn('scroll ', TScrollBar(Sender).Position);
end;

procedure TMain.Tab(Sender: TObject);
begin
  if Sender = Pages then
    WriteLn('page ', Pages.ActivePage.Caption)
  else
    WriteLn('tab ', Tabs2.TabIndex);
end;

procedure TMain.Panel(StatusBar: TStatusBar; Panel: TStatusPanel; const Rect: TRect);
begin
  StatusBar.Canvas.Brush.Color := clYellow;
  StatusBar.Canvas.FillRect(Rect);
  StatusBar.Canvas.TextOut(Rect.Left + 4, Rect.Top + 1, 'own');
end;

function Button(const ACaption: string; AImage: Integer; AStyle: TToolButtonStyle): TToolButton;
begin
  Result := TToolButton.Create(Main);
  Result.Parent := Bar;
  Result.Caption := ACaption;
  Result.ImageIndex := AImage;
  Result.Style := AStyle;
  Result.OnClick := Main.Tool;
end;

procedure Sheet(const ACaption: string; AImage: Integer; AShown: Boolean);
var
  T: TTabSheet;
begin
  T := TTabSheet.Create(Main);
  T.PageControl := Pages;
  T.Caption := ACaption;
  T.ImageIndex := AImage;
  T.TabVisible := AShown;
  with TLabel.Create(Main) do
  begin
    Parent := T;
    SetBounds(10, 10, 120, 15);
    Caption := 'On ' + ACaption;
  end;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Bars';
  Main.ClientWidth := 600;
  Main.ClientHeight := 380;
  Pictures := TImageList.Create(Main);
  Picture := TBitmap.Create;
  Picture.SetSize(16, 16);
  for I := 0 to 2 do
  begin
    case I of
      0: Picture.Canvas.Brush.Color := clRed;
      1: Picture.Canvas.Brush.Color := clGreen;
    else
      Picture.Canvas.Brush.Color := clBlue;
    end;
    Picture.Canvas.FillRect(Rect(0, 0, 16, 16));
    Pictures.Add(Picture, nil);
  end;
  Picture.Free;

  Bar := TToolBar.Create(Main);
  Bar.Parent := Main;
  Bar.Images := Pictures;
  Bar.ShowCaptions := True;
  Button('New', 0, tbsButton);
  Button('Open', 1, tbsDropDown);
  Button('', -1, tbsSeparator);
  Bold := Button('Bold', 2, tbsCheck);
  Button('Off', 0, tbsButton).Enabled := False;
  Ed := TEdit.Create(Main);
  Ed.Parent := Bar;
  Ed.Width := 90;
  Ed.Text := 'on the bar';
  Button('Last', 1, tbsButton);

  Track1 := TTrackBar.Create(Main);
  Track1.Parent := Main;
  Track1.SetBounds(10, 140, 200, 45);
  Track1.TickMarks := tmBoth;
  Track1.SelStart := 2;
  Track1.SelEnd := 6;
  Track1.OnChange := Main.Track;
  Track2 := TTrackBar.Create(Main);
  Track2.Parent := Main;
  Track2.SetBounds(220, 90, 45, 130);
  Track2.Orientation := trVertical;
  Track2.TickStyle := tsManual;
  Track2.SetTick(3);
  Track2.Position := 5;
  Prog1 := TProgressBar.Create(Main);
  Prog1.Parent := Main;
  Prog1.SetBounds(10, 90, 200, 17);
  Prog2 := TProgressBar.Create(Main);
  Prog2.Parent := Main;
  Prog2.SetBounds(10, 112, 200, 17);
  Prog2.Position := 60;
  Prog2.State := pbsError;
  Ups := TUpDown.Create(Main);
  Ups.Parent := Main;
  Ups.SetBounds(10, 240, 40, 22);
  Ups.Orientation := udHorizontal;
  Ups.OnChanging := Main.Ask;
  Ups.Max := 10;
  Ups.Position := 1;
  HBar := TScrollBar.Create(Main);
  HBar.Parent := Main;
  HBar.SetBounds(10, 300, 200, 17);
  HBar.PageSize := 20;
  HBar.LargeChange := 20;
  HBar.OnChange := Main.Scrolled;
  VBar := TScrollBar.Create(Main);
  VBar.Parent := Main;
  VBar.Kind := sbVertical;
  VBar.SetBounds(230, 230, 17, 100);
  VBar.Position := 50;

  Pages := TPageControl.Create(Main);
  Pages.Parent := Main;
  Pages.SetBounds(280, 90, 310, 120);
  Pages.Images := Pictures;
  Sheet('One', 0, True);
  Sheet('Hidden', 1, False);
  Sheet('Two', 2, True);
  Sheet('Three', -1, True);
  Pages.OnChange := Main.Tab;
  Tabs2 := TTabControl.Create(Main);
  Tabs2.Parent := Main;
  Tabs2.SetBounds(280, 220, 310, 120);
  Tabs2.MultiLine := True;
  for I := 1 to 7 do
    Tabs2.Tabs.Add('Number ' + IntToStr(I));
  Tabs2.TabIndex := 1;
  Tabs2.OnChange := Main.Tab;

  Status := TStatusBar.Create(Main);
  Status.Parent := Main;
  Status.Panels.Add.Text := 'left';
  Status.Panels[0].Width := 90;
  Status.Panels.Add.Text := 'middle';
  Status.Panels[1].Width := 120;
  Status.Panels[1].Alignment := taCenter;
  Status.Panels.Add.Style := psOwnerDraw;
  Status.Panels[2].Width := 80;
  Status.Panels.Add.Text := 'Ελληνικά';
  Status.OnDrawPanel := Main.Panel;
  Application.Run;
  WriteLn(Bold.Down, ' ', Track1.Position, ' ', Ups.Position, ' ', HBar.Position, ' ', Pages.ActivePageIndex);
end.
