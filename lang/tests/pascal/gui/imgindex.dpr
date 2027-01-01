{ hidden: 1000 }
program imgindex;
{ the ImageIndex a new component has: none, a page's 0 as in Delphi; a menu with Images shows no picture then }

uses
  Classes, Controls, StdCtrls, ComCtrls, Menus, ActnList, Forms;

var
  Main: TForm;
  Item: TMenuItem;
  Action: TAction;
  Tool: TToolButton;
  Sheet: TTabSheet;
begin
  Main := TForm.CreateNew(nil);
  Item := TMenuItem.Create(Main);
  Action := TAction.Create(Main);
  Tool := TToolButton.Create(Main);
  Sheet := TTabSheet.Create(Main);
  WriteLn(Item.ImageIndex, ' ', Action.ImageIndex, ' ', Tool.ImageIndex, ' ', Sheet.ImageIndex);
  Item.Action := Action;
  WriteLn(Item.ImageIndex);
  Action.ImageIndex := 3;
  WriteLn(Item.ImageIndex);
  Main.Free;
end.
