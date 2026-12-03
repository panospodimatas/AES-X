{ ncmenus.inc - Menus's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TMenuItem (VB6's Menu, .nform item): A menu of the menu bar, or an item of one }
  TCustomMenuItem = class(TNCComponent)
  private
    function GetEnabled: Boolean;
    procedure SetEnabled(Value: Boolean);
    function GetVisible: Boolean;
    procedure SetVisible(Value: Boolean);
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
  public
    class function NCWord: string; override;
    property Enabled: Boolean read GetEnabled write SetEnabled;
    property Visible: Boolean read GetVisible write SetVisible;
    property Caption: string read GetCaption write SetCaption;
    property Checked: Boolean read GetChecked write SetChecked;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TMenuItem}
  TMenuItem = class(TCustomMenuItem)
  end;
{$ENDIF}

  { TPopupMenu (VB6's PopupMenu, .nform popupmenu): A menu of its own items, shown where the program says (Popup); each item's Click as for the menu bar's }
  TCustomPopupMenu = class(TNCComponent)
  private
    function GetCount: Integer;
  public
    class function NCWord: string; override;
    property Count: Integer read GetCount;
    procedure Popup(AX: Integer; AY: Integer);
    procedure PopupAtCursor;
  end;

{$IFNDEF NC_OWN_TPopupMenu}
  TPopupMenu = class(TCustomPopupMenu)
  end;
{$ENDIF}

