program natdates;
{ inject: wait:900;nclickw:25,20;wait:200;ntype:7;wait:200;nkey:27,0,4D00;wait:150;ntype:3;nkey:27,0,4D00;wait:200;nkey:26,0,4800;wait:200;nclickw:25,50;wait:200;nkey:26,0,4800;wait:200;nkey:09,0,0F09;nkey:09,0,0F09;wait:200;nkey:27,0,4D00;wait:200;nkey:28,0,5000;wait:200;nclickw:330,100;wait:300;wshot:natdates.png;close }
{ Windows's own date pickers and calendar (elsewhere AESXCL's) }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, ComCtrls, Forms;

type
  TMain = class(TForm)
    procedure Changed(Sender: TObject);
    procedure Day(Sender: TObject);
  end;

var
  Main: TMain;
  Date1, Date2, Time1: TDateTimePicker;
  Month: TMonthCalendar;

procedure TMain.Changed(Sender: TObject);
begin
  if Sender = Time1 then
    WriteLn('time ', FormatDateTime('hh:nn:ss', Time1.Time))
  else
    WriteLn('date ', FormatDateTime('yyyy-mm-dd', TDateTimePicker(Sender).Date), ' ', TDateTimePicker(Sender).Checked);
end;

procedure TMain.Day(Sender: TObject);
begin
  WriteLn('day ', FormatDateTime('yyyy-mm-dd', Month.Date));
end;

function Picker(Y: Integer): TDateTimePicker;
begin
  Result := TDateTimePicker.Create(Main);
  Result.Parent := Main;
  Result.SetBounds(10, Y, 190, 24);
  Result.Date := EncodeDate(2026, 5, 17);
  Result.OnChange := Main.Changed;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Dates';
  Main.ClientWidth := 480;
  Main.ClientHeight := 220;
  Date1 := Picker(10);
  Date1.Format := 'dd/MM/yyyy';
  Time1 := Picker(40);
  Time1.Kind := dtkTime;
  Time1.Time := EncodeTime(10, 20, 30, 0);
  Time1.Format := 'HH:mm:ss';
  Date2 := Picker(70);
  Date2.ShowCheckbox := True;
  Date2.Format := '''on'' d MMM yyyy';
  Date2.Checked := False;
  Month := TMonthCalendar.Create(Main);
  Month.Parent := Main;
  Month.SetBounds(220, 10, 250, 190);
  Month.Date := EncodeDate(2026, 5, 17);
  Month.OnClick := Main.Day;
  Main.ActiveControl := Date1;
  Application.Run;
  WriteLn(FormatDateTime('yyyy-mm-dd', Date1.Date), ' ', FormatDateTime('yyyy-mm-dd', Month.Date), ' ', Date2.Checked);
end.
