{ hidden: 5000 }
{ the everyday properties of bars, tabs, tool bars, dates, images, splitters, scroll boxes: set, read back, their places }
program barprops;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Grids, Mask, Menus;

type
  TMain = class(TForm)
    procedure Go(Sender: TObject);
    procedure Bars;
    procedure Pages;
    procedure Tools;
    procedure Dates;
    procedure Pictures;
    procedure Scrolls;
    procedure PageShown(Sender: TObject);
    procedure PageHidden(Sender: TObject);
    procedure Changing(Sender: TObject; var AllowChange: Boolean);
    procedure Scrolled(Sender: TObject; ScrollCode: TScrollCode; var ScrollPos: Integer);
  end;

var
  Main: TMain;
  Ticker: TTimer;
  Allow: Boolean = True;

procedure Say(const What: string; Ok: Boolean);
begin
  if Ok then
    WriteLn(What, ': yes')
  else
    WriteLn(What, ': NO');
end;

procedure TMain.PageShown(Sender: TObject);
begin
  WriteLn('shown ', TTabSheet(Sender).Caption);
end;

procedure TMain.PageHidden(Sender: TObject);
begin
  WriteLn('hidden ', TTabSheet(Sender).Caption);
end;

procedure TMain.Changing(Sender: TObject; var AllowChange: Boolean);
begin
  WriteLn('changing');
  AllowChange := Allow;
end;

procedure TMain.Scrolled(Sender: TObject; ScrollCode: TScrollCode; var ScrollPos: Integer);
begin
  WriteLn('scrolled ', Ord(ScrollCode), ' ', ScrollPos);
end;

procedure TMain.Bars;
var
  P: TProgressBar;
  T: TTrackBar;
  U: TUpDown;
  E: TEdit;
  S: TScrollBar;
begin
  P := TProgressBar.Create(Self);
  P.Parent := Self;
  P.SetBounds(8, 8, 150, 17);
  WriteLn('progress ', P.Step, ' ', Ord(P.Orientation), ' ', P.Smooth, ' ', Ord(P.State));
  P.Step := 30;
  P.StepIt;
  P.StepIt;
  P.StepIt;
  P.State := pbsPaused;
  P.Smooth := True;
  Write('progress ', P.Position);
  P.StepIt;
  WriteLn(' ', P.Position, ' ', Ord(P.State), ' ', P.Smooth);
  P.Orientation := pbVertical;
  WriteLn('progress ', Ord(P.Orientation));
  P.Orientation := pbHorizontal;

  T := TTrackBar.Create(Self);
  T.Parent := Self;
  T.SetBounds(8, 30, 200, 45);
  WriteLn('track ', T.Min, ' ', T.Max, ' ', T.Frequency, ' ', T.LineSize, ' ', T.PageSize, ' ', Ord(T.Orientation), ' ',
    Ord(T.TickMarks), ' ', Ord(T.TickStyle));
  T.Max := 50;
  T.Frequency := 5;
  T.LineSize := 2;
  T.PageSize := 10;
  T.TickMarks := tmBoth;
  T.SelStart := 10;
  T.SelEnd := 30;
  T.Position := 20;
  WriteLn('track ', T.Position, ' ', T.Frequency, ' ', T.LineSize, ' ', T.PageSize, ' ', Ord(T.TickMarks), ' ', T.SelStart, ' ', T.SelEnd);

  E := TEdit.Create(Self);
  E.Parent := Self;
  E.SetBounds(8, 80, 60, 24);
  U := TUpDown.Create(Self);
  U.Parent := Self;
  WriteLn('updown ', U.Min, ' ', U.Max, ' ', U.Position, ' ', U.Increment, ' ', U.Wrap, ' ', Ord(U.Orientation), ' ', U.Thousands,
    ' ', U.ArrowKeys, ' ', Ord(U.AlignButton));
  U.Associate := E;
  Say('beside its edit', (U.Left = E.Left + E.Width) and (U.Top = E.Top) and (U.Height = E.Height));
  U.Max := 5000;
  U.Position := 1234;
  WriteLn('updown ', E.Text = '1' + ThousandSeparator + '234', ' ', U.Position);
  U.Thousands := False;
  WriteLn('updown ', E.Text);
  E.Text := '77';
  WriteLn('updown ', U.Position);
  U.AlignButton := udLeft;
  Say('at its left', U.Left + U.Width = E.Left);
  U.Position := 9999;
  WriteLn('updown ', U.Position, ' ', U.Associate = E);

  S := TScrollBar.Create(Self);
  S.Parent := Self;
  S.SetBounds(8, 110, 150, 17);
  S.OnScroll := Scrolled;
  Write('scroll bar ', Ord(S.Kind));
  S.SetParams(5, 0, 20);
  Write(' ', S.Position, ' ', S.Max);
  S.Kind := sbVertical;
  WriteLn(' ', Ord(S.Kind));
  S.SetBounds(400, 8, 17, 100);
