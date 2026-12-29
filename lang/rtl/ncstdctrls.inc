{ ncstdctrls.inc - StdCtrls's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TLabel (VB6's Label, .nform label): Text the user does not edit }
  TCustomLabel = class(TGraphicControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TLabel}
  TLabel = class(TCustomLabel)
  end;
{$ENDIF}

  { TButton (VB6's CommandButton, .nform button): A push button }
  TCustomButton = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TButton}
  TButton = class(TCustomButton)
  end;
{$ENDIF}

  { TCheckBox (VB6's CheckBox, .nform check): On or off }
  TCustomCheckBox = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property Checked: Boolean read GetChecked write SetChecked;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TCheckBox}
  TCheckBox = class(TCustomCheckBox)
  end;
{$ENDIF}

  { TCheckBox3 (VB6's CheckBox, .nform check3): On, off or mixed (Delphi's TCheckBox with AllowGrayed) }
  TCustomCheckBox3 = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property Checked: Boolean read GetChecked write SetChecked;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TCheckBox3}
  TCheckBox3 = class(TCustomCheckBox3)
  end;
{$ENDIF}

  { TRadioButton (VB6's OptionButton, .nform radio): One of a group: the radio buttons of one layout }
  TCustomRadioButton = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property Checked: Boolean read GetChecked write SetChecked;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TRadioButton}
  TRadioButton = class(TCustomRadioButton)
  end;
{$ENDIF}

  { TEdit (VB6's TextBox, .nform edit): A line of text the user edits (or several, multiline) }
  TCustomEdit = class(TWinControl)
  private
    function GetText: string;
    procedure SetText(const Value: string);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  public
    class function NCWord: string; override;
    property Text: string read GetText write SetText;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
  end;

{$IFNDEF NC_OWN_TEdit}
  TEdit = class(TCustomEdit)
  end;
{$ENDIF}

  { TComboBox (VB6's ComboBox, .nform combo): An edit with a list to choose from }
  TCustomComboBox = class(TWinControl)
  private
    function GetText: string;
    procedure SetText(const Value: string);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
    function GetItems: TStrings;
    procedure SetItems(const Value: TStrings);
  public
    class function NCWord: string; override;
    property Text: string read GetText write SetText;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    property Items: TStrings read GetItems write SetItems;
    procedure Clear;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
  end;

{$IFNDEF NC_OWN_TComboBox}
  TComboBox = class(TCustomComboBox)
  end;
{$ENDIF}

  { TDropDownList (VB6's ComboBox, .nform popup): A list that drops down, one element chosen (Delphi's TComboBox with csDropDownList) }
  TCustomDropDownList = class(TWinControl)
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
  end;

{$IFNDEF NC_OWN_TDropDownList}
  TDropDownList = class(TCustomDropDownList)
  end;
{$ENDIF}

  { TListBox (VB6's ListBox, .nform listbox): A list of elements }
  TCustomListBox = class(TWinControl)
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

{$IFNDEF NC_OWN_TListBox}
  TListBox = class(TCustomListBox)
  end;
{$ENDIF}

  { TScrollBar (VB6's HScrollBar, .nform scrollbar): A scroll bar, across or upright (Vertical) }
  TCustomScrollBar = class(TWinControl)
  private
    function GetMin: Integer;
    procedure SetMin(Value: Integer);
    function GetMax: Integer;
    procedure SetMax(Value: Integer);
    function GetPosition: Integer;
    procedure SetPosition(Value: Integer);
    function GetSmallChange: Integer;
    procedure SetSmallChange(Value: Integer);
    function GetLargeChange: Integer;
    procedure SetLargeChange(Value: Integer);
    function GetPageSize: Integer;
    procedure SetPageSize(Value: Integer);
  public
    class function NCWord: string; override;
    property Min: Integer read GetMin write SetMin;
    property Max: Integer read GetMax write SetMax;
    property Position: Integer read GetPosition write SetPosition;
    property SmallChange: Integer read GetSmallChange write SetSmallChange;
    property LargeChange: Integer read GetLargeChange write SetLargeChange;
    property PageSize: Integer read GetPageSize write SetPageSize;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TScrollBar}
  TScrollBar = class(TCustomScrollBar)
  end;
{$ENDIF}

  { TMemo (VB6's TextView, .nform textview): Text of many lines }
  TCustomMemo = class(TWinControl)
  private
    function GetText: string;
    procedure SetText(const Value: string);
  public
    class function NCWord: string; override;
    property Text: string read GetText write SetText;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
  end;

{$IFNDEF NC_OWN_TMemo}
  TMemo = class(TCustomMemo)
  end;
{$ENDIF}

  { TGroupBox (VB6's Frame, .nform groupbox): A titled frame around its own layout (VB6's Frame) }
  TCustomGroupBox = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
  end;

{$IFNDEF NC_OWN_TGroupBox}
  TGroupBox = class(TCustomGroupBox)
  end;
{$ENDIF}

  { TStaticText (VB6's StaticText, .nform statictext): A label in a frame }
  TCustomStaticText = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TStaticText}
  TStaticText = class(TCustomStaticText)
  end;
{$ENDIF}

