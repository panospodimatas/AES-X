{ hidden: 5000 }
program Actions;
{ actions, menus the program makes, the program's events and Screen, without a form file }
{$MODE DELPHI}
uses SysUtils, Classes, Types, Graphics, Controls, Menus, ActnList, StdActns, AppEvnts, StdCtrls, ExtCtrls, Forms;

type
  TMain = class(TForm)
    Edit1: TEdit;
    Btn, Btn2: TButton;
    Chk: TCheckBox;
    List: TActionList;
    Save, Bold, Bare: TAction;
    Cut: TEditCut;
    MenuBar: TMainMenu;
    Pop: TPopupMenu;
    Ev: TApplicationEvents;
    Idles: Integer;
    CanSave: Boolean;
    constructor Create(AOwner: TComponent); override;
    procedure SaveExecute(Sender: TObject);
    procedure SaveUpdate(Sender: TObject);
    procedure BoldExecute(Sender: TObject);
    procedure ItemClick(Sender: TObject);
    procedure ListExecute(Action: TBasicAction; var Handled: Boolean);
    procedure AppIdle(Sender: TObject; var Done: Boolean);
    procedure AppHint(Sender: TObject);
    procedure AppError(Sender: TObject; E: Exception);
    procedure State(const Title: string);
  end;

constructor TMain.Create(AOwner: TComponent);
begin
  inherited CreateNew(AOwner);
  Name := 'Main';
  SetBounds(10, 10, 300, 200);
  Edit1 := TEdit.Create(Self); Edit1.Name := 'Edit1'; Edit1.Parent := Self; Edit1.SetBounds(8, 8, 100, 24);
  Btn := TButton.Create(Self); Btn.Name := 'Btn'; Btn.Parent := Self; Btn.SetBounds(8, 40, 100, 24);
  Btn2 := TButton.Create(Self); Btn2.Name := 'Btn2'; Btn2.Parent := Self; Btn2.SetBounds(8, 70, 100, 24);
  Chk := TCheckBox.Create(Self); Chk.Name := 'Chk'; Chk.Parent := Self; Chk.SetBounds(8, 100, 100, 24);
  List := TActionList.Create(Self); List.Name := 'List'; List.OnExecute := ListExecute;
  Save := TAction.Create(Self); Save.Name := 'Save'; WriteLn('caption of a new one: ', Save.Caption);
  Save.ActionList := List; Save.Caption := '&Save'; Save.Hint := 'Save|Saves the file';
  Save.ShortCut := ShortCut(Ord('S'), [ssCtrl]); Save.OnExecute := SaveExecute; Save.OnUpdate := SaveUpdate;
  Bold := TAction.Create(Self); Bold.Name := 'Bold'; Bold.ActionList := List; Bold.AutoCheck := True; Bold.OnExecute := BoldExecute;
  Bare := TAction.Create(Self); Bare.Name := 'Bare'; Bare.ActionList := List;
  Cut := TEditCut.Create(Self); Cut.Name := 'Cut'; Cut.ActionList := List; Cut.Caption := 'Cu&t';
  Btn.Action := Save; Chk.Action := Bold; Btn2.Action := Save; Btn2.Caption := 'My own';
  MenuBar := TMainMenu.Create(Self);
  Pop := TPopupMenu.Create(Self);
  Ev := TApplicationEvents.Create(Self); Ev.OnHint := AppHint; Ev.OnException := AppError;
end;

procedure TMain.SaveExecute(Sender: TObject);
begin
  WriteLn('save, from ', (Sender as TComponent).Name);
end;

procedure TMain.SaveUpdate(Sender: TObject);
begin
  (Sender as TAction).Enabled := CanSave;
end;

procedure TMain.BoldExecute(Sender: TObject);
begin
  WriteLn('bold ', Bold.Checked, ' ', Chk.Checked);
end;

procedure TMain.ItemClick(Sender: TObject);
begin
  WriteLn('item ', (Sender as TMenuItem).Caption, ' ', (Sender as TMenuItem).Checked);
end;

procedure TMain.ListExecute(Action: TBasicAction; var Handled: Boolean);
begin
  if Action = Bare then begin WriteLn('the list does ', Action.Name); Handled := True; end;
end;

procedure TMain.AppIdle(Sender: TObject; var Done: Boolean);
begin
  Inc(Idles);
  Done := Idles >= 5;
  if Idles = 5 then begin WriteLn('idle five times'); Application.Terminate; end;
end;

procedure TMain.AppHint(Sender: TObject);
begin
  WriteLn('hint: ', Application.Hint);
end;

procedure TMain.AppError(Sender: TObject; E: Exception);
begin
  WriteLn('error: ', E.Message);
end;

procedure TMain.State(const Title: string);
begin
  WriteLn(Title, ': ', Btn.Caption, ' ', Btn.Enabled, ' ', Btn.Hint, ' / ', Btn2.Caption, ' ', Btn2.Enabled);
end;

var
  Main: TMain;
  Item, Sub: TMenuItem;
  I: Integer;
begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  with Main do
  begin
    WriteLn(List.ActionCount, ' ', List[0].Name, ' ', List[3].Name, ' ', Bold.Index, ' ', Save.GetParentComponent.Name);
    State('made');
    Save.Caption := 'Save it';
    State('other caption');
    CanSave := False; Save.Update; State('updated');
    WriteLn('execute: ', Save.Execute);
    CanSave := True; WriteLn('execute: ', Save.Execute); State('again');
    Btn.Click;
    Chk.Click; WriteLn(Bold.Checked, Chk.Checked); Bold.Execute;
    WriteLn('bare: ', Bare.Execute, ' ', Bare.Enabled);
    List.OnExecute := nil; Bare.Update; WriteLn('bare: ', Bare.Enabled);
    { menus }
    Item := TMenuItem.Create(MenuBar); Item.Caption := '&File'; MenuBar.Items.Add(Item);
    Item.Add(NewItem('&Open...', TextToShortCut('Ctrl+O'), False, True, ItemClick, 0, 'miOpen'));
    Sub := TMenuItem.Create(Main); Sub.Action := Save; Item.Add(Sub);
    Item.Add(NewLine);
    Item.Add(NewItem('Wrap', 0, False, True, ItemClick, 0, 'miWrap'));
    Item[3].AutoCheck := True;
    for I := 0 to Item.Count - 1 do
      WriteLn(I, ' ', Item[I].Caption, ' [', ShortCutToText(Item[I].ShortCut), '] ', Item[I].IsLine, ' ', Item[I].MenuIndex, ' ', Item[I].Parent = Item);
    WriteLn(Item.Parent = MenuBar.Items, ' ', MenuBar.Items.Parent = nil, ' ', Menu = MenuBar, ' ', Item.Find('open...').Name);
    Item[3].Click; Item[3].Click; Sub.Click; Item[0].Click;
    Item[3].MenuIndex := 0; WriteLn(Item[0].Caption, ' ', Item[3].Caption);
    Sub.Free; WriteLn(Item.Count);
    Item.Delete(0); WriteLn(Item.Count, ' ', Item[0].Caption);
    try MenuBar.Items.Add(Item); except on E: EMenuError do WriteLn(E.Message); end;
    try Item[7].Click; except on E: Exception do WriteLn(E.Message); end;
    Item.Clear; WriteLn(Item.Count);
    Pop.Items.Add(NewItem('Copy', 0, False, True, ItemClick, 0, 'miCopy')); Edit1.PopupMenu := Pop;
    WriteLn(Pop.Items.Count, ' ', Edit1.PopupMenu = Pop); Pop.Free; WriteLn(Edit1.PopupMenu = nil);
    Edit1.Text := 'hello'; Edit1.SelectAll;
    WriteLn('handles: ', Cut.HandlesTarget(Edit1), ' ', Cut.HandlesTarget(Btn));
    Cut.UpdateTarget(Edit1); WriteLn('cut ', Cut.Enabled); Edit1.SelLength := 0; Cut.UpdateTarget(Edit1); WriteLn('cut ', Cut.Enabled);
  end;
  Application.Hint := 'a|b'; WriteLn(GetShortHint('a|b'), GetLongHint('a|b'));
  Application.OnIdle := Main.AppIdle;
  try raise Exception.Create('oops'); except Application.HandleException(nil); end;
  WriteLn(Screen.FormCount, ' ', Screen.Forms[0].Name, ' ', Screen.Width > 100, ' ', Screen.Fonts.Count > 0, ' ', Screen.WorkAreaWidth <= Screen.Width);
  Screen.Cursor := crHourGlass; Screen.Cursor := crDefault;
  Application.Run;
end.
