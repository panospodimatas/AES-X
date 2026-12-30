{ hidden: 1 }
{ inject: wait:900;clickw:300,18;type:abc;clickw:300,46;type:a1b2;clickw:330,30;clickw:410,30;clickw:330,30;clickw:485,24;clickw:485,42;clickw:485,42;clickw:485,60;clickw:485,78;clickw:520,105;type:b;wait:200;key:3E00;wait:300;key:4800;wait:200;key:1C0D;wait:200;clickw:110,176;clickw:20,196;clickw:50,275;clickw:110,275;key:1C0D;key:011B;close }
{ the everyday properties under the mouse and the keys }
program propsinput;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, Buttons, CheckLst;

type
  TMain = class(TForm)
    procedure Clicked(Sender: TObject);
    procedure Changed(Sender: TObject);
    procedure Chosen(Sender: TObject);
    procedure DropDown(Sender: TObject);
    procedure CloseUp(Sender: TObject);
    procedure Check(Sender: TObject);
    procedure Draw(Control: TWinControl; Index: Integer; Rect: TRect; State: TOwnerDrawState);
    procedure Measure(Control: TWinControl; Index: Integer; var Height: Integer);
  end;

var
  Main: TMain;

function Put(X: TControl; const AName: string; ALeft, ATop, AWidth, AHeight: Integer): TControl;
begin
  X.Name := AName;
  X.Parent := Main;
  X.SetBounds(ALeft, ATop, AWidth, AHeight);
  Result := X;
end;

procedure TMain.Clicked(Sender: TObject);
begin
  WriteLn('click ', TComponent(Sender).Name);
end;

procedure TMain.Changed(Sender: TObject);
begin
  WriteLn('change ', TComponent(Sender).Name, ' ', TEdit(Sender).Text);
end;

procedure TMain.Chosen(Sender: TObject);
var
  I: Integer;
begin
  Write('chosen ', TComponent(Sender).Name);
  for I := 0 to TListBox(Sender).Count - 1 do
    if TListBox(Sender).Selected[I] then
      Write(' ', TListBox(Sender).Items[I]);
  WriteLn;
end;

procedure TMain.DropDown(Sender: TObject);
begin
  WriteLn('list shown ', TComponent(Sender).Name);
end;

procedure TMain.CloseUp(Sender: TObject);
begin
  WriteLn('list gone ', TComponent(Sender).Name);
end;

procedure TMain.Check(Sender: TObject);
var
  I: Integer;
begin
  Write('check ');
  for I := 0 to TCheckListBox(Sender).Count - 1 do
    Write(Ord(TCheckListBox(Sender).State[I]));
  WriteLn;
end;

procedure TMain.Draw(Control: TWinControl; Index: Integer; Rect: TRect; State: TOwnerDrawState);
const
  Colors: array[0..2] of TColor = (clRed, clGreen, clBlue);
var
  Canvas: TCanvas;
begin
  if Control is TListBox then
    Canvas := TListBox(Control).Canvas
  else
    Canvas := TComboBox(Control).Canvas;
  Canvas.FillRect(Rect);
  Canvas.Brush.Color := Colors[Index mod 3];
  Canvas.Rectangle(Rect.Left + 2, Rect.Top + 2, Rect.Left + 16, Rect.Bottom - 2);
  Canvas.Brush.Style := bsClear;
  Canvas.TextOut(Rect.Left + 22, Rect.Top + 2, 'row ' + IntToStr(Index));
end;

procedure TMain.Measure(Control: TWinControl; Index: Integer; var Height: Integer);
begin
  Height := 18 + 2 * Index;
end;

