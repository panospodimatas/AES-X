unit CompsForm;
{ P11: every component of AESBuilder's forms in Pascal, through the classes ncompgen
  makes from the descriptors (the form gxBasic's gui\compstest and tests\compsc.c have):
  their members, sub-objects (a font dialog's Font), indexed properties (a grid's Cells),
  lists' Items, events set by the program, containers, a splitter's halves, menu items of
  a popup menu, dialogs and image lists of the form and one the program makes }

interface

uses
  SysUtils, Classes, Types, Controls, StdCtrls, ComCtrls, ExtCtrls, Menus, Dialogs, Forms,
  Mask, CheckLst, Grids, ValEdit, Buttons, ActnList;

type
  TComps = class(TForm)
    volume: TTrackBar;
    done: TProgressBar;
    todo: TCheckListBox;
    plain: TListBox;
    note: TEdit;
    top: TPanel;
    status: TLabel;
    opts: TGroupBox;
    fast: TCheckBox;
    more: TScrollBox;
    deep: TEdit;
    tools: TToolBar;
    go: TSpeedButton;
    ok: TBitBtn;
    who: TLabeledEdit;
    framed: TStaticText;
    bar: TStatusBar;
    sizes: TRadioGroup;
    book: TPageControl;
    second: TEdit;
    line: TBevel;
    heads: THeaderControl;
    grid: TStringGrid;
    props: TValueListEditor;
    cal: TMonthCalendar;
    when: TDateTimePicker;
    paint: TColorBox;
    strip: TTabControl;
    phone: TMaskEdit;
    board: TDrawGrid;
    tree: TTreeView;
    rich: TRichEdit;
    split: TSplitter;
    lefty, righty: TEdit;
    tick, late: TTimer;
    pop: TPopupMenu;
    popCut, popAll: TMenuItem;
    find: TFindDialog;
    swap: TReplaceDialog;
    open: TOpenDialog;
    store: TSaveDialog;
    folder: TSelectDirectoryDialog;
    font: TFontDialog;
    pick: TColorDialog;
    icons: TImageList;
    acts: TActionList;
    procedure FormCreate(Sender: TObject);
    procedure todoClick(Sender: TObject);
    procedure sizesClick(Sender: TObject);
    procedure headsClick(Sender: TObject);
    procedure gridClick(Sender: TObject);
    procedure whenChange(Sender: TObject);
    procedure paintChange(Sender: TObject);
    procedure actsExecute(Sender: TObject);
    procedure findFind(Sender: TObject);
    procedure popCutClick(Sender: TObject);
    procedure boardDrawCell(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
    procedure noteChange(Sender: TObject);
    procedure noteKey(Sender: TObject; var Key: Char);
  end;

var
  Comps: TComps;

implementation

{$R ..\..\basic\gui\comps.xfm}

procedure TComps.FormCreate(Sender: TObject);
var
  D: TOpenDialog;
  T: TTimer;
  I: Integer;
begin
  todo.OnClick := todoClick;
  sizes.OnClick := sizesClick;
  heads.OnClick := headsClick;
  grid.OnClick := gridClick;
  when.OnChange := whenChange;
  paint.OnChange := paintChange;
  acts.OnNotify := actsExecute;
  find.OnFind := findFind;
  popCut.OnClick := popCutClick;
  board.OnDrawCell := boardDrawCell;
  note.OnChange := noteChange;
  note.OnKeyPress := noteKey;

  { a track bar and a progress bar: Min and Max the .nform's, which the run time sets }
  WriteLn('volume: ', volume.Min, ' ', volume.Max, ' ', volume.Position);
  volume.Position := 12;
  WriteLn('volume: ', volume.Position);
  done.Position := 25;
  WriteLn('done: ', done.Min, ' ', done.Max, ' ', done.Position);
  done.StepBy(10);
  WriteLn('done: ', done.Position);
  { lists: Items, ItemIndex (setting it runs nothing, as Delphi's) }
  WriteLn('todo: ', todo.Items.Count, ' ', todo.Items[1], ' ', plain.Items[0]);
  todo.Items.Add('Eggs');
  todo.ItemIndex := 2;
  WriteLn('todo: ', todo.Text, ' ', todo.Items.Count);
  todo.Items.Delete(0);
  WriteLn('todo: ', todo.Items.Count, ' ', todo.Items.Text = 'Bread' + sLineBreak + 'Eggs' + sLineBreak);
  todo.Click;
  { an edit: setting its Text runs its OnChange }
  note.Text := 'hello';
  note.ReadOnly := True;
  WriteLn('note: ', note.ReadOnly);
  { containers }
  WriteLn('opts: ', opts.Caption, ' ', top.Visible, ' ', deep.Text, ' ', status.Caption);
  opts.Caption := 'Choices';
  top.Visible := False;
  fast.Checked := True;
  WriteLn('opts: ', opts.Caption, ' ', top.Visible, ' ', fast.Checked, ' ', Ord(fast.State));
  WriteLn('who: ', who.Text, ' ', who.EditLabel.Caption, ' ', bar.SimpleText, ' ', framed.Caption, ' ', ok.Caption, ' ', tools.Visible);
  who.EditLabel.Caption := 'Who:';
  bar.SimpleText := 'Done';
  WriteLn('who: ', who.EditLabel.Caption, ' ', bar.SimpleText);
  WriteLn('sizes: ', sizes.ItemIndex, ' ', sizes.Caption);
  sizes.ItemIndex := 0;
  WriteLn('book: ', book.ActivePageIndex, ' ', book.PageCount, ' ', second.Text);
  book.ActivePageIndex := 1;
  WriteLn('book: ', book.ActivePageIndex);
  { drawn components }
  WriteLn('heads: ', heads.SectionCount, ' ', heads.SectionText[1], ' ', heads.ClickedSection, ' ', Ord(line.Shape), ' ', Ord(line.Style));
  heads.AddSection('Kind');
  line.Shape := bsFrame;
  WriteLn('heads: ', heads.SectionCount, ' ', Ord(line.Shape));
  grid.SetCell(1, 2, 'B2');
  WriteLn('grid: ', grid.ColCount, ' ', grid.RowCount, ' ', grid.FixedRows, ' ', grid.Cells[1, 2], ' ', grid.Col, ' ', grid.Row);
  grid.Row := 3;
  WriteLn('props: ', props.Count, ' ', props.Keys[1], ' ', props.Values['Name']);
  props.SetValue('Name', 'Bo');
  props.InsertRow('Kind', 'file');
  WriteLn('props: ', props.Values['Name'], ' ', props.Count, ' ', props.Keys[2]);
  WriteLn('cal: ', FormatDateTime('yyyy-mm-dd', cal.Date), ' ', cal.DayOfWeek, ' ', Ord(cal.FirstDayOfWeek));
  cal.Month := 2;
  WriteLn('cal: ', FormatDateTime('yyyy-mm-dd', cal.Date), ' ', cal.Day);
  WriteLn('when: ', FormatDateTime('yyyy-mm-dd', when.Date), ' ', FormatDateTime('hh:nn:ss', when.Time), ' ', when.Hour, ' ', Ord(when.Kind));
  when.Year := 2025;
  when.Minute := 45;
  WriteLn('when: ', FormatDateTime('yyyy-mm-dd', when.Date), ' ', FormatDateTime('hh:nn:ss', when.Time));
  WriteLn('paint: ', paint.Count, ' ', cbExtendedColors in paint.Style, ' ', paint.Selected, ' ', paint.ItemIndex, ' ', paint.ColorNames[20]);
  paint.Selected := $00FFFF;
  paint.AddColor($030201, 'Deep');
  WriteLn('paint: ', paint.ItemIndex, ' ', paint.Count, ' ', paint.Colors[21]);
  WriteLn('strip: ', strip.TabCount, ' ', strip.TabText[1], ' ', phone.Text, ' ', phone.ClipText, ' ', phone.IsComplete);
  strip.TabIndex := 1;
  phone.Text := '12';
  WriteLn('strip: ', strip.TabIndex, ' ', phone.IsComplete, ' ', phone.EditMask);
  WriteLn('board: ', board.ColCount, ' ', Round(board.CellWidth), ' ', tree.Count, ' ', tree.ItemText[1], ' ', tree.ParentIndex[3]);
  tree.Selected := tree.Items.GetNode(2);
  WriteLn('tree: ', tree.SelectedPath, ' ', tree.AddChild(3, 'Walnut'), ' ', tree.Count);
  rich.SelAttributes.Bold := True;
  rich.Append(' more');
  WriteLn('rich: ', rich.Text);
  { a splitter: its halves' edits }
  righty.Text := 'Right';
  WriteLn('split: ', split.Position, ' ', lefty.Text, ' ', righty.Text);
  split.Position := 120;
  WriteLn('split: ', split.Position);
  { what is not in a cell: dialogs (a sub-object: Font), an image list, actions, a popup menu, timers }
  WriteLn('find: ', find.FindText, ' ', find.MatchCase, ' ', swap.ReplaceText, ' ', swap.ReplaceAll);
  find.FindText := 'pin';
  WriteLn('open: ', find.FindText, ' ', open.Title, ' ', open.FilterIndex, ' ', font.Font.Name, ' ', font.Font.Size, ' ', font.Font.Bold, ' ', pick.Color);
  WriteLn('icons: ', icons.Count, ' ', icons.FileNames[1], ' ', icons.Add('star.png'), ' ', icons.Count);
  if acts.Execute('Load') then
    WriteLn('ran ', acts.Count, ' ', acts.ActionNames[0]);
  acts.SetEnabled('Save', False);
  WriteLn('acts: ', acts.IsEnabled('Save'), ' ', acts.Execute('Save'));
  popAll.Enabled := False;
  WriteLn('pop: ', pop.Count, ' ', popCut.Caption, ' ', popAll.Enabled, ' ', popCut.Name);
  popCut.Click;
  WriteLn('timers: ', tick.Interval, ' ', tick.Enabled, ' ', late.Interval);
  { a dialog and a timer the program makes: they bind themselves }
  D := TOpenDialog.Create(nil);
  try
    D.Title := 'Mine';
    D.Filter := 'All|*.*';
    WriteLn('mine: ', D.Title, ' ', D.Filter, ' ', D.FilterIndex);
  finally
    D.Free;
  end;
  T := TTimer.Create(Self);
  T.Interval := 250;
  WriteLn('timer: ', T.Interval, ' ', T.Enabled, ' ', T.Name = '');
  { every component the form made, with its class }
  I := 0;
  while (I < ComponentCount) and (Components[I] <> T) do
    I := I + 1;
  WriteLn('components: ', I, ' ', Components[0].ClassName, ' ', Components[I - 1].ClassName);
end;

procedure TComps.todoClick(Sender: TObject);
begin
  WriteLn('click ', todo.ItemIndex);
end;

procedure TComps.sizesClick(Sender: TObject);
begin
  WriteLn('size ', sizes.ItemIndex);
end;

procedure TComps.headsClick(Sender: TObject);
begin
  WriteLn('section ', heads.ClickedSection);
end;

procedure TComps.gridClick(Sender: TObject);
begin
  WriteLn('cell ', grid.Col, ' ', grid.Row);
end;

procedure TComps.whenChange(Sender: TObject);
begin
  WriteLn('date ', FormatDateTime('yyyy-mm-dd', when.Date));
end;

procedure TComps.paintChange(Sender: TObject);
begin
  WriteLn('colour ', paint.Selected);
end;

procedure TComps.actsExecute(Sender: TObject);
begin
  WriteLn('action ', acts.ActionName);
end;

procedure TComps.findFind(Sender: TObject);
begin
  WriteLn('find ', find.FindText);
end;

procedure TComps.popCutClick(Sender: TObject);
begin
  WriteLn('cut ', (Sender as TMenuItem).Name);
end;

procedure TComps.boardDrawCell(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
begin
  board.FillCell($FFFFFF);
end;

procedure TComps.noteChange(Sender: TObject);
begin
  WriteLn('change ', note.Text);
end;

procedure TComps.noteKey(Sender: TObject; var Key: Char);
begin
  WriteLn('key ', Key);
end;

end.
