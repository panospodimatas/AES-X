{ ncactnlist.inc - ActnList's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TActionList (VB6's ActionList, .nform actionlist): Named actions, each enabled or not; OnExecute runs them }
  TCustomActionList = class(TNCComponent)
  private
    function GetCount: Integer;
    function GetActionNames(AIndex: Integer): string;
    function GetActionName: string;
  public
    class function NCWord: string; override;
    property Count: Integer read GetCount;
    property ActionNames[AIndex: Integer]: string read GetActionNames;
    property ActionName: string read GetActionName;
    function Execute(const AName: string): Boolean;
    procedure SetEnabled(const AName: string; AValue: Boolean);
    function IsEnabled(const AName: string): Boolean;
    procedure Add(const AName: string);
    property OnExecute: TNotifyEvent read FOnExecute write FOnExecute;
  end;

{$IFNDEF NC_OWN_TActionList}
  TActionList = class(TCustomActionList)
  end;
{$ENDIF}

