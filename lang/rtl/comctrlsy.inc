{ ComCtrls's small controls: a header's Sections, a hot key's field, a combo box whose items have pictures }

type
  THeaderControl = class;
  THeaderSectionStyle = (hsText, hsOwnerDraw);

  THeaderSection = class(TCollectionItem)
  private
    FText: string;
    FWidth, FMinWidth, FMaxWidth, FImageIndex: Integer;
    FAlignment: TAlignment;
    FNoClick: Boolean;
    FStyle: THeaderSectionStyle;
    procedure SetText(const Value: string);
    function GetWidth: Integer;
    procedure SetWidth(Value: Integer);
    procedure SetMinWidth(Value: Integer);
    procedure SetMaxWidth(Value: Integer);
    procedure SetAlignment(Value: TAlignment);
    procedure SetImageIndex(Value: Integer);
    function GetAllowClick: Boolean;
    procedure SetAllowClick(Value: Boolean);
    function GetLeft: Integer;
    function GetRight: Integer;
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    property Left: Integer read GetLeft;
    property Right: Integer read GetRight;
    property Text: string read FText write SetText;
    property Width: Integer read GetWidth write SetWidth;
    property MinWidth: Integer read FMinWidth write SetMinWidth;
    property MaxWidth: Integer read FMaxWidth write SetMaxWidth;
    property Alignment: TAlignment read FAlignment write SetAlignment;
    property AllowClick: Boolean read GetAllowClick write SetAllowClick;
    { a picture of the header's Images; -1 none }
    property ImageIndex: Integer read FImageIndex write SetImageIndex;
    { (hsOwnerDraw: kept, its Text is drawn) }
    property Style: THeaderSectionStyle read FStyle write FStyle;
  end;

  THeaderSections = class(TCollection)
  private
    FHeader: THeaderControl;
    FReading: Boolean;
    function GetSection(Index: Integer): THeaderSection;
    procedure SetSection(Index: Integer; Value: THeaderSection);
  protected
    function GetOwner: TPersistent; override;
    procedure Update(Item: TCollectionItem); override;
  public
    constructor Create(AHeader: THeaderControl);
    function Add: THeaderSection;
    function Insert(Index: Integer): THeaderSection;
    property Items[Index: Integer]: THeaderSection read GetSection write SetSection; default;
  end;

  TSectionNotifyEvent = procedure(HeaderControl: THeaderControl; Section: THeaderSection) of object;

  THeaderControl = class(TCustomHeaderControl)
  private
    FSections: THeaderSections;
    FImages: TImageList;
    FOnSectionClick, FOnSectionResize: TSectionNotifyEvent;
    function GetSections: THeaderSections;
    procedure SetSections(Value: THeaderSections);
    procedure SetImages(Value: TImageList);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure SectionClick(Section: THeaderSection); virtual;
    procedure SectionResize(Section: THeaderSection); virtual;
  public
    destructor Destroy; override;
    procedure Click; override;
    procedure DoOther(Event: Integer); override;
    property Sections: THeaderSections read GetSections write SetSections;
    property Images: TImageList read FImages write SetImages;
    property OnSectionClick: TSectionNotifyEvent read FOnSectionClick write FOnSectionClick;
    property OnSectionResize: TSectionNotifyEvent read FOnSectionResize write FOnSectionResize;
  end;

  THKModifier = (hkShift, hkCtrl, hkAlt, hkExt);
  THKModifiers = set of THKModifier;
  THKInvalidKey = (hcNone, hcShift, hcCtrl, hcAlt, hcShiftCtrl, hcShiftAlt, hcCtrlAlt, hcShiftCtrlAlt);
  THKInvalidKeys = set of THKInvalidKey;

  { The keys pressed in it, as a shortcut (Menus' ShortCutToText); a key with one of InvalidKeys' shifts alone gets
    Modifiers too; Backspace, Delete or Space alone: none }
  TCustomHotKey = class(TCustomEdit)
  private
    FModifiers: THKModifiers;
    FInvalidKeys: THKInvalidKeys;
    FNotAuto: Boolean;
    function GetHotKey: TShortCut;
    procedure SetHotKey(Value: TShortCut);
    procedure SetModifiers(Value: THKModifiers);
    procedure SetInvalidKeys(Value: THKInvalidKeys);
    function GetAutoSize: Boolean;
    procedure SetAutoSize(Value: Boolean);
    procedure Rules;
  public
    constructor Create(AOwner: TComponent); override;
    procedure NPAttach(ABind: Pointer); override;
    property HotKey: TShortCut read GetHotKey write SetHotKey;
    property Modifiers: THKModifiers read FModifiers write SetModifiers;
    property InvalidKeys: THKInvalidKeys read FInvalidKeys write SetInvalidKeys;
    { kept }
    property AutoSize: Boolean read GetAutoSize write SetAutoSize;
  end;

  THotKey = class(TCustomHotKey)
  end;

  TCustomComboBoxEx = class;

  TComboExItem = class(TCollectionItem)
  private
    FCaption: string;
    FImageIndex, FSelectedImageIndex, FOverlayImageIndex, FIndent: Integer;
    FData: Pointer;
    procedure SetCaption(const Value: string);
    procedure SetImageIndex(Value: Integer);
    procedure SetSelectedImageIndex(Value: Integer);
    procedure SetOverlayImageIndex(Value: Integer);
    procedure SetIndent(Value: Integer);
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    property Data: Pointer read FData write FData;
    property Caption: string read FCaption write SetCaption;
    { pictures of the box's Images, -1 none: in its list, in its field (-1: ImageIndex), and one over it }
    property ImageIndex: Integer read FImageIndex write SetImageIndex;
    property SelectedImageIndex: Integer read FSelectedImageIndex write SetSelectedImageIndex;
    property OverlayImageIndex: Integer read FOverlayImageIndex write SetOverlayImageIndex;
    { so many times 10 pixels from the left, in the list }
    property Indent: Integer read FIndent write SetIndent;
  end;

  TComboExItems = class(TCollection)
  private
    FBox: TCustomComboBoxEx;
    FReading: Boolean;
    function GetItem(Index: Integer): TComboExItem;
    procedure SetItem(Index: Integer; Value: TComboExItem);
    procedure Sync;
  protected
    function GetOwner: TPersistent; override;
    procedure Update(Item: TCollectionItem); override;
  public
    constructor Create(ABox: TCustomComboBoxEx);
    function Add: TComboExItem;
    function Insert(Index: Integer): TComboExItem;
    function AddItem(const Caption: string; const ImageIndex, SelectedImageIndex, OverlayImageIndex, Indent: Integer;
      Data: Pointer): TComboExItem;
    property ComboItems[Index: Integer]: TComboExItem read GetItem;
    property Items[Index: Integer]: TComboExItem read GetItem write SetItem; default;
  end;

  TComboBoxExStyle = (csExDropDown, csExSimple, csExDropDownList);

  { ItemsEx: each with a picture of Images.  Items are their captions.  (In csExDropDown the field the user types in has
    no picture) }
  TCustomComboBoxEx = class(TComboBox)
  private
    FItemsEx: TComboExItems;
    FImages: TImageList;
    function GetItemsEx: TComboExItems;
    procedure SetItemsEx(Value: TComboExItems);
    procedure SetImages(Value: TImageList);
    function GetExStyle: TComboBoxExStyle;
    procedure SetExStyle(Value: TComboBoxExStyle);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState); override;
  public
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    property ItemsEx: TComboExItems read GetItemsEx write SetItemsEx;
    property Images: TImageList read FImages write SetImages;
    property Style: TComboBoxExStyle read GetExStyle write SetExStyle;
  end;

  TComboBoxEx = class(TCustomComboBoxEx)
  end;
