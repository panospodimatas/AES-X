program natedits;
{ inject: wait:900;nclickw:60,20;wait:200;ntype:Hello;wait:200;nkey:24,0,4700;ntype:>;wait:200;nkey:09,0,0F09;ntype:12a3;wait:200;nkey:5A,4,2C1A;wait:200;nclickw:60,130;wait:200;nkey:23,4,4F00;ntype:end;nkey:0D,0,1C0D;ntype:x;wait:300;nkey:41,4,1E01;wait:200;wshot:natedits.png;nkey:5A,4,2C1A;wait:200;clickw:300,20;type:Zed;wait:300;nkey:09,1,0F09;nkey:09,1,0F09;ntype:7;nchar:1F600;nchar:3B1;wait:300;close }
{ Windows's own edit fields and memos (elsewhere AESXCL's): typed into with the keys and the mouse; masks, NumbersOnly,
  CharCase, OnKeyPress and Undo as before }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Spin, Mask, Forms;

type
  TMain = class(TForm)
    procedure Changed(Sender: TObject);
    procedure Key(Sender: TObject; var Key: Char);
    procedure Enter(Sender: TObject);
  end;

var
  Main: TMain;
  Name_, Num, Up, Pass, Hint_, Off, Red: TEdit;
  Memo, Long: TMemo;
  Spin: TSpinEdit;
  Box: TScrollBox;
  In_: TEdit;
  Mask: TMaskEdit;
  Changes: Integer;

procedure TMain.Changed(Sender: TObject);
begin
  Inc(Changes);
end;

procedure TMain.Key(Sender: TObject; var Key: Char);
begin
  if Key = 'l' then
    Key := 'L';
end;

procedure TMain.Enter(Sender: TObject);
begin
  WriteLn('enter ', (Sender as TComponent).Name);
end;

function Edit(const AName: string; X, Y, W: Integer): TEdit;
begin
  Result := TEdit.Create(Main);
  Result.Parent := Main;
  Result.Name := AName;
  Result.SetBounds(X, Y, W, 23);
  Result.Text := '';
  Result.OnEnter := Main.Enter;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Edits';
  Main.ClientWidth := 420;
  Main.ClientHeight := 330;
  Name_ := Edit('Name_', 10, 10, 180);
  Name_.OnChange := Main.Changed;
  Name_.OnKeyPress := Main.Key;
  Num := Edit('Num', 10, 40, 180);
  Num.NumbersOnly := True;
  Num.Alignment := taRightJustify;
  Up := Edit('Up', 210, 10, 180);
  Up.CharCase := ecUpperCase;
  Pass := Edit('Pass', 210, 40, 180);
  Pass.PasswordChar := '*';
  Pass.Text := 'secret';
  Hint_ := Edit('Hint_', 10, 70, 180);
  Hint_.TextHint := 'a hint';
  Off := Edit('Off', 210, 70, 85);
  Off.Text := 'off';
  Off.Enabled := False;
  Red := Edit('Red', 305, 70, 85);
  Red.Text := 'red';
  Red.Font.Color := clRed;
  Red.Color := clYellow;
  Red.Font.Style := [fsBold];
  Memo := TMemo.Create(Main);
  Memo.Parent := Main;
  Memo.Name := 'Memo';
  Memo.SetBounds(10, 100, 180, 100);
  Memo.ScrollBars := ssVertical;
  Memo.Text := 'one' + LineEnding + 'two, a line that is longer than the memo is wide' + LineEnding + 'Ελληνικά é 三';
  Memo.OnEnter := Main.Enter;
  Long := TMemo.Create(Main);
  Long.Parent := Main;
  Long.SetBounds(210, 100, 180, 100);
  Long.ScrollBars := ssBoth;
  Long.WordWrap := False;
  Long.ReadOnly := True;
  Long.Text := 'read only, not wrapped, with both of its scroll bars' + LineEnding + '2';
  Spin := TSpinEdit.Create(Main);
  Spin.Parent := Main;
  Spin.SetBounds(10, 210, 80, 24);
  Spin.Value := 42;
  Mask := TMaskEdit.Create(Main);
  Mask.Parent := Main;
  Mask.SetBounds(100, 210, 90, 24);
  Mask.EditMask := '000-000;1;_';
  Mask.Text := '123-456';
  Box := TScrollBox.Create(Main);
  Box.Parent := Main;
  Box.SetBounds(210, 210, 180, 80);
  In_ := TEdit.Create(Main);
  In_.Parent := Box;
  In_.SetBounds(20, 60, 140, 23);
  In_.Text := 'half in its box';
  Application.Run;
  WriteLn('[', Name_.Text, '] [', Num.Text, '] [', Up.Text, '] [', Pass.Text, ']');
  Write('[', StringReplace(StringReplace(Memo.Text, #13, '', [rfReplaceAll]), #10, '|', [rfReplaceAll]), '] ');
  WriteLn(Memo.SelStart, ' ', Memo.SelLength, ' changed ', Changes);
end.
