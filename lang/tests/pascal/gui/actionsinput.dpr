program ActionsInput;
{ inject: wait:1200;clickw:100,20;wait:300;type:ab;wait:300;key:1F13,4;wait:300;key:1E01,4;wait:400;clickw:60,120;wait:500;key:0F09;wait:400;clickw:60,20;wait:400;close }
{ A13: actions, Screen and the program's events with the keyboard and the mouse }
uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, Buttons, Menus, ActnList, StdActns, AppEvnts, Forms;

type
  TMain = class(TForm)
    procedure Save(Sender: TObject);
    procedure ButtonClick(Sender: TObject);
    procedure FormChange(Sender: TObject);
    procedure ControlChange(Sender: TObject);
    procedure Hinted(Sender: TObject);
    procedure Activated(Sender: TObject);
  end;

var
  Main: TMain;
  Edit1, Edit2: TEdit;
  Button: TSpeedButton;
  List: TActionList;
  acSave: TAction;
  acAll: TEditSelectAll;
  acCut: TEditDelete;
  Ev: TApplicationEvents;
  Told: Boolean;

procedure TMain.Save(Sender: TObject);
begin
  WriteLn('save: ', Edit1.Text);
end;

procedure TMain.ButtonClick(Sender: TObject);
begin
  WriteLn('delete enabled: ', acCut.Enabled, ', selected: ', Edit1.SelText);
  acCut.Execute;
  WriteLn('left: "', Edit1.Text, '"');
end;

procedure TMain.FormChange(Sender: TObject);
begin
  if Screen.ActiveForm <> nil then
    WriteLn('form: ', Screen.ActiveForm.Name);
end;

procedure TMain.ControlChange(Sender: TObject);
begin
  if Screen.ActiveControl <> nil then
    WriteLn('control: ', Screen.ActiveControl.Name);
end;

procedure TMain.Hinted(Sender: TObject);
begin
  if (Application.Hint <> '') and not Told then
    WriteLn('hint: ', Application.Hint);
  Told := Told or (Application.Hint <> '');
end;

procedure TMain.Activated(Sender: TObject);
begin
  WriteLn('active: ', Application.Active);
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Name := 'Main';
  Main.SetBounds(100, 100, 260, 200);
  Edit1 := TEdit.Create(Main); Edit1.Name := 'Edit1'; Edit1.Parent := Main; Edit1.SetBounds(20, 10, 160, 22);
  Edit2 := TEdit.Create(Main); Edit2.Name := 'Edit2'; Edit2.Parent := Main; Edit2.SetBounds(20, 40, 160, 22);
  Button := TSpeedButton.Create(Main); Button.Name := 'Button'; Button.Parent := Main; Button.SetBounds(20, 110, 100, 26);
  Button.OnClick := Main.ButtonClick;
  Button.Hint := 'Go|Deletes the selection';
  List := TActionList.Create(Main);
  acSave := TAction.Create(Main); acSave.ActionList := List; acSave.ShortCut := TextToShortCut('Ctrl+S'); acSave.OnExecute := Main.Save;
  acAll := TEditSelectAll.Create(Main); acAll.ActionList := List; acAll.ShortCut := TextToShortCut('Ctrl+A');
  acCut := TEditDelete.Create(Main); acCut.ActionList := List;
  Ev := TApplicationEvents.Create(Main);
  Ev.OnHint := Main.Hinted;
  Ev.OnActivate := Main.Activated;
  Screen.OnActiveFormChange := Main.FormChange;
  Screen.OnActiveControlChange := Main.ControlChange;
  Application.Run;
end.
