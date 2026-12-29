{ ncchecklst.inc - CheckLst's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TCheckListBox (VB6's ListBox, .nform checklistbox): A list of elements, each with a check box }
  TCustomCheckListBox = class(TWinControl)
  private
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
    function GetItems: TStrings;
    procedure SetItems(const Value: TStrings);
    function GetText: string;
  public
    class function NCWord: string; override;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    property Items: TStrings read GetItems write SetItems;
    procedure Clear;
    property Text: string read GetText;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
  end;

{$IFNDEF NC_OWN_TCheckListBox}
  TCheckListBox = class(TCustomCheckListBox)
  end;
{$ENDIF}

