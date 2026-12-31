{ hidden: 5000 }
{ TCodeEdit: its text and lines, the selection, undo and redo, find and replace, files, languages }
program codeedits;

uses
  SysUtils, Classes, Types, Controls, Forms, StdCtrls, StdActns, CodeEdit;

var
  F: TForm;
  C: TCodeEdit;
  M: TMemo;
  L: TStringList;
  P: TPoint;
  Name: string;
  I: Integer;

procedure Say(const What: string; Ok: Boolean);
begin
  if Ok then
    WriteLn(What, ': yes')
  else
    WriteLn(What, ': NO');
end;

function Shown(const S: string): string;
begin
  Result := StringReplace(StringReplace(S, #13#10, '|', [rfReplaceAll]), #10, '|', [rfReplaceAll]);
end;

begin
  F := TForm.CreateNew(nil);
  F.SetBounds(0, 0, 500, 400);
  C := TCodeEdit.Create(F);
  C.Parent := F;
  C.Name := 'Code1';
  C.SetBounds(8, 8, 400, 300);
  WriteLn(C.ClassName, ' ', C.Left, ',', C.Top, ' ', C.Width, 'x', C.Height, ' tab stop ', C.TabStop);
  WriteLn('empty: ', C.Lines.Count, ' of ', C.LineCount, ' [', C.Text, '] ', C.Modified, ' ', C.CanUndo);

  { the lines, each in its place }
  C.Lines.Add('program p;');
  C.Lines.Add('');
  C.Lines.Add('begin');
  C.Lines.Add('end.');
  WriteLn(C.Lines.Count, ' of ', C.LineCount, ' ', Shown(C.Text));
  C.Lines.Insert(1, 'var x: Integer;');
  C.Lines[3] := 'begin { main }';
  C.Lines.Delete(2);
  WriteLn(C.Lines.Count, ' ', Shown(C.Text));
  for I := 0 to C.Lines.Count - 1 do
    WriteLn(I, ' [', C.Lines[I], ']');
  try
    WriteLn(C.Lines[9]);
  except
    on E: Exception do WriteLn(E.ClassName, ': ', E.Message);
  end;

  { undo and redo: each change by itself }
  Say('changed', C.Modified and C.CanUndo and not C.CanRedo);
  C.Undo;
  WriteLn('undone ', C.Lines.Count, ' [', C.Lines[2], ']');
  C.Redo;
  WriteLn('redone ', C.Lines.Count, ' [', C.Lines[2], ']');
  C.ClearUndo;
  Say('none to undo', not C.CanUndo);
  C.Modified := False;
  Say('not modified', not C.Modified);

  { the text as it was given, and characters of more than one byte }
  C.Text := 'alpha beta'#10'βήτα gamma'#10'beta';
  WriteLn(Shown(C.Text), ' ', C.Lines.Count, ' ', C.Modified, ' ', C.CanUndo);
  C.SelStart := 11;
  C.SelLength := 4;
  WriteLn('[', C.SelText, '] ', C.SelStart, ' ', C.SelLength);
  C.SelText := 'δ';
  WriteLn('[', C.Lines[1], '] ', C.SelStart, ' ', C.SelLength);
  P := C.CaretPos;
  WriteLn('cursor ', P.X, ',', P.Y, ' line ', C.Line, ' column ', C.Column);
  C.CaretPos := Point(2, 2);
  WriteLn('cursor at ', C.SelStart, ' line ', C.Line, ' column ', C.Column);
  C.CaretPos := Point(99, 0);
  WriteLn('cursor at ', C.SelStart, ' line ', C.Line, ' column ', C.Column);
  C.GotoLine(3, 4);
  WriteLn('line ', C.Line, ' column ', C.Column);
  C.SelectAll;
  WriteLn('all ', C.SelStart, ' ', C.SelLength);
  C.SelStart := 6;
  C.SelLength := 4;
  C.ClearSelection;
  WriteLn(Shown(C.Text));

  { find and replace }
  C.Text := 'one two ONE twofold two';
  C.SelStart := 0;
  Say('found', C.Find('one', [cfMatchCase]));
  WriteLn(C.SelStart, ' ', C.SelText);
  Say('found again', C.Find('one'));
  WriteLn(C.SelStart, ' ', C.SelText);
  Say('no more', not C.Find('one'));
  Say('from the start', C.Find('one', [cfWrap]) and (C.SelStart = 0));
  Say('backward', C.Find('two', [cfBackward, cfWrap, cfWholeWord]) and (C.SelStart = 20));
  WriteLn(C.ReplaceAll('two', '2', [cfWholeWord]), ' ', C.Text);
  C.Undo;
  WriteLn('undone ', C.Text);

  { read only is for the user }
  C.ReadOnly := True;
  C.Text := 'kept';
  C.Lines.Add('and added');
  Say('read only', C.ReadOnly);
  WriteLn(Shown(C.Text));
  C.ReadOnly := False;

  { languages, colours, tabs, marks }
  WriteLn(Ord(C.Language), ' ', Ord(TCodeEdit.LanguageOf('a.pas')), ' ', Ord(TCodeEdit.LanguageOf('b.cpp')), ' ',
    Ord(TCodeEdit.LanguageOf('c.txt')));
  C.Language := lgPascal;
  Say('Pascal', C.Language = lgPascal);
  C.TabWidth := 2;
  C.UseTabs := True;
  WriteLn(C.TabWidth, ' ', C.UseTabs, ' [', C.ColorScheme, '] ', C.WindowBars);
  C.WindowBars := False;
  Say('its own bars', not C.WindowBars);
  C.Mark(1, cmError);
  Say('marked', (C.Send(2046, 0) and 1) = 1);
  C.ClearMarks(cmError);
  Say('not marked', C.Send(2046, 0) = 0);

  { files }
  Name := GetTempDir + 'codeedit_test.pas';
  C.Text := 'unit a;'#10'interface'#10;
  C.SaveToFile(Name);
  C.Text := '';
  C.Language := lgText;
  C.LoadFromFile(Name);
  WriteLn(Shown(C.Text), ' ', Ord(C.Language), ' ', C.Lines.Count, ' ', C.Modified);
  DeleteFile(Name);
  try
    C.LoadFromFile(Name);
  except
    on E: Exception do WriteLn(E.ClassName);
  end;

  { to other lists and back }
  L := TStringList.Create;
  L.Assign(C.Lines);
  L.Add('implementation');
  C.Lines := L;
  WriteLn(C.Lines.Count, ' ', C.Lines[2]);
  L.Free;

  { a memo's lines the same way }
  M := TMemo.Create(F);
  M.Parent := F;
  M.Lines.Add('a');
  M.Lines.Add('');
  M.Lines.Add('b');
  WriteLn('memo ', M.Lines.Count, ' ', Shown(M.Text));

  C.Free;
  WriteLn(F.ControlCount, ' left');
  F.Free;
end.