var
  L: TLabel;
  P: TPanel;
  B: TButton;
  C: TCheckBox;
  R: TRadioButton;
  E: TEdit;
  M: TMemo;
  Bit: TBitBtn;
  S: TSpeedButton;
  X: TListBox;
  O: TComboBox;
  K: TCheckListBox;
  Bmp: TBitmap;
  I: Integer;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(100, 100, 640, 420);
  Main.Caption := 'Properties';
  { labels }
  for I := 0 to 2 do
  begin
    L := TLabel(Put(TLabel.Create(Main), 'L' + IntToStr(I), 8 + 68 * I, 8, 64, 50));
    L.AutoSize := False;
    L.SetBounds(8 + 68 * I, 8, 64, 50);
    L.Color := clYellow;
    L.Alignment := TAlignment(I);
    L.Layout := TTextLayout(I);
    L.WordWrap := I = 1;
    L.Caption := 'A && B at';
  end;
  L.Transparent := True;
  L.ShowAccelChar := False;
  { panels }
  P := TPanel(Put(TPanel.Create(Main), 'P1', 8, 64, 100, 50));
  P.BevelInner := bvLowered;
  P.BorderWidth := 4;
  P.BevelWidth := 2;
  P.Caption := 'Panel';
  P := TPanel(Put(TPanel.Create(Main), 'P2', 112, 64, 96, 50));
  P.BevelOuter := bvLowered;
  P.BorderStyle := bsSingle;
  P.Caption := 'low left';
  P.Alignment := taLeftJustify;
  P.VerticalAlignment := taAlignBottom;
  { buttons }
  B := TButton(Put(TButton.Create(Main), 'B1', 8, 122, 90, 40));
  B.Caption := 'Two lines of words';
  B.WordWrap := True;
  B.Default := True;
  B.OnClick := Main.Clicked;
  B := TButton(Put(TButton.Create(Main), 'B2', 104, 122, 90, 40));
  B.Caption := 'Cancel';
  B.Cancel := True;
  B.OnClick := Main.Clicked;
  C := TCheckBox(Put(TCheckBox.Create(Main), 'C1', 8, 168, 90, 17));
  C.Caption := 'At the left';
  C.Alignment := taLeftJustify;
  C.Checked := True;
  C.OnClick := Main.Clicked;
  C := TCheckBox(Put(TCheckBox.Create(Main), 'C2', 104, 168, 90, 36));
  C.Caption := 'In two lines of words';
  C.WordWrap := True;
  C.OnClick := Main.Clicked;
  R := TRadioButton(Put(TRadioButton.Create(Main), 'R1', 8, 188, 90, 17));
  R.Caption := 'So is this';
  R.Alignment := taLeftJustify;
  R.Checked := True;
  R.OnClick := Main.Clicked;
  Bmp := TBitmap.Create;
  Bmp.Width := 32;
  Bmp.Height := 16;
  Bmp.Canvas.Brush.Color := clFuchsia;
  Bmp.Canvas.FillRect(Rect(0, 0, 32, 16));
  Bmp.Canvas.Brush.Color := clBlue;
  Bmp.Canvas.Ellipse(1, 1, 15, 15);
  Bmp.Canvas.Brush.Color := clGray;
  Bmp.Canvas.Ellipse(17, 1, 31, 15);
  for I := 0 to 3 do
  begin
    Bit := TBitBtn(Put(TBitBtn.Create(Main), 'G' + IntToStr(I), 8 + 76 * I, 212, 72, 44));
    Bit.Caption := 'Side ' + IntToStr(I);
    Bit.Glyph := Bmp;
    Bit.NumGlyphs := 2;
    Bit.Layout := TButtonLayout(I);
    Bit.Enabled := I <> 3;
  end;
  for I := 0 to 2 do
  begin
    S := TSpeedButton(Put(TSpeedButton.Create(Main), 'S' + IntToStr(I), 8 + 62 * I, 262, 60, 26));
    S.Caption := 'One ' + IntToStr(I);
    S.GroupIndex := 1;
    S.Flat := I = 2;
    S.OnClick := Main.Clicked;
  end;
  S.Down := True;
  { edits }
  E := TEdit(Put(TEdit.Create(Main), 'E1', 216, 8, 90, 23));
  E.CharCase := ecUpperCase;
  E.OnChange := Main.Changed;
  E := TEdit(Put(TEdit.Create(Main), 'E2', 216, 36, 90, 23));
  E.NumbersOnly := True;
  E.Alignment := taRightJustify;
  E.OnChange := Main.Changed;
  E := TEdit(Put(TEdit.Create(Main), 'E3', 216, 64, 90, 23));
  E.BorderStyle := bsNone;
  E.Text := 'no frame';
  M := TMemo(Put(TMemo.Create(Main), 'M', 216, 92, 90, 70));
  M.BorderStyle := bsNone;
  M.ScrollBars := ssVertical;
  M.Lines.Text := 'one'#10'two'#10'three'#10'four'#10'five'#10'six';
  { lists }
  X := TListBox(Put(TListBox.Create(Main), 'X1', 316, 8, 150, 80));
  X.Columns := 2;
  X.MultiSelect := True;
  X.ExtendedSelect := False;
  for I := 1 to 12 do
    X.Items.Add('item ' + IntToStr(I));
  X.OnClick := Main.Chosen;
  X := TListBox(Put(TListBox.Create(Main), 'X2', 316, 94, 150, 68));
  X.Items.Text := 'a'#10'b'#10'c'#10'd'#10'e';
  X.Style := lbOwnerDrawVariable;
  X.OnMeasureItem := Main.Measure;
  X.OnDrawItem := Main.Draw;
  X.ItemIndex := 1;
  K := TCheckListBox(Put(TCheckListBox.Create(Main), 'K', 476, 8, 140, 80));
  K.Items.Text := 'Title'#10'grayed'#10'off'#10'checked'#10'plain';
  K.Header[0] := True;
  K.State[1] := cbGrayed;
  K.ItemEnabled[2] := False;
  K.Checked[3] := True;
  K.AllowGrayed := True;
  K.OnClickCheck := Main.Check;
  O := TComboBox(Put(TComboBox.Create(Main), 'O1', 476, 94, 140, 23));
  O.Items.Text := 'apple'#10'banana'#10'cherry';
  O.OnChange := Main.Changed;
  O.OnSelect := Main.Clicked;
  O.OnDropDown := Main.DropDown;
  O.OnCloseUp := Main.CloseUp;
  O := TComboBox(Put(TComboBox.Create(Main), 'O2', 476, 122, 140, 25));
  O.Items.Text := 'a'#10'b'#10'c'#10'd';
  O.Style := csOwnerDrawFixed;
  O.ItemHeight := 20;
  O.OnDrawItem := Main.Draw;
  O.ItemIndex := 2;
  Main.Show;
  Application.Run;
end.
