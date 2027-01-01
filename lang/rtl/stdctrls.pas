unit StdCtrls;
{ gxPascal's StdCtrls: labels, buttons, check boxes, radio buttons, edits, memos,
  list boxes, combo boxes, group boxes and static text: the components' classes
  (ncstdctrls.inc, ncompgen's), and what Delphi's have beyond them here.
  As Delphi's: setting a check box's Checked runs its OnClick when it changes, a
  radio button's when it becomes checked; setting an edit's Text runs its OnChange;
  setting a list's ItemIndex runs nothing. NAppGUI tells an edit's OnChange as its
  text changes. A combo box is a .nform's combo (csDropDown) or popup
  (csDropDownList: TDropDownList, a TComboBox); choosing an item runs its OnClick
  and OnSelect, and a drop-down list's OnChange too. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Types, Graphics, Controls;

type
  TCheckBoxState = (cbUnchecked, cbChecked, cbGrayed);
  TTextLayout = (tlTop, tlCenter, tlBottom);
  TComboBoxStyle = (csDropDown, csSimple, csDropDownList, csOwnerDrawFixed, csOwnerDrawVariable);
  TListBoxStyle = (lbStandard, lbOwnerDrawFixed, lbOwnerDrawVariable, lbVirtual, lbVirtualOwnerDraw);
  TEditCharCase = (ecNormal, ecUpperCase, ecLowerCase);
  TOwnerDrawStateType = (odSelected, odGrayed, odDisabled, odChecked, odFocused, odDefault, odHotLight, odInactive,
    odNoAccel, odNoFocusRect, odReserved1, odReserved2, odComboBoxEdit);
  TOwnerDrawState = set of TOwnerDrawStateType;
  TDrawItemEvent = procedure(Control: TWinControl; Index: Integer; Rect: TRect; State: TOwnerDrawState) of object;
  TMeasureItemEvent = procedure(Control: TWinControl; Index: Integer; var Height: Integer) of object;

{$DEFINE NC_OWN_TLabel}
{$DEFINE NC_OWN_TRadioButton}
{$DEFINE NC_OWN_TButton}
{$DEFINE NC_OWN_TCheckBox}
{$DEFINE NC_OWN_TCheckBox3}
{$DEFINE NC_OWN_TEdit}
{$DEFINE NC_OWN_TComboBox}
{$DEFINE NC_OWN_TDropDownList}
{$DEFINE NC_OWN_TMemo}
{$DEFINE NC_OWN_TListBox}
{$DEFINE NC_OWN_TScrollBar}
{$I ncstdctrls.inc}

type
  { AutoSize: as large as its Caption (with WordWrap: as high as its lines); FocusControl: what its Caption's & key goes to }
  TLabel = class(TCustomLabel)
  private
    FFocusControl: TWinControl;
    function GetLayout: TTextLayout;
    procedure SetLayout(Value: TTextLayout);
    procedure SetFocusControl(Value: TWinControl);
  public
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property Layout: TTextLayout read GetLayout write SetLayout;
    property AutoSize: Boolean index nmAutoSize read NPBool write NPSetBool;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
    property Transparent: Boolean index nmTransparent read NPBool write NPSetBool;
    property ShowAccelChar: Boolean index nmShowAccelChar read NPBool write NPSetBool;
    property FocusControl: TWinControl read FFocusControl write SetFocusControl;
  end;

  { Default: Return clicks it, Cancel: Escape; ImageIndex: a picture of Images at its Caption's left }
  TButton = class(TCustomButton)
  private
    FModalResult: TModalResult;
    FImages: TImageList;
    procedure SetImages(Value: TImageList);
    function GetModalResult: TModalResult;
    procedure SetModalResult(Value: TModalResult);
  public
    procedure Click; override;
    property Default: Boolean index nmDefault read NPBool write NPSetBool;
    property Cancel: Boolean index nmCancel read NPBool write NPSetBool;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
    property Images: TImageList read FImages write SetImages;
    property ImageIndex: Integer index nmImageIndex read NPInt write NPSetInt;
    property ModalResult: TModalResult read GetModalResult write SetModalResult;
  end;

  TCheckBox = class(TCustomCheckBox)
  private
    function GetAllowGrayed: Boolean;
    procedure SetAllowGrayed(Value: Boolean);
    function GetState: TCheckBoxState;
    procedure SetState(Value: TCheckBoxState);
  public
    property State: TCheckBoxState read GetState write SetState;
    property AllowGrayed: Boolean read GetAllowGrayed write SetAllowGrayed;
    { taLeftJustify: its Caption at the left, the box at the right }
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
  end;

  { Alignment: taLeftJustify its Caption at the left, the button at the right }
  TRadioButton = class(TCustomRadioButton)
  public
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
  end;

  { a .nform's check3: Delphi's TCheckBox with AllowGrayed }
  TCheckBox3 = class(TCheckBox)
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TEdit = class(TCustomEdit)
  private
    FPasswordChar: Char;
    FNotAuto: Boolean;
    function GetAutoSize: Boolean;
    procedure SetAutoSize(Value: Boolean);
    FSetting: Boolean;
    FModified: Boolean;
    function GetMaxLength: Integer;
    procedure SetMaxLength(Value: Integer);
    function GetSelStart: Integer;
    procedure SetSelStart(Value: Integer);
    function GetSelLength: Integer;
    procedure SetSelLength(Value: Integer);
    function GetSelText: string;
    procedure SetSelText(const Value: string);
    procedure SetPasswordChar(Value: Char);
    function GetEditText: string;
    procedure SetEditText(const Value: string);
    function GetTextHint: string;
    procedure SetTextHint(const Value: string);
    function GetCharCase: TEditCharCase;
    procedure SetCharCase(Value: TEditCharCase);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
  public
    procedure Change; override;
    procedure Clear;
    procedure SelectAll;
    procedure CutToClipboard;
    procedure CopyToClipboard;
    procedure PasteFromClipboard;
    procedure ClearSelection;
    { the user's last change (Ctrl+Z); once more, and it is back. The program's own changes leave nothing to undo }
    procedure Undo;
    procedure ClearUndo;
    function CanUndo: Boolean;
    property Text: string read GetEditText write SetEditText;
    { shown greyed while it is empty }
    property TextHint: string read GetTextHint write SetTextHint;
    { AutoSelect: the Tab key selects its text; NumbersOnly: digits alone are typed in; HideSelection is kept }
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property AutoSelect: Boolean index nmAutoSelect read NPBool write NPSetBool;
    property CharCase: TEditCharCase read GetCharCase write SetCharCase;
    property NumbersOnly: Boolean index nmNumbersOnly read NPBool write NPSetBool;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    property HideSelection: Boolean index nmHideSelection read NPBool write NPSetBool;
    { kept: it is as high as it is made }
    property AutoSize: Boolean read GetAutoSize write SetAutoSize;
    { #0: the text as it is }
    property PasswordChar: Char read FPasswordChar write SetPasswordChar;
    { its texts' places, in characters }
    property MaxLength: Integer read GetMaxLength write SetMaxLength;
    property SelStart: Integer read GetSelStart write SetSelStart;
    property SelLength: Integer read GetSelLength write SetSelLength;
    property SelText: string read GetSelText write SetSelText;
    { the user, or SelText, has changed the text since the program set it }
    property Modified: Boolean read FModified write FModified;
  end;

  { csSimple is shown as csDropDown; AutoComplete: what is typed is finished from Items; AutoDropDown is kept }
  TComboBox = class(TCustomComboBox)
  private
    FCanvas: TCanvas;
    FOnDrawItem: TDrawItemEvent;
    FOnMeasureItem: TMeasureItemEvent;
    FOnSelect: TNotifyEvent;
    FOnDropDown, FOnCloseUp: TNotifyEvent;
    function GetStyle: TComboBoxStyle;
    procedure SetStyle(Value: TComboBoxStyle);
    function GetCount: Integer;
    function GetSelStart: Integer;
    procedure SetSelStart(Value: Integer);
    function GetSelLength: Integer;
    procedure SetSelLength(Value: Integer);
    function GetSelText: string;
    procedure SetSelText(const Value: string);
    procedure SetOnDrawItem(const Value: TDrawItemEvent);
    procedure SetOnMeasureItem(const Value: TMeasureItemEvent);
    function GetCharCase: TEditCharCase;
    procedure SetCharCase(Value: TEditCharCase);
  protected
    procedure DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState); virtual;
    procedure MeasureItem(Index: Integer; var Height: Integer); virtual;
    procedure DropDown; virtual;
    procedure CloseUp; virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    procedure Click; override;
    procedure AddItem(const Item: string; AObject: TObject);
    procedure SelectAll;
    procedure ClearSelection;
    procedure DeleteSelected;
    property Canvas: TCanvas read FCanvas;
    property Style: TComboBoxStyle read GetStyle write SetStyle;
    property ItemCount: Integer read GetCount;
    property SelStart: Integer read GetSelStart write SetSelStart;
    property SelLength: Integer read GetSelLength write SetSelLength;
    property SelText: string read GetSelText write SetSelText;
    property Sorted: Boolean index nmSorted read NPBool write NPSetBool;
    property DropDownCount: Integer index nmDropDownCount read NPInt write NPSetInt;
    property MaxLength: Integer index nmMaxLength read NPInt write NPSetInt;
    property CharCase: TEditCharCase read GetCharCase write SetCharCase;
    property ItemHeight: Integer index nmItemHeight read NPInt write NPSetInt;
    property DroppedDown: Boolean index nmDroppedDown read NPBool write NPSetBool;
    property AutoComplete: Boolean index nmAutoComplete read NPBool write NPSetBool;
    property AutoDropDown: Boolean index nmAutoDropDown read NPBool write NPSetBool;
    property TextHint: string index nmTextHint read NPStr write NPSetStr;
    property OnDropDown: TNotifyEvent read FOnDropDown write FOnDropDown;
    property OnCloseUp: TNotifyEvent read FOnCloseUp write FOnCloseUp;
    property OnDrawItem: TDrawItemEvent read FOnDrawItem write SetOnDrawItem;
    property OnMeasureItem: TMeasureItemEvent read FOnMeasureItem write SetOnMeasureItem;
    property OnSelect: TNotifyEvent read FOnSelect write FOnSelect;
  end;

  TDropDownList = class(TComboBox)
  end;

  { Style lbOwnerDrawFixed, lbOwnerDrawVariable: OnDrawItem draws each row on Canvas (variable: all are as high as the
    highest OnMeasureItem gives); lbVirtual's rows are Items all the same }
  TListBox = class(TCustomListBox)
  private
    FCanvas: TCanvas;
    FOnDrawItem: TDrawItemEvent;
    FOnMeasureItem: TMeasureItemEvent;
    function GetStyle: TListBoxStyle;
    procedure SetStyle(Value: TListBoxStyle);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
    function GetMultiSelect: Boolean;
    procedure SetMultiSelect(Value: Boolean);
    function GetSelCount: Integer;
    function GetSelected(Index: Integer): Boolean;
    procedure SetSelected(Index: Integer; Value: Boolean);
    function GetCount: Integer;
    procedure SetOnDrawItem(const Value: TDrawItemEvent);
    procedure SetOnMeasureItem(const Value: TMeasureItemEvent);
  protected
    procedure DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState); virtual;
    procedure MeasureItem(Index: Integer; var Height: Integer); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    procedure AddItem(const Item: string; AObject: TObject);
    { the item there; -1 none (Existing False: past the last its number, Count) }
    function ItemAtPos(Pos: TPoint; Existing: Boolean): Integer;
    function ItemRect(Index: Integer): TRect;
    procedure SelectAll;
    procedure ClearSelection;
    procedure DeleteSelected;
    property Canvas: TCanvas read FCanvas;
    property Count: Integer read GetCount;
    { of each item with MultiSelect, else the chosen one's }
    property Selected[Index: Integer]: Boolean read GetSelected write SetSelected;
    { -1 without MultiSelect }
    property SelCount: Integer read GetSelCount;
    property MultiSelect: Boolean read GetMultiSelect write SetMultiSelect;
    property Style: TListBoxStyle read GetStyle write SetStyle;
    property Sorted: Boolean index nmSorted read NPBool write NPSetBool;
    property ExtendedSelect: Boolean index nmExtendedSelect read NPBool write NPSetBool;
    property Columns: Integer index nmColumns read NPInt write NPSetInt;
    property TopIndex: Integer index nmTopIndex read NPInt write NPSetInt;
    property ItemHeight: Integer index nmItemHeight read NPInt write NPSetInt;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    property AutoComplete: Boolean index nmAutoComplete read NPBool write NPSetBool;
    property OnDrawItem: TDrawItemEvent read FOnDrawItem write SetOnDrawItem;
    property OnMeasureItem: TMeasureItemEvent read FOnMeasureItem write SetOnMeasureItem;
  end;

  { A memo's lines: its text, line by line }
  TScrollCode = (scLineUp, scLineDown, scPageUp, scPageDown, scPosition, scTrack, scTop, scBottom, scEndScroll);
  TScrollEvent = procedure(Sender: TObject; ScrollCode: TScrollCode; var ScrollPos: Integer) of object;

  TScrollBar = class(TCustomScrollBar)
  private
    FOnScroll: TScrollEvent;
    FLast: Integer;
    function GetKind: TScrollBarKind;
    procedure SetKind(Value: TScrollBarKind);
  protected
    procedure DoOther(Event: Integer); override;
    procedure Scroll(ScrollCode: TScrollCode; var ScrollPos: Integer); virtual;
  public
    procedure Change; override;
    procedure SetParams(APosition, AMin, AMax: Integer);
    { as it moves: ScrollCode scLineUp, scPageDown ... as far as it went, ScrollPos may be made another }
    property OnScroll: TScrollEvent read FOnScroll write FOnScroll;
    property Kind: TScrollBarKind read GetKind write SetKind;
  end;

  TNPMemoLines = class(TStrings)
  private
    FControl: TControl;
    FList: TStringList;
    { the text FList is of }
    FLoaded: string;
    procedure Load;
    procedure Store;
  protected
    function Get(Index: Integer): string; override;
    function GetCount: Integer; override;
    procedure Put(Index: Integer; const S: string); override;
    function GetTextStr: string; override;
    procedure SetTextStr(const Value: string); override;
  public
    constructor Create(AControl: TControl);
    destructor Destroy; override;
    function Add(const S: string): Integer; override;
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Insert(Index: Integer; const S: string); override;
  end;

  { its text with the system's line ends (sLineBreak) }
  TMemo = class(TCustomMemo)
  private
    FSetting: Boolean;
    FModified: Boolean;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    function GetMaxLength: Integer;
    procedure SetMaxLength(Value: Integer);
    function GetSelStart: Integer;
    procedure SetSelStart(Value: Integer);
    function GetSelLength: Integer;
    procedure SetSelLength(Value: Integer);
    function GetSelText: string;
    procedure SetSelText(const Value: string);
    FLines: TNPMemoLines;
    function GetScrollBars: TScrollStyle;
    procedure SetScrollBars(Value: TScrollStyle);
    function GetCharCase: TEditCharCase;
    procedure SetCharCase(Value: TEditCharCase);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
    function GetCaretPos: TPoint;
    procedure SetCaretPos(const Value: TPoint);
    function GetText: string;
    procedure SetText(const Value: string);
    function GetLines: TStrings;
    procedure SetLines(Value: TStrings);
  public
    destructor Destroy; override;
    procedure Change; override;
    procedure Clear;
    procedure SelectAll;
    procedure CutToClipboard;
    procedure CopyToClipboard;
    procedure PasteFromClipboard;
    procedure ClearSelection;
    { the user's last change (Ctrl+Z); once more, and it is back. The program's own changes leave nothing to undo }
    procedure Undo;
    procedure ClearUndo;
    function CanUndo: Boolean;
    property Text: string read GetText write SetText;
    property Lines: TStrings read GetLines write SetLines;
    { the cursor: X its character, Y its line, 0 the first }
    property CaretPos: TPoint read GetCaretPos write SetCaretPos;
    { Alignment, WordWrap and HideSelection are kept: a line is as long as it is }
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property ScrollBars: TScrollStyle read GetScrollBars write SetScrollBars;
    property WantReturns: Boolean index nmWantReturns read NPBool write NPSetBool;
    property WantTabs: Boolean index nmWantTabs read NPBool write NPSetBool;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
    property CharCase: TEditCharCase read GetCharCase write SetCharCase;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    property HideSelection: Boolean index nmHideSelection read NPBool write NPSetBool;
    { its texts' places, in characters }
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly;
    property MaxLength: Integer read GetMaxLength write SetMaxLength;
    property SelStart: Integer read GetSelStart write SetSelStart;
    property SelLength: Integer read GetSelLength write SetSelLength;
    property SelText: string read GetSelText write SetSelText;
    { the user, or SelText, has changed the text since the program set it }
    property Modified: Boolean read FModified write FModified;
  end;

type
  TDrawItemProc = procedure(Index: Integer; Rect: TRect; State: TOwnerDrawState) of object;

{ (the units' own) a row, a status panel the program draws }
procedure NPDrawItem(C: TControl; Canvas: TCanvas; Draw: TDrawItemProc);

implementation

{$I ncstdctrls_imp.inc}

procedure ax_set_read_only(C: Pointer; AOn: Integer); cdecl; external;
function ax_read_only(C: Pointer): Integer; cdecl; external;
function ax_memo_add(C: Pointer; S: PAnsiChar): Integer; cdecl; external;
function ax_allow_grayed(C: Pointer): Integer; cdecl; external;
procedure ax_set_allow_grayed(C: Pointer; AOn: Integer); cdecl; external;
procedure ax_set_max_length(C: Pointer; N: Integer); cdecl; external;
procedure ax_set_password_char(C: Pointer; Ch: Cardinal); cdecl; external;
procedure ax_set_sel_start(C: Pointer; N: Integer); cdecl; external;
function ax_max_length(C: Pointer): Integer; cdecl; external;
function ax_sel_start(C: Pointer): Integer; cdecl; external;
procedure ax_set_sel_length(C: Pointer; N: Integer); cdecl; external;
function ax_sel_length(C: Pointer): Integer; cdecl; external;
function ax_sel_text(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_sel_text(C: Pointer; Text: PAnsiChar); cdecl; external;
procedure ax_select_all(C: Pointer); cdecl; external;
procedure ax_cut_to_clipboard(C: Pointer); cdecl; external;
procedure ax_copy_to_clipboard(C: Pointer); cdecl; external;
procedure ax_paste_from_clipboard(C: Pointer); cdecl; external;
function ax_undo(C: Pointer): Integer; cdecl; external;
function ax_can_undo(C: Pointer): Integer; cdecl; external;
procedure ax_clear_undo(C: Pointer); cdecl; external;
function npg_cstr(Text: PAnsiChar): string; external;

procedure npg_draws_items(Bind: Pointer; AOn, Measures: Integer); external;
function ax_multi_select(C: Pointer): Integer; cdecl; external;
procedure ax_set_multi_select(C: Pointer; AOn: Integer); cdecl; external;
function ax_sel_count(C: Pointer): Integer; cdecl; external;
function ax_selected(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_selected(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_item_at_pos(C: Pointer; X, Y: Integer): Integer; cdecl; external;
procedure ax_item_rect(C: Pointer; I: Integer; X1, Y1, X2, Y2: Pointer); cdecl; external;
procedure ax_caret_pos(C: Pointer; X, Y: Pointer); cdecl; external;
procedure ax_set_caret_pos(C: Pointer; X, Y: Integer); cdecl; external;
function ax_style(C: Pointer): Integer; cdecl; external;
procedure ax_set_style(C: Pointer; S: Integer); cdecl; external;

const
  neDrawItem = 124;
  neMeasureItem = 125;
  neDropDown = 126;
  neCloseUp = 127;

{ TLabel }

function TLabel.GetLayout: TTextLayout;
begin
  Result := TTextLayout(NPInt(nmLayout));
end;

procedure TLabel.SetLayout(Value: TTextLayout);
begin
  NPSetInt(nmLayout, Ord(Value));
end;

procedure TLabel.SetFocusControl(Value: TWinControl);
begin
  FFocusControl := Value;
  NPLink('FocusControl', Value);
end;

{ TButton }

function ax_modal_result(C: Pointer): Integer; cdecl; external;
procedure ax_set_modal_result(C: Pointer; R: Integer); cdecl; external;

{ the program's, or a form file's (AESXCL's own button closes the form with it) }
function TButton.GetModalResult: TModalResult;
begin
  Result := FModalResult;
  if Result = mrNone then
    Result := ax_modal_result(Handle);
end;

procedure TButton.SetModalResult(Value: TModalResult);
begin
  FModalResult := Value;
  ax_set_modal_result(Handle, mrNone);
end;

procedure TButton.SetImages(Value: TImageList);
begin
  FImages := Value;
  NPLink('Images', Value);
end;

procedure TButton.Click;
begin
  if (FModalResult <> mrNone) and Assigned(NPModalHook) then
    NPModalHook(Owner, FModalResult);
  inherited Click;
end;

{ TCheckBox: VB6's Value, 0, 1 or 2 }

function TCheckBox.GetState: TCheckBoxState;
var
  V: TNCVal;
begin
  V := NCGet(Self, 'Value', nil, 0);
  Result := TCheckBoxState(V.I);
end;

procedure TCheckBox.SetState(Value: TCheckBoxState);
begin
  NCSet(Self, 'Value', NCArgI(Ord(Value)));
end;

function TCheckBox.GetAllowGrayed: Boolean;
begin
  Result := ax_allow_grayed(Handle) <> 0;
end;

procedure TCheckBox.SetAllowGrayed(Value: Boolean);
begin
  ax_set_allow_grayed(Handle, Ord(Value));
end;

{ TCheckBox3 }

constructor TCheckBox3.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  AllowGrayed := True;
end;

{ a list's row the program draws: its canvas as Delphi's gives it, in the colours of a chosen row or of the control }
procedure NPDrawItem(C: TControl; Canvas: TCanvas; Draw: TDrawItemProc);
var
  I, B: Integer;
  Box: array[0..3] of Integer;
  R: TRect;
  O: TOwnerDrawStateType;
  State: TOwnerDrawState;
begin
  if npg_canvas_begin(C.NCBind, @I, @B, @Box[0]) = 0 then
    Exit;
  try
    State := [];
    for O := Low(TOwnerDrawStateType) to High(TOwnerDrawStateType) do
      if B and (1 shl Ord(O)) <> 0 then
        Include(State, O);
    R := Rect(Box[0], Box[1], Box[2], Box[3]);
    Canvas.NPSetClip(R, True);
    Canvas.Font := C.Font;
    Canvas.Brush.Style := bsSolid;
    if odSelected in State then
    begin
      Canvas.Brush.Color := clHighlight;
      Canvas.Font.Color := clHighlightText;
    end
    else
      Canvas.Brush.Color := C.Color;
    if odDisabled in State then
      Canvas.Font.Color := clGrayText;
    Draw(I, R, State);
  finally
    Canvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_canvas_end(C.NCBind);
  end;
end;

{ TListBox }

constructor TListBox.Create(AOwner: TComponent);
begin
  FCanvas := TCanvas.Create;
  inherited Create(AOwner);
end;

destructor TListBox.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TListBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
  if Assigned(FOnDrawItem) or Assigned(FOnMeasureItem) then
    npg_draws_items(ABind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TListBox.SetOnDrawItem(const Value: TDrawItemEvent);
begin
  FOnDrawItem := Value;
  npg_draws_items(NCBind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TListBox.SetOnMeasureItem(const Value: TMeasureItemEvent);
begin
  FOnMeasureItem := Value;
  npg_draws_items(NCBind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TListBox.DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState);
begin
  if Assigned(FOnDrawItem) then
    FOnDrawItem(Self, Index, Rect, State);
end;

procedure TListBox.MeasureItem(Index: Integer; var Height: Integer);
begin
  if Assigned(FOnMeasureItem) then
    FOnMeasureItem(Self, Index, Height);
end;

function TListBox.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  P: PInteger;
begin
  if Event = neDrawItem then
    NPDrawItem(Self, FCanvas, DrawItem)
  else if (Event = neMeasureItem) and (Key <> nil) then
  begin
    P := Key;
    Inc(P);
    MeasureItem(PInteger(Key)^, P^);
  end
  else
  begin
    Result := inherited NPEvent(Event, Key);
    Exit;
  end;
  Result := 1;
end;

function TListBox.GetMultiSelect: Boolean;
begin
  Result := ax_multi_select(Handle) <> 0;
end;

procedure TListBox.SetMultiSelect(Value: Boolean);
begin
  ax_set_multi_select(Handle, Ord(Value));
end;

function TListBox.GetSelCount: Integer;
begin
  Result := -1;
  if MultiSelect then
    Result := ax_sel_count(Handle);
end;

function TListBox.GetSelected(Index: Integer): Boolean;
begin
  if (Index < 0) or (Index >= Count) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := ax_selected(Handle, Index) <> 0;
end;

procedure TListBox.SetSelected(Index: Integer; Value: Boolean);
begin
  if (Index < 0) or (Index >= Count) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  ax_set_selected(Handle, Index, Ord(Value));
end;

function TListBox.GetCount: Integer;
begin
  Result := Items.Count;
end;

procedure TListBox.AddItem(const Item: string; AObject: TObject);
begin
  Items.AddObject(Item, AObject);
end;

function TListBox.ItemAtPos(Pos: TPoint; Existing: Boolean): Integer;
begin
  Result := ax_item_at_pos(Handle, Pos.X, Pos.Y);
  if (Result < 0) and not Existing and PtInRect(ClientRect, Pos) then
    Result := Count;
end;

function TListBox.ItemRect(Index: Integer): TRect;
begin
  ax_item_rect(Handle, Index, @Result.Left, @Result.Top, @Result.Right, @Result.Bottom);
end;

procedure TListBox.SelectAll;
var
  I: Integer;
begin
  if MultiSelect then
    for I := 0 to Count - 1 do
      ax_set_selected(Handle, I, 1);
end;

procedure TListBox.ClearSelection;
var
  I: Integer;
begin
  if MultiSelect then
    for I := 0 to Count - 1 do
      ax_set_selected(Handle, I, 0)
  else
    ItemIndex := -1;
end;

procedure TListBox.DeleteSelected;
var
  I: Integer;
begin
  if MultiSelect then
  begin
    for I := Count - 1 downto 0 do
      if Selected[I] then
        Items.Delete(I);
  end
  else if ItemIndex >= 0 then
    Items.Delete(ItemIndex);
end;

function TListBox.GetStyle: TListBoxStyle;
begin
  Result := TListBoxStyle(NPInt(nmStyle));
end;

procedure TListBox.SetStyle(Value: TListBoxStyle);
begin
  NPSetInt(nmStyle, Ord(Value));
end;

function TListBox.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TListBox.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
end;

{ TEdit }

function TEdit.GetCharCase: TEditCharCase;
begin
  Result := TEditCharCase(NPInt(nmCharCase));
end;

procedure TEdit.SetCharCase(Value: TEditCharCase);
begin
  NPSetInt(nmCharCase, Ord(Value));
end;

function TEdit.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TEdit.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
end;

function TEdit.GetMaxLength: Integer;
begin
  Result := ax_max_length(Handle);
end;

procedure TEdit.SetMaxLength(Value: Integer);
begin
  ax_set_max_length(Handle, Value);
end;

function TEdit.GetSelStart: Integer;
begin
  Result := ax_sel_start(Handle);
end;

procedure TEdit.SetSelStart(Value: Integer);
begin
  ax_set_sel_start(Handle, Value);
end;

function TEdit.GetSelLength: Integer;
begin
  Result := ax_sel_length(Handle);
end;

procedure TEdit.SetSelLength(Value: Integer);
begin
  ax_set_sel_length(Handle, Value);
end;

function TEdit.GetSelText: string;
begin
  Result := npg_cstr(ax_sel_text(Handle));
end;

procedure TEdit.SetSelText(const Value: string);
begin
  ax_set_sel_text(Handle, PAnsiChar(AnsiString(Value)));
  FModified := True;
end;

procedure TEdit.CutToClipboard;
begin
  ax_cut_to_clipboard(Handle);
end;

procedure TEdit.CopyToClipboard;
begin
  ax_copy_to_clipboard(Handle);
end;

procedure TEdit.PasteFromClipboard;
begin
  ax_paste_from_clipboard(Handle);
end;

procedure TEdit.Undo;
begin
  ax_undo(Handle);
end;

procedure TEdit.ClearUndo;
begin
  ax_clear_undo(Handle);
end;

function TEdit.CanUndo: Boolean;
begin
  Result := ax_can_undo(Handle) <> 0;
end;

procedure TEdit.ClearSelection;
begin
  if SelLength > 0 then
    SelText := '';
end;

procedure TEdit.SelectAll;
begin
  ax_select_all(Handle);
end;

procedure TEdit.Change;
begin
  if not FSetting then
    FModified := True;
  inherited Change;
end;

procedure TEdit.SetPasswordChar(Value: Char);
begin
  FPasswordChar := Value;
  ax_set_password_char(Handle, Ord(Value));
end;

function TEdit.GetEditText: string;
begin
  Result := inherited Text;
end;

procedure TEdit.SetEditText(const Value: string);
begin
  FSetting := True;
  try
    inherited Text := Value;
  finally
    FSetting := False;
  end;
  FModified := False;
end;

function npg_prop_set(C: Pointer; const Name, Value: string): Integer; external;
function npg_prop(C: Pointer; const Name: string): string; external;

function TEdit.GetTextHint: string;
begin
  Result := npg_prop(Handle, 'TextHint');
end;

procedure TEdit.SetTextHint(const Value: string);
begin
  npg_prop_set(Handle, 'TextHint', Value);
end;

function TEdit.GetAutoSize: Boolean;
begin
  Result := not FNotAuto;
end;

procedure TEdit.SetAutoSize(Value: Boolean);
begin
  FNotAuto := not Value;
end;

procedure TEdit.Clear;
begin
  Text := '';
end;

{ TComboBox }

function TComboBox.GetStyle: TComboBoxStyle;
begin
  Result := TComboBoxStyle(ax_style(Handle));
end;

procedure TComboBox.SetStyle(Value: TComboBoxStyle);
begin
  ax_set_style(Handle, Ord(Value));
end;

constructor TComboBox.Create(AOwner: TComponent);
begin
  FCanvas := TCanvas.Create;
  inherited Create(AOwner);
end;

destructor TComboBox.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TComboBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
  { Delphi's True, unless the form file says False }
  AutoComplete := AutoComplete;
  if Assigned(FOnDrawItem) or Assigned(FOnMeasureItem) then
    npg_draws_items(ABind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TComboBox.SetOnDrawItem(const Value: TDrawItemEvent);
begin
  FOnDrawItem := Value;
  npg_draws_items(NCBind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TComboBox.SetOnMeasureItem(const Value: TMeasureItemEvent);
begin
  FOnMeasureItem := Value;
  npg_draws_items(NCBind, Ord(Assigned(FOnDrawItem)), Ord(Assigned(FOnMeasureItem)));
end;

procedure TComboBox.DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState);
begin
  if Assigned(FOnDrawItem) then
    FOnDrawItem(Self, Index, Rect, State);
end;

procedure TComboBox.MeasureItem(Index: Integer; var Height: Integer);
begin
  if Assigned(FOnMeasureItem) then
    FOnMeasureItem(Self, Index, Height);
end;

function TComboBox.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  P: PInteger;
begin
  Result := 1;
  case Event of
    neDrawItem: NPDrawItem(Self, FCanvas, DrawItem);
    neDropDown: DropDown;
    neCloseUp: CloseUp;
    neMeasureItem:
      if Key <> nil then
      begin
        P := Key;
        Inc(P);
        MeasureItem(PInteger(Key)^, P^);
      end;
  else
    Result := inherited NPEvent(Event, Key);
  end;
end;

procedure TComboBox.DropDown;
begin
  if Assigned(FOnDropDown) then
    FOnDropDown(Self);
end;

procedure TComboBox.CloseUp;
begin
  if Assigned(FOnCloseUp) then
    FOnCloseUp(Self);
end;

function TComboBox.GetCount: Integer;
begin
  Result := Items.Count;
end;

function TComboBox.GetSelStart: Integer;
begin
  Result := ax_sel_start(Handle);
end;

procedure TComboBox.SetSelStart(Value: Integer);
begin
  ax_set_sel_start(Handle, Value);
end;

function TComboBox.GetSelLength: Integer;
begin
  Result := ax_sel_length(Handle);
end;

procedure TComboBox.SetSelLength(Value: Integer);
begin
  ax_set_sel_length(Handle, Value);
end;

function TComboBox.GetSelText: string;
begin
  Result := npg_cstr(ax_sel_text(Handle));
end;

procedure TComboBox.SetSelText(const Value: string);
begin
  ax_set_sel_text(Handle, PAnsiChar(AnsiString(Value)));
end;

procedure TComboBox.AddItem(const Item: string; AObject: TObject);
begin
  Items.AddObject(Item, AObject);
end;

procedure TComboBox.SelectAll;
begin
  ax_select_all(Handle);
end;

procedure TComboBox.ClearSelection;
begin
  ItemIndex := -1;
end;

procedure TComboBox.DeleteSelected;
begin
  if ItemIndex >= 0 then
    Items.Delete(ItemIndex);
end;

function TComboBox.GetCharCase: TEditCharCase;
begin
  Result := TEditCharCase(NPInt(nmCharCase));
end;

procedure TComboBox.SetCharCase(Value: TEditCharCase);
begin
  NPSetInt(nmCharCase, Ord(Value));
end;


procedure TComboBox.Click;
begin
  inherited Click;
  if Assigned(FOnSelect) then
    FOnSelect(Self);
end;

{ TScrollBar }

function TScrollBar.GetKind: TScrollBarKind;
begin
  Result := TScrollBarKind(NPInt(nmKind));
end;

procedure TScrollBar.SetKind(Value: TScrollBarKind);
begin
  NPSetInt(nmKind, Ord(Value));
end;

procedure TScrollBar.SetParams(APosition, AMin, AMax: Integer);
begin
  Min := AMin;
  Max := AMax;
  Position := APosition;
end;

procedure TScrollBar.Scroll(ScrollCode: TScrollCode; var ScrollPos: Integer);
begin
  if Assigned(FOnScroll) then
    FOnScroll(Self, ScrollCode, ScrollPos);
end;

procedure TScrollBar.DoOther(Event: Integer);
var
  P, Was, By: Integer;
  Code: TScrollCode;
begin
  if Event <> neScroll then
  begin
    inherited DoOther(Event);
    Exit;
  end;
  P := Position;
  By := P - FLast;
  FLast := P;
  if By = SmallChange then
    Code := scLineDown
  else if By = -SmallChange then
    Code := scLineUp
  else if By = LargeChange then
    Code := scPageDown
  else if By = -LargeChange then
    Code := scPageUp
  else
    Code := scTrack;
  Was := P;
  Scroll(Code, P);
  if P <> Was then
    Position := P;
  FLast := Position;
end;

procedure TScrollBar.Change;
begin
  FLast := Position;
  inherited Change;
end;

{ TNPMemoLines }

constructor TNPMemoLines.Create(AControl: TControl);
begin
  inherited Create;
  FControl := AControl;
  FList := TStringList.Create;
end;

destructor TNPMemoLines.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

procedure TNPMemoLines.Load;
var
  T: string;
begin
  T := TMemo(FControl).Text;
  if T = FLoaded then
    Exit;
  FList.Text := T;
  FLoaded := T;
end;

{ at the end, the text before it left as it is }
function TNPMemoLines.Add(const S: string): Integer;
begin
  if (Pos(#10, S) > 0) or (Pos(#13, S) > 0) then
    Exit(inherited Add(S));
  if FControl is TMemo then
    TMemo(FControl).FSetting := True;
  try
    Result := ax_memo_add(FControl.NPHandle, PAnsiChar(AnsiString(S)));
  finally
    if FControl is TMemo then
    begin
      TMemo(FControl).FSetting := False;
      TMemo(FControl).FModified := False;
    end;
  end;
end;

procedure TNPMemoLines.Store;
var
  S: string;
begin
  FLoaded := #0;
  { no line end after the last line, unless it is empty: it would be lost }
  S := FList.Text;
  if (FList.Count > 0) and (FList[FList.Count - 1] <> '') then
  begin
    if (Length(S) > 0) and (S[Length(S)] = #10) then
      SetLength(S, Length(S) - 1);
    if (Length(S) > 0) and (S[Length(S)] = #13) then
      SetLength(S, Length(S) - 1);
  end;
  TMemo(FControl).Text := S;
end;

function TNPMemoLines.Get(Index: Integer): string;
begin
  Load;
  Result := FList[Index];
end;

function TNPMemoLines.GetCount: Integer;
begin
  Load;
  Result := FList.Count;
end;

procedure TNPMemoLines.Put(Index: Integer; const S: string);
begin
  Load;
  FList[Index] := S;
  Store;
end;

function TNPMemoLines.GetTextStr: string;
begin
  Load;
  Result := FList.Text;
end;

procedure TNPMemoLines.SetTextStr(const Value: string);
begin
  FList.Text := Value;
  Store;
end;

procedure TNPMemoLines.Clear;
begin
  TMemo(FControl).Text := '';
end;

procedure TNPMemoLines.Delete(Index: Integer);
begin
  Load;
  FList.Delete(Index);
  Store;
end;

procedure TNPMemoLines.Insert(Index: Integer; const S: string);
begin
  Load;
  FList.Insert(Index, S);
  Store;
end;

{ TMemo }

function TMemo.GetScrollBars: TScrollStyle;
begin
  Result := TScrollStyle(NPInt(nmScrollBars));
end;

procedure TMemo.SetScrollBars(Value: TScrollStyle);
begin
  NPSetInt(nmScrollBars, Ord(Value));
end;

function TMemo.GetCharCase: TEditCharCase;
begin
  Result := TEditCharCase(NPInt(nmCharCase));
end;

procedure TMemo.SetCharCase(Value: TEditCharCase);
begin
  NPSetInt(nmCharCase, Ord(Value));
end;

function TMemo.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TMemo.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
end;

function TMemo.GetCaretPos: TPoint;
begin
  ax_caret_pos(Handle, @Result.X, @Result.Y);
end;

procedure TMemo.SetCaretPos(const Value: TPoint);
begin
  ax_set_caret_pos(Handle, Value.X, Value.Y);
end;

function TMemo.GetReadOnly: Boolean;
begin
  Result := ax_read_only(Handle) <> 0;
end;

procedure TMemo.SetReadOnly(Value: Boolean);
begin
  ax_set_read_only(Handle, Ord(Value));
end;

function TMemo.GetMaxLength: Integer;
begin
  Result := ax_max_length(Handle);
end;

procedure TMemo.SetMaxLength(Value: Integer);
begin
  ax_set_max_length(Handle, Value);
end;

function TMemo.GetSelStart: Integer;
begin
  Result := ax_sel_start(Handle);
end;

procedure TMemo.SetSelStart(Value: Integer);
begin
  ax_set_sel_start(Handle, Value);
end;

function TMemo.GetSelLength: Integer;
begin
  Result := ax_sel_length(Handle);
end;

procedure TMemo.SetSelLength(Value: Integer);
begin
  ax_set_sel_length(Handle, Value);
end;

function TMemo.GetSelText: string;
begin
  Result := npg_cstr(ax_sel_text(Handle));
end;

procedure TMemo.SetSelText(const Value: string);
begin
  ax_set_sel_text(Handle, PAnsiChar(AnsiString(Value)));
  FModified := True;
end;

procedure TMemo.CutToClipboard;
begin
  ax_cut_to_clipboard(Handle);
end;

procedure TMemo.CopyToClipboard;
begin
  ax_copy_to_clipboard(Handle);
end;

procedure TMemo.PasteFromClipboard;
begin
  ax_paste_from_clipboard(Handle);
end;

procedure TMemo.Undo;
begin
  ax_undo(Handle);
end;

procedure TMemo.ClearUndo;
begin
  ax_clear_undo(Handle);
end;

function TMemo.CanUndo: Boolean;
begin
  Result := ax_can_undo(Handle) <> 0;
end;

procedure TMemo.ClearSelection;
begin
  if SelLength > 0 then
    SelText := '';
end;

procedure TMemo.SelectAll;
begin
  ax_select_all(Handle);
end;

procedure TMemo.Change;
begin
  if not FSetting then
    FModified := True;
  inherited Change;
end;

destructor TMemo.Destroy;
begin
  FLines.Free;
  inherited Destroy;
end;

function TMemo.GetText: string;
begin
  Result := npg_lines(Handle);
end;

procedure TMemo.SetText(const Value: string);
begin
  FSetting := True;
  try
    NCSet(Self, 'Text', NCArgS(Value));
  finally
    FSetting := False;
  end;
  FModified := False;
end;

function TMemo.GetLines: TStrings;
begin
  if FLines = nil then
    FLines := TNPMemoLines.Create(Self);
  Result := FLines;
end;

procedure TMemo.SetLines(Value: TStrings);
begin
  GetLines.Assign(Value);
end;

procedure TMemo.Clear;
begin
  Text := '';
end;

end.
