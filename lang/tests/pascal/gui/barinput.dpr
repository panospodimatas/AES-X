{ hidden: 9000 }
{ inject: wait:600;clickw:60,20;wait:200;clickw:60,20;wait:200;clickw:178,20;wait:200;clickw:90,62;wait:200;clickw:140,62;wait:200;clickw:140,62;wait:200;clickw:74,113;wait:200;clickw:74,123;wait:200;clickw:20,167;wait:200;clickw:100,167;wait:200;clickw:150,167;wait:200;pick:0;clickw:194,167;wait:300;close }
{ the events of bars, pages and tool buttons, by the mouse }
program barinput;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Menus;

type
  TMain = class(TForm)
    procedure Scrolled(Sender: TObject; ScrollCode: TScrollCode; var ScrollPos: Integer);
    procedure BarChange(Sender: TObject);
    procedure Changing(Sender: TObject; var AllowChange: Boolean);
    procedure Changed(Sender: TObject);
    procedure Up(Sender: TObject; Button: TUDBtnType);
    procedure UpAsk(Sender: TObject; var AllowChange: Boolean);
    procedure Tool(Sender: TObject);
    procedure Dropped(Sender: TObject);
    procedure Picked(Sender: TObject);
  end;

var
  Main: TMain;
  Bar: TScrollBar;
  Pages: TPageControl;
  Sheet: TTabSheet;
  Edit: TEdit;
  UpDown: TUpDown;
  Tools: TToolBar;
  B: TToolButton;
  Menu: TPopupMenu;
  I, Asked: Integer;

procedure TMain.Scrolled(Sender: TObject; ScrollCode: TScrollCode; var ScrollPos: Integer);
begin
  WriteLn('scroll ', Ord(ScrollCode), ' ', ScrollPos);
  if ScrollCode = scPageDown then
    ScrollPos := 50;
end;

procedure TMain.BarChange(Sender: TObject);
begin
  WriteLn('bar at ', Bar.Position);
end;

procedure TMain.Changing(Sender: TObject; var AllowChange: Boolean);
begin
  Inc(Asked);
  AllowChange := Asked <> 2;
  WriteLn('changing from ', Pages.ActivePage.Caption, ' ', AllowChange);
end;

procedure TMain.Changed(Sender: TObject);
begin
  WriteLn('changed to ', Pages.ActivePage.Caption);
end;

procedure TMain.Up(Sender: TObject; Button: TUDBtnType);
begin
  WriteLn('up-down ', Ord(Button), ' ', UpDown.Position, ' ', Edit.Text);
end;

procedure TMain.UpAsk(Sender: TObject; var AllowChange: Boolean);
begin
  WriteLn('may it?');
end;

procedure TMain.Tool(Sender: TObject);
begin
  WriteLn('tool ', TToolButton(Sender).Caption, ' ', TToolButton(Sender).Down);
end;

procedure TMain.Dropped(Sender: TObject);
begin
  WriteLn('menu of the tool button');
end;

procedure TMain.Picked(Sender: TObject);
begin
  WriteLn('picked ', TMenuItem(Sender).Caption);
end;

function NewPage(const Name: string): TTabSheet;
begin
  Result := TTabSheet.Create(Main);
  Result.Caption := Name;
  Result.PageControl := Pages;
end;

function NewTool(const Name: string; Style: TToolButtonStyle): TToolButton;
begin
  Result := TToolButton.Create(Main);
  Result.Caption := Name;
  Result.Style := Style;
  Result.OnClick := Main.Tool;
  Result.Parent := Tools;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(40, 40, 320, 260);
  Main.Caption := 'Bars by the mouse';

  Bar := TScrollBar.Create(Main);
  Bar.Parent := Main;
  Bar.SetBounds(20, 12, 166, 17);
  Bar.SetParams(80, 0, 100);
  Bar.LargeChange := 10;
  Bar.OnScroll := Main.Scrolled;
  Bar.OnChange := Main.BarChange;

  Pages := TPageControl.Create(Main);
  Pages.Parent := Main;
  Pages.SetBounds(20, 48, 200, 50);
  Pages.TabWidth := 50;
  Pages.TabHeight := 24;
  Sheet := NewPage('One');
  Sheet := NewPage('Two');
  Sheet := NewPage('Three');
  Pages.OnChanging := Main.Changing;
  Pages.OnChange := Main.Changed;

  Edit := TEdit.Create(Main);
  Edit.Parent := Main;
  Edit.SetBounds(20, 106, 46, 24);
  UpDown := TUpDown.Create(Main);
  UpDown.Parent := Main;
  UpDown.Associate := Edit;
  UpDown.Position := 7;
  UpDown.Increment := 5;
  UpDown.OnClick := Main.Up;
  UpDown.OnChanging := Main.UpAsk;

  Tools := TToolBar.Create(Main);
  Tools.Parent := Main;
  Tools.Align := alNone;
  Tools.SetBounds(0, 150, 300, 34);
  Tools.ShowCaptions := True;
  Tools.ButtonWidth := 60;
  Tools.ButtonHeight := 28;
  B := NewTool('Go', tbsButton);
  B := NewTool('Check', tbsCheck);
  B := NewTool('Drop', tbsDropDown);
  Menu := TPopupMenu.Create(Main);
  Menu.OnPopup := Main.Dropped;
  Menu.Items.Add(NewItem('An item', 0, False, True, Main.Picked, 0, 'Item1'));
  B.DropdownMenu := Menu;
  Application.Run;
end.
