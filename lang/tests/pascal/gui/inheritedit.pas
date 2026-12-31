unit inheritedit;

interface

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Menus, ActnList, Forms, inheritbase, inheritdata;

type
  TEditForm = class(TBaseForm)
    ApplyButton: TButton;
    Extra: TCheckBox;
    miSave: TMenuItem;
    Wide: TWidePart;
    procedure FormCreate(Sender: TObject);
    procedure OkButtonClick(Sender: TObject);
    procedure ApplyButtonClick(Sender: TObject);
    procedure miSaveClick(Sender: TObject);
    procedure Other(Sender: TObject);
  end;

var
  EditForm: TEditForm;

implementation

{$R *.xfm}

procedure TEditForm.FormCreate(Sender: TObject);
begin
  inherited;
  Told('edit create');
end;

procedure TEditForm.OkButtonClick(Sender: TObject);
begin
  Told('edit ok');
  inherited;
end;

procedure TEditForm.ApplyButtonClick(Sender: TObject);
begin
  Told('apply ' + BoolToStr(Extra.Checked, True));
end;

procedure TEditForm.miSaveClick(Sender: TObject);
begin
  Told('save');
end;

procedure TEditForm.Other(Sender: TObject);
begin
  Told('other');
end;

end.
