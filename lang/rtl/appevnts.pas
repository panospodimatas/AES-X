unit AppEvnts;
{ gxPascal's AppEvnts: TApplicationEvents, the program's events (Application's) as a component's; as many as a program has,
  each on its form, hear them, the last one made first. OnMessage, OnShortCut, OnHelp, OnShowHint and OnSettingChange are
  Windows's: none. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, ActnList, Forms;

type
  TCustomApplicationEvents = class(TNPAppEvents)
  public
    { its events first, from now on }
    procedure Activate;
    { in a handler: the others do not hear this event }
    procedure CancelDispatch;
  end;

  TApplicationEvents = class(TCustomApplicationEvents)
  end;

implementation

procedure TCustomApplicationEvents.Activate;
begin
  NPFirst;
end;

procedure TCustomApplicationEvents.CancelDispatch;
begin
  NPCancel;
end;

end.
