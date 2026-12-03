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
  Classes, Graphics, Controls;

type
  TCheckBoxState = (cbUnchecked, cbChecked, cbGrayed);
  TComboBoxStyle = (csDropDown, csDropDownList);

{$DEFINE NC_OWN_TButton}
{$DEFINE NC_OWN_TCheckBox}
{$DEFINE NC_OWN_TCheckBox3}
{$DEFINE NC_OWN_TEdit}
{$DEFINE NC_OWN_TComboBox}
{$DEFINE NC_OWN_TDropDownList}
{$DEFINE NC_OWN_TMemo}
{$I ncstdctrls.inc}

type
  TButton = class(TCustomButton)
  private
    FModalResult: TModalResult;
  public
    procedure Click; override;
    property ModalResult: TModalResult read FModalResult write FModalResult;
  end;

  TCheckBox = class(TCustomCheckBox)
  private
    FAllowGrayed: Boolean;
    function GetState: TCheckBoxState;
    procedure SetState(Value: TCheckBoxState);
  public
    property State: TCheckBoxState read GetState write SetState;
    property AllowGrayed: Boolean read FAllowGrayed write FAllowGrayed;
  end;

  { a .nform's check3: Delphi's TCheckBox with AllowGrayed }
  TCheckBox3 = class(TCheckBox)
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TEdit = class(TCustomEdit)
  public
    procedure Clear;
  end;

  TComboBox = class(TCustomComboBox)
  private
    FOnSelect: TNotifyEvent;
    function GetStyle: TComboBoxStyle;
  public
    procedure Click; override;
    property Style: TComboBoxStyle read GetStyle;
    property OnSelect: TNotifyEvent read FOnSelect write FOnSelect;
  end;

  TDropDownList = class(TComboBox)
  end;

  { A memo's lines: its text, line by line }
  TNPMemoLines = class(TStrings)
  private
    FControl: TControl;
    FList: TStringList;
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
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Insert(Index: Integer; const S: string); override;
  end;

  { its text with the system's line ends (sLineBreak) }
  TMemo = class(TCustomMemo)
  private
    FLines: TNPMemoLines;
    function GetText: string;
    procedure SetText(const Value: string);
    function GetLines: TStrings;
    procedure SetLines(Value: TStrings);
  public
    destructor Destroy; override;
    procedure Clear;
    property Text: string read GetText write SetText;
    property Lines: TStrings read GetLines write SetLines;
  end;

implementation

{$I ncstdctrls_imp.inc}

{ TButton }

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

{ TCheckBox3 }

constructor TCheckBox3.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  AllowGrayed := True;
end;

{ TEdit }

procedure TEdit.Clear;
begin
  Text := '';
end;

{ TComboBox }

function TComboBox.GetStyle: TComboBoxStyle;
begin
  if NPKind = nkCombo then
    Result := csDropDown
  else
    Result := csDropDownList;
end;

procedure TComboBox.Click;
begin
  inherited Click;
  if Assigned(FOnSelect) then
    FOnSelect(Self);
  if Style = csDropDownList then
    Change;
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
begin
  FList.Text := TMemo(FControl).Text;
end;

procedure TNPMemoLines.Store;
var
  S: string;
begin
  { no line end after the last line }
  S := FList.Text;
  if (Length(S) > 0) and (S[Length(S)] = #10) then
    SetLength(S, Length(S) - 1);
  if (Length(S) > 0) and (S[Length(S)] = #13) then
    SetLength(S, Length(S) - 1);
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
  NCSet(Self, 'Text', NCArgS(Value));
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
