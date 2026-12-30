{ hidden: 5000 }
{ the everyday properties of labels, panels, buttons and check boxes: set, read back, seen in places and sizes }
program moreprops;

uses
  SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ExtCtrls, Buttons;

type
  TMain = class(TForm)
    procedure Go(Sender: TObject);
    procedure Clicked(Sender: TObject);
  end;

var
  Main: TMain;
  Ticker: TTimer;
  L: TLabel;
  P, Q: TPanel;
  B, B2: TButton;
  C: TCheckBox;
  R: TRadioButton;
  E: TEdit;
  Bit: TBitBtn;
  S1, S2: TSpeedButton;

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

procedure TMain.Clicked(Sender: TObject);
begin
  WriteLn('clicked ', TComponent(Sender).Name);
end;

procedure TMain.Go(Sender: TObject);
var
  W, H: Integer;
  Bmp: TBitmap;
begin
  Ticker.Enabled := False;
  { a label }
  Say('AutoSize at first', L.AutoSize);
  W := L.Width;
  L.Caption := L.Caption + ' and more';
  Say('wider', L.Width > W);
  H := L.Height;
  L.WordWrap := True;
  L.Width := 60;
  Say('higher when wrapped', L.Height > H);
  L.WordWrap := False;
  L.AutoSize := False;
  L.SetBounds(8, 8, 200, 60);
  L.Alignment := taRightJustify;
  L.Layout := tlCenter;
  L.Caption := 'Save && go';
  Say('its place its own', (L.Width = 200) and (L.Height = 60));
  WriteLn(Ord(L.Alignment), ' ', Ord(L.Layout), ' ', L.ShowAccelChar, ' ', L.Transparent, ' ', L.WordWrap);
  L.ShowAccelChar := False;
  L.Transparent := True;
  L.Alignment := taCenter;
  L.Layout := tlBottom;
  WriteLn(Ord(L.Alignment), ' ', Ord(L.Layout), ' ', L.ShowAccelChar, ' ', L.Transparent, ' ', L.Caption);
  L.FocusControl := E;
  Say('FocusControl', L.FocusControl = E);

  { a panel: what its edges take from an alClient control on it }
  WriteLn(Q.Left, ',', Q.Top, ' ', P.Width - Q.Width, ' ', P.Height - Q.Height);
  P.BevelInner := bvLowered;
  P.BorderWidth := 3;
  WriteLn(Q.Left, ',', Q.Top, ' ', P.Width - Q.Width, ' ', P.Height - Q.Height);
  P.BevelWidth := 2;
  P.BorderStyle := bsSingle;
  WriteLn(Q.Left, ',', Q.Top, ' ', P.Width - Q.Width, ' ', P.Height - Q.Height);
  P.BevelOuter := bvNone;
  P.Padding.SetBounds(1, 2, 3, 4);
  WriteLn(Q.Left, ',', Q.Top, ' ', P.Width - Q.Width, ' ', P.Height - Q.Height);
  P.Caption := 'A panel';
  P.VerticalAlignment := taAlignBottom;
  P.Alignment := taLeftJustify;
  P.ShowCaption := False;
  P.ParentBackground := False;
  WriteLn(P.Caption, ' ', Ord(P.VerticalAlignment), ' ', Ord(P.Alignment), ' ', P.ShowCaption, ' ', P.ParentBackground, ' ',
    P.FullRepaint, ' ', Ord(P.BevelOuter), ' ', Ord(P.BevelInner), ' ', P.BevelWidth, ' ', P.BorderWidth, ' ',
    Ord(P.BorderStyle), ' ', P.Padding.Bottom);

  { a button }
  WriteLn(B.Default, ' ', B.Cancel, ' ', B.ImageIndex, ' ', B.WordWrap, ' ', B.ModalResult);
  B.Default := True;
  B2.Cancel := True;
  B2.ModalResult := mrCancel;
  B.WordWrap := True;
  B.ImageIndex := 2;
  WriteLn(B.Default, ' ', B2.Cancel, ' ', B.ImageIndex, ' ', B.WordWrap, ' ', B2.ModalResult);
  B2.Default := True;
  WriteLn('one default: ', B.Default, ' ', B2.Default);

  { a check box, a radio button }
  WriteLn(Ord(C.Alignment), ' ', C.WordWrap, ' ', Ord(R.Alignment));
  C.Alignment := taLeftJustify;
  C.WordWrap := True;
  R.Alignment := taLeftJustify;
  WriteLn(Ord(C.Alignment), ' ', C.WordWrap, ' ', Ord(R.Alignment));

  { buttons with pictures }
  Bit.Kind := bkCancel;
  WriteLn(Bit.Caption, ' ', Bit.ModalResult, ' ', Bit.Cancel, ' ', Bit.Default, ' ', Ord(Bit.Kind));
  Bit.ModalResult := mrNone;
  Say('no picture yet', Bit.Glyph.Empty);
  Bmp := TBitmap.Create;
  Bmp.Width := 32;
  Bmp.Height := 16;
  Bmp.Canvas.Brush.Color := clFuchsia;
  Bmp.Canvas.FillRect(Rect(0, 0, 32, 16));
  Bmp.Canvas.Brush.Color := clBlue;
  Bmp.Canvas.FillRect(Rect(4, 4, 12, 12));
  Bit.Glyph := Bmp;
  Bit.NumGlyphs := 2;
  S1.Glyph.Assign(Bmp);
  Bmp.Free;
  WriteLn(Bit.Glyph.Width, 'x', Bit.Glyph.Height, ' ', Bit.NumGlyphs, ' ', Bit.Margin, ' ', Bit.Spacing, ' ', Ord(Bit.Layout));
  Bit.Layout := blGlyphTop;
  Bit.Margin := 5;
  Bit.Spacing := 0;
  WriteLn(Bit.Margin, ' ', Bit.Spacing, ' ', Ord(Bit.Layout));
  S1.Caption := 'One';
  S1.GroupIndex := 1;
  S2.GroupIndex := 1;
  S1.Down := True;
  S2.Click;
  WriteLn(S1.Caption, ' ', S1.GroupIndex, ' ', S1.Down, ' ', S2.Down, ' ', S1.AllowAllUp, ' ', S1.Flat);
  S1.Flat := True;
  S1.Down := True;
  WriteLn(S1.Down, ' ', S2.Down, ' ', S1.Flat);
  Close;
