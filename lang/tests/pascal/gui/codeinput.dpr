program codeinput;
{ inject: wait:900;nclickw:200,10;wait:300;ntype:x;wait:200;nkey:0D,0,1C0D;ntype:Abc;wait:400;pick:0;nkey:5D,0,5D00;wait:900;close }
{ A TCodeEdit typed into, its events and its own menu (codeform.pas) }

uses
  SysUtils, Forms, CodeForm;

begin
  Application.Initialize;
  Application.CreateForm(TEditForm, EditForm);
  Application.Run;
  Write(StringReplace(EditForm.Code.Text, #10, '|', [rfReplaceAll]));
  WriteLn(' changed ', EditForm.Changes > 0, ' at ', EditForm.Where.Caption);
end.
