{ ComCtrls's second part (the interface): a tree view's nodes, a list view's rows and columns, a status bar's
  panels as Delphi's objects, on AESXCL's (ax_node_*, ax_items_*, ax_sections_*, ax_panels_*). Written from Delphi's
  documentation. An object is made as it is first asked for, so what an .xfm has costs nothing until then. }

  TTreeNode = class;
  TTreeNodes = class;
  TTreeView = class;
  TListItem = class;
  TListItems = class;
  TListView = class;
  TStatusBar = class;

  TSortType = (stNone, stData, stText, stBoth);
  TNodeAttachMode = (naAdd, naAddFirst, naAddChild, naAddChildFirst, naInsert);
  TTVChangedEvent = procedure(Sender: TObject; Node: TTreeNode) of object;
  TTVExpandedEvent = procedure(Sender: TObject; Node: TTreeNode) of object;
  TTVChangingEvent = procedure(Sender: TObject; Node: TTreeNode; var AllowChange: Boolean) of object;
  TTVExpandingEvent = procedure(Sender: TObject; Node: TTreeNode; var AllowExpansion: Boolean) of object;
  TTVCollapsingEvent = procedure(Sender: TObject; Node: TTreeNode; var AllowCollapse: Boolean) of object;
  { a click on the node, the row already selected: its text edited in its place; what was typed is S }
  TTVEditingEvent = procedure(Sender: TObject; Node: TTreeNode; var AllowEdit: Boolean) of object;
  TTVEditedEvent = procedure(Sender: TObject; Node: TTreeNode; var S: string) of object;
  { drawn by the program on the view's Canvas: DefaultDraw True: the view draws it too, in the Canvas's Font.Color,
    Font.Style and Brush.Color }
  TCustomDrawStateFlag = (cdsSelected, cdsGrayed, cdsDisabled, cdsChecked, cdsFocused, cdsDefault, cdsHot, cdsMarked,
    cdsIndeterminate);
  TCustomDrawState = set of TCustomDrawStateFlag;
  TCustomDrawStage = (cdPrePaint, cdPostPaint, cdPreErase, cdPostErase);
  TTVCustomDrawEvent = procedure(Sender: TCustomTreeView; const ARect: TRect; var DefaultDraw: Boolean) of object;
  TTVCustomDrawItemEvent = procedure(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState;
    var DefaultDraw: Boolean) of object;
  TTVAdvancedCustomDrawEvent = procedure(Sender: TCustomTreeView; const ARect: TRect; Stage: TCustomDrawStage;
    var DefaultDraw: Boolean) of object;
  TTVAdvancedCustomDrawItemEvent = procedure(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState;
    Stage: TCustomDrawStage; var PaintImages, DefaultDraw: Boolean) of object;
  TTVCompareEvent = procedure(Sender: TObject; Node1, Node2: TTreeNode; Data: Integer; var Compare: Integer) of object;
  TTVCompare = function(Node1, Node2: TTreeNode; Data: PtrInt): Integer; stdcall;

  { A node: the tree's own, freed with it (or by its Delete, or its Free) }
  TTreeNode = class(TPersistent)
  private
    FNodes: TTreeNodes;
    FID: Integer;
    FAt: Integer;
    FDead: Boolean;
    FData: Pointer;
    FStateIndex: Integer;
    FSelectedIndex: Integer;
    function Ctl: Pointer;
    function Near(Which: Integer): TTreeNode;
    function GetText: string;
    procedure SetText(const Value: string);
    function GetParent: TTreeNode;
    function GetLevel: Integer;
    function GetCount: Integer;
    function GetItem(Index: Integer): TTreeNode;
    function GetIndex: Integer;
    function GetAbsoluteIndex: Integer;
    function GetHasChildren: Boolean;
    procedure SetHasChildren(Value: Boolean);
    function GetExpanded: Boolean;
    procedure SetExpanded(Value: Boolean);
    function GetSelected: Boolean;
    procedure SetSelected(Value: Boolean);
    function GetImageIndex: Integer;
    procedure SetImageIndex(Value: Integer);
    procedure SetSelectedIndex(Value: Integer);
    function GetTreeView: TTreeView;
    function GetVisible: Boolean;
  public
    constructor Create(AOwner: TTreeNodes);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure Delete;
    procedure DeleteChildren;
    procedure Expand(Recurse: Boolean);
    procedure Collapse(Recurse: Boolean);
    function GetFirstChild: TTreeNode;
    function GetLastChild: TTreeNode;
    function GetNextSibling: TTreeNode;
    function GetPrevSibling: TTreeNode;
    function GetNextChild(Value: TTreeNode): TTreeNode;
    function GetPrevChild(Value: TTreeNode): TTreeNode;
    { as the tree lists them all }
    function GetNext: TTreeNode;
    function GetPrev: TTreeNode;
    { ... those whose parents are open }
    function GetNextVisible: TTreeNode;
    function GetPrevVisible: TTreeNode;
    function HasAsParent(Value: TTreeNode): Boolean;
    { its place in the tree; empty: it is in none that is open }
    function DisplayRect(TextOnly: Boolean): TRect;
    function EditText: Boolean;
    procedure EndEdit(Cancel: Boolean);
    function IndexOf(Value: TTreeNode): Integer;
    procedure MakeVisible;
    procedure MoveTo(Destination: TTreeNode; Mode: TNodeAttachMode);
    function AlphaSort(ARecurse: Boolean = False): Boolean;
    function CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean = False): Boolean;
    property AbsoluteIndex: Integer read GetAbsoluteIndex;
    property Count: Integer read GetCount;
    property Data: Pointer read FData write FData;
    property Deleting: Boolean read FDead;
    property Expanded: Boolean read GetExpanded write SetExpanded;
    property Focused: Boolean read GetSelected write SetSelected;
    { True with no children yet: it can be opened; the tree's OnExpanding brings them }
    property HasChildren: Boolean read GetHasChildren write SetHasChildren;
    property ImageIndex: Integer read GetImageIndex write SetImageIndex;
    property Index: Integer read GetIndex;
    property IsVisible: Boolean read GetVisible;
    property Item[Index: Integer]: TTreeNode read GetItem; default;
    { AESXCL's number of it }
    property ItemId: Integer read FID;
    property Level: Integer read GetLevel;
    property Owner: TTreeNodes read FNodes;
    property Parent: TTreeNode read GetParent;
    property Selected: Boolean read GetSelected write SetSelected;
    property SelectedIndex: Integer read FSelectedIndex write SetSelectedIndex;
    { kept, not shown }
    property StateIndex: Integer read FStateIndex write FStateIndex;
    property Text: string read GetText write SetText;
    property TreeView: TTreeView read GetTreeView;
  end;

  TTreeNodesEnumerator = class
  private
    FNodes: TTreeNodes;
    FAt: Integer;
  public
    constructor Create(ANodes: TTreeNodes);
    function GetCurrent: TTreeNode;
    function MoveNext: Boolean;
    property Current: TTreeNode read GetCurrent;
  end;

  { A tree view's Items }
  TTreeNodes = class(TPersistent)
  private
    FTree: TTreeView;
    FObjs: TList;
    FUpdates: Integer;
    function Ctl: Pointer;
    function Obj(ID: Integer): TTreeNode;
    function Put(AParent, ABefore: Integer; const S: string; Ptr: Pointer): TTreeNode;
    procedure Forget(N: TTreeNode);
    procedure ForgetUnder(ID: Integer);
    procedure Drop(N: TTreeNode);
    function GetCount: Integer;
    function GetItem(Index: Integer): TTreeNode;
    procedure SetItem(Index: Integer; Value: TTreeNode);
    procedure Sort(AParent: Integer; Proc: TTVCompare; Data: PtrInt; Recurse: Boolean);
  public
    constructor Create(AOwner: TTreeView);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    { after Sibling's last; nil: at the top }
    function Add(Sibling: TTreeNode; const S: string): TTreeNode;
    function AddObject(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
    function AddFirst(Sibling: TTreeNode; const S: string): TTreeNode;
    function AddObjectFirst(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
    function AddChild(AParent: TTreeNode; const S: string): TTreeNode;
    function AddChildObject(AParent: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
    function AddChildFirst(AParent: TTreeNode; const S: string): TTreeNode;
    function AddChildObjectFirst(AParent: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
    { in front of Sibling }
    function Insert(Sibling: TTreeNode; const S: string): TTreeNode;
    function InsertObject(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
    procedure Delete(Node: TTreeNode);
    procedure Clear;
    procedure BeginUpdate;
    procedure EndUpdate;
    function GetFirstNode: TTreeNode;
    { by AESXCL's number; nil: not a node }
    function GetNode(ItemId: Integer): TTreeNode;
    function GetEnumerator: TTreeNodesEnumerator;
    function AlphaSort(ARecurse: Boolean = False): Boolean;
    function CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean = True): Boolean;
    property Count: Integer read GetCount;
    property Item[Index: Integer]: TTreeNode read GetItem write SetItem; default;
    property Owner: TTreeView read FTree;
  end;

  { (TCustomTreeView's ItemText, ParentIndex, AddChild ...: by AESXCL's numbers, as before) }
  TTreeView = class(TCustomTreeView)
  private
    FNodes: TTreeNodes;
    FImages: TImageList;
    FSortType: TSortType;
    FHideSelection: Boolean;
    FReadOnly: Boolean;
    FRowSelect: Boolean;
    FShowButtons: Boolean;
    FShowLines: Boolean;
    FShowRoot: Boolean;
    FHotTrack: Boolean;
    FAutoExpand: Boolean;
    FOnTVChange: TTVChangedEvent;
    FOnChanging: TTVChangingEvent;
    FOnExpanding: TTVExpandingEvent;
    FOnExpanded: TTVExpandedEvent;
    FOnCollapsing: TTVCollapsingEvent;
    FOnCollapsed: TTVExpandedEvent;
    FOnAddition: TTVExpandedEvent;
    FOnDeletion: TTVExpandedEvent;
    FOnCompare: TTVCompareEvent;
    FOnEditing: TTVEditingEvent;
    FOnEdited: TTVEditedEvent;
    FOnCancelEdit: TTVChangedEvent;
    FOnCustomDraw: TTVCustomDrawEvent;
    FOnCustomDrawItem: TTVCustomDrawItemEvent;
    FOnAdvancedCustomDraw: TTVAdvancedCustomDrawEvent;
    FOnAdvancedCustomDrawItem: TTVAdvancedCustomDrawItemEvent;
    procedure SetReadOnly(Value: Boolean);
    procedure SetOnCustomDraw(const Value: TTVCustomDrawEvent);
    procedure SetOnCustomDrawItem(const Value: TTVCustomDrawItemEvent);
    procedure SetOnAdvancedCustomDraw(const Value: TTVAdvancedCustomDrawEvent);
    procedure SetOnAdvancedCustomDrawItem(const Value: TTVAdvancedCustomDrawItemEvent);
    procedure TellDraws;
    procedure DrawAsked(Query: Pointer);
    procedure EditAsked(Query: Pointer);
    function GetItems: TTreeNodes;
    procedure SetItems(Value: TTreeNodes);
    function GetSelection: TTreeNode;
    procedure SetSelection(Value: TTreeNode);
    function GetTopItem: TTreeNode;
    procedure SetTopItem(Value: TTreeNode);
    procedure SetImages(Value: TImageList);
    procedure SetSortType(Value: TSortType);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    procedure Change; override;
    function IsEditing: Boolean;
    procedure FullExpand;
    procedure FullCollapse;
    function GetNodeAt(X, Y: Integer): TTreeNode;
    function AlphaSort(ARecurse: Boolean = True): Boolean;
    function CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean = True): Boolean;
    { a line a node, a tab a level }
    procedure LoadFromFile(const FileName: string);
    procedure LoadFromStream(Stream: TStream);
    procedure SaveToFile(const FileName: string);
    procedure SaveToStream(Stream: TStream);
    property Items: TTreeNodes read GetItems write SetItems;
    property Selected: TTreeNode read GetSelection write SetSelection;
    property TopItem: TTreeNode read GetTopItem write SetTopItem;
    property Images: TImageList read FImages write SetImages;
    property SortType: TSortType read FSortType write SetSortType;
    { True: no node is edited by a click }
    property ReadOnly: Boolean read FReadOnly write SetReadOnly;
    { kept, the look is AESXCL's }
    property AutoExpand: Boolean read FAutoExpand write FAutoExpand;
    property HideSelection: Boolean read FHideSelection write FHideSelection;
    property HotTrack: Boolean read FHotTrack write FHotTrack;
    property RowSelect: Boolean read FRowSelect write FRowSelect;
    property ShowButtons: Boolean read FShowButtons write FShowButtons;
    property ShowLines: Boolean read FShowLines write FShowLines;
    property ShowRoot: Boolean read FShowRoot write FShowRoot;
    property OnAddition: TTVExpandedEvent read FOnAddition write FOnAddition;
    property OnAdvancedCustomDraw: TTVAdvancedCustomDrawEvent read FOnAdvancedCustomDraw write SetOnAdvancedCustomDraw;
    property OnAdvancedCustomDrawItem: TTVAdvancedCustomDrawItemEvent read FOnAdvancedCustomDrawItem
      write SetOnAdvancedCustomDrawItem;
    property OnCancelEdit: TTVChangedEvent read FOnCancelEdit write FOnCancelEdit;
    property OnCustomDraw: TTVCustomDrawEvent read FOnCustomDraw write SetOnCustomDraw;
    property OnCustomDrawItem: TTVCustomDrawItemEvent read FOnCustomDrawItem write SetOnCustomDrawItem;
    property OnEdited: TTVEditedEvent read FOnEdited write FOnEdited;
    property OnEditing: TTVEditingEvent read FOnEditing write FOnEditing;
    property OnChange: TTVChangedEvent read FOnTVChange write FOnTVChange;
    property OnChanging: TTVChangingEvent read FOnChanging write FOnChanging;
    property OnCollapsed: TTVExpandedEvent read FOnCollapsed write FOnCollapsed;
    property OnCollapsing: TTVCollapsingEvent read FOnCollapsing write FOnCollapsing;
    property OnCompare: TTVCompareEvent read FOnCompare write FOnCompare;
    property OnDeletion: TTVExpandedEvent read FOnDeletion write FOnDeletion;
    property OnExpanded: TTVExpandedEvent read FOnExpanded write FOnExpanded;
    property OnExpanding: TTVExpandingEvent read FOnExpanding write FOnExpanding;
  end;

  TViewStyle = (vsIcon, vsSmallIcon, vsList, vsReport);
  TItemState = (isNone, isCut, isDropHilited, isFocused, isSelected, isActivating);
  TItemStates = set of TItemState;
  TItemChange = (ctText, ctImage, ctState);
  TSearchDirection = (sdLeft, sdRight, sdAbove, sdBelow, sdAll);
  TLVChangeEvent = procedure(Sender: TObject; Item: TListItem; Change: TItemChange) of object;
  TLVSelectItemEvent = procedure(Sender: TObject; Item: TListItem; Selected: Boolean) of object;
  { OwnerData's }
  TItemFind = (ifData, ifPartialString, ifExactString, ifNearest);
  TLVOwnerDataEvent = procedure(Sender: TObject; Item: TListItem) of object;
  TLVOwnerDataFindEvent = procedure(Sender: TObject; Find: TItemFind; const FindString: string; const FindPosition: TPoint;
    FindData: Pointer; StartIndex: Integer; Direction: TSearchDirection; Wrap: Boolean; var Index: Integer) of object;
  TLVOwnerDataHintEvent = procedure(Sender: TObject; StartIndex, EndIndex: Integer) of object;
  TLVOwnerDataStateChangeEvent = procedure(Sender: TObject; StartIndex, EndIndex: Integer;
    OldState, NewState: TItemStates) of object;
  TLVNotifyEvent = procedure(Sender: TObject; Item: TListItem) of object;
  TLVDeletedEvent = TLVNotifyEvent;
  TLVCheckedItemEvent = TLVNotifyEvent;
  TLVEditingEvent = procedure(Sender: TObject; Item: TListItem; var AllowEdit: Boolean) of object;
  TLVEditedEvent = procedure(Sender: TObject; Item: TListItem; var S: string) of object;
  TDisplayCode = (drBounds, drIcon, drLabel, drSelectBounds);
  TLVCustomDrawEvent = procedure(Sender: TCustomListView; const ARect: TRect; var DefaultDraw: Boolean) of object;
  TLVCustomDrawItemEvent = procedure(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState;
    var DefaultDraw: Boolean) of object;
  { a cell of a column after the first: SubItem 1 is SubItems[0] }
  TLVCustomDrawSubItemEvent = procedure(Sender: TCustomListView; Item: TListItem; SubItem: Integer;
    State: TCustomDrawState; var DefaultDraw: Boolean) of object;
  TLVAdvancedCustomDrawEvent = procedure(Sender: TCustomListView; const ARect: TRect; Stage: TCustomDrawStage;
    var DefaultDraw: Boolean) of object;
  TLVAdvancedCustomDrawItemEvent = procedure(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState;
    Stage: TCustomDrawStage; var DefaultDraw: Boolean) of object;
  TLVDrawItemEvent = procedure(Sender: TCustomListView; Item: TListItem; Rect: TRect; State: TOwnerDrawState) of object;
  TLVCompareEvent = procedure(Sender: TObject; Item1, Item2: TListItem; Data: Integer; var Compare: Integer) of object;
  TLVCompare = function(Item1, Item2: TListItem; Data: PtrInt): Integer; stdcall;

  { A list view's column }
  TListColumn = class(TCollectionItem)
  private
    FCaption: string;
    FWidth: Integer;
    FMinWidth: Integer;
    FMaxWidth: Integer;
    FAlignment: TAlignment;
    FImageIndex: Integer;
    FTag: PtrInt;
    FAutoSize: Boolean;
    procedure SetCaption(const Value: string);
    procedure SetWidth(Value: Integer);
    procedure SetAlignment(Value: TAlignment);
    procedure SetMinWidth(Value: Integer);
    procedure SetMaxWidth(Value: Integer);
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    property Caption: string read FCaption write SetCaption;
    { ColumnTextWidth (-1): its widest cell's; ColumnHeaderWidth (-2): its Caption's too }
    property Width: Integer read FWidth write SetWidth;
    property Alignment: TAlignment read FAlignment write SetAlignment;
    { as narrow, as wide as the user may drag it (MaxWidth 0: any) }
    property MinWidth: Integer read FMinWidth write SetMinWidth;
    property MaxWidth: Integer read FMaxWidth write SetMaxWidth;
    { kept }
    property AutoSize: Boolean read FAutoSize write FAutoSize;
    property ImageIndex: Integer read FImageIndex write FImageIndex;
    property Tag: PtrInt read FTag write FTag;
  end;

  TListColumns = class(TCollection)
  private
    FList: TListView;
    FReading: Boolean;
    function GetCol(Index: Integer): TListColumn;
    procedure SetCol(Index: Integer; Value: TListColumn);
    procedure Sized;
  protected
    function GetOwner: TPersistent; override;
    procedure Update(Item: TCollectionItem); override;
  public
    constructor Create(AOwner: TListView);
    function Add: TListColumn;
    property Items[Index: Integer]: TListColumn read GetCol write SetCol; default;
    property Owner: TListView read FList;
  end;

  TLVColumnClickEvent = procedure(Sender: TObject; Column: TListColumn) of object;

  { A row: the list view's own, freed with it (or by its Delete, or its Free) }
  TListItem = class(TPersistent)
  private
    FItems: TListItems;
    FAt: Integer;
    FHint: Integer;
    FDead: Boolean;
    FData: Pointer;
    FStateIndex: Integer;
    FSubItems: TStrings;
    FSubsSent: Integer;
    { OwnerData's own item: what OnData tells of the row it stands for }
    FVirt: Boolean;
    FCaption: string;
    FImage: Integer;
    function Ctl: Pointer;
    function GetIndex: Integer;
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetSubItems: TStrings;
    procedure SetSubItems(Value: TStrings);
    procedure SubsChanged(Sender: TObject);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
    function GetSelected: Boolean;
    procedure SetSelected(Value: Boolean);
    function GetFocused: Boolean;
    procedure SetFocused(Value: Boolean);
    function GetImageIndex: Integer;
    procedure SetImageIndex(Value: Integer);
    function GetListView: TListView;
  public
    constructor Create(AOwner: TListItems);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure Delete;
    procedure MakeVisible(PartialOK: Boolean);
    function DisplayRect(Code: TDisplayCode): TRect;
    { its Caption edited in its place }
    function EditCaption: Boolean;
    procedure CancelEdit;
    property Caption: string read GetCaption write SetCaption;
    property Checked: Boolean read GetChecked write SetChecked;
    property Data: Pointer read FData write FData;
    property Deleting: Boolean read FDead;
    property Focused: Boolean read GetFocused write SetFocused;
    property ImageIndex: Integer read GetImageIndex write SetImageIndex;
    property Index: Integer read GetIndex;
    property ListView: TListView read GetListView;
    property Owner: TListItems read FItems;
    property Selected: Boolean read GetSelected write SetSelected;
    { kept, not shown }
    property StateIndex: Integer read FStateIndex write FStateIndex;
    { the cells of its columns after the first }
    property SubItems: TStrings read GetSubItems write SetSubItems;
  end;

  TListItemsEnumerator = class
  private
    FItems: TListItems;
    FAt: Integer;
  public
    constructor Create(AItems: TListItems);
    function GetCurrent: TListItem;
    function MoveNext: Boolean;
    property Current: TListItem read GetCurrent;
  end;

  { A list view's Items }
  TListItems = class(TPersistent)
  private
    FList: TListView;
    FObjs: TList;
    FUpdates: Integer;
    { OwnerData's: the program's, the one drawn }
    FTemp, FShown: TListItem;
    function Ctl: Pointer;
    function Fetch(var I: TListItem; Index: Integer): TListItem;
    procedure SetCount(Value: Integer);
    procedure Forget(I: TListItem);
    procedure Drop(I: TListItem);
    function GetCount: Integer;
    function GetItem(Index: Integer): TListItem;
    procedure SetItem(Index: Integer; Value: TListItem);
  public
    constructor Create(AOwner: TListView);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    function Add: TListItem;
    { Item's Caption, SubItems, Data ... in a new row at Index (-1: the last) }
    function AddItem(Item: TListItem; Index: Integer = -1): TListItem;
    function Insert(Index: Integer): TListItem;
    procedure Delete(Index: Integer);
    procedure Clear;
    procedure BeginUpdate;
    procedure EndUpdate;
    function IndexOf(Value: TListItem): Integer;
    function GetEnumerator: TListItemsEnumerator;
    { set for an OwnerData list: how many rows it is to show }
    property Count: Integer read GetCount write SetCount;
    { (an OwnerData list's: one item that stands for the row asked for last, as OnData tells it) }
    property Item[Index: Integer]: TListItem read GetItem write SetItem; default;
    property Owner: TListView read FList;
  end;

  TListView = class(TCustomListView)
  private
    FListItems: TListItems;
    FColumns: TListColumns;
    FSelNow: TList;
    FVirtNow: array of Integer;
    FSmallImages: TImageList;
    FLargeImages: TImageList;
    FSortType: TSortType;
    FHideSelection: Boolean;
    FReadOnly: Boolean;
    FColumnClick: Boolean;
    FShowColumnHeaders: Boolean;
    FHotTrack: Boolean;
    FOnLVChange: TLVChangeEvent;
    FOnSelectItem: TLVSelectItemEvent;
    FOnItemChecked: TLVCheckedItemEvent;
    FOnColumnClick: TLVColumnClickEvent;
    FOnCompare: TLVCompareEvent;
    FOnDeletion: TLVDeletedEvent;
    FOnInsert: TLVDeletedEvent;
    FOnData: TLVOwnerDataEvent;
    FOnDataFind: TLVOwnerDataFindEvent;
    FOnDataHint: TLVOwnerDataHintEvent;
    FOnDataStateChange: TLVOwnerDataStateChangeEvent;
    FOwnerDraw: Boolean;
    FOnEditing: TLVEditingEvent;
    FOnEdited: TLVEditedEvent;
    FOnCancelEdit: TLVNotifyEvent;
    FOnDrawItem: TLVDrawItemEvent;
    FOnCustomDraw: TLVCustomDrawEvent;
    FOnCustomDrawItem: TLVCustomDrawItemEvent;
    FOnCustomDrawSubItem: TLVCustomDrawSubItemEvent;
    FOnAdvancedCustomDraw: TLVAdvancedCustomDrawEvent;
    FOnAdvancedCustomDrawItem: TLVAdvancedCustomDrawItemEvent;
    procedure SetReadOnly(Value: Boolean);
    procedure SetOwnerDraw(Value: Boolean);
    procedure SetOnDrawItem(const Value: TLVDrawItemEvent);
    procedure SetOnCustomDraw(const Value: TLVCustomDrawEvent);
    procedure SetOnCustomDrawItem(const Value: TLVCustomDrawItemEvent);
    procedure SetOnCustomDrawSubItem(const Value: TLVCustomDrawSubItemEvent);
    procedure SetOnAdvancedCustomDraw(const Value: TLVAdvancedCustomDrawEvent);
    procedure SetOnAdvancedCustomDrawItem(const Value: TLVAdvancedCustomDrawItemEvent);
    procedure TellDraws;
    procedure DrawAsked(Query: Pointer);
    procedure EditAsked(Query: Pointer);
    function GetOwnerData: Boolean;
    procedure SetOwnerData(Value: Boolean);
    procedure VirtChanged;
    function OwnerFind(Find: TItemFind; const S: string; Data: Pointer; StartIndex: Integer; Wrap: Boolean): Integer;
    function GetListItems: TListItems;
    procedure SetListItems(Value: TListItems);
    function GetColumns: TListColumns;
    procedure SetColumns(Value: TListColumns);
    function GetSelection: TListItem;
    procedure SetSelection(Value: TListItem);
    function GetItemFocused: TListItem;
    procedure SetItemFocused(Value: TListItem);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
    function GetSelCount: Integer;
    function GetTopItem: TListItem;
    function GetViewStyle: TViewStyle;
    procedure SetViewStyle(Value: TViewStyle);
    function GetCheckboxes: Boolean;
    procedure SetCheckboxes(Value: Boolean);
    function GetRowSelect: Boolean;
    procedure SetRowSelect(Value: Boolean);
    function GetGridLines: Boolean;
    procedure SetGridLines(Value: Boolean);
    function GetMultiSelect: Boolean;
    procedure SetMultiSelect(Value: Boolean);
    procedure SetSmallImages(Value: TImageList);
    procedure SetLargeImages(Value: TImageList);
    procedure SetSortType(Value: TSortType);
    procedure ShowImages;
    procedure Changed(Item: TListItem; Change: TItemChange);
    { OnSelectItem, OnChange for each row that became selected, or is no longer }
    procedure SelChanged;
    procedure SortBy(Proc: TLVCompare; Data: PtrInt);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    function IsEditing: Boolean;
    { rows FirstIndex..LastIndex drawn again }
    procedure UpdateItems(FirstIndex, LastIndex: Integer);
    function AlphaSort: Boolean;
    function CustomSort(SortProc: TLVCompare; Data: PtrInt): Boolean;
    procedure Clear;
    procedure ClearSelection;
    procedure SelectAll;
    procedure DeleteSelected;
    function FindCaption(StartIndex: Integer; const Value: string; Partial, Inclusive, Wrap: Boolean): TListItem;
    function FindData(StartIndex: Integer; Value: Pointer; Inclusive, Wrap: Boolean): TListItem;
    function GetItemAt(X, Y: Integer): TListItem;
    { the next row after StartItem (nil: from the first) in one of States }
    function GetNextItem(StartItem: TListItem; Direction: TSearchDirection; States: TItemStates): TListItem;
    property Items: TListItems read GetListItems write SetListItems;
    property Columns: TListColumns read GetColumns write SetColumns;
    property Selected: TListItem read GetSelection write SetSelection;
    property ItemFocused: TListItem read GetItemFocused write SetItemFocused;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    property SelCount: Integer read GetSelCount;
    property TopItem: TListItem read GetTopItem;
    property ViewStyle: TViewStyle read GetViewStyle write SetViewStyle;
    property Checkboxes: Boolean read GetCheckboxes write SetCheckboxes;
    property RowSelect: Boolean read GetRowSelect write SetRowSelect;
    property GridLines: Boolean read GetGridLines write SetGridLines;
    property MultiSelect: Boolean read GetMultiSelect write SetMultiSelect;
    { the list has none of its rows' texts: OnData tells each as it is shown; Items.Count says how many there are }
    property OwnerData: Boolean read GetOwnerData write SetOwnerData;
    property SmallImages: TImageList read FSmallImages write SetSmallImages;
    property LargeImages: TImageList read FLargeImages write SetLargeImages;
    property SortType: TSortType read FSortType write SetSortType;
    { OnDrawItem draws the rows }
    property OwnerDraw: Boolean read FOwnerDraw write SetOwnerDraw;
    { True: no row is edited by a click }
    property ReadOnly: Boolean read FReadOnly write SetReadOnly;
    { kept, the look is AESXCL's }
    property ColumnClick: Boolean read FColumnClick write FColumnClick;
    property HideSelection: Boolean read FHideSelection write FHideSelection;
    property HotTrack: Boolean read FHotTrack write FHotTrack;
    property ShowColumnHeaders: Boolean read FShowColumnHeaders write FShowColumnHeaders;
    property OnAdvancedCustomDraw: TLVAdvancedCustomDrawEvent read FOnAdvancedCustomDraw write SetOnAdvancedCustomDraw;
    property OnAdvancedCustomDrawItem: TLVAdvancedCustomDrawItemEvent read FOnAdvancedCustomDrawItem
      write SetOnAdvancedCustomDrawItem;
    property OnCancelEdit: TLVNotifyEvent read FOnCancelEdit write FOnCancelEdit;
    property OnCustomDraw: TLVCustomDrawEvent read FOnCustomDraw write SetOnCustomDraw;
    property OnCustomDrawItem: TLVCustomDrawItemEvent read FOnCustomDrawItem write SetOnCustomDrawItem;
    property OnCustomDrawSubItem: TLVCustomDrawSubItemEvent read FOnCustomDrawSubItem write SetOnCustomDrawSubItem;
    property OnDrawItem: TLVDrawItemEvent read FOnDrawItem write SetOnDrawItem;
    property OnEdited: TLVEditedEvent read FOnEdited write FOnEdited;
    property OnEditing: TLVEditingEvent read FOnEditing write FOnEditing;
    property OnChange: TLVChangeEvent read FOnLVChange write FOnLVChange;
    property OnColumnClick: TLVColumnClickEvent read FOnColumnClick write FOnColumnClick;
    property OnCompare: TLVCompareEvent read FOnCompare write FOnCompare;
    property OnData: TLVOwnerDataEvent read FOnData write FOnData;
    { a letter was pressed, FindCaption or FindData called }
    property OnDataFind: TLVOwnerDataFindEvent read FOnDataFind write FOnDataFind;
    property OnDataHint: TLVOwnerDataHintEvent read FOnDataHint write FOnDataHint;
    { rows side by side became selected, or are no longer; one alone, or no handler: OnSelectItem }
    property OnDataStateChange: TLVOwnerDataStateChangeEvent read FOnDataStateChange write FOnDataStateChange;
    property OnDeletion: TLVDeletedEvent read FOnDeletion write FOnDeletion;
    property OnInsert: TLVDeletedEvent read FOnInsert write FOnInsert;
    property OnItemChecked: TLVCheckedItemEvent read FOnItemChecked write FOnItemChecked;
    property OnSelectItem: TLVSelectItemEvent read FOnSelectItem write FOnSelectItem;
  end;

  TStatusPanelBevel = (pbNone, pbLowered, pbRaised);
  TStatusPanelStyle = (psText, psOwnerDraw);

  { A status bar's panel; the last one takes what is left }
  TStatusPanel = class(TCollectionItem)
  private
    FText: string;
    FWidth: Integer;
    FAlignment: TAlignment;
    FBevel: TStatusPanelBevel;
    FStyle: TStatusPanelStyle;
    procedure SetText(const Value: string);
    procedure SetWidth(Value: Integer);
    procedure SetAlignment(Value: TAlignment);
    procedure SetBevel(Value: TStatusPanelBevel);
    procedure SetStyle(Value: TStatusPanelStyle);
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    property Text: string read FText write SetText;
    property Width: Integer read FWidth write SetWidth;
    property Alignment: TAlignment read FAlignment write SetAlignment;
    { (pbRaised looks as pbLowered) }
    property Bevel: TStatusPanelBevel read FBevel write SetBevel;
    { psOwnerDraw: the bar's OnDrawPanel draws it }
    property Style: TStatusPanelStyle read FStyle write SetStyle;
  end;

  TStatusPanels = class(TCollection)
  private
    FBar: TStatusBar;
    FReading: Boolean;
    function GetPanel(Index: Integer): TStatusPanel;
    procedure SetPanel(Index: Integer; Value: TStatusPanel);
  protected
    function GetOwner: TPersistent; override;
    procedure Update(Item: TCollectionItem); override;
  public
    constructor Create(AOwner: TStatusBar);
    function Add: TStatusPanel;
    function Insert(Index: Integer): TStatusPanel;
    property Items[Index: Integer]: TStatusPanel read GetPanel write SetPanel; default;
  end;

  { Rect: the panel's in the bar, within its frame; Canvas draws there while it runs }
  TDrawPanelEvent = procedure(StatusBar: TStatusBar; Panel: TStatusPanel; const Rect: TRect) of object;

  TStatusBar = class(TCustomStatusBar)
  private
    FPanels: TStatusPanels;
    FCanvas: TCanvas;
    FOnDrawPanel: TDrawPanelEvent;
    procedure DrawOne(Index: Integer; Rect: TRect; State: TOwnerDrawState);
    FAutoHint: Boolean;
    procedure SetAutoHint(Value: Boolean);
    function GetPanels: TStatusPanels;
    procedure SetPanels(Value: TStatusPanels);
    function GetSimplePanel: Boolean;
    procedure SetSimplePanel(Value: Boolean);
    function GetSizeGrip: Boolean;
    procedure SetSizeGrip(Value: Boolean);
  protected
    procedure DrawPanel(Panel: TStatusPanel; const Rect: TRect); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    property Canvas: TCanvas read FCanvas;
    property Panels: TStatusPanels read GetPanels write SetPanels;
    { SimpleText across the whole bar }
    property SimplePanel: Boolean read GetSimplePanel write SetSimplePanel;
    property SizeGrip: Boolean read GetSizeGrip write SetSizeGrip;
    { shows the Hint where the mouse is (unless Application.OnHint has a handler) }
    property AutoHint: Boolean read FAutoHint write SetAutoHint;
    property OnDrawPanel: TDrawPanelEvent read FOnDrawPanel write FOnDrawPanel;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
  end;

const
  ColumnTextWidth = -1;
  ColumnHeaderWidth = -2;
