program Inherit;
{ forms that come from another form ("inherited" in the form's file): its ancestor's controls and handlers with the form's
  own over them, three deep; one with no file of its own; a frame that comes from another, on such a form }
uses
  SysUtils, Classes, Controls, StdCtrls, Forms, framespart in 'framespart.pas' {Part: TFrame}, inheritdata in 'inheritdata.pas' {WidePart: TFrame},
  inheritbase in 'inheritbase.pas' {BaseForm}, inheritedit in 'inheritedit.pas' {EditForm}, inheritlast in 'inheritlast.pas' {LastForm};

{$R *.res}

procedure Show(F: TBaseForm);
var
  I: Integer;
begin
  WriteLn('-- ', F.Name, ' ', F.Caption, ' ', F.ClientWidth, 'x', F.ClientHeight, ' visible ', F.Visible);
  for I := 0 to F.ComponentCount - 1 do
    Write(F.Components[I].Name, ' ');
  WriteLn;
  WriteLn(F.OkButton.Caption, ' ', F.OkButton.Left, ' ', F.OkButton.Default, ' | ', F.CancelButton.Caption, ' ', F.CancelButton.Left, ' ',
    F.CancelButton.Cancel, ' | ', F.Panel1.Top, ' ', F.Panel1.Width, ' ', F.Panel1.ControlCount);
  WriteLn(F.Edit1.Text, ' ', F.Edit1.Left, ' ', F.Edit1.Width, ' | ', F.Memo1.Lines.CommaText, ' | ', F.Timer1.Interval, ' ', F.Timer1.Enabled);
  WriteLn(F.Part.Edit1.Text, ' ', F.Part.Edit1.Left, ' ', F.Part.Button1.Caption, ' ', F.Part.Owner = F, ' ', F.Part.Edit1.Owner = F.Part);
  for I := 0 to F.File1.Count - 1 do
    Write(F.File1[I].Caption, ', ');
  WriteLn((F.FindComponent('GoButton') as TButton).Caption);
  F.OkButton.Click;
  F.CancelButton.Click;
  F.Edit1.Text := 'x';
  F.miOpen.Click;
  F.miQuit.Click;
  F.actGo.Execute;
  F.Part.Button1.Click;
end;

procedure ShowEdit(F: TEditForm);
begin
  WriteLn(F.ApplyButton.Parent = F.Panel1, ' ', F.Panel1.Controls[0].Name, ' ', F.Extra.Checked, ' ', F.Wide.Edit1.Text, ' ',
    F.Wide.Label1.Caption, ' ', F.Wide.Width);
  F.ApplyButton.Click;
  F.miSave.Click;
  F.Wide.More.Checked := True;
  F.Wide.Button1.Click;
end;

var
  P: TPlainForm;
begin
  Application.Initialize;
  Application.CreateForm(TBaseForm, BaseForm);
  Application.CreateForm(TEditForm, EditForm);
  Application.CreateForm(TLastForm, LastForm);
  Show(BaseForm);
  Show(EditForm);
  ShowEdit(EditForm);
  Show(LastForm);
  ShowEdit(LastForm);
  WriteLn(LastForm.Last.Text);
  P := TPlainForm.Create(Application);
  Show(P);
  P.Free;
  Application.Run;
end.
