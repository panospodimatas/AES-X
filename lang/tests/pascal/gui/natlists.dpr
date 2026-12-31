program natlists;
{ inject: wait:900;nclickw:40,30;wait:200;nkey:28,0,5000;wait:200;ntype:t;wait:200;nclickw:150,30;wait:150;nkey:28,0,5000;nkey:20,0,3920;wait:200;nclickw:290,30;wait:200;nclickw:262,30;wait:200;nkey:20,0,3920;wait:200;nclickw:40,150;wait:200;nkey:28,0,5000;nkey:0D,0,1C0D;wait:300;nkey:28,0,5000;wait:200;nclickw:190,150;wait:200;nkey:28,0,5000;wait:200;nkey:1B,0,011B;wait:200;nclickw:130,190;wait:100;ntype:th;wait:200;nkey:28,0,5000;wait:200;nkey:73,0,3E00;wait:200;nkey:28,0,5000;nkey:0D,0,1C0D;wait:300;wshot:natlists.png;close }
{ Windows's own list boxes and combo boxes (elsewhere AESXCL's): chosen in with the mouse and the keys }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, CheckLst, Forms;

type
  TMain = class(TForm)
    procedure Click_(Sender: TObject);
    procedure Check(Sender: TObject);
    procedure Change(Sender: TObject);
    procedure Select(Sender: TObject);
    procedure Drop(Sender: TObject);
    procedure Up(Sender: TObject);
    procedure Draw(Control: TWinControl; Index: Integer; ARect: TRect; State: TOwnerDrawState);
  end;

var
  Main: TMain;
  One, Many, Own, Cols: TListBox;
  Checks: TCheckListBox;
  Fixed, Off, Typed: TComboBox;
  Colors: TColorBox;
  I: Integer;

function Chosen(L: TListBox): string;
var
  K: Integer;
begin
  Result := '';
  for K := 0 to L.Items.Count - 1 do
    if L.Selected[K] then
      Result := Result + ' ' + IntToStr(K);
end;

procedure TMain.Click_(Sender: TObject);
begin
  WriteLn('click ', (Sender as TComponent).Name, ' ', TListBox(Sender).ItemIndex, ':', Chosen(TListBox(Sender)));
end;

procedure TMain.Check(Sender: TObject);
begin
  WriteLn('check ', Checks.ItemIndex, ' ', Checks.Checked[Checks.ItemIndex]);
end;

procedure TMain.Change(Sender: TObject);
begin
  WriteLn('change ', (Sender as TComponent).Name, ' "', TComboBox(Sender).Text, '" ', TComboBox(Sender).ItemIndex);
end;

procedure TMain.Select(Sender: TObject);
begin
  WriteLn('select ', (Sender as TComponent).Name, ' ', TComboBox(Sender).ItemIndex);
end;

procedure TMain.Drop(Sender: TObject);
begin
  WriteLn('drop ', (Sender as TComponent).Name);
end;

procedure TMain.Up(Sender: TObject);
begin
  WriteLn('up ', (Sender as TComponent).Name, ' ', TComboBox(Sender).ItemIndex);
end;

procedure TMain.Draw(Control: TWinControl; Index: Integer; ARect: TRect; State: TOwnerDrawState);
begin
  if odSelected in State then
    Own.Canvas.Brush.Color := clNavy
  else if Odd(Index) then
    Own.Canvas.Brush.Color := clYellow
  else
    Own.Canvas.Brush.Color := clWhite;
  Own.Canvas.FillRect(ARect);
  if odSelected in State then
    Own.Canvas.Font.Color := clWhite
  else
    Own.Canvas.Font.Color := clRed;
  Own.Canvas.TextOut(ARect.Left + 10, ARect.Top + 1, 'own ' + IntToStr(Index));
end;

procedure Fill(L: TStrings);
begin
  L.Add('one');
  L.Add('two');
  L.Add('three');
  L.Add('four');
  L.Add('Ελληνικά é');
  L.Add('six & more');
end;

function List(const AName: string; X, Y: Integer): TListBox;
begin
  Result := TListBox.Create(Main);
  Result.Parent := Main;
  Result.Name := AName;
  Result.SetBounds(X, Y, 100, 110);
  Fill(Result.Items);
  Result.OnClick := Main.Click_;
end;

function Combo(const AName: string; X, Y: Integer; AStyle: TComboBoxStyle): TComboBox;
begin
  Result := TComboBox.Create(Main);
  Result.Parent := Main;
  Result.Name := AName;
  Result.Text := '';
  Result.Style := AStyle;
  Result.SetBounds(X, Y, 130, 24);
  Fill(Result.Items);
  Result.OnChange := Main.Change;
  Result.OnSelect := Main.Select;
  Result.OnDropDown := Main.Drop;
  Result.OnCloseUp := Main.Up;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Lists';
  Main.ClientWidth := 480;
  Main.ClientHeight := 340;
  One := List('One', 10, 10);
  Many := List('Many', 125, 10);
  Many.MultiSelect := True;
  Checks := TCheckListBox.Create(Main);
  Checks.Parent := Main;
  Checks.Name := 'Checks';
  Checks.SetBounds(250, 10, 100, 110);
  Fill(Checks.Items);
  Checks.Checked[2] := True;
  Checks.OnClick := Main.Click_;
  Checks.OnClickCheck := Main.Check;
  Own := List('Own', 365, 10);
  Own.Style := lbOwnerDrawFixed;
  Own.OnDrawItem := Main.Draw;
  Own.ItemIndex := 2;
  Fixed := Combo('Fixed', 10, 140, csDropDownList);
  Off := Combo('Off', 160, 140, csDropDownList);
  Off.ItemIndex := 1;
  Typed := Combo('Typed', 10, 180, csDropDown);
  Colors := TColorBox.Create(Main);
  Colors.Parent := Main;
  Colors.SetBounds(160, 180, 130, 24);
  Colors.Selected := clRed;
  Cols := List('Cols', 10, 220);
  Cols.Width := 220;
  Cols.Columns := 2;
  Cols.Height := 60;
  for I := 1 to 30 do
    Own.Items.Add('row ' + IntToStr(I));
  Main.ActiveControl := One;
  Application.Run;
  WriteLn(One.ItemIndex, Chosen(Many), ' ', Checks.ItemIndex, ' ', Fixed.ItemIndex, ' ', Off.ItemIndex, ' "', Typed.Text, '"');
end.
