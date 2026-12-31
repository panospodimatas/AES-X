unit inheritbase;

interface

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Menus, ActnList, Forms, framespart, inheritdata;

type
  TBaseForm = class(TForm)
    Panel1: TPanel;
    OkButton: TButton;
    CancelButton: TButton;
    Label1: TLabel;
    Edit1: TEdit;
    Memo1: TMemo;
    Part: TPart;
    Timer1: TTimer;
    ActionList1: TActionList;
    actGo: TAction;
    MainMenu1: TMainMenu;
    File1: TMenuItem;
    miOpen: TMenuItem;
    miQuit: TMenuItem;
    procedure FormCreate(Sender: TObject);
    procedure OkButtonClick(Sender: TObject);
    procedure CancelButtonClick(Sender: TObject);
    procedure miOpenClick(Sender: TObject);
    procedure miQuitClick(Sender: TObject);
    procedure actGoExecute(Sender: TObject);
    procedure Edit1Change(Sender: TObject);
  protected
    procedure Told(const S: string); virtual;
  end;

  { no form file of its own: its parent's is its form }
  TPlainForm = class(TBaseForm)
  protected
    procedure Told(const S: string); override;
  end;

var
  BaseForm: TBaseForm;

implementation

{$R *.xfm}

procedure TBaseForm.Told(const S: string);
begin
  WriteLn(Name, ' (', ClassName, '): ', S);
end;

procedure TBaseForm.FormCreate(Sender: TObject);
begin
  Told('base create, ' + IntToStr(ComponentCount) + ' components');
end;

procedure TBaseForm.OkButtonClick(Sender: TObject);
begin
  Told('base ok: ' + (Sender as TButton).Caption);
end;

procedure TBaseForm.CancelButtonClick(Sender: TObject);
begin
  Told('base cancel');
end;

procedure TBaseForm.miOpenClick(Sender: TObject);
begin
  Told('base open');
end;

procedure TBaseForm.miQuitClick(Sender: TObject);
begin
  Told('base quit');
end;

procedure TBaseForm.actGoExecute(Sender: TObject);
begin
  Told('base go');
end;

procedure TBaseForm.Edit1Change(Sender: TObject);
begin
  Told('base change: ' + Edit1.Text);
end;

procedure TPlainForm.Told(const S: string);
begin
  WriteLn('plain: ', S);
end;

end.