end;

procedure TMain.Pages;
var
  P: TPageControl;
  T: TTabControl;
  S: array[0..3] of TTabSheet;
  I: Integer;
begin
  P := TPageControl.Create(Self);
  P.Parent := Self;
  P.SetBounds(220, 8, 170, 100);
  for I := 0 to 3 do
  begin
    S[I] := TTabSheet.Create(Self);
    S[I].Caption := 'Page ' + IntToStr(I);
    S[I].PageControl := P;
    S[I].OnShow := PageShown;
    S[I].OnHide := PageHidden;
  end;
  P.OnChanging := Changing;
  P.ActivePage := S[1];
  S[2].TabVisible := False;
  WriteLn('pages ', S[3].PageIndex, ' ', S[3].TabIndex, ' ', S[2].TabIndex, ' ', S[2].TabVisible, ' ', S[0].ImageIndex);
  P.SelectNextPage(True);
  WriteLn('page ', P.ActivePage.Caption);
  Allow := False;
  P.SelectNextPage(True);
  WriteLn('page ', P.ActivePage.Caption);
  Allow := True;
  S[3].PageIndex := 0;
  WriteLn('page ', P.ActivePage.Caption, ' ', P.ActivePageIndex, ' ', P.Pages[1].Caption, ' ', S[0].PageIndex);
  WriteLn('look ', P.MultiLine, ' ', Ord(P.TabPosition), ' ', Ord(P.Style), ' ', P.HotTrack, ' ', P.TabHeight, ' ', P.TabWidth);
  I := S[3].Top;
  P.TabPosition := tpBottom;
  Say('the page higher', S[3].Top < I);
  P.TabPosition := tpTop;
  P.TabHeight := 40;
  Say('the page lower', S[3].Top > I);
  P.TabHeight := 0;
  P.Style := tsButtons;
  P.MultiLine := True;
  P.HotTrack := True;
  WriteLn('look ', P.MultiLine, ' ', Ord(P.TabPosition), ' ', Ord(P.Style), ' ', P.HotTrack, ' ', P.TabHeight);

  T := TTabControl.Create(Self);
  T.Parent := Self;
  T.SetBounds(220, 115, 170, 60);
  T.Tabs.Add('One');
  T.Tabs.Add('Two');
  T.Tabs.Insert(1, 'Between');
  T.TabIndex := 1;
  WriteLn('tabs ', T.Tabs.Count, ' ', T.Tabs[T.TabIndex], ' ', T.Tabs.IndexOf('Two'));
  T.Tabs.Delete(0);
  WriteLn('tabs ', T.Tabs.CommaText);
end;

procedure TMain.Tools;
var
  T: TToolBar;
  B: array[0..4] of TToolButton;
  I, H: Integer;
  M: TPopupMenu;
