unit Main;
{ a Delphi form with tool buttons, tab sheets and the events every control has }

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, ExtCtrls, ComCtrls,
  Menus, Dialogs, Forms;

type
  TMembers = class(TForm)
    Head: TPanel;
    Title: TLabel;
    Tools: TToolBar;
    GoTool: TToolButton;
    CheckTool: TToolButton;
    MenuTool: TToolButton;
    Pages: TPageControl;
    First: TTabSheet;
    Edit: TEdit;
    Second: TTabSheet;
    Drag: TButton;
    List: TListBox;
    Shape: TShape;
    Open: TOpenDialog;
    Fonts: TFontDialog;
    Images: TImageList;
    Colors: TColorDialog;
    Popup: TPopupMenu;
    Item1: TMenuItem;
    procedure FormActivate(Sender: TObject);
    procedure FormCreate(Sender: TObject);
    procedure FormPaint(Sender: TObject);
    procedure FormMouseWheel(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
    procedure FormShortCut(var Msg: TWMKey; var Handled: Boolean);
    procedure HeadMouseEnter(Sender: TObject);
    procedure HeadContextPopup(Sender: TObject; MousePos: TPoint; var Handled: Boolean);
    procedure ToolClick(Sender: TObject);
    procedure SheetShow(Sender: TObject);
    procedure SheetHide(Sender: TObject);
    procedure DragStart(Sender: TObject; var DragObject: TDragObject);
    procedure DragOver(Sender, Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean);
    procedure ListDrop(Sender, Source: TObject; X, Y: Integer);
    procedure OpenShow(Sender: TObject);
    procedure ItemClick(Sender: TObject);
  end;

var
  Members: TMembers;

implementation

{$R *.xfm}

procedure Say(const What: string; Ok: Boolean);
begin
  if Ok then
    WriteLn(What, ': yes')
  else
    WriteLn(What, ': NO');
end;

procedure TMembers.FormActivate(Sender: TObject);
begin
end;

procedure TMembers.FormPaint(Sender: TObject);
begin
end;

procedure TMembers.FormMouseWheel(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
begin
end;

procedure TMembers.FormShortCut(var Msg: TWMKey; var Handled: Boolean);
begin
end;

procedure TMembers.HeadMouseEnter(Sender: TObject);
begin
end;

procedure TMembers.HeadContextPopup(Sender: TObject; MousePos: TPoint; var Handled: Boolean);
begin
end;

procedure TMembers.ToolClick(Sender: TObject);
begin
  WriteLn('tool ', TToolButton(Sender).Caption);
end;

procedure TMembers.SheetShow(Sender: TObject);
begin
  WriteLn('shown ', TTabSheet(Sender).Caption);
end;

procedure TMembers.SheetHide(Sender: TObject);
begin
  WriteLn('hidden ', TTabSheet(Sender).Caption);
end;

procedure TMembers.DragStart(Sender: TObject; var DragObject: TDragObject);
begin
end;

procedure TMembers.DragOver(Sender, Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean);
begin
end;

procedure TMembers.ListDrop(Sender, Source: TObject; X, Y: Integer);
begin
end;

procedure TMembers.OpenShow(Sender: TObject);
begin
end;

procedure TMembers.ItemClick(Sender: TObject);
begin
  WriteLn('item ', TMenuItem(Sender).Caption);
end;

procedure TMembers.FormCreate(Sender: TObject);
begin
  WriteLn('least ', Constraints.MinWidth, 'x', Constraints.MinHeight);
  Say('icons', BorderIcons = [biSystemMenu, biMinimize]);
  WriteLn('form ', KeyPreview, ' ', AlphaBlendValue, ' ', HorzScrollBar.Range, ' ', Scaled);
  WriteLn('margins ', Head.AlignWithMargins, ' ', Head.Margins.Left, ' ', Head.Margins.Top, ' ', Head.Margins.Right, ' at ', Head.Left, ',', Head.Top);
  Say('hints', ShowHint and not Head.ShowHint and not Title.ShowHint and List.ShowHint);
  Say('title', (Title.Alignment = taRightJustify) and not Title.AutoSize and Title.WordWrap);
  Say('panel', Head.BevelOuter = bvLowered);
  WriteLn('edit ', Edit.Text, ' ', Ord(Edit.CharCase));
  Say('button', Drag.Default and (Drag.DragMode = dmAutomatic) and (Drag.DragCursor = crHandPoint));
  Say('list', List.MultiSelect and List.Sorted and (List.Items[0] = 'apple'));
  Say('shape', (Shape.Shape = stEllipse) and (Shape.Brush.Color = clRed) and (Shape.Pen.Style = psDot));
  Say('open', Open.Options = [ofHideReadOnly, ofAllowMultiSelect, ofFileMustExist]);
  Say('fonts', (Fonts.Options = [fdEffects, fdLimitSize]) and (Fonts.MinFontSize = 8) and (Fonts.MaxFontSize = 24));
  WriteLn('images ', Images.Width, 'x', Images.Height, ' ', Images.Masked, ' ', Ord(Images.ColorDepth));
  Say('colors', (Colors.Options = [cdPreventFullOpen]) and (Colors.CustomColors.Values['ColorA'] = '0000FF'));
  WriteLn('tools ', Tools.ButtonCount, ' ', GoTool.Caption, ' ', CheckTool.Down, ' ', Ord(CheckTool.Style), ' ', Tools.Buttons[1] = CheckTool);
  GoTool.Click;
  WriteLn('menu tool ', MenuTool.Caption, ' ', CheckTool.Marked, ' ', Edit.AutoSize);
  MenuTool.Click;
  Say('events', Assigned(OnActivate) and Assigned(OnPaint) and Assigned(OnMouseWheel) and Assigned(OnShortCut) and
    Assigned(Head.OnMouseEnter) and Assigned(Head.OnContextPopup) and Assigned(Drag.OnStartDrag) and
    Assigned(Drag.OnDragOver) and Assigned(List.OnDragDrop) and Assigned(Open.OnShow));
  WriteLn('sheets ', First.Caption, ' ', Second.PageIndex, ' ', Pages.ActivePage = Second, ' ', First.PageControl = Pages, ' ', Edit.Parent = First);
  Pages.ActivePage := First;
  Pages.ActivePage := Second;
end;

end.
