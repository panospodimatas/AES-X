program Runtime;
{ A13 V7: controls made, placed, moved and freed while the program runs, no .xfm (Delphi's way) }

uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, ExtCtrls, ComCtrls, Forms;

type
  TTile = class(TButton)
  private
    FGone: Boolean;
  public
    Number: Integer;
    destructor Destroy; override;
    procedure Click; override;
  end;

  TMain = class(TForm)
    Log: TMemo;
    Side: TPanel;
    Tiles: array[0..2] of TTile;
    procedure Pressed(Sender: TObject);
    procedure Bye(Sender: TObject);
    procedure Typed(Sender: TObject);
    procedure Pages;
    procedure Holders;
    constructor Create(AOwner: TComponent); override;
  end;

var
  Main: TMain;

destructor TTile.Destroy;
begin
  FGone := True;
  WriteLn('tile ', Number, ' goes');
  inherited Destroy;
end;

procedure TTile.Click;
begin
  Write('tile ', Number, ': ');
  inherited Click;
end;

procedure TMain.Pressed(Sender: TObject);
begin
  WriteLn('pressed ', (Sender as TButton).Caption, ' on ', TControl(Sender).Parent.ClassName);
end;

procedure TMain.Bye(Sender: TObject);
begin
  WriteLn('freed in its own click');
  Sender.Free;
end;

procedure TMain.Typed(Sender: TObject);
begin
  WriteLn('typed ', TEdit(Sender).Text);
end;

procedure Place(const What: string; C: TControl);
begin
  WriteLn(What, ': ', C.Left, ' ', C.Top, ' ', C.Width, ' ', C.Height);
end;

{ a page control and its pages, both made here }
procedure TMain.Pages;
var
  PC: TPageControl;
  S: array[0..2] of TTabSheet;
  I: Integer;
  B: TTile;
begin
  PC := TPageControl.Create(Self);
  PC.Parent := Self;
  PC.SetBounds(0, 0, 200, 150);
  WriteLn(PC.PageCount, ' pages, ', PC.ActivePage = nil);
  for I := 0 to 2 do
  begin
    S[I] := TTabSheet.Create(PC);
    S[I].Caption := 'Page ' + IntToStr(I);
    WriteLn(S[I].PageIndex);
    S[I].PageControl := PC;
  end;
  WriteLn(PC.PageCount, ' ', S[2].PageIndex, ' ', PC.Pages[1] = S[1], ' ', PC.Pages[1].Caption, ' ', PC.ActivePage = S[0]);
  B := TTile.Create(Self);
  B.Number := 5;
  B.Parent := S[1];
  PC.ActivePage := S[1];
  WriteLn(PC.ActivePageIndex, ' ', B.Parent = S[1], ' ', S[1].ControlCount, ' ', PC.ControlCount);
  { on a page control: on its page that shows }
  B.Parent := PC;
  WriteLn(B.Parent.ClassName, ' ', TTabSheet(B.Parent).PageIndex);
  PC.SelectNextPage(True);
  WriteLn(PC.ActivePage.Caption);
  S[2].Free;
  WriteLn(PC.PageCount, ' ', PC.ActivePageIndex);
  S[0].PageControl := nil;
  WriteLn(PC.PageCount, ' ', S[1].PageIndex, ' ', PC.ActivePage.Caption, ' ', S[0].Caption);
  PC.Free;
  WriteLn(ControlCount);
end;

procedure TMain.Holders;

  procedure OnIt(P: TWinControl);
  var
    B: TButton;
  begin
    P.Parent := Self;
    P.SetBounds(10, 10, 200, 150);
    B := TButton.Create(P);
    try
      B.Parent := P;
      B.SetBounds(5, 6, 70, 20);
      WriteLn(P.ClassName, ' ', P.ControlCount, ' ', B.Parent = P, ' ', B.Left);
    except
      on E: Exception do
        WriteLn(E.Message);
    end;
    P.Free;
  end;

begin
  OnIt(TPanel.Create(Self));
  OnIt(TGroupBox.Create(Self));
  OnIt(TScrollBox.Create(Self));
  OnIt(TTabControl.Create(Self));
  OnIt(TListBox.Create(Self));
  WriteLn(ControlCount, ' ', ComponentCount);
end;

constructor TMain.Create(AOwner: TComponent);
var
  I: Integer;
  E: TEdit;
  L: TLabel;
  B: TButton;
  P: TPaintBox;
  R: TRect;
  Loose: TButton;
  Bar: TScrollBar;
  Ln: TLine;
  C: TControl;
begin
  inherited Create(AOwner);
  Caption := 'Made as it runs';
  SetBounds(40, 50, 400, 300);
  ClientWidth := 400;
  ClientHeight := 300;
  WriteLn(ControlCount, ' controls, ', ComponentCount, ' components, ', ClientWidth, ' x ', ClientHeight);

  Holders;
  Pages;

  Side := TPanel.Create(Self);
  Side.Parent := Self;
  Side.Width := 100;
  Side.Align := alLeft;
  Place('side', Side);
  WriteLn(Side.Align = alLeft, ' ', Side.Parent = Self, ' ', Side.Owner = Self);

  { its members before its Parent, and after }
  for I := 0 to 2 do
  begin
    Tiles[I] := TTile.Create(Self);
    Tiles[I].Number := I;
    Tiles[I].Caption := 'Tile ' + IntToStr(I);
    Tiles[I].SetBounds(10, 10 + 30 * I, 80, 25);
    Tiles[I].OnClick := Pressed;
    WriteLn(Tiles[I].Parent = nil, ' ', Tiles[I].HasParent);
    Tiles[I].Parent := Side;
  end;
  Place('tile 2', Tiles[2]);
  Tiles[2].Left := 15;
  Tiles[2].Height := 40;
  Place('tile 2', Tiles[2]);
  Tiles[1].Click;
  WriteLn(ControlCount, ' on the form, ', Side.ControlCount, ' on the panel: ', TButton(Side.Controls[1]).Caption);
  WriteLn(ContainsControl(Tiles[0]), ' ', Side.ContainsControl(Side), ' ', Tiles[0].ContainsControl(Side));

  E := TEdit.Create(Self);
  E.Name := 'Entry';
  E.Parent := Self;
  E.OnChange := Typed;
  E.BoundsRect := Rect(110, 10, 210, 33);
  E.Text := 'hello';
  R := E.BoundsRect;
  WriteLn(R.Left, ' ', R.Top, ' ', R.Right, ' ', R.Bottom, ' ', E.TabStop, ' ', (FindComponent('Entry') = E));
  E.Hint := 'a word';
  E.Cursor := crHandPoint;
  E.Anchors := [akLeft, akTop, akRight];
  WriteLn(E.Hint, ' ', E.Cursor, ' ', akRight in E.Anchors, ' ', akBottom in E.Anchors);
  E.Enabled := False;
  E.Visible := False;
  WriteLn(E.Enabled, ' ', E.Visible);
  E.Show;
  WriteLn(E.Visible);

  { its font its Parent's, until it has its own }
  L := TLabel.Create(Self);
  L.Parent := Self;
  L.Caption := 'Big';
  L.Left := 110;
  L.Top := 50;
  WriteLn(L.ParentFont, ' ', L.ParentColor);
  L.Font.Size := 18;
  L.Font.Style := [fsBold, fsItalic];
  L.Font.Color := clRed;
  L.Color := clYellow;
  WriteLn(L.Font.Size, ' ', fsBold in L.Font.Style, ' ', fsUnderline in L.Font.Style, ' ', L.Font.Color = clRed, ' ', L.Color = clYellow, ' ', L.ParentFont, ' ', L.ParentColor);
  Tiles[0].Font := L.Font;
  WriteLn(Tiles[0].Font.Size, ' ', Tiles[1].Font.Size = 18);
  L.ParentFont := True;
  WriteLn(L.ParentFont, ' ', L.Font.Size = 18);

  { a paint box drawn on at once, its size its own }
  P := TPaintBox.Create(Self);
  P.Parent := Self;
  P.SetBounds(110, 90, 300, 150);
  P.Canvas.Pixels[290, 140] := clBlue;
  WriteLn(P.Width, ' ', P.Canvas.Pixels[290, 140] = clBlue);

  Bar := TScrollBar.Create(Self);
  Bar.Parent := Self;
  Bar.SetBounds(110, 250, 150, 17);
  Bar.Max := 10;
  Bar.Position := 4;
  Ln := TLine.Create(Self);
  Ln.Parent := Self;
  Ln.X1 := 300;
  Ln.Y1 := 20;
  Ln.X2 := 280;
  Ln.Y2 := 80;
  Place('line', Ln);
  WriteLn(Bar.Position, ' ', Ln is TGraphicControl, ' ', Bar is TWinControl);

  { to another Parent, to none, and freed }
  Tiles[2].Parent := Self;
  WriteLn(Side.ControlCount, ' ', Tiles[2].Parent.ClassName);
  Tiles[2].Parent := nil;
  WriteLn(ControlCount, ' ', Tiles[2].HasParent, ' ', Tiles[2].Caption);
  Tiles[2].Free;
  B := TButton.Create(nil);
  B.Parent := Self;
  B.OnClick := Bye;
  I := ControlCount;
  B.Click;
  WriteLn(I - ControlCount, ' less');
  try
    B := TButton.Create(Self);
    B.Parent := E;
  except
    on X: Exception do
      WriteLn(X.ClassName, ': ', X.Message);
  end;
  B.Free;

  { what is on it goes with it }
  Side.Free;
  Side := nil;
  WriteLn(ControlCount, ' controls, ', ComponentCount, ' components');
  for I := 0 to ControlCount - 1 do
  begin
    C := Controls[I];
    Write(C.ClassName, ' ');
  end;
  WriteLn;
  { one with no owner goes with the form it is on }
  Tiles[0] := TTile.Create(nil);
  Tiles[0].Number := 9;
  Tiles[0].Parent := Self;
  { and one on no form, with its owner }
  Loose := TTile.Create(Self);
  TTile(Loose).Number := 8;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Application.Run;
end.