begin
  T := TToolBar.Create(Self);
  T.Parent := Self;
  WriteLn('tools ', T.ShowCaptions, ' ', T.List, ' ', T.Wrapable, ' ', T.Flat, ' ', T.ButtonCount, ' ', T.ButtonWidth > 0);
  for I := 0 to 4 do
  begin
    B[I] := TToolButton.Create(Self);
    B[I].Caption := 'B' + IntToStr(I);
    B[I].Parent := T;
  end;
  B[1].Style := tbsSeparator;
  B[2].Style := tbsCheck;
  B[3].Style := tbsCheck;
  B[2].Grouped := True;
  B[3].Grouped := True;
  B[2].Down := True;
  B[3].Down := True;
  WriteLn('tools ', T.ButtonCount, ' ', T.Buttons[4].Caption, ' ', B[4].Index, ' ', B[2].Down, ' ', B[3].Down, ' ', B[3].Grouped, ' ',
    Ord(B[1].Style), ' ', B[0].ImageIndex, ' ', B[0].AllowAllUp);
  T.ButtonWidth := 60;
  T.ButtonHeight := 30;
  WriteLn('tools ', B[0].Width, 'x', B[0].Height, ' ', B[1].Width < 60, ' ', T.ButtonWidth, ' ', T.ButtonHeight);
  H := T.Height;
  T.Align := alNone;
  T.Width := 130;
  Say('in two rows', (B[4].Top > B[0].Top) and (T.Height > H));
  T.Wrapable := False;
  Say('in one row', B[4].Top = B[0].Top);
  T.Align := alTop;
  T.ShowCaptions := True;
  T.List := True;
  T.EdgeBorders := [ebTop, ebBottom];
  WriteLn('tools ', T.ShowCaptions, ' ', T.List, ' ', ebTop in T.EdgeBorders, ' ', ebLeft in T.EdgeBorders);
  M := TPopupMenu.Create(Self);
  B[4].Style := tbsDropDown;
  B[4].DropdownMenu := M;
  Say('wider for its arrow', B[4].Width > B[0].Width);
  WriteLn('tools ', B[4].DropdownMenu = M, ' ', B[4].ToolBar = T);
  M.Free;
  WriteLn('tools ', B[4].DropdownMenu = nil);
  T.Align := alBottom;
end;

procedure TMain.Dates;
var
  C: TMonthCalendar;
  D: TDateTimePicker;
begin
  C := TMonthCalendar.Create(Self);
  C.Parent := Self;
  C.SetBounds(8, 180, 200, 170);
  C.Date := EncodeDate(2026, 12, 24);
  WriteLn('calendar ', FormatDateTime('yyyy-mm-dd', C.Date), ' ', C.MultiSelect, ' ', C.ShowToday, ' ', C.WeekNumbers, ' ',
    Ord(C.FirstDayOfWeek), ' ', C.MinDate = 0);
  C.MinDate := EncodeDate(2026, 12, 10);
  C.MaxDate := EncodeDate(2026, 12, 28);
  C.Date := EncodeDate(2026, 1, 1);
  WriteLn('calendar ', FormatDateTime('yyyy-mm-dd', C.Date), ' ', FormatDateTime('yyyy-mm-dd', C.MaxDate));
  C.MultiSelect := True;
  C.Date := EncodeDate(2026, 12, 14);
  C.EndDate := EncodeDate(2026, 12, 18);
  C.FirstDayOfWeek := dowSunday;
  C.ShowToday := False;
  C.WeekNumbers := True;
  WriteLn('calendar ', FormatDateTime('yyyy-mm-dd', C.EndDate), ' ', Ord(C.FirstDayOfWeek), ' ', C.ShowToday, ' ', C.WeekNumbers, ' ',
    C.MultiSelect);

  D := TDateTimePicker.Create(Self);
  D.Parent := Self;
  D.SetBounds(220, 180, 170, 24);
  D.DateTime := EncodeDate(2024, 2, 29) + EncodeTime(14, 5, 9, 0);
  WriteLn('picker ', FormatDateTime('yyyy-mm-dd hh:nn:ss', D.DateTime), ' ', Ord(D.Kind), ' ', Ord(D.DateMode), ' ', Ord(D.DateFormat), ' [',
    D.Format, '] ', D.ShowCheckbox, ' ', D.Checked);
  D.Date := D.Date + 1;
  D.Time := EncodeTime(23, 59, 59, 0);
  WriteLn('picker ', FormatDateTime('yyyy-mm-dd', D.Date), ' ', FormatDateTime('hh:nn:ss', D.Time), ' ', D.Year, ' ', D.Hour);
  D.Format := 'dd/MM/yyyy HH:mm';
  D.ShowCheckbox := True;
  D.Checked := False;
  D.DateMode := dmUpDown;
  D.MinDate := EncodeDate(2024, 6, 1);
  WriteLn('picker ', FormatDateTime('yyyy-mm-dd', D.Date), ' ', D.Format, ' ', D.ShowCheckbox, ' ', D.Checked, ' ', Ord(D.DateMode));
  D.Kind := dtkTime;
  WriteLn('picker ', Ord(D.Kind));
