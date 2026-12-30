unit framesouter;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, Forms, framespart;

type
  TOuter = class(TFrame)
    Panel1: TPanel;
    Check1: TCheckBox;
    Inner: TPart;
  end;

implementation

{$R *.xfm}

end.
