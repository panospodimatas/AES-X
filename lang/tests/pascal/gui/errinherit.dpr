// error: 8: 'Gone' is inherited, but the form of TBaseForm has no such component
program ErrInherit;
{ a form that comes from another: what its file says of a component the other has not }
uses
  Forms, framespart in 'framespart.pas' {Part: TFrame}, inheritdata in 'inheritdata.pas' {WidePart: TFrame},
  inheritbase in 'inheritbase.pas' {BaseForm}, errinheritform in 'errinheritform.pas' {BadForm};

{$R *.res}

begin
  Application.Initialize;
  Application.CreateForm(TBadForm, BadForm);
  Application.Run;
end.
