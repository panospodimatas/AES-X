unit inheritlast;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, Forms, inheritbase, inheritedit;

type
  { nothing here between it and TEditForm has a form file }
  TMiddle = class(TEditForm)
  end;

  TLastForm = class(TMiddle)
    Last: TEdit;
  protected
    procedure Told(const S: string); override;
  end;

var
  LastForm: TLastForm;

implementation

{$R *.xfm}

procedure TLastForm.Told(const S: string);
begin
  inherited Told('last: ' + S);
end;

end.
