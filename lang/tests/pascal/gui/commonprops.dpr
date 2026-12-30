{ hidden: 5000 }
{ the properties every control and form has: set, read back, seen in places and sizes }
program commonprops;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Menus, Dialogs;

type
  TMain = class(TForm)
    procedure Go(Sender: TObject);
    procedure Asked(Sender: TObject; var NewWidth, NewHeight: Integer; var Resize: Boolean);
    procedure Limited(Sender: TObject; var MinWidth, MinHeight, MaxWidth, MaxHeight: Integer);
    procedure LimitSet(Sender: TObject);
    procedure Shown(Sender: TObject);
    procedure ItemClick(Sender: TObject);
  end;

var
  Main: TMain;
  Ticker: TTimer;
  P, Q: TPanel;
  B: TButton;
  E: TEdit;
  Images: TImageList;
  Open: TOpenDialog;
  Save: TSaveDialog;
  Colors: TColorDialog;
  Fonts: TFontDialog;
  Item: TMenuItem;
  Bar: TToolBar;
  Tool: TToolButton;

procedure Say(const What: string; Ok: Boolean);
begin
  if Ok then
    WriteLn(What, ': yes')
  else
    WriteLn(What, ': NO');
end;

function Place(X: TControl): string;
begin
  Result := Format('%d,%d %dx%d', [X.Left, X.Top, X.Width, X.Height]);
end;

procedure TMain.Asked(Sender: TObject; var NewWidth, NewHeight: Integer; var Resize: Boolean);
begin
  Resize := NewWidth <> 77;
  if NewWidth = 88 then
    NewWidth := 90;
end;

procedure TMain.Limited(Sender: TObject; var MinWidth, MinHeight, MaxWidth, MaxHeight: Integer);
begin
  MaxWidth := 120;
end;

procedure TMain.LimitSet(Sender: TObject);
begin
  WriteLn('a limit is set');
end;

procedure TMain.Shown(Sender: TObject);
begin
  WriteLn('never');
end;

procedure TMain.ItemClick(Sender: TObject);
begin
  WriteLn('the item is chosen');
end;

procedure TMain.Go(Sender: TObject);
var
  O: TOpenOptions;
