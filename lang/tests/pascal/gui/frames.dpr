program Frames;
{ frames on a form, twice and one in another; what the form's file changes there; a frame the program makes; a data module
  whose actions and pictures the form's controls have; the form's menu as objects }
uses
  Forms, framesmain in 'framesmain.pas' {MainForm}, framesdata in 'framesdata.pas' {Data: TDataModule},
  framespart in 'framespart.pas' {Part: TFrame}, framesouter in 'framesouter.pas' {Outer: TFrame};

{$R *.res}

begin
  Application.Initialize;
  Application.CreateForm(TData, Data);
  Application.CreateForm(TMainForm, MainForm);
  WriteLn(Screen.FormCount, ' ', Screen.DataModuleCount);
  MainForm.Report;
  Application.Run;
end.
