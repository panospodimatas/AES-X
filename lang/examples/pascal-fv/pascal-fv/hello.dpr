{$MODE FPC}
program hello;

{ A Free Vision program: Turbo Vision's objects, from Free Pascal }

uses
  Objects, Drivers, Views, Menus, Dialogs, App, MsgBox;

const
  cmAbout = 100;

type
  THelloApp = object(TApplication)
    procedure InitMenuBar; virtual;
    procedure HandleEvent(var Event: TEvent); virtual;
  end;

procedure THelloApp.InitMenuBar;
var
  R: TRect;
begin
  GetExtent(R);
  R.B.Y := R.A.Y + 1;
  MenuBar := New(PMenuBar, Init(R, NewMenu(
    NewSubMenu('~F~ile', hcNoContext, NewMenu(
      NewItem('~A~bout...', '', kbNoKey, cmAbout, hcNoContext,
      NewLine(
      NewItem('E~x~it', 'Alt+X', kbAltX, cmQuit, hcNoContext, nil)))),
    nil))));
end;

procedure THelloApp.HandleEvent(var Event: TEvent);
begin
  inherited HandleEvent(Event);
  if (Event.What = evCommand) and (Event.Command = cmAbout) then
  begin
    MessageBox(#3'Hello from gxPascal'#13#3'and Free Vision', nil, mfInformation or mfOkButton);
    ClearEvent(Event);
  end;
end;

var
  HelloApp: THelloApp;
begin
  HelloApp.Init;
  HelloApp.Run;
  HelloApp.Done;
end.