begin
  Ticker.Enabled := False;
  { Constraints }
  B.Constraints.OnChange := LimitSet;
  B.Constraints.MinWidth := 60;
  B.Constraints.MaxWidth := 200;
  B.Constraints.MaxHeight := 40;
  B.SetBounds(200, 10, 20, 90);
  WriteLn('held: ', Place(B));
  B.Width := 500;
  WriteLn('held: ', Place(B));
  B.Constraints.MinWidth := 250;
  WriteLn('the greatest follows: ', B.Constraints.MaxWidth, ' ', Place(B));
  B.Constraints.MinWidth := 0;
  B.Constraints.MaxWidth := 0;
  B.Constraints.MaxHeight := 0;
  B.OnCanResize := Asked;
  B.Width := 100;
  B.Width := 77;
  WriteLn('refused: ', B.Width);
  B.Width := 88;
  WriteLn('changed: ', B.Width);
  B.OnCanResize := nil;
  B.OnConstrainedResize := Limited;
  B.Width := 300;
  WriteLn('limited: ', B.Width);
  { Margins }
  WriteLn('margins ', P.Margins.Left, P.Margins.Top, P.Margins.Right, P.Margins.Bottom);
  P.Align := alTop;
  WriteLn('without: ', P.Left, ',', P.Top);
  P.Margins.SetBounds(10, 5, 20, 7);
  P.AlignWithMargins := True;
  WriteLn('with: ', P.Left, ',', P.Top, ' ', Main.ClientWidth - P.Width);
  Q.Align := alTop;
  Q.Top := 100;
  WriteLn('the next: ', Q.Top - P.Top - P.Height);
  P.AlignWithMargins := False;
  WriteLn('off: ', P.Left, ' ', Q.Top - P.Top - P.Height);
  { hints }
  Say('hints shown', B.ShowHint and B.ParentShowHint and Application.ShowHint);
  B.ShowHint := False;
  Say('not its own', not B.ShowHint and not B.ParentShowHint);
  B.ParentShowHint := True;
  P.ShowHint := False;
  Say('the parent''s', B.ShowHint and Q.ShowHint and not P.ShowHint and not P.ParentShowHint);
  Application.HintPause := 300;
  Application.HintHidePause := 2500;
  WriteLn('hint times ', Application.HintPause, ' ', Application.HintHidePause);
  { drag and what is kept }
  Say('drag as made', (B.DragMode = dmManual) and (B.DragCursor = crDrag) and (B.DragKind = dkDrag) and not B.Dragging);
  B.DragMode := dmAutomatic;
  B.DragCursor := crHandPoint;
  Say('drag set', (B.DragMode = dmAutomatic) and (B.DragCursor = crHandPoint));
  B.DragMode := dmManual;
  WriteLn('threshold ', Mouse.DragThreshold, ' ', Mouse.DragImmediate);
  B.HelpContext := 12;
  B.HelpKeyword := 'ok';
  B.HelpType := htKeyword;
  B.BiDiMode := bdRightToLeft;
  WriteLn('help ', B.HelpContext, ' ', B.HelpKeyword, ' ', Ord(B.HelpType), ' ', Ord(B.BiDiMode));
  Q.DoubleBuffered := True;
  Say('buffered', Q.DoubleBuffered);
  Say('showing', Q.Showing);
  Q.Visible := False;
  Say('not showing', not Q.Showing);
  Q.Visible := True;
  Q.Brush.Color := clRed;
  Say('the brush is its color', Q.Color = clRed);
  { the form }
  Say('icons as made', Main.BorderIcons = [biSystemMenu, biMinimize, biMaximize]);
  Main.BorderIcons := [biSystemMenu];
  Say('icons set', Main.BorderIcons = [biSystemMenu]);
  WriteLn('blend ', Main.AlphaBlend, ' ', Main.AlphaBlendValue, ' ', Main.Scaled);
  Main.KeyPreview := True;
  Say('key preview', Main.KeyPreview);
  Main.Constraints.MinWidth := 340;
  Main.ClientWidth := 100;
  WriteLn('the form''s least: ', Main.ClientWidth > 300);
  Main.HorzScrollBar.Range := 900;
  Say('the form scrolls', Main.HorzScrollBar.Range = 900);
  Main.HorzScrollBar.Range := 0;
  { image lists, tool buttons, edits }
  WriteLn('images ', Images.Width, 'x', Images.Height, ' ', Images.Masked, ' ', Ord(Images.ColorDepth));
  Images.Width := 32;
  Images.Height := 24;
  WriteLn('images ', Images.Width, 'x', Images.Height);
  Tool.MenuItem := Item;
  WriteLn('tool ', Tool.Caption);
  Tool.Click;
  Say('edit', E.AutoSize);
  { the dialogs' }
  Say('open as made', Open.Options = [ofHideReadOnly, ofPathMustExist, ofFileMustExist, ofEnableSizing]);
  Say('save as made', Save.Options = [ofHideReadOnly, ofEnableSizing]);
  O := [ofAllowMultiSelect, ofFileMustExist, ofReadOnly];
  Open.Options := O;
  Save.Options := Save.Options + [ofOverwritePrompt];
  Say('options set', (Open.Options = O) and (ofOverwritePrompt in Save.Options));
  WriteLn('files ', Open.Files.Count);
  Open.FileName := 'one.txt';
  WriteLn('files ', Open.Files.Count, ' ', Open.Files[0]);
  Open.OnShow := Shown;
  Say('colors as made', Colors.Options = [cdFullOpen]);
  Colors.CustomColors.Add('ColorB=0000FF');
  Colors.Options := [cdPreventFullOpen];
  Say('colors set', (Colors.Options = [cdPreventFullOpen]) and (Colors.CustomColors.Values['ColorB'] = '0000FF'));
  Say('fonts as made', Fonts.Options = [fdEffects]);
  Fonts.Options := [fdLimitSize, fdFixedPitchOnly];
  Fonts.MinFontSize := 8;
  Fonts.MaxFontSize := 20;
  Say('fonts set', (Fonts.Options = [fdLimitSize, fdFixedPitchOnly]) and (Fonts.MinFontSize = 8) and (Fonts.MaxFontSize = 20));
  Close;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(20, 20, 400, 300);
  P := TPanel.Create(Main);
  P.Parent := Main;
  P.SetBounds(5, 150, 100, 30);
  Q := TPanel.Create(Main);
  Q.Parent := Main;
  Q.SetBounds(5, 200, 100, 30);
  B := TButton.Create(Main);
  B.Parent := Main;
  B.SetBounds(200, 10, 80, 25);
  E := TEdit.Create(Main);
  E.Parent := Main;
  E.SetBounds(200, 120, 80, 24);
  Bar := TToolBar.Create(Main);
  Bar.Parent := Main;
  Bar.Align := alBottom;
  Tool := TToolButton.Create(Main);
  Tool.Parent := Bar;
  Item := NewItem('An item', 0, False, True, Main.ItemClick, 0, 'Item1');
  Images := TImageList.Create(Main);
  Open := TOpenDialog.Create(Main);
  Save := TSaveDialog.Create(Main);
  Colors := TColorDialog.Create(Main);
  Fonts := TFontDialog.Create(Main);
  Ticker := TTimer.Create(Main);
  Ticker.Interval := 200;
  Ticker.OnTimer := Main.Go;
  Application.Run;
end.
