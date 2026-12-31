program findinput;
{ inject: wait:900;find:1;wait:200;find:1152,needle;find:1041;find:1;wait:200;find:1;wait:200;find:2;wait:600;find:1152,old;find:1153,new;find:1024;wait:200;find:1025;wait:200;find:2;wait:500;close }
// not: linux freebsd netbsd gemx web tos

{ TFindDialog and TReplaceDialog are Windows's own: what is typed and pressed in them, and the program goes on }

{$codepage utf8}

uses
  SysUtils, Classes, Controls, Forms, StdCtrls, ExtCtrls, Dialogs;

type
  TMain = class(TForm)
    procedure Look(Sender: TObject);
    procedure Find(Sender: TObject);
    procedure Replace(Sender: TObject);
  end;

var
  Main: TMain;
  FindD: TFindDialog;
  ReplD: TReplaceDialog;
  Clock: TTimer;
  Turn, Finds: Integer;

procedure TMain.Look(Sender: TObject);
begin
  Inc(Turn);
  if Turn = 1 then
  begin
    FindD.FindText := 'ύλη';
    WriteLn('shown ', FindD.Execute);
  end
  else if (Finds = 3) and (Turn >= 8) then
  begin
    Clock.Enabled := False;
    WriteLn('shown ', ReplD.Execute);
  end;
end;

procedure TMain.Find(Sender: TObject);
begin
  Inc(Finds);
  WriteLn('find [', FindD.FindText, '] case ', FindD.MatchCase, ' word ', FindD.WholeWord, ' up ', FindD.Up);
end;

procedure TMain.Replace(Sender: TObject);
begin
  WriteLn('replace [', ReplD.FindText, '] with [', ReplD.ReplaceText, '] all ', ReplD.ReplaceAll);
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.SetBounds(200, 200, 500, 300);
  FindD := TFindDialog.Create(Main);
  FindD.OnFind := Main.Find;
  ReplD := TReplaceDialog.Create(Main);
  ReplD.OnReplace := Main.Replace;
  Clock := TTimer.Create(Main);
  Clock.Interval := 200;
  Clock.OnTimer := Main.Look;
  Application.Run;
end.