end;

function Put(X: TControl; const AName: string; ALeft, ATop, AWidth, AHeight: Integer): TControl;
begin
  X.Name := AName;
  X.Parent := Main;
  X.SetBounds(ALeft, ATop, AWidth, AHeight);
  Result := X;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(100, 100, 420, 320);
  L := TLabel(Put(TLabel.Create(Main), 'L', 8, 8, 20, 17));
  L.Caption := 'A label';
  E := TEdit(Put(TEdit.Create(Main), 'E', 220, 8, 100, 23));
  P := TPanel(Put(TPanel.Create(Main), 'P', 8, 80, 200, 80));
  Q := TPanel(Put(TPanel.Create(Main), 'Q', 0, 0, 20, 20));
  Q.Parent := P;
  Q.Align := alClient;
  B := TButton(Put(TButton.Create(Main), 'B', 220, 40, 80, 40));
  B.Caption := 'Two words';
  B2 := TButton(Put(TButton.Create(Main), 'B2', 310, 40, 80, 40));
  B2.Caption := 'Leave';
  C := TCheckBox(Put(TCheckBox.Create(Main), 'C', 220, 90, 100, 40));
  C.Caption := 'A longer text of a check box';
  R := TRadioButton(Put(TRadioButton.Create(Main), 'R', 220, 134, 100, 17));
  R.Caption := 'A radio';
  Bit := TBitBtn(Put(TBitBtn.Create(Main), 'Bit', 8, 170, 90, 50));
  S1 := TSpeedButton(Put(TSpeedButton.Create(Main), 'S1', 110, 170, 60, 30));
  S2 := TSpeedButton(Put(TSpeedButton.Create(Main), 'S2', 172, 170, 60, 30));
  S2.OnClick := Main.Clicked;
  Ticker := TTimer.Create(Main);
  Ticker.Interval := 50;
  Ticker.OnTimer := Main.Go;
  Main.Show;
  Application.Run;
end.