end;

procedure TMain.Pictures;
var
  I: TImage;
  R: TRadioGroup;
  S: TSplitter;
  Sh: TShape;
  B: TBevel;
  C: TColorBox;
  G: TStringGrid;
  M: TMaskEdit;
  Bar: TStatusBar;
begin
  I := TImage.Create(Self);
  I.Parent := Self;
  WriteLn('image ', I.AutoSize, ' ', I.Center, ' ', I.Proportional, ' ', I.Transparent, ' ', I.Stretch);
  I.SetBounds(220, 210, 80, 60);
  I.Picture.Bitmap.SetSize(40, 30);
  I.Canvas.Brush.Color := clLime;
  I.Canvas.FillRect(Rect(0, 0, 40, 30));
  I.Canvas.Brush.Color := clRed;
  I.Canvas.FillRect(Rect(10, 8, 30, 22));
  I.Center := True;
  I.Proportional := True;
  I.Transparent := True;
  Write('image ', I.Width, 'x', I.Height);
  I.AutoSize := True;
  WriteLn(' ', I.Width, 'x', I.Height, ' ', I.Center, ' ', I.Proportional, ' ', I.Transparent);

  R := TRadioGroup.Create(Self);
  R.Parent := Self;
  R.SetBounds(310, 210, 150, 80);
  R.Items.CommaText := 'a,b,c,d,e';
  Write('group ', R.Columns);
  R.Columns := 2;
  WriteLn(' ', R.Columns);
  R.ItemIndex := 3;
  WriteLn('group ', R.ItemIndex, ' ', R.Items.Count);

  S := TSplitter.Create(Self);
  S.Parent := Self;
  S.Align := alRight;
  WriteLn('splitter ', S.AutoSnap, ' ', S.Beveled, ' ', S.MinSize, ' ', Ord(S.ResizeStyle));
  S.AutoSnap := False;
  S.Beveled := True;
  S.MinSize := 50;
  S.ResizeStyle := rsLine;
  WriteLn('splitter ', S.AutoSnap, ' ', S.Beveled, ' ', S.MinSize, ' ', Ord(S.ResizeStyle));

  Sh := TShape.Create(Self);
  Sh.Parent := Self;
  Sh.SetBounds(220, 280, 60, 40);
  WriteLn('shape ', Ord(Sh.Shape), ' ', Sh.Pen.Width, ' ', Ord(Sh.Pen.Style), ' ', Sh.Brush.Color = clWhite, ' ', Ord(Sh.Brush.Style));
  Sh.Shape := stEllipse;
  Sh.Pen.Color := clBlue;
  Sh.Pen.Width := 3;
  Sh.Brush.Style := bsClear;
  WriteLn('shape ', Ord(Sh.Shape), ' ', Sh.Pen.Width, ' ', Sh.Pen.Color = clBlue, ' ', Ord(Sh.Brush.Style));
  B := TBevel.Create(Self);
  B.Parent := Self;
  B.SetBounds(220, 325, 240, 4);
  Write('bevel ', Ord(B.Shape), ' ', Ord(B.Style));
  B.Shape := bsTopLine;
  B.Style := bsRaised;
  WriteLn(' ', Ord(B.Shape), ' ', Ord(B.Style));
  C := TColorBox.Create(Self);
  C.Parent := Self;
  C.SetBounds(310, 295, 100, 22);
  C.Style := [cbStandardColors, cbExtendedColors];
  C.Selected := clRed;
  WriteLn('colours ', C.Selected = clRed, ' ', cbExtendedColors in C.Style, ' ', cbCustomColor in C.Style);

  G := TStringGrid.Create(Self);
  G.Parent := Self;
  G.SetBounds(220, 335, 200, 80);
  WriteLn('grid ', Ord(G.ScrollBars), ' ', G.GridLineWidth, ' ', G.FixedColor = clBtnFace, ' ', Ord(G.BorderStyle));
  G.ScrollBars := ssVertical;
  G.GridLineWidth := 3;
  G.FixedColor := clYellow;
  WriteLn('grid ', Ord(G.ScrollBars), ' ', G.GridLineWidth, ' ', G.FixedColor = clYellow);

  M := TMaskEdit.Create(Self);
  M.Parent := Self;
  M.SetBounds(8, 355, 100, 24);
  M.EditMask := '00/00;1;_';
  M.EditText := '12/34';
  WriteLn('mask ', M.EditText);

  Bar := TStatusBar.Create(Self);
  Bar.Parent := Self;
  Bar.SimplePanel := True;
  Bar.AutoHint := True;
  Application.Hint := 'what it does';
  WriteLn('bar ', Bar.SimpleText, ' ', Bar.AutoHint);
  Bar.SimplePanel := False;
  Bar.Panels.Add.Width := 200;
  Application.Hint := 'another';
  WriteLn('bar ', Bar.Panels[0].Text);
  Bar.AutoHint := False;
  Application.Hint := '';
  WriteLn('bar ', Bar.Panels[0].Text);
