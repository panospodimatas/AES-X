program UndoInput;
{ inject: wait:60000 }
{ Undo of the edits, a memo and a combo box, as the user's keys and Ctrl+Z have it; the keys are the program's own here
  (AESXCL's ax_send_key: one is handled a round) }
uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, ActnList, StdActns, Forms;

procedure ax_send_key(Key: Word; Shift: Integer; Ch: Cardinal); cdecl; external;

type
  TMain = class(TForm)
  public
    Edit: TEdit;
    Memo: TMemo;
    Combo: TComboBox;
    Undo: TEditUndo;
    procedure Changed(Sender: TObject);
  end;

procedure TMain.Changed(Sender: TObject);
begin
  Write('*');
end;

procedure Keys(const S: string);
var
  I: Integer;
begin
  { '<' Backspace, '>' Delete, '[' Left, ']' Right, '^' Ctrl+Z, '|' Return }
  for I := 1 to Length(S) do
  begin
    case S[I] of
      '<': ax_send_key($0E08, 0, 0);
      '>': ax_send_key($5300, 0, 0);
      '[': ax_send_key($4B00, 0, 0);
      ']': ax_send_key($4D00, 0, 0);
      '^': ax_send_key($2C1A, 4, 0);
      '|': ax_send_key($1C0D, 0, 0);
    else
      ax_send_key(Ord(S[I]), 0, 0);
    end;
    Application.HandleMessage;
    Application.ProcessMessages;
  end;
end;

procedure Show(const What: string; E: TEdit); overload;
begin
  WriteLn(' ', What, ': "', StringReplace(E.Text, #13#10, '/', [rfReplaceAll]), '" ', E.SelStart, ',', E.SelLength, ' ', E.CanUndo);
end;

procedure Show(const What: string; E: TMemo); overload;
begin
  WriteLn(' ', What, ': "', StringReplace(E.Text, #13#10, '/', [rfReplaceAll]), '" ', E.SelStart, ',', E.SelLength, ' ', E.CanUndo);
end;

var
  Main: TMain;
  E: TEdit;
begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Edit := TEdit.Create(Main);
  Main.Edit.Parent := Main;
  Main.Edit.SetBounds(10, 10, 150, 22);
  Main.Memo := TMemo.Create(Main);
  Main.Memo.Parent := Main;
  Main.Memo.SetBounds(10, 40, 200, 80);
  Main.Combo := TComboBox.Create(Main);
  Main.Combo.Parent := Main;
  Main.Combo.SetBounds(10, 130, 150, 22);
  Main.Combo.Items.CommaText := 'one,two,three';
  Main.Combo.AutoComplete := False;
  Main.Undo := TEditUndo.Create(Main);
  Main.Show;
  Main.Edit.SetFocus;
  Application.ProcessMessages;
  E := Main.Edit;
  E.OnChange := Main.Changed;
  Show('new', E);
  Keys('abc');
  Show('typed', E);
  Keys('^');
  Show('undone', E);
  Keys('^');
  Show('back', E);
  Keys(']d');
  Show('one more', E);
  Keys('^');
  Show('it alone', E);
  E.Text := 'aaaa';
  Show('set', E);
  E.SelStart := 2;
  Keys('aa');
  Show('in the same letters', E);
  Keys('^');
  Show('undone', E);
  E.Text := 'one two three';
  E.SelStart := 7;
  Keys('<<');
  Keys('<');
  Show('deleted', E);
  Keys('>>');
  Show('and after it', E);
  E.Undo;
  Show('Undo', E);
  E.SelStart := 0;
  E.SelLength := 3;
  Keys('ten');
  Show('over the selection', E);
  E.Undo;
  Show('Undo', E);
  E.SelStart := 4;
  Keys('x[y');
  Show('two places', E);
  E.Undo;
  Show('the last', E);
  E.SelStart := 0;
  E.SelLength := 4;
  Keys('z');
  E.ClearUndo;
  Show('ClearUndo', E);
  Keys('q');
  E.SelText := 'program';
  Show('SelText', E);
  Keys('w');
  E.ReadOnly := True;
  Show('ReadOnly', E);
  E.Undo;
  Show('Undo', E);
  E.ReadOnly := False;
  E.CharCase := ecUpperCase;
  Keys('hi');
  Show('capitals', E);
  E.Undo;
  Show('Undo', E);
  { more than ASCII: a letter's bytes are kept together }
  E.CharCase := ecNormal;
  E.Text := 'αβγ';
  E.SelStart := 1;
  Keys('>');
  WriteLn(' ', E.Text = 'αγ');
  E.Undo;
  WriteLn(' ', E.Text = 'αβγ', ' ', E.SelStart, ',', E.SelLength);

  Main.Memo.SetFocus;
  Main.Memo.Text := 'first' + LineEnding + 'second';
  Main.Memo.SelStart := 2;
  Keys('|new|');
  Show('memo', Main.Memo);
  Main.Undo.UpdateTarget(Main.Memo);
  WriteLn(' action ', Main.Undo.Enabled);
  Main.Undo.ExecuteTarget(Main.Memo);
  Show('its action', Main.Memo);
  Main.Memo.Lines.Add('third');
  Show('a line added', Main.Memo);
  Main.Undo.UpdateTarget(Main.Memo);
  WriteLn(' action ', Main.Undo.Enabled);

  Main.Combo.SetFocus;
  Keys('two');
  WriteLn(Main.Combo.Text, ' ', Main.Combo.ItemIndex);
  Keys('x');
  WriteLn(Main.Combo.Text, ' ', Main.Combo.ItemIndex);
  Keys('^');
  WriteLn('"', Main.Combo.Text, '" ', Main.Combo.ItemIndex);
  Keys('^');
  WriteLn(Main.Combo.Text, ' ', Main.Combo.ItemIndex);
end.
