unit MdiSheet;

{$mode delphi}

interface

uses
  SysUtils, Classes, Controls, Forms, StdCtrls;

type
  TSheet = class(TForm)
    Note: TEdit;
    procedure FormCloseQuery(Sender: TObject; var CanClose: Boolean);
    procedure FormDestroy(Sender: TObject);
  end;

implementation

{$R mdisheet.xfm}

procedure TSheet.FormCloseQuery(Sender: TObject; var CanClose: Boolean);
begin
  CanClose := Tag = 0;
  WriteLn('  ', Caption, ' asked: ', CanClose);
end;

procedure TSheet.FormDestroy(Sender: TObject);
begin
  WriteLn('  ', Caption, ' with "', Note.Text, '" goes');
end;

end.
