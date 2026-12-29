{ ncvaledit.inc - ValEdit's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TValueListEditor (VB6's ValueList, .nform valuelisteditor): Keys and their values, a row each }
  TCustomValueListEditor = class(TWinControl)
  private
    function GetCol: Integer;
    procedure SetCol(Value: Integer);
    function GetRow: Integer;
    procedure SetRow(Value: Integer);
    function GetDefaultColWidth: Integer;
    procedure SetDefaultColWidth(Value: Integer);
    function GetDefaultRowHeight: Integer;
    procedure SetDefaultRowHeight(Value: Integer);
    function GetCount: Integer;
    function GetKeys(AIndex: Integer): string;
    function GetValues(const AKey: string): string;
  public
    class function NCWord: string; override;
    property Col: Integer read GetCol write SetCol;
    property Row: Integer read GetRow write SetRow;
    property DefaultColWidth: Integer read GetDefaultColWidth write SetDefaultColWidth;
    property DefaultRowHeight: Integer read GetDefaultRowHeight write SetDefaultRowHeight;
    property Count: Integer read GetCount;
    property Keys[AIndex: Integer]: string read GetKeys;
    property Values[AKey: string]: string read GetValues;
    procedure SetValue(const AKey: string; const AValue: string);
    procedure InsertRow(const AKey: string; const AValue: string);
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TValueListEditor}
  TValueListEditor = class(TCustomValueListEditor)
  end;
{$ENDIF}

