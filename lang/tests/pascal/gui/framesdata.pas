unit framesdata;

interface

uses
  SysUtils, Classes, ActnList, ExtCtrls, Controls, Menus;

type
  TData = class(TDataModule)
    Actions: TActionList;
    actSave: TAction;
    actBold: TAction;
    Images: TImageList;
    Clock: TTimer;
    Popup: TPopupMenu;
    miCopy: TMenuItem;
    procedure DataModuleCreate(Sender: TObject);
    procedure DataModuleDestroy(Sender: TObject);
    procedure actSaveExecute(Sender: TObject);
    procedure actBoldExecute(Sender: TObject);
  public
    Saves: Integer;
  end;

var
  Data: TData;

implementation

uses Forms;

{$R *.xfm}

procedure TData.DataModuleCreate(Sender: TObject);
begin
  WriteLn('data module: ', Name, ' ', Actions.ActionCount, ' ', Actions[1].Name, ' ', Clock.Interval, ' ', Clock.Enabled,
    ' ', Popup.Items.Count, ' ', Screen.DataModules[0] = Self, ' ', actSave.Category);
end;

procedure TData.DataModuleDestroy(Sender: TObject);
begin
  WriteLn('data module goes, saves: ', Saves);
end;

procedure TData.actSaveExecute(Sender: TObject);
begin
  Inc(Saves);
  WriteLn('save');
end;

procedure TData.actBoldExecute(Sender: TObject);
begin
  WriteLn('bold: ', actBold.Checked);
end;

end.
