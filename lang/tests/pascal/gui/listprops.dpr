{ hidden: 5000 }
{ the everyday properties of edits, memos, list boxes and combo boxes, set and read back }
program listprops;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, CheckLst;

type
  TMain = class(TForm)
    procedure Go(Sender: TObject);
    procedure Changed(Sender: TObject);
  end;

var
  Main: TMain;
  Ticker: TTimer;
  E: TEdit;
  M: TMemo;
  L: TListBox;
  C: TComboBox;
  K: TCheckListBox;

function Put(X: TControl; const AName: string; ALeft, ATop, AWidth, AHeight: Integer): TControl;
begin
  X.Name := AName;
  X.Parent := Main;
  X.SetBounds(ALeft, ATop, AWidth, AHeight);
  Result := X;
end;

procedure TMain.Changed(Sender: TObject);
begin
  WriteLn(TComponent(Sender).Name, ' changed to ', TEdit(Sender).Text);
end;

function Items(X: TListBox): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to X.Count - 1 do
    if X.Selected[I] then
      Result := Result + '[' + X.Items[I] + ']'
    else
      Result := Result + ' ' + X.Items[I];
end;

procedure TMain.Go(Sender: TObject);
var
  I: Integer;
  R: TRect;
begin
  Ticker.Enabled := False;
  { an edit }
  WriteLn(Ord(E.Alignment), ' ', E.AutoSelect, ' ', Ord(E.CharCase), ' ', E.NumbersOnly, ' ', Ord(E.BorderStyle), ' ', E.HideSelection);
  E.OnChange := Changed;
  E.Text := 'Abc déf ωμέγα';
  E.CharCase := ecUpperCase;
  WriteLn(E.Text);
  E.SelStart := 3;
  E.SelText := ' xyz';
  WriteLn(E.Text, ' ', E.SelStart);
  E.CharCase := ecLowerCase;
  WriteLn(E.Text);
  E.CharCase := ecNormal;
  E.Alignment := taRightJustify;
  E.AutoSelect := False;
  E.NumbersOnly := True;
  E.BorderStyle := bsNone;
  WriteLn(Ord(E.Alignment), ' ', E.AutoSelect, ' ', Ord(E.CharCase), ' ', E.NumbersOnly, ' ', Ord(E.BorderStyle));

  { a memo }
  WriteLn(Ord(M.ScrollBars), ' ', M.WantReturns, ' ', M.WantTabs, ' ', Ord(M.BorderStyle));
  M.ScrollBars := ssVertical;
  M.WantReturns := False;
  M.WantTabs := True;
  M.BorderStyle := bsNone;
  WriteLn(Ord(M.ScrollBars), ' ', M.WantReturns, ' ', M.WantTabs, ' ', Ord(M.BorderStyle));
  M.Lines.Text := 'one'#10'zwölf'#10'three';
  M.CaretPos := Point(2, 1);
  M.SelText := '*';
  WriteLn(M.Lines[1], ' ', M.CaretPos.X, ',', M.CaretPos.Y);
  M.CaretPos := Point(99, 2);
  WriteLn(M.CaretPos.X, ',', M.CaretPos.Y);

  { a list box }
  WriteLn(L.MultiSelect, ' ', L.ExtendedSelect, ' ', L.Sorted, ' ', L.Columns, ' ', L.SelCount, ' ', L.TopIndex, ' ',
    Ord(L.Style), ' ', Ord(L.BorderStyle), ' ', L.AutoComplete, ' ', L.Count);
  L.ItemIndex := 1;
  WriteLn(Items(L), ' ', L.ItemIndex);
  L.Sorted := True;
  L.AddItem('delta', nil);
  WriteLn(Items(L), ' ', L.Sorted);
  L.MultiSelect := True;
  L.Selected[0] := True;
  L.Selected[2] := True;
  WriteLn(Items(L), ' ', L.SelCount);
  L.DeleteSelected;
  WriteLn(Items(L), ' ', L.SelCount);
  L.SelectAll;
  WriteLn(Items(L), ' ', L.SelCount);
  L.ClearSelection;
  WriteLn(Items(L), ' ', L.SelCount);
  L.Sorted := False;
  L.Items.Clear;
  for I := 1 to 20 do
    L.Items.Add('item ' + IntToStr(I));
  L.ItemHeight := 20;
  L.TopIndex := 5;
  WriteLn(L.ItemAtPos(Point(5, 25), True), ' ', L.ItemAtPos(Point(5, 25), False), ' ', L.TopIndex);
  R := L.ItemRect(6);
  WriteLn(R.Top, ' ', R.Bottom - R.Top);
  { 4 of 20 pixels in 84, one less over the scroll bar }
  L.Columns := 2;
  L.TopIndex := 0;
  R := L.ItemRect(4);
  WriteLn(L.Columns, ' ', R.Left, ',', R.Top, ' ', R.Right - R.Left, ' ', L.ItemAtPos(Point(70, 25), True));
  try
    WriteLn(L.Selected[20]);
  except
    on X: Exception do
      WriteLn(X.ClassName);
  end;

  { a combo box }
  WriteLn(Ord(C.Style), ' ', C.Sorted, ' ', C.DropDownCount, ' ', C.MaxLength, ' ', Ord(C.CharCase), ' ', C.DroppedDown, ' ',
    C.AutoComplete, ' ', C.AutoDropDown, ' ', C.TextHint, '.');
  C.Text := 'pear';
  WriteLn(C.ItemIndex);
  C.Style := csDropDownList;
  WriteLn(Ord(C.Style), ' ', C.Text, ' ', C.ItemIndex);
  C.Style := csOwnerDrawFixed;
  C.ItemIndex := 0;
  WriteLn(Ord(C.Style), ' ', C.Text, ' ', C.ItemIndex);
  C.Style := csDropDown;
  WriteLn(Ord(C.Style), ' ', C.Text, ' ', C.ItemIndex);
  C.CharCase := ecUpperCase;
  C.SelStart := 1;
  C.SelLength := 2;
  WriteLn(C.Text, ' ', C.SelText);
  C.Sorted := True;
  C.DropDownCount := 3;
  C.MaxLength := 10;
  C.TextHint := 'a fruit';
  C.AutoComplete := False;
  WriteLn(C.Items[0], ' ', C.Sorted, ' ', C.DropDownCount, ' ', C.MaxLength, ' ', C.TextHint, ' ', C.AutoComplete, ' ', C.ItemCount);

  { a check list box }
  K.Checked[0] := True;
  K.State[1] := cbGrayed;
  K.ItemEnabled[2] := False;
  K.Header[3] := True;
  for I := 0 to K.Count - 1 do
    Write(K.Checked[I], ' ', Ord(K.State[I]), ' ', K.ItemEnabled[I], ' ', K.Header[I], '; ');
  WriteLn;
  K.CheckAll(cbChecked, True, False);
  for I := 0 to K.Count - 1 do
    Write(Ord(K.State[I]), ' ');
  WriteLn(K.AllowGrayed);
  K.Sorted := True;
  for I := 0 to K.Count - 1 do
    Write(K.Items[I], ' ', Ord(K.State[I]), ' ');
  WriteLn;
  Close;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(100, 100, 420, 320);
  E := TEdit(Put(TEdit.Create(Main), 'E', 8, 8, 150, 23));
  M := TMemo(Put(TMemo.Create(Main), 'M', 8, 40, 150, 80));
  L := TListBox(Put(TListBox.Create(Main), 'L', 170, 8, 104, 84));
  L.Items.Text := 'gamma'#10'alpha'#10'beta';
  C := TComboBox(Put(TComboBox.Create(Main), 'C', 290, 8, 110, 23));
  C.Items.Text := 'plum'#10'pear'#10'apple';
  K := TCheckListBox(Put(TCheckListBox.Create(Main), 'K', 290, 40, 110, 84));
  K.Items.Text := 'one'#10'two'#10'three'#10'four';
  Ticker := TTimer.Create(Main);
  Ticker.Interval := 50;
  Ticker.OnTimer := Main.Go;
  Main.Show;
  Application.Run;
end.
