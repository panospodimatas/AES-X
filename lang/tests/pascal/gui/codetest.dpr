{ hidden: 400 }
{ a TCodeEdit of a form's file (codeform.pas) }
program codetest;

uses
  Forms, CodeForm;

begin
  Application.Initialize;
  Application.CreateForm(TEditForm, EditForm);
  Application.Run;
  WriteLn(EditForm.Code.Text);
end.