end;

procedure TMain.Scrolls;
var
  B: TScrollBox;
  E, F: TEdit;
  P: TPanel;
begin
  B := TScrollBox.Create(Self);
  B.Parent := Self;
  B.SetBounds(480, 8, 120, 100);
  WriteLn('box ', B.AutoScroll, ' ', Ord(B.BorderStyle), ' ', B.VertScrollBar.Visible, ' ', B.VertScrollBar.IsScrollBarVisible, ' ',
    B.VertScrollBar.Increment, ' ', B.VertScrollBar.Position);
  E := TEdit.Create(Self);
  E.Parent := B;
  E.SetBounds(5, 5, 60, 24);
  F := TEdit.Create(Self);
  F.Parent := B;
  F.SetBounds(5, 300, 60, 24);
  WriteLn('box ', B.VertScrollBar.IsScrollBarVisible, ' ', B.HorzScrollBar.IsScrollBarVisible, ' ', B.VertScrollBar.Range);
  Say('narrower for its bar', B.ClientWidth < 110);
  B.VertScrollBar.Position := 50;
  WriteLn('box ', B.VertScrollBar.Position, ' ', E.Top, ' ', F.Top, ' ', B.VertScrollBar.Range);
  B.ScrollInView(F);
  Say('seen', (F.Top >= 0) and (F.Top + F.Height <= B.ClientHeight + 2));
  B.VertScrollBar.Position := 10000;
  Say('to its end', F.Top + F.Height = B.ClientHeight + 1);
  F.Top := 40 - B.VertScrollBar.Position;
  WriteLn('box ', B.VertScrollBar.IsScrollBarVisible, ' ', B.VertScrollBar.Position, ' ', E.Top, ' ', F.Top);
  B.AutoScroll := False;
  B.VertScrollBar.Range := 500;
  B.HorzScrollBar.Range := 400;
  B.HorzScrollBar.Increment := 16;
  B.HorzScrollBar.Position := 30;
  WriteLn('box ', B.VertScrollBar.IsScrollBarVisible, ' ', B.HorzScrollBar.IsScrollBarVisible, ' ', B.HorzScrollBar.Increment, ' ', E.Left);
  B.HorzScrollBar.Visible := False;
  WriteLn('box ', B.HorzScrollBar.Visible, ' ', B.HorzScrollBar.IsScrollBarVisible);
  B.HorzScrollBar.Visible := True;
  P := TPanel.Create(Self);
  P.Parent := B;
  P.Align := alTop;
  P.Height := 20;
  Say('as wide as its range', P.Width = 400);
  B.BorderStyle := bsNone;
  WriteLn('box ', Ord(B.BorderStyle));
end;

procedure TMain.Go(Sender: TObject);
begin
  Ticker.Enabled := False;
  Bars;
  Pages;
  Tools;
  Dates;
  Pictures;
  Scrolls;
  if ParamCount = 0 then
    Close;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(40, 40, 640, 520);
  Main.Caption := 'Bars';
  Ticker := TTimer.Create(Main);
  Ticker.Interval := 50;
  Ticker.OnTimer := Main.Go;
  Application.Run;
end.
