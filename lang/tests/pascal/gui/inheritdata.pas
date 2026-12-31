unit inheritdata;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, Forms, framespart;

type
  { a frame that comes from another }
  TWidePart = class(TPart)
    More: TCheckBox;
    procedure MoreClick(Sender: TObject);
  end;

implementation

{$R *.xfm}

procedure TWidePart.MoreClick(Sender: TObject);
begin
  WriteLn(Name, ': more ', More.Checked, ' ', Edit1.Text);
end;

end.
