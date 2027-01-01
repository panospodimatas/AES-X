{ gxPascal's own: TTaskDialog, a part of Dialogs (its interface) }

type
  TTaskDialogFlag = (tfEnableHyperlinks, tfUseHiconMain, tfUseHiconFooter, tfAllowDialogCancellation,
    tfUseCommandLinks, tfUseCommandLinksNoIcon, tfExpandFooterArea, tfExpandedByDefault,
    tfVerificationFlagChecked, tfShowProgressBar, tfShowMarqueeProgressBar, tfCallbackTimer,
    tfPositionRelativeToWindow, tfRtlLayout, tfNoDefaultRadioButton, tfCanBeMinimized);
  TTaskDialogFlags = set of TTaskDialogFlag;
  TTaskDialogCommonButton = (tcbOk, tcbYes, tcbNo, tcbCancel, tcbRetry, tcbClose);
  TTaskDialogCommonButtons = set of TTaskDialogCommonButton;
  TTaskDialogIcon = 0..4;
  TProgressBarState = (pbsNormal, pbsError, pbsPaused);

const
  tdiNone = 0;
  tdiWarning = 1;
  tdiError = 2;
  tdiInformation = 3;
  tdiShield = 4;

type
  TCustomTaskDialog = class;
  TTaskDialogButtons = class;

  TTaskDialogProgressBar = class(TPersistent)
  private
    FClient: TCustomTaskDialog;
    FMarqueeSpeed: Cardinal;
    FMax, FMin, FPosition: Integer;
    FState: TProgressBarState;
    procedure SetMarqueeSpeed(Value: Cardinal);
    procedure SetMax(Value: Integer);
    procedure SetMin(Value: Integer);
    procedure SetPosition(Value: Integer);
    procedure SetState(Value: TProgressBarState);
  public
    constructor Create(AClient: TCustomTaskDialog);
    procedure Assign(Source: TPersistent); override;
  published
    property MarqueeSpeed: Cardinal read FMarqueeSpeed write SetMarqueeSpeed default 0;
    property Max: Integer read FMax write SetMax default 100;
    property Min: Integer read FMin write SetMin default 0;
    property Position: Integer read FPosition write SetPosition default 0;
    { (Windows' dialog shows it) }
    property State: TProgressBarState read FState write SetState default pbsNormal;
  end;

  TTaskDialogBaseButtonItem = class(TCollectionItem)
  private
    FCaption: string;
    FEnabled: Boolean;
    FModalResult: TModalResult;
    FCommandLinkHint: string;
    FElevationRequired: Boolean;
    function GetDefault: Boolean;
    procedure SetDefault(Value: Boolean);
    procedure SetEnabled(Value: Boolean);
    function Client: TCustomTaskDialog;
  protected
    function GetDisplayName: string; override;
    procedure DoSetEnabled; virtual;
  public
    constructor Create(Collection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    procedure Click; virtual;
    property ModalResult: TModalResult read FModalResult write FModalResult;
    { a button's, not a radio button's; here, as a form's file sets an item by what Items gives }
    property CommandLinkHint: string read FCommandLinkHint write FCommandLinkHint;
    property ElevationRequired: Boolean read FElevationRequired write FElevationRequired default False;
  published
    property Caption: string read FCaption write FCaption;
    property Default: Boolean read GetDefault write SetDefault default False;
    property Enabled: Boolean read FEnabled write SetEnabled default True;
  end;

  TTaskDialogButtonItem = class(TTaskDialogBaseButtonItem)
  protected
    procedure DoSetEnabled; override;
  public
    procedure Assign(Source: TPersistent); override;
  published
    { the second line of a command link (tfUseCommandLinks) }
    property CommandLinkHint;
    { Windows' shield on it }
    property ElevationRequired;
    property ModalResult;
  end;

  TTaskDialogRadioButtonItem = class(TTaskDialogBaseButtonItem)
  protected
    procedure DoSetEnabled; override;
  end;

  TTaskDialogButtonsEnumerator = class
  private
    FIndex: Integer;
    FCollection: TTaskDialogButtons;
  public
    constructor Create(ACollection: TTaskDialogButtons);
    function GetCurrent: TTaskDialogBaseButtonItem;
    function MoveNext: Boolean;
    property Current: TTaskDialogBaseButtonItem read GetCurrent;
  end;

  TTaskDialogButtons = class(TOwnedCollection)
  private
    FDefaultButton: TTaskDialogBaseButtonItem;
    function GetItem(Index: Integer): TTaskDialogBaseButtonItem;
    procedure SetItem(Index: Integer; Value: TTaskDialogBaseButtonItem);
  public
    function Add: TTaskDialogBaseButtonItem;
    function FindButton(AModalResult: TModalResult): TTaskDialogBaseButtonItem;
    function GetEnumerator: TTaskDialogButtonsEnumerator;
    property DefaultButton: TTaskDialogBaseButtonItem read FDefaultButton write FDefaultButton;
    property Items[Index: Integer]: TTaskDialogBaseButtonItem read GetItem write SetItem; default;
  end;

  TTaskDlgClickEvent = procedure(Sender: TObject; ModalResult: TModalResult; var CanClose: Boolean) of object;
  TTaskDlgTimerEvent = procedure(Sender: TObject; TickCount: Cardinal; var Reset: Boolean) of object;

  { Windows' task dialog; on the other systems a window of AESXCL's with the same things in it.  In a program
    without forms, and in hidden mode, it is printed and answered with its default button }
  TCustomTaskDialog = class(TComponent)
  private
    FTask: Pointer;
    FButton: TTaskDialogButtonItem;
    FButtons, FRadioButtons: TTaskDialogButtons;
    FCaption, FTitle, FText, FFooterText, FExpandedText, FExpandButtonCaption, FVerificationText, FURL: string;
    FCommonButtons: TTaskDialogCommonButtons;
    FDefaultButton: TTaskDialogCommonButton;
    FCustomMainIcon, FCustomFooterIcon: TIcon;
    FMainIcon, FFooterIcon: TTaskDialogIcon;
    FExpanded: Boolean;
    FFlags: TTaskDialogFlags;
    FHelpContext: Integer;
    FModalResult: TModalResult;
    FProgressBar: TTaskDialogProgressBar;
    FRadioButton: TTaskDialogRadioButtonItem;
    FFailure: TObject;
    FOnButtonClicked: TTaskDlgClickEvent;
    FOnDialogConstructed, FOnDialogCreated, FOnDialogDestroyed, FOnExpanded, FOnHyperlinkClicked, FOnNavigated,
      FOnRadioButtonClicked, FOnVerificationClicked: TNotifyEvent;
    FOnTimer: TTaskDlgTimerEvent;
    procedure SetButtons(Value: TTaskDialogButtons);
    procedure SetRadioButtons(Value: TTaskDialogButtons);
    procedure SetCustomMainIcon(Value: TIcon);
    procedure SetCustomFooterIcon(Value: TIcon);
    procedure SetMainIcon(Value: TTaskDialogIcon);
    procedure SetFooterIcon(Value: TTaskDialogIcon);
    procedure SetCaption(const Value: string);
    procedure SetTitle(const Value: string);
    procedure SetText(const Value: string);
    procedure SetFooterText(const Value: string);
    procedure SetExpandedText(const Value: string);
    procedure SetProgressBar(Value: TTaskDialogProgressBar);
    function GetHandle: THandle;
    procedure Fill;
    procedure ShowProgress;
    function Happened(What: Integer; N: PtrInt; const Link: string): Boolean;
  protected
    function CallEvent(What: Integer; N: PtrInt; Link: PAnsiChar): Boolean;
    procedure DoOnButtonClicked(AModalResult: TModalResult; var CanClose: Boolean); dynamic;
    procedure DoOnDialogConstructed; dynamic;
    procedure DoOnDialogCreated; dynamic;
    procedure DoOnDialogDestroyed; dynamic;
    procedure DoOnExpandButtonClicked(Expanded: Boolean); dynamic;
    procedure DoOnHyperlinkClicked(const AURL: string); dynamic;
    procedure DoOnNavigated; dynamic;
    procedure DoOnRadioButtonClicked(ButtonID: Integer); dynamic;
    procedure DoOnTimer(TickCount: Cardinal; var Reset: Boolean); dynamic;
    procedure DoOnVerificationClicked(Checked: Boolean); dynamic;
    function DoExecute(ParentWnd: THandle): Boolean; dynamic;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    { True: shown, and answered: ModalResult, RadioButton, tfVerificationFlagChecked in Flags }
    function Execute: Boolean; overload; dynamic;
    function Execute(ParentWnd: THandle): Boolean; overload; dynamic;
    { while it shows: made anew from the properties as they are now }
    procedure Navigate;
    { Windows' window while it shows, else 0 }
    property Handle: THandle read GetHandle;
    property Button: TTaskDialogButtonItem read FButton write FButton;
    property Buttons: TTaskDialogButtons read FButtons write SetButtons;
    property Caption: string read FCaption write SetCaption;
    property CommonButtons: TTaskDialogCommonButtons read FCommonButtons write FCommonButtons
      default [tcbOk, tcbCancel];
    property CustomFooterIcon: TIcon read FCustomFooterIcon write SetCustomFooterIcon;
    property CustomMainIcon: TIcon read FCustomMainIcon write SetCustomMainIcon;
    property DefaultButton: TTaskDialogCommonButton read FDefaultButton write FDefaultButton default tcbOk;
    property ExpandButtonCaption: string read FExpandButtonCaption write FExpandButtonCaption;
    property Expanded: Boolean read FExpanded;
    property ExpandedText: string read FExpandedText write SetExpandedText;
    property Flags: TTaskDialogFlags read FFlags write FFlags default [tfAllowDialogCancellation];
    property FooterIcon: TTaskDialogIcon read FFooterIcon write SetFooterIcon default tdiNone;
    property FooterText: string read FFooterText write SetFooterText;
    property HelpContext: Integer read FHelpContext write FHelpContext default 0;
    property MainIcon: TTaskDialogIcon read FMainIcon write SetMainIcon default tdiInformation;
    property ModalResult: TModalResult read FModalResult write FModalResult;
    property ProgressBar: TTaskDialogProgressBar read FProgressBar write SetProgressBar;
    property RadioButton: TTaskDialogRadioButtonItem read FRadioButton;
    property RadioButtons: TTaskDialogButtons read FRadioButtons write SetRadioButtons;
    property Text: string read FText write SetText;
    property Title: string read FTitle write SetTitle;
    property URL: string read FURL;
    property VerificationText: string read FVerificationText write FVerificationText;
    property OnButtonClicked: TTaskDlgClickEvent read FOnButtonClicked write FOnButtonClicked;
    property OnDialogConstructed: TNotifyEvent read FOnDialogConstructed write FOnDialogConstructed;
    property OnDialogCreated: TNotifyEvent read FOnDialogCreated write FOnDialogCreated;
    property OnDialogDestroyed: TNotifyEvent read FOnDialogDestroyed write FOnDialogDestroyed;
    property OnExpanded: TNotifyEvent read FOnExpanded write FOnExpanded;
    property OnHyperlinkClicked: TNotifyEvent read FOnHyperlinkClicked write FOnHyperlinkClicked;
    property OnNavigated: TNotifyEvent read FOnNavigated write FOnNavigated;
    property OnRadioButtonClicked: TNotifyEvent read FOnRadioButtonClicked write FOnRadioButtonClicked;
    property OnTimer: TTaskDlgTimerEvent read FOnTimer write FOnTimer;
    property OnVerificationClicked: TNotifyEvent read FOnVerificationClicked write FOnVerificationClicked;
  end;

  TTaskDialog = class(TCustomTaskDialog)
  published
    property Buttons;
    property Caption;
    property CommonButtons;
    property CustomFooterIcon;
    property CustomMainIcon;
    property DefaultButton;
    property ExpandButtonCaption;
    property ExpandedText;
    property Flags;
    property FooterIcon;
    property FooterText;
    property HelpContext;
    property MainIcon;
    property ProgressBar;
    property RadioButtons;
    property Text;
    property Title;
    property VerificationText;
    property OnButtonClicked;
    property OnDialogConstructed;
    property OnDialogCreated;
    property OnDialogDestroyed;
    property OnExpanded;
    property OnHyperlinkClicked;
    property OnNavigated;
    property OnRadioButtonClicked;
    property OnTimer;
    property OnVerificationClicked;
  end;

{ A message with a title over it }
function TaskMessageDlg(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint): Integer; overload;
function TaskMessageDlg(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint; DefaultButton: TMsgDlgBtn): Integer; overload;
{ (the dialog is in the middle of the screen: X and Y are kept for Delphi's sake) }
function TaskMessageDlgPos(const Title, Msg: string; DlgType: TMsgDlgType; Buttons: TMsgDlgButtons;
  HelpCtx: Longint; X, Y: Integer): Integer;
