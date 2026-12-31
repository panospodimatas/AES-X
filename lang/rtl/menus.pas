unit Menus;
{ gxPascal's Menus: TMainMenu and TPopupMenu, each with its Items, a tree of TMenuItems: a form file's, or made by the
  program (NewItem, or TMenuItem.Create and Add); shortcuts (ShortCut, TextToShortCut ...). On the components' classes
  (ncmenus.inc, ncompgen's). Setting Checked does not run OnClick; Click does. An item's text and its shortcut are
  shown as the system shows them; Windows's menus show ImageIndex's picture, Default in bold, RadioItem's dot and the
  letter after an '&' too, others keep them. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls;

{$DEFINE NC_OWN_TMenuItem}
{$DEFINE NC_OWN_TPopupMenu}
{$I ncmenus.inc}

const
  scNone = 0;
  scShift = $2000;
  scCtrl = $4000;
  scAlt = $8000;
  cLineCaption = '-';

type
  EMenuError = class(Exception);

  { a key (VK_) and scShift, scCtrl, scAlt }
  TShortCut = Low(Word)..High(Word);

  TMenuItem = class(TCustomMenuItem)
  private
    FRoot: Pointer;
    FAutoCheck: Boolean;
    FGroupIndex: Byte;
    function GetItemCount: Integer;
    function GetItem(Index: Integer): TMenuItem;
    function GetMenuItemParent: TMenuItem;
    function GetMenuIndex: Integer;
    procedure SetMenuIndex(Value: Integer);
    function GetShortCut: TShortCut;
    procedure SetShortCut(Value: TShortCut);
    function GetImageIndex: Integer;
    procedure SetImageIndex(Value: Integer);
    function GetHint: string;
    procedure SetHint(const Value: string);
    function GetDefault: Boolean;
    procedure SetDefault(Value: Boolean);
    function GetRadioItem: Boolean;
    procedure SetRadioItem(Value: Boolean);
    procedure SetGroupIndex(Value: Byte);
  public
    destructor Destroy; override;
    function NPHandle: Pointer; override;
    { the item of a menu itself (Items): AESXCL's menu }
    procedure NPRoot(AMenu: Pointer);
    procedure Click; override;
    procedure Add(Item: TMenuItem); overload;
    procedure Add(const AItems: array of TMenuItem); overload;
    procedure Insert(Index: Integer; Item: TMenuItem);
    { out of the menu, not freed }
    procedure Delete(Index: Integer);
    procedure Remove(Item: TMenuItem);
    { all of its items freed }
    procedure Clear;
    function IndexOf(Item: TMenuItem): Integer;
    { by its caption, without the & }
    function Find(ACaption: string): TMenuItem;
    function IsLine: Boolean;
    property Count: Integer read GetItemCount;
    property Items[Index: Integer]: TMenuItem read GetItem; default;
    property Parent: TMenuItem read GetMenuItemParent;
    property MenuIndex: Integer read GetMenuIndex write SetMenuIndex;
    property Action: TBasicAction read GetAction write SetAction;
    property AutoCheck: Boolean read FAutoCheck write FAutoCheck;
    { one of its menu's items }
    property Default: Boolean read GetDefault write SetDefault;
    property GroupIndex: Byte read FGroupIndex write SetGroupIndex;
    property Hint: string read GetHint write SetHint;
    property ImageIndex: Integer read GetImageIndex write SetImageIndex;
    property RadioItem: Boolean read GetRadioItem write SetRadioItem;
    property ShortCut: TShortCut read GetShortCut write SetShortCut;
  end;

  TMenu = class(TNCComponent)
  private
    FItems: TMenuItem;
    FImages: TImageList;
    function GetItems: TMenuItem;
    procedure SetImages(Value: TImageList);
  public
    destructor Destroy; override;
    property Items: TMenuItem read GetItems;
    property Images: TImageList read FImages write SetImages;
  end;

  { a form's menu bar: the one of its Menu }
  TMainMenu = class(TMenu)
  private
    FAutoMerge: Boolean;
  public
    class function NCWord: string; override;
    property AutoMerge: Boolean read FAutoMerge write FAutoMerge;
  end;

  TPopupAlignment = (paLeft, paRight, paCenter);

  TPopupMenu = class(TCustomPopupMenu)
  private
    FItems: TMenuItem;
    FImages: TImageList;
    FPopupComponent: TComponent;
    FAutoPopup: Boolean;
    FAlignment: TPopupAlignment;
    FOnPopup: TNotifyEvent;
    function GetItems: TMenuItem;
    procedure SetImages(Value: TImageList);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure DoOther(Event: Integer); override;
    { at a place of the screen (Popup), or where the pointer is (PopupAtCursor): OnPopup comes first, and may change
      the items }
    procedure Popup(X, Y: Integer);
    procedure PopupAtCursor;
    property Items: TMenuItem read GetItems;
    property Images: TImageList read FImages write SetImages;
    property PopupComponent: TComponent read FPopupComponent write FPopupComponent;
    { kept }
    property AutoPopup: Boolean read FAutoPopup write FAutoPopup;
    property Alignment: TPopupAlignment read FAlignment write FAlignment;
    property OnPopup: TNotifyEvent read FOnPopup write FOnPopup;
  end;

function ShortCut(Key: Word; Shift: TShiftState): TShortCut;
procedure ShortCutToKey(ShortCut: TShortCut; var Key: Word; var Shift: TShiftState);
{ 'Ctrl+S', 'Shift+F5' ... }
function ShortCutToText(ShortCut: TShortCut): string;
{ 0: no key }
function TextToShortCut(Text: string): TShortCut;
function StripHotkey(const Text: string): string;
function NewItem(const ACaption: string; AShortCut: TShortCut; AChecked, AEnabled: Boolean; AOnClick: TNotifyEvent;
  hCtx: Integer; const AName: string): TMenuItem;
function NewLine: TMenuItem;
function NewSubMenu(const ACaption: string; hCtx: Integer; const AName: string; const AItems: array of TMenuItem;
  AEnabled: Boolean = True): TMenuItem;

implementation

function npg_menu_count(Menu: Pointer): Integer; external;
function npg_menu_child(Menu: Pointer; Index: Integer): Pointer; external;
function npg_menu_wrap(Menu: Pointer; Index: Integer; Obj: Pointer): Pointer; external;
procedure npg_drop(C: Pointer); external;
procedure npg_link(C: Pointer; const Prop: string; Target: Pointer); external;
function npg_ctl_going(C: Pointer): Integer; external;
function npg_obj(C: Pointer): Pointer; external;
function npg_cstr(P: PAnsiChar): string; external;
function ax_move_component(C, Parent: Pointer; Index: Integer): Integer; cdecl; external;
function ax_parent(C: Pointer): Pointer; cdecl; external;
function ax_menu_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_menu_index(C: Pointer; Index: Integer); cdecl; external;
procedure ax_set_short_cut(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_short_cut(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_image_index(C: Pointer; I: Integer); cdecl; external;
function ax_image_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_hint(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_hint(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_radio_item(C: Pointer; Value: Integer); cdecl; external;
function ax_default(C: Pointer): Integer; cdecl; external;
procedure ax_set_default(C: Pointer; Value: Integer); cdecl; external;
function ax_radio_item(C: Pointer): Integer; cdecl; external;

{$I ncmenus_imp.inc}

{ ---- shortcuts ---- }

type
  TKeyName = record
    Key: Word;
    Name: string;
  end;

const
  KeyNames: array[0..16] of TKeyName = (
    (Key: VK_BACK; Name: 'BkSp'), (Key: VK_TAB; Name: 'Tab'), (Key: VK_ESCAPE; Name: 'Esc'),
    (Key: VK_RETURN; Name: 'Enter'), (Key: VK_SPACE; Name: 'Space'), (Key: VK_PRIOR; Name: 'PgUp'),
    (Key: VK_NEXT; Name: 'PgDn'), (Key: VK_END; Name: 'End'), (Key: VK_HOME; Name: 'Home'), (Key: VK_LEFT; Name: 'Left'),
    (Key: VK_UP; Name: 'Up'), (Key: VK_RIGHT; Name: 'Right'), (Key: VK_DOWN; Name: 'Down'), (Key: VK_INSERT; Name: 'Ins'),
    (Key: VK_DELETE; Name: 'Del'), (Key: VK_INSERT; Name: 'Insert'), (Key: VK_DELETE; Name: 'Delete'));

function ShortCut(Key: Word; Shift: TShiftState): TShortCut;
begin
  Result := 0;
  if Hi(Key) <> 0 then
    Exit;
  Result := Key;
  if ssShift in Shift then
    Inc(Result, scShift);
  if ssCtrl in Shift then
    Inc(Result, scCtrl);
  if ssAlt in Shift then
    Inc(Result, scAlt);
end;

procedure ShortCutToKey(ShortCut: TShortCut; var Key: Word; var Shift: TShiftState);
begin
  Key := ShortCut and not (scShift + scCtrl + scAlt);
  Shift := [];
  if ShortCut and scShift <> 0 then
    Include(Shift, ssShift);
  if ShortCut and scCtrl <> 0 then
    Include(Shift, ssCtrl);
  if ShortCut and scAlt <> 0 then
    Include(Shift, ssAlt);
end;

function ShortCutToText(ShortCut: TShortCut): string;
var
  K, I: Integer;
  Name: string;
begin
  Result := '';
  Name := '';
  K := ShortCut and $FF;
  if (K >= Ord('0')) and (K <= Ord('9')) or (K >= Ord('A')) and (K <= Ord('Z')) then
    Name := Chr(K)
  else if (K >= VK_F1) and (K <= VK_F1 + 23) then
    Name := 'F' + IntToStr(K - VK_F1 + 1)
  else if (K >= VK_NUMPAD0) and (K <= VK_NUMPAD9) then
    Name := 'Num ' + IntToStr(K - VK_NUMPAD0)
  else
    case K of
      186: Name := ';';
      187: Name := '=';
      188: Name := ',';
      189: Name := '-';
      190: Name := '.';
      191: Name := '/';
      192: Name := '`';
      219: Name := '[';
      220: Name := '\';
      221: Name := ']';
      222: Name := '''';
    else
      for I := Low(KeyNames) to High(KeyNames) do
        if (Name = '') and (KeyNames[I].Key = K) then
          Name := KeyNames[I].Name;
    end;
  if Name = '' then
    Exit;
  if ShortCut and scShift <> 0 then
    Result := Result + 'Shift+';
  if ShortCut and scCtrl <> 0 then
    Result := Result + 'Ctrl+';
  if ShortCut and scAlt <> 0 then
    Result := Result + 'Alt+';
  Result := Result + Name;
end;

function TextToShortCut(Text: string): TShortCut;
var
  Shift, K, I: Integer;

  function Front(const S: string): Boolean;
  begin
    Result := SameText(Copy(Text, 1, Length(S)), S);
    if Result then
      System.Delete(Text, 1, Length(S));
  end;

begin
  Shift := 0;
  Text := Trim(Text);
  while True do
    if Front('Shift+') then
      Shift := Shift or scShift
    else if Front('Ctrl+') then
      Shift := Shift or scCtrl
    else if Front('Alt+') then
      Shift := Shift or scAlt
    else if Front('^') then
      Shift := Shift or scCtrl
    else
      Break;
  Result := 0;
  if Text = '' then
    Exit;
  for K := $08 to $FF do
    if SameText(ShortCutToText(K), Text) then
    begin
      Result := K or Shift;
      Exit;
    end;
  for I := Low(KeyNames) to High(KeyNames) do
    if SameText(KeyNames[I].Name, Text) then
    begin
      Result := KeyNames[I].Key or Shift;
      Exit;
    end;
end;

function StripHotkey(const Text: string): string;
var
  I: Integer;
begin
  Result := '';
  I := 1;
  while I <= Length(Text) do
  begin
    if Text[I] = '&' then
    begin
      Inc(I);
      if I > Length(Text) then
        Break;
    end;
    Result := Result + Text[I];
    Inc(I);
  end;
end;

{ ---- TMenuItem ---- }

destructor TMenuItem.Destroy;
var
  H: Pointer;
begin
  if FRoot = nil then
    H := NPHandle
  else
    H := FRoot;
  { with its form its items go too, and AESXCL's }
  if (H <> nil) and (npg_ctl_going(H) = 0) then
  begin
    Clear;
    if FRoot = nil then
    begin
      inherited Destroy;
      npg_drop(H);
      Exit;
    end;
  end;
  inherited Destroy;
end;

procedure TMenuItem.NPRoot(AMenu: Pointer);
begin
  FRoot := AMenu;
end;

function TMenuItem.NPHandle: Pointer;
begin
  if FRoot <> nil then
    Result := FRoot
  else
    Result := inherited NPHandle;
end;

function TMenuItem.GetItemCount: Integer;
begin
  Result := npg_menu_count(NPHandle);
end;

function TMenuItem.GetItem(Index: Integer): TMenuItem;
begin
  if (Index < 0) or (Index >= Count) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := TMenuItem(npg_menu_child(NPHandle, Index));
  if Result = nil then
  begin
    { a form file's without a name: a line }
    Result := TMenuItem.Create(Owner);
    Result.NPAttach(npg_menu_wrap(NPHandle, Index, Result));
  end;
end;

function TMenuItem.GetMenuItemParent: TMenuItem;
var
  O: TObject;
begin
  Result := nil;
  if FRoot <> nil then
    Exit;
  O := TObject(npg_obj(ax_parent(NPHandle)));
  if O is TMenuItem then
    Result := TMenuItem(O)
  else if O is TMenu then
    Result := TMenu(O).Items
  else if O is TPopupMenu then
    Result := TPopupMenu(O).Items;
end;

function TMenuItem.GetMenuIndex: Integer;
begin
  Result := -1;
  if Parent <> nil then
    Result := ax_menu_index(NPHandle);
end;

procedure TMenuItem.SetMenuIndex(Value: Integer);
begin
  if Parent <> nil then
    ax_set_menu_index(NPHandle, Value);
end;

procedure TMenuItem.Insert(Index: Integer; Item: TMenuItem);
begin
  if Item.Parent <> nil then
    raise EMenuError.Create('Menu inserted twice');
  if (Index < 0) or (Index > Count) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  if Index = Count then
    Index := -1;
  ax_move_component(Item.NPHandle, NPHandle, Index);
end;

procedure TMenuItem.Add(Item: TMenuItem);
begin
  Insert(Count, Item);
end;

procedure TMenuItem.Add(const AItems: array of TMenuItem);
var
  I: Integer;
begin
  for I := Low(AItems) to High(AItems) do
    Add(AItems[I]);
end;

procedure npg_menu_out(C: Pointer); external;

procedure TMenuItem.Delete(Index: Integer);
begin
  npg_menu_out(Items[Index].NPHandle);
end;

procedure TMenuItem.Remove(Item: TMenuItem);
var
  I: Integer;
begin
  I := IndexOf(Item);
  if I < 0 then
    raise EMenuError.Create('Sub-menu is not in menu');
  Delete(I);
end;

procedure TMenuItem.Clear;
var
  I: Integer;
begin
  for I := Count - 1 downto 0 do
    Items[I].Free;
end;

function TMenuItem.IndexOf(Item: TMenuItem): Integer;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if npg_menu_child(NPHandle, I) = Pointer(Item) then
      Exit(I);
  Result := -1;
end;

function TMenuItem.Find(ACaption: string): TMenuItem;
var
  I: Integer;
begin
  Result := nil;
  ACaption := StripHotkey(ACaption);
  for I := 0 to Count - 1 do
    if SameText(ACaption, StripHotkey(Items[I].Caption)) then
      Exit(Items[I]);
end;

function TMenuItem.IsLine: Boolean;
begin
  Result := Caption = cLineCaption;
end;

procedure TMenuItem.Click;
begin
  if not Enabled then
    Exit;
  { an action has its own AutoCheck }
  if FAutoCheck and ((Action = nil) or Assigned(OnClick)) then
    if RadioItem then
      Checked := True
    else
      Checked := not Checked;
  inherited Click;
end;

function TMenuItem.GetShortCut: TShortCut;
begin
  Result := TextToShortCut(npg_cstr(ax_short_cut(NPHandle)));
end;

procedure TMenuItem.SetShortCut(Value: TShortCut);
begin
  ax_set_short_cut(NPHandle, PAnsiChar(ShortCutToText(Value)));
end;

function TMenuItem.GetImageIndex: Integer;
begin
  Result := ax_image_index(NPHandle);
end;

procedure TMenuItem.SetImageIndex(Value: Integer);
begin
  ax_set_image_index(NPHandle, Value);
end;

function TMenuItem.GetHint: string;
begin
  Result := npg_cstr(ax_hint(NPHandle));
end;

procedure TMenuItem.SetHint(const Value: string);
begin
  ax_set_hint(NPHandle, PAnsiChar(Value));
end;

function TMenuItem.GetDefault: Boolean;
begin
  Result := ax_default(NPHandle) <> 0;
end;

procedure TMenuItem.SetDefault(Value: Boolean);
begin
  ax_set_default(NPHandle, Ord(Value));
end;

function TMenuItem.GetRadioItem: Boolean;
begin
  Result := ax_radio_item(NPHandle) <> 0;
end;

procedure TMenuItem.SetRadioItem(Value: Boolean);
begin
  ax_set_radio_item(NPHandle, Ord(Value));
end;

procedure TMenuItem.SetGroupIndex(Value: Byte);
begin
  FGroupIndex := Value;
end;

{ ---- TMenu, TMainMenu, TPopupMenu ---- }

function NewRoot(AMenu: TNCComponent): TMenuItem;
begin
  Result := TMenuItem.Create(nil);
  Result.NPRoot(AMenu.NPHandle);
end;

{ a menu freed by the program: its items with it (a form's go with the form) }
procedure FreeMenu(AMenu: TNCComponent; var Items: TMenuItem);
var
  H: Pointer;
begin
  H := AMenu.NPHandle;
  if (H <> nil) and (npg_ctl_going(H) = 0) then
  begin
    if Items = nil then
      Items := NewRoot(AMenu);
    Items.Free;
    npg_drop(H);
  end
  else
    Items.Free;
  Items := nil;
end;

destructor TMenu.Destroy;
begin
  FreeMenu(Self, FItems);
  inherited Destroy;
end;

function TMenu.GetItems: TMenuItem;
begin
  if FItems = nil then
    FItems := NewRoot(Self);
  Result := FItems;
end;

procedure TMenu.SetImages(Value: TImageList);
begin
  FImages := Value;
  if Value <> nil then
    npg_link(NPHandle, 'Images', Value.NPHandle)
  else
    npg_link(NPHandle, 'Images', nil);
end;

class function TMainMenu.NCWord: string;
begin
  Result := 'TMainMenu';
end;

constructor TPopupMenu.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FAutoPopup := True;
end;

destructor TPopupMenu.Destroy;
begin
  FreeMenu(Self, FItems);
  inherited Destroy;
end;

function TPopupMenu.GetItems: TMenuItem;
begin
  if FItems = nil then
    FItems := NewRoot(Self);
  Result := FItems;
end;

procedure TPopupMenu.SetImages(Value: TImageList);
begin
  FImages := Value;
  if Value <> nil then
    npg_link(NPHandle, 'Images', Value.NPHandle)
  else
    npg_link(NPHandle, 'Images', nil);
end;

function npg_popup_control(Menu: Pointer): Pointer; external;
procedure npg_tray_menu(Menu: Pointer; X, Y: Integer); external;
procedure npg_mouse_at(var X, Y: Integer); external;

procedure TPopupMenu.Popup(X, Y: Integer);
begin
  npg_tray_menu(NPHandle, X, Y);
end;

procedure TPopupMenu.PopupAtCursor;
var
  X, Y: Integer;
begin
  npg_mouse_at(X, Y);
  Popup(X, Y);
end;

procedure TPopupMenu.DoOther(Event: Integer);
var
  C: TObject;
begin
  if Event <> 115 then
  begin
    inherited DoOther(Event);
    Exit;
  end;
  { the control it is shown for, or what the program said }
  C := TObject(npg_popup_control(NPHandle));
  if C <> nil then
    FPopupComponent := TComponent(C);
  if Assigned(FOnPopup) then
    FOnPopup(Self);
end;

function NewItem(const ACaption: string; AShortCut: TShortCut; AChecked, AEnabled: Boolean; AOnClick: TNotifyEvent;
  hCtx: Integer; const AName: string): TMenuItem;
begin
  Result := TMenuItem.Create(nil);
  Result.Caption := ACaption;
  Result.ShortCut := AShortCut;
  Result.Checked := AChecked;
  Result.Enabled := AEnabled;
  Result.OnClick := AOnClick;
  Result.Name := AName;
end;

function NewLine: TMenuItem;
begin
  Result := TMenuItem.Create(nil);
  Result.Caption := cLineCaption;
end;

function NewSubMenu(const ACaption: string; hCtx: Integer; const AName: string; const AItems: array of TMenuItem;
  AEnabled: Boolean = True): TMenuItem;
begin
  Result := TMenuItem.Create(nil);
  Result.Caption := ACaption;
  Result.Name := AName;
  Result.Add(AItems);
  Result.Enabled := AEnabled;
end;

end.
