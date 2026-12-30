{ hidden: 9000 }
{ inject: wait:600;movew:60,40;wait:200;movew:60,75;wait:200;wheelw:60,40,-3;wait:200;wheelw:60,40,3;wait:200;wheelw:200,200,3;wait:200;rclickw:200,40;wait:200;clickw:300,230;wait:200;key:1E61;wait:200;key:3B00;wait:200;downw:40,120;wait:100;movew:60,125;wait:100;movew:200,125;wait:100;movew:220,130;wait:100;upw:220,130;wait:300;downw:40,120;wait:100;movew:60,125;wait:100;movew:300,235;wait:100;upw:300,235;wait:300;downw:40,160;wait:100;movew:43,161;wait:100;movew:200,125;wait:100;upw:200,125;wait:300;clickw:40,120;wait:200;wheelw:60,200,3;wait:200;downw:40,235;wait:100;movew:200,125;wait:100;upw:200,125;wait:300;close }
{ the wheel, the mouse coming and going, the right button, the form's own events, its keys, and drag and drop }
program draginput;

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, StdCtrls, ExtCtrls;

type
  TMain = class(TForm)
    procedure Enter(Sender: TObject);
    procedure Leave(Sender: TObject);
    procedure Wheel(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
    procedure WheelUp(Sender: TObject; Shift: TShiftState; MousePos: TPoint; var Handled: Boolean);
    procedure Popup(Sender: TObject; MousePos: TPoint; var Handled: Boolean);
    procedure Down(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure Keyed(Sender: TObject; var Key: Word; Shift: TShiftState);
    procedure Short(var Msg: TWMKey; var Handled: Boolean);
    procedure Painted(Sender: TObject);
    procedure Active(Sender: TObject);
    procedure Typed(Sender: TObject);
    procedure Closing(Sender: TObject; var Action: TCloseAction);
    procedure StartDrag(Sender: TObject; var DragObject: TDragObject);
    procedure Over(Sender, Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean);
    procedure Drop(Sender, Source: TObject; X, Y: Integer);
    procedure EndOf(Sender, Target: TObject; X, Y: Integer);
    procedure Clicked(Sender: TObject);
    procedure WheelGone(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
    procedure DragGone(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure Pressed(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
  end;

var
  Main: TMain;
  A, From1, From2, Target: TPanel;
  E: TEdit;
  Paints: Integer;

function NameOf(X: TObject): string;
begin
  if X = nil then
    Result := 'nothing'
  else if X is TControl then
    Result := TControl(X).Name
  else
    Result := X.ClassName;
end;

procedure TMain.Enter(Sender: TObject);
begin
  WriteLn('enter ', NameOf(Sender));
end;

procedure TMain.Leave(Sender: TObject);
begin
  WriteLn('leave ', NameOf(Sender));
end;

procedure TMain.Wheel(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
begin
  WriteLn('wheel ', NameOf(Sender), ' ', WheelDelta);
end;

procedure TMain.WheelUp(Sender: TObject; Shift: TShiftState; MousePos: TPoint; var Handled: Boolean);
begin
  WriteLn('wheel up ', NameOf(Sender));
  Handled := True;
end;

procedure TMain.Popup(Sender: TObject; MousePos: TPoint; var Handled: Boolean);
begin
  WriteLn('right button ', NameOf(Sender), ' ', MousePos.X, ',', MousePos.Y);
  Handled := True;
end;

procedure TMain.Down(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('the form at ', X, ',', Y);
  E.SetFocus;
end;

procedure TMain.Keyed(Sender: TObject; var Key: Word; Shift: TShiftState);
begin
  WriteLn('the form''s key ', Key);
end;

procedure TMain.Short(var Msg: TWMKey; var Handled: Boolean);
begin
  if Msg.CharCode = 112 then
  begin
    WriteLn('F1');
    Handled := True;
  end;
end;

procedure TMain.Painted(Sender: TObject);
begin
  Inc(Paints);
  Canvas.Brush.Color := clRed;
  Canvas.FillRect(Rect(300, 100, 340, 140));
end;

procedure TMain.Active(Sender: TObject);
begin
  WriteLn('active');
end;

procedure TMain.Typed(Sender: TObject);
begin
  WriteLn('typed ', E.Text);
end;

procedure TMain.Closing(Sender: TObject; var Action: TCloseAction);
begin
  WriteLn('painted ', Paints > 0);
end;

procedure TMain.StartDrag(Sender: TObject; var DragObject: TDragObject);
begin
  WriteLn('drag starts ', NameOf(Sender));
end;

procedure TMain.Over(Sender, Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean);
begin
  if State <> dsDragMove then
    WriteLn('over ', NameOf(Sender), ' ', NameOf(Source), ' ', Ord(State));
  Accept := Source is TPanel;
end;

procedure TMain.Drop(Sender, Source: TObject; X, Y: Integer);
begin
  WriteLn('dropped ', NameOf(Source), ' on ', NameOf(Sender), ' at ', X, ',', Y);
end;

procedure TMain.EndOf(Sender, Target: TObject; X, Y: Integer);
begin
  WriteLn('ended ', NameOf(Sender), ' on ', NameOf(Target));
end;

procedure TMain.Pressed(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Button = mbLeft then
    (Sender as TControl).BeginDrag(False);
end;

procedure TMain.Clicked(Sender: TObject);
begin
  WriteLn('clicked ', NameOf(Sender));
end;

{ freed by their own handlers: nothing more is asked of them (the wheel's as long as it is Handled, as Delphi's) }
procedure TMain.WheelGone(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean);
begin
  WriteLn('gone ', NameOf(Sender));
  Handled := True;
  Sender.Free;
end;

procedure TMain.DragGone(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('gone ', NameOf(Sender));
  TControl(Sender).BeginDrag(True);
  Sender.Free;
end;

function NewPanel(const AName: string; X, Y, W, H: Integer): TPanel;
begin
  Result := TPanel.Create(Main);
  Result.Parent := Main;
  Result.Name := AName;
  Result.Caption := AName;
  Result.SetBounds(X, Y, W, H);
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.ClientWidth := 360;
  Main.ClientHeight := 260;
  Main.Name := 'Main';
  A := NewPanel('First', 10, 20, 100, 40);
  A.OnMouseEnter := Main.Enter;
  A.OnMouseLeave := Main.Leave;
  A.OnMouseWheel := Main.Wheel;
  A.OnMouseWheelUp := Main.WheelUp;
  Main.OnMouseWheel := Main.Wheel;
  From1 := NewPanel('From1', 10, 105, 100, 30);
  From1.DragMode := dmAutomatic;
  From1.OnStartDrag := Main.StartDrag;
  From1.OnEndDrag := Main.EndOf;
  From1.OnClick := Main.Clicked;
  NewPanel('Gone1', 10, 185, 100, 30).OnMouseWheel := Main.WheelGone;
  NewPanel('Gone2', 10, 220, 100, 30).OnMouseDown := Main.DragGone;
  From2 := NewPanel('From2', 10, 145, 100, 30);
  From2.OnMouseDown := Main.Pressed;
  From2.OnEndDrag := Main.EndOf;
  Target := NewPanel('Target', 150, 100, 120, 60);
  Target.OnDragOver := Main.Over;
  Target.OnDragDrop := Main.Drop;
  NewPanel('Right', 150, 20, 120, 40).OnContextPopup := Main.Popup;
  E := TEdit.Create(Main);
  E.Parent := Main;
  E.SetBounds(150, 180, 100, 24);
  Main.KeyPreview := True;
  Main.OnMouseDown := Main.Down;
  Main.OnKeyDown := Main.Keyed;
  Main.OnShortCut := Main.Short;
  Main.OnPaint := Main.Painted;
  Main.OnActivate := Main.Active;
  E.OnChange := Main.Typed;
  Main.OnClose := Main.Closing;
  Application.Run;
end.
