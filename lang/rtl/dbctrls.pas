unit DBCtrls;
{ gxPascal's DBCtrls: controls that show a field of a dataset's current record, and change it (Delphi's TDBEdit,
  TDBText, TDBMemo, TDBCheckBox, TDBRadioGroup, TDBListBox, TDBComboBox, TDBLookupComboBox, TDBLookupListBox, TDBImage)
  or move among its records (TDBNavigator). Each is the plain control (TEdit ...) with a TFieldDataLink, which any
  control of the program's own can use as well.
  A control the user changes puts its dataset into edit mode (DataSource.AutoEdit); the text goes into the field as the
  control is left, or as the record is posted. Escape takes the change back. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, DB;

type
  TFieldDataLink = class(TDataLink)
  private
    FField: TField;
    FFieldName: string;
    FControl: TComponent;
    FModified: Boolean;
    FOnDataChange, FOnEditingChange, FOnUpdateData, FOnActiveChange: TNotifyEvent;
    procedure SetFieldName(const Value: string);
    procedure FindField;
    function GetCanModify: Boolean;
  protected
    procedure ActiveChanged; override;
    procedure DataSetChanged; override;
    procedure EditingChanged; override;
    procedure FocusControl(Field: TFieldRef); override;
    procedure LayoutChanged; override;
    procedure RecordChanged(Field: TField); override;
    procedure UpdateData; override;
  public
    { the dataset goes into edit mode, if it may; whether it is in it }
    function Edit: Boolean;
    procedure Modified;
    { the field's value again, what the user typed forgotten }
    procedure Reset;
    property CanModify: Boolean read GetCanModify;
    property Control: TComponent read FControl write FControl;
    property Field: TField read FField;
    property FieldName: string read FFieldName write SetFieldName;
    property OnDataChange: TNotifyEvent read FOnDataChange write FOnDataChange;
    property OnEditingChange: TNotifyEvent read FOnEditingChange write FOnEditingChange;
    property OnUpdateData: TNotifyEvent read FOnUpdateData write FOnUpdateData;
    property OnActiveChange: TNotifyEvent read FOnActiveChange write FOnActiveChange;
  end;

  TDBEdit = class(TEdit)
  private
    FDataLink: TFieldDataLink;
    FLoading: Boolean;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Change; override;
    procedure DoEnter; override;
    procedure DoExit; override;
    procedure KeyPress(var Key: Char); override;
    property Field: TField read GetField;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TDBText = class(TLabel)
  private
    FDataLink: TFieldDataLink;
    procedure DataChange(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    property Field: TField read GetField;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
  end;

  TDBMemo = class(TMemo)
  private
    FDataLink: TFieldDataLink;
    FLoading, FAutoDisplay, FShown: Boolean;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    procedure SetAutoDisplay(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Change; override;
    procedure DoExit; override;
    procedure DblClick; override;
    { AutoDisplay False: the memo's text, now }
    procedure LoadMemo;
    property Field: TField read GetField;
  published
    property AutoDisplay: Boolean read FAutoDisplay write SetAutoDisplay default True;
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TDBCheckBox = class(TCheckBox)
  private
    FDataLink: TFieldDataLink;
    FLoading: Boolean;
    FValueCheck, FValueUncheck: string;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    procedure SetValueCheck(const Value: string);
    procedure SetValueUncheck(const Value: string);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Click; override;
    procedure DoExit; override;
    property Field: TField read GetField;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
    { a field that is no Boolean: the texts that tick it ('Yes;Y'), the first is what a tick writes }
    property ValueChecked: string read FValueCheck write SetValueCheck;
    property ValueUnchecked: string read FValueUncheck write SetValueUncheck;
  end;

  TDBRadioGroup = class(TRadioGroup)
  private
    FDataLink: TFieldDataLink;
    FLoading: Boolean;
    FValue: string;
    FValues: TStringList;
    FOnChange: TNotifyEvent;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    procedure ValuesChanged(Sender: TObject);
    function ButtonValue(Index: Integer): string;
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    procedure SetValue(const AValue: string);
    function GetValues: TStrings;
    procedure SetValues(AValue: TStrings);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Click; override;
    procedure DoExit; override;
    property Field: TField read GetField;
    property Value: string read FValue write SetValue;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
    { what each button writes; one that has none here: its caption }
    property Values: TStrings read GetValues write SetValues;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TDBListBox = class(TListBox)
  private
    FDataLink: TFieldDataLink;
    FLoading: Boolean;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Click; override;
    procedure DoExit; override;
    property Field: TField read GetField;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TDBComboBox = class(TComboBox)
  private
    FDataLink: TFieldDataLink;
    FLoading: Boolean;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    procedure UserChanged;
    procedure ShowText(const S: string);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Click; override;
    procedure Change; override;
    procedure DoExit; override;
    property Field: TField read GetField;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  { What the lookup controls share: the field, the rows of another dataset it is chosen from, and their keys.
    A lookup field (fkLookup) brings its own dataset, key and result }
  TDBLookup = class(TComponent)
  private
    FDataLink: TFieldDataLink;
    FListLink: TFieldDataLink;
    FKeyField, FListField: string;
    FKeys: array of Variant;
    FKeyCount: Integer;
    FItems: TStrings;
    FFilling: Boolean;
    FOnShow: TNotifyEvent;
    FListIndex: Integer;
    procedure Fill;
    procedure ListChange(Sender: TObject);
    procedure DataChange(Sender: TObject);
    function MasterField: TField;
    function KeyIndex: Integer;
    procedure Choose(Index: Integer);
    procedure SetKeyField(const Value: string);
    procedure SetListField(const Value: string);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  end;

  TDBLookupComboBox = class(TDropDownList)
  private
    FLookup: TDBLookup;
    FLoading: Boolean;
    procedure ShowKey(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetKeyField: string;
    procedure SetKeyField(const Value: string);
    function GetListField: string;
    procedure SetListField(const Value: string);
    function GetListSource: TDataSource;
    procedure SetListSource(Value: TDataSource);
    function GetKeyValue: Variant;
    procedure SetKeyValue(const Value: Variant);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    class function NCWord: string; override;
    procedure Click; override;
    procedure DoExit; override;
    property Field: TField read GetField;
    property KeyValue: Variant read GetKeyValue write SetKeyValue;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property KeyField: string read GetKeyField write SetKeyField;
    property ListField: string read GetListField write SetListField;
    property ListSource: TDataSource read GetListSource write SetListSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TDBLookupListBox = class(TListBox)
  private
    FLookup: TDBLookup;
    FLoading: Boolean;
    procedure ShowKey(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetKeyField: string;
    procedure SetKeyField(const Value: string);
    function GetListField: string;
    procedure SetListField(const Value: string);
    function GetListSource: TDataSource;
    procedure SetListSource(Value: TDataSource);
    function GetKeyValue: Variant;
    procedure SetKeyValue(const Value: Variant);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Click; override;
    procedure DoExit; override;
    property Field: TField read GetField;
    property KeyValue: Variant read GetKeyValue write SetKeyValue;
  published
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property KeyField: string read GetKeyField write SetKeyField;
    property ListField: string read GetListField write SetListField;
    property ListSource: TDataSource read GetListSource write SetListSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TDBImage = class(TImage)
  private
    FDataLink: TFieldDataLink;
    FAutoDisplay: Boolean;
    procedure DataChange(Sender: TObject);
    procedure UpdateData(Sender: TObject);
    function GetDataField: string;
    procedure SetDataField(const Value: string);
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetField: TField;
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    procedure SetAutoDisplay(Value: Boolean);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure DblClick; override;
    { the field's picture, now }
    procedure LoadPicture;
    { Picture was changed: into the field as the record is posted }
    procedure PictureChanged;
    property Field: TField read GetField;
  published
    property AutoDisplay: Boolean read FAutoDisplay write SetAutoDisplay default True;
    property DataField: string read GetDataField write SetDataField;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
  end;

  TNavigateBtn = (nbFirst, nbPrior, nbNext, nbLast, nbInsert, nbDelete, nbEdit, nbPost, nbCancel, nbRefresh);
  TNavigatorButtonSet = set of TNavigateBtn;
  TNavigateButtonSet = TNavigatorButtonSet;
  ENavClick = procedure(Sender: TObject; Button: TNavigateBtn) of object;

  TDBNavigator = class;

  TNavDataLink = class(TDataLink)
  private
    FNavigator: TDBNavigator;
  protected
    procedure ActiveChanged; override;
    procedure DataSetChanged; override;
    procedure EditingChanged; override;
  end;

  TDBNavigator = class(TDataControl)
  private
    FDataLink: TNavDataLink;
    FVisibleButtons: TNavigatorButtonSet;
    FConfirmDelete: Boolean;
    FOnNavClick, FBeforeAction: ENavClick;
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    procedure SetVisibleButtons(Value: TNavigatorButtonSet);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    { which can be clicked, by the dataset's state }
    procedure DataChanged;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure Click; override;
    procedure BtnClick(Index: TNavigateBtn); virtual;
  published
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property VisibleButtons: TNavigatorButtonSet read FVisibleButtons write SetVisibleButtons;
    property ConfirmDelete: Boolean read FConfirmDelete write FConfirmDelete default True;
    property BeforeAction: ENavClick read FBeforeAction write FBeforeAction;
    property OnClick: ENavClick read FOnNavClick write FOnNavClick;
  end;

const
  { the question before a record is deleted }
  SDeleteRecordQuestion = 'Delete record?';
  SDeleteMultipleRecordsQuestion = 'Delete all selected records?';

implementation

uses
  Variants, Dialogs;

procedure ax_set_data_buttons(C: Pointer; Shown, Enabled: Integer); cdecl; external;

{ --- TFieldDataLink --- }

procedure TFieldDataLink.SetFieldName(const Value: string);
begin
  if FFieldName = Value then
    Exit;
  FFieldName := Value;
  FindField;
end;

{ the field of the name, as the dataset opens or its fields change; none while it is closed }
procedure TFieldDataLink.FindField;
var
  F: TField;
begin
  F := nil;
  if Active and (FFieldName <> '') then
    F := DataSet.FindField(FFieldName);
  FField := F;
  if Active and (F = nil) and (FFieldName <> '') then
    DatabaseErrorFmt('Field ''%s'' not found', [FFieldName]);
  if Assigned(FOnActiveChange) then
    FOnActiveChange(Self);
  if Assigned(FOnEditingChange) then
    FOnEditingChange(Self);
  Reset;
end;

function TFieldDataLink.GetCanModify: Boolean;
begin
  Result := not ReadOnly and (FField <> nil) and FField.CanModify;
end;

procedure TFieldDataLink.ActiveChanged;
begin
  inherited ActiveChanged;
  FindField;
end;

procedure TFieldDataLink.LayoutChanged;
begin
  FindField;
end;

procedure TFieldDataLink.DataSetChanged;
begin
  RecordChanged(nil);
end;

procedure TFieldDataLink.EditingChanged;
begin
  if not Editing then
    FModified := False;
  if Assigned(FOnEditingChange) then
    FOnEditingChange(Self);
end;

procedure TFieldDataLink.FocusControl(Field: TFieldRef);
begin
  if (Field^ <> nil) and (Field^ = FField) and (FControl is TWinControl) and TWinControl(FControl).CanFocus then
  begin
    Field^ := nil;
    TWinControl(FControl).SetFocus;
  end;
end;

procedure TFieldDataLink.RecordChanged(Field: TField);
begin
  if (Field = nil) or (Field = FField) then
  begin
    if Assigned(FOnDataChange) then
      FOnDataChange(Self);
    FModified := False;
  end;
end;

procedure TFieldDataLink.UpdateData;
begin
  if not FModified then
    Exit;
  if (FField <> nil) and Assigned(FOnUpdateData) then
    FOnUpdateData(Self);
  FModified := False;
end;

function TFieldDataLink.Edit: Boolean;
begin
  if CanModify and (DataSource <> nil) then
    inherited Edit;
  Result := Editing and CanModify;
end;

procedure TFieldDataLink.Modified;
begin
  FModified := True;
end;

procedure TFieldDataLink.Reset;
begin
  RecordChanged(nil);
end;

{ the text a control shows: as it is typed while it is being edited }
function ShownText(F: TField; Editing: Boolean): string;
begin
  if F = nil then
    Result := ''
  else if Editing and F.CanModify then
    Result := F.Text
  else
    Result := F.DisplayText;
end;

{ a source that goes takes itself out of a link }
procedure SourceGoes(Link: TDataLink; AComponent: TComponent; Operation: TOperation);
begin
  if (Operation = opRemove) and (Link <> nil) and (AComponent = Link.DataSource) then
    Link.DataSource := nil;
end;

procedure LinkTo(Link: TDataLink; Control: TComponent; Value: TDataSource);
begin
  Link.DataSource := Value;
  if Value <> nil then
    Value.FreeNotification(Control);
end;

function NewLink(Control: TComponent; OnData, OnUpdate: TNotifyEvent): TFieldDataLink;
begin
  Result := TFieldDataLink.Create;
  Result.Control := Control;
  Result.OnDataChange := OnData;
  Result.OnUpdateData := OnUpdate;
end;

{ what was changed goes into the field as the control is left; if it cannot, the control keeps the keys }
procedure Leave(Link: TFieldDataLink; Control: TWinControl);
begin
  if not Link.Editing then
    Exit;
  try
    Link.UpdateRecord;
  except
    Control.SetFocus;
    raise;
  end;
end;

{ --- TDBEdit --- }

constructor TDBEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBEdit.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBEdit.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBEdit.DataChange(Sender: TObject);
var
  S: string;
begin
  if csDestroying in ComponentState then
    Exit;
  S := ShownText(FDataLink.Field, Focused);
  FLoading := True;
  try
    if (FDataLink.Field <> nil) and (FDataLink.Field.DataType in [ftString, ftFixedChar, ftWideString, ftFixedWideChar]) and
      (MaxLength = 0) then
      MaxLength := FDataLink.Field.Size;
    if Text <> S then
      Text := S;
    inherited ReadOnly := not FDataLink.CanModify;
  finally
    FLoading := False;
  end;
  Modified := False;
end;

procedure TDBEdit.UpdateData(Sender: TObject);
begin
  FDataLink.Field.Text := Text;
end;

{ the user typed: the dataset into edit mode (which shows the field again), and the text back }
procedure TDBEdit.Change;
var
  S: string;
  At: Integer;
begin
  if not FLoading and (FDataLink <> nil) and (FDataLink.Field <> nil) then
  begin
    if not FDataLink.Editing then
    begin
      S := Text;
      At := SelStart;
      if FDataLink.Edit then
      begin
        FLoading := True;
        try
          Text := S;
          SelStart := At;
        finally
          FLoading := False;
        end;
      end
      else
      begin
        FDataLink.Reset;
        Exit;
      end;
    end;
    Modified := True;
    FDataLink.Modified;
  end;
  inherited Change;
end;

procedure TDBEdit.KeyPress(var Key: Char);
begin
  inherited KeyPress(Key);
  if (Key >= ' ') and (FDataLink.Field <> nil) and not FDataLink.Field.IsValidChar(Key) then
    Key := #0;
end;

procedure TDBEdit.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = VK_ESCAPE) and Modified then
  begin
    FDataLink.Reset;
    SelectAll;
    Key := 0;
  end;
end;

procedure TDBEdit.DoEnter;
begin
  if (FDataLink.Field <> nil) and not Modified then
    FDataLink.Reset;
  inherited DoEnter;
end;

procedure TDBEdit.DoExit;
begin
  Leave(FDataLink, Self);
  if FDataLink.Field <> nil then
  begin
    FLoading := True;
    try
      if Text <> FDataLink.Field.DisplayText then
        Text := FDataLink.Field.DisplayText;
    finally
      FLoading := False;
    end;
  end;
  inherited DoExit;
end;

function TDBEdit.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBEdit.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBEdit.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBEdit.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBEdit.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBEdit.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBEdit.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
  inherited ReadOnly := not FDataLink.CanModify;
end;

{ --- TDBText --- }

constructor TDBText.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataLink := NewLink(Self, DataChange, nil);
end;

destructor TDBText.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBText.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBText.DataChange(Sender: TObject);
begin
  if not (csDestroying in ComponentState) then
    Caption := ShownText(FDataLink.Field, False);
end;

function TDBText.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBText.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBText.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBText.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBText.GetField: TField;
begin
  Result := FDataLink.Field;
end;

{ --- TDBMemo --- }

constructor TDBMemo.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FAutoDisplay := True;
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBMemo.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBMemo.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBMemo.DataChange(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  FShown := FAutoDisplay or (FDataLink.Field = nil) or not FDataLink.Field.IsBlob or FShown and FDataLink.Editing;
  FLoading := True;
  try
    if not FShown then
      Text := '(' + FDataLink.Field.DisplayLabel + ')'
    else if FDataLink.Field = nil then
      Text := ''
    else if Text <> AdjustLineBreaks(FDataLink.Field.AsString) then
      Text := FDataLink.Field.AsString;
    inherited ReadOnly := not FShown or not FDataLink.CanModify;
  finally
    FLoading := False;
  end;
  Modified := False;
end;

procedure TDBMemo.UpdateData(Sender: TObject);
begin
  if FShown then
    FDataLink.Field.AsString := Text;
end;

procedure TDBMemo.LoadMemo;
begin
  if FShown or (FDataLink.Field = nil) then
    Exit;
  FAutoDisplay := True;
  try
    FDataLink.Reset;
  finally
    FAutoDisplay := False;
  end;
end;

procedure TDBMemo.SetAutoDisplay(Value: Boolean);
begin
  if Value = FAutoDisplay then
    Exit;
  if Value then
    LoadMemo;
  FAutoDisplay := Value;
end;

procedure TDBMemo.Change;
var
  S: string;
  At: Integer;
begin
  if not FLoading and (FDataLink <> nil) and (FDataLink.Field <> nil) then
  begin
    if not FDataLink.Editing then
    begin
      S := Text;
      At := SelStart;
      if FDataLink.Edit then
      begin
        FLoading := True;
        try
          Text := S;
          SelStart := At;
        finally
          FLoading := False;
        end;
      end
      else
      begin
        FDataLink.Reset;
        Exit;
      end;
    end;
    Modified := True;
    FDataLink.Modified;
  end;
  inherited Change;
end;

procedure TDBMemo.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = VK_ESCAPE) and Modified then
  begin
    FDataLink.Reset;
    Key := 0;
  end
  else if (Key = VK_RETURN) and not FShown then
  begin
    LoadMemo;
    Key := 0;
  end;
end;

procedure TDBMemo.DblClick;
begin
  LoadMemo;
  inherited DblClick;
end;

procedure TDBMemo.DoExit;
begin
  Leave(FDataLink, Self);
  inherited DoExit;
end;

function TDBMemo.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBMemo.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBMemo.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBMemo.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBMemo.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBMemo.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBMemo.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
  inherited ReadOnly := not FDataLink.CanModify;
end;

{ --- TDBCheckBox --- }

constructor TDBCheckBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FValueCheck := 'True';
  FValueUncheck := 'False';
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBCheckBox.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBCheckBox.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

{ the first of texts with semicolons between them; the rest }
function CutText(var Rest: string): string;
var
  I: Integer;
begin
  I := Pos(';', Rest);
  if I = 0 then
    I := Length(Rest) + 1;
  Result := Trim(Copy(Rest, 1, I - 1));
  Rest := Copy(Rest, I + 1, Length(Rest));
end;

function OneOf(const S: string; Values: string): Boolean;
begin
  Result := True;
  repeat
    if SameText(CutText(Values), S) then
      Exit;
  until Values = '';
  Result := False;
end;

procedure TDBCheckBox.DataChange(Sender: TObject);
var
  F: TField;
  S: TCheckBoxState;
begin
  if csDestroying in ComponentState then
    Exit;
  F := FDataLink.Field;
  if F = nil then
    S := cbUnchecked
  else if F.IsNull then
    S := cbGrayed
  else if F.DataType = ftBoolean then
  begin
    if F.AsBoolean then
      S := cbChecked
    else
      S := cbUnchecked;
  end
  else if OneOf(F.Text, FValueCheck) then
    S := cbChecked
  else if OneOf(F.Text, FValueUncheck) then
    S := cbUnchecked
  else
    S := cbGrayed;
  FLoading := True;
  try
    if State <> S then
      State := S;
  finally
    FLoading := False;
  end;
end;

procedure TDBCheckBox.UpdateData(Sender: TObject);
var
  S: string;
begin
  if State = cbGrayed then
    FDataLink.Field.Clear
  else if FDataLink.Field.DataType = ftBoolean then
    FDataLink.Field.AsBoolean := Checked
  else
  begin
    if Checked then
      S := FValueCheck
    else
      S := FValueUncheck;
    FDataLink.Field.Text := CutText(S);
  end;
end;

{ the user ticked it: a dataset that cannot be changed takes the tick back }
procedure TDBCheckBox.Click;
var
  S: TCheckBoxState;
begin
  if FLoading then
    Exit;
  if FDataLink.Field <> nil then
  begin
    S := State;
    if not FDataLink.Editing and not FDataLink.Edit or not FDataLink.CanModify then
    begin
      FDataLink.Reset;
      Exit;
    end;
    if State <> S then
    begin
      FLoading := True;
      try
        State := S;
      finally
        FLoading := False;
      end;
    end;
    FDataLink.Modified;
  end;
  inherited Click;
end;

procedure TDBCheckBox.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = VK_ESCAPE) and FDataLink.FModified then
  begin
    FDataLink.Reset;
    Key := 0;
  end;
end;

procedure TDBCheckBox.DoExit;
begin
  Leave(FDataLink, Self);
  inherited DoExit;
end;

procedure TDBCheckBox.SetValueCheck(const Value: string);
begin
  FValueCheck := Value;
  FDataLink.Reset;
end;

procedure TDBCheckBox.SetValueUncheck(const Value: string);
begin
  FValueUncheck := Value;
  FDataLink.Reset;
end;

function TDBCheckBox.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBCheckBox.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBCheckBox.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBCheckBox.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBCheckBox.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBCheckBox.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBCheckBox.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

{ --- TDBRadioGroup --- }

constructor TDBRadioGroup.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FValues := TStringList.Create;
  FValues.OnChange := ValuesChanged;
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBRadioGroup.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  FValues.Free;
  FValues := nil;
  inherited Destroy;
end;

procedure TDBRadioGroup.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

function TDBRadioGroup.ButtonValue(Index: Integer): string;
begin
  if (Index < FValues.Count) and (FValues[Index] <> '') then
    Result := FValues[Index]
  else if Index < Items.Count then
    Result := Items[Index]
  else
    Result := '';
end;

procedure TDBRadioGroup.SetValue(const AValue: string);
var
  I, Found: Integer;
begin
  Found := -1;
  for I := 0 to Items.Count - 1 do
    if AValue = ButtonValue(I) then
    begin
      Found := I;
      Break;
    end;
  FLoading := True;
  try
    if ItemIndex <> Found then
      ItemIndex := Found;
  finally
    FLoading := False;
  end;
  if FValue <> AValue then
  begin
    FValue := AValue;
    if Assigned(FOnChange) then
      FOnChange(Self);
  end;
end;

procedure TDBRadioGroup.DataChange(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  if FDataLink.Field <> nil then
    Value := FDataLink.Field.Text
  else
    Value := '';
end;

procedure TDBRadioGroup.UpdateData(Sender: TObject);
begin
  FDataLink.Field.Text := Value;
end;

procedure TDBRadioGroup.Click;
var
  I: Integer;
begin
  if FLoading then
    Exit;
  I := ItemIndex;
  if FDataLink.Field <> nil then
  begin
    if not FDataLink.Edit then
    begin
      FDataLink.Reset;
      Exit;
    end;
    FDataLink.Modified;
  end;
  if I >= 0 then
    Value := ButtonValue(I);
  if FDataLink.Field <> nil then
    FDataLink.Modified;
  inherited Click;
end;

procedure TDBRadioGroup.DoExit;
begin
  Leave(FDataLink, Self);
  inherited DoExit;
end;

procedure TDBRadioGroup.ValuesChanged(Sender: TObject);
begin
  DataChange(Sender);
end;

function TDBRadioGroup.GetValues: TStrings;
begin
  Result := FValues;
end;

procedure TDBRadioGroup.SetValues(AValue: TStrings);
begin
  FValues.Assign(AValue);
end;

function TDBRadioGroup.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBRadioGroup.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBRadioGroup.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBRadioGroup.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBRadioGroup.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBRadioGroup.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBRadioGroup.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

{ --- TDBListBox --- }

constructor TDBListBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBListBox.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBListBox.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBListBox.DataChange(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  FLoading := True;
  try
    if FDataLink.Field <> nil then
      ItemIndex := Items.IndexOf(FDataLink.Field.Text)
    else
      ItemIndex := -1;
  finally
    FLoading := False;
  end;
end;

procedure TDBListBox.UpdateData(Sender: TObject);
begin
  if ItemIndex >= 0 then
    FDataLink.Field.Text := Items[ItemIndex]
  else
    FDataLink.Field.Text := '';
end;

procedure TDBListBox.Click;
var
  I: Integer;
begin
  if FLoading then
    Exit;
  I := ItemIndex;
  if FDataLink.Field <> nil then
  begin
    if not FDataLink.Edit then
    begin
      FDataLink.Reset;
      Exit;
    end;
    FLoading := True;
    try
      ItemIndex := I;
    finally
      FLoading := False;
    end;
    FDataLink.Modified;
  end;
  inherited Click;
end;

procedure TDBListBox.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = VK_ESCAPE) and FDataLink.FModified then
  begin
    FDataLink.Reset;
    Key := 0;
  end;
end;

procedure TDBListBox.DoExit;
begin
  Leave(FDataLink, Self);
  inherited DoExit;
end;

function TDBListBox.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBListBox.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBListBox.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBListBox.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBListBox.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBListBox.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBListBox.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

{ --- TDBComboBox --- }

constructor TDBComboBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBComboBox.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBComboBox.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBComboBox.ShowText(const S: string);
begin
  FLoading := True;
  try
    if Style = csDropDownList then
      ItemIndex := Items.IndexOf(S)
    else if Text <> S then
      Text := S;
  finally
    FLoading := False;
  end;
end;

procedure TDBComboBox.DataChange(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  if FDataLink.Field <> nil then
    ShowText(FDataLink.Field.Text)
  else
    ShowText('');
end;

procedure TDBComboBox.UpdateData(Sender: TObject);
begin
  FDataLink.Field.Text := Text;
end;

procedure TDBComboBox.UserChanged;
var
  S: string;
begin
  if FDataLink.Field = nil then
    Exit;
  S := Text;
  if not FDataLink.Edit then
  begin
    FDataLink.Reset;
    Exit;
  end;
  if Text <> S then
    ShowText(S);
  FDataLink.Modified;
end;

procedure TDBComboBox.Click;
begin
  if FLoading then
    Exit;
  UserChanged;
  inherited Click;
end;

procedure TDBComboBox.Change;
begin
  if not FLoading then
    UserChanged;
  inherited Change;
end;

procedure TDBComboBox.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = VK_ESCAPE) and FDataLink.FModified then
  begin
    FDataLink.Reset;
    Key := 0;
  end;
end;

procedure TDBComboBox.DoExit;
begin
  Leave(FDataLink, Self);
  inherited DoExit;
end;

function TDBComboBox.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBComboBox.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBComboBox.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBComboBox.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBComboBox.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBComboBox.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBComboBox.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

{ --- TDBLookup --- }

constructor TDBLookup.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FListIndex := -1;
  FDataLink := NewLink(AOwner, DataChange, nil);
  FListLink := NewLink(nil, nil, nil);
  FListLink.OnActiveChange := ListChange;
  FListLink.OnDataChange := ListChange;
end;

destructor TDBLookup.Destroy;
begin
  { (the links tell of the end of their sources: nothing to show any more) }
  FFilling := True;
  FDataLink.Free;
  FListLink.Free;
  inherited Destroy;
end;

{ the field the key goes into: a lookup field's KeyFields', else the field itself }
function TDBLookup.MasterField: TField;
begin
  Result := FDataLink.Field;
  if (Result <> nil) and (Result.FieldKind = fkLookup) then
    Result := Result.DataSet.FindField(Result.KeyFields);
end;

{ the rows' texts and keys, all of them; the dataset stays where it was }
procedure TDBLookup.Fill;
var
  D: TDataSet;
  Key, Text: TField;
  KeyName, TextName: string;
  Mark: TBookmark;
begin
  if FFilling or (FItems = nil) then
    Exit;
  D := nil;
  KeyName := FKeyField;
  TextName := FListField;
  if (FDataLink.Field <> nil) and (FDataLink.Field.FieldKind = fkLookup) then
  begin
    D := FDataLink.Field.LookupDataSet;
    KeyName := FDataLink.Field.LookupKeyFields;
    TextName := FDataLink.Field.LookupResultField;
  end
  else if FListLink.Active then
    D := FListLink.DataSet;
  FFilling := True;
  try
    FItems.Clear;
    FKeyCount := 0;
    if (D = nil) or not D.Active or not (D.State in [dsBrowse]) or (KeyName = '') then
      Exit;
    if Pos(';', TextName) > 0 then
      TextName := Copy(TextName, 1, Pos(';', TextName) - 1);
    Key := D.FieldByName(KeyName);
    if TextName = '' then
      Text := Key
    else
      Text := D.FieldByName(TextName);
    Mark := D.GetBookmark;
    D.DisableControls;
    try
      D.First;
      while not D.EOF do
      begin
        if FKeyCount = Length(FKeys) then
          SetLength(FKeys, FKeyCount * 2 + 16);
        FKeys[FKeyCount] := Key.Value;
        Inc(FKeyCount);
        FItems.Add(Text.DisplayText);
        D.Next;
      end;
      if D.BookmarkValid(Mark) then
        D.GotoBookmark(Mark);
    finally
      D.EnableControls;
      D.FreeBookmark(Mark);
    end;
  finally
    FFilling := False;
  end;
end;

procedure TDBLookup.ListChange(Sender: TObject);
begin
  if FFilling then
    Exit;
  Fill;
  DataChange(Sender);
end;

procedure TDBLookup.DataChange(Sender: TObject);
begin
  if FFilling then
    Exit;
  if (FKeyCount = 0) and (FItems <> nil) then
    Fill;
  if (MasterField <> nil) or (FDataLink.FieldName <> '') then
    FListIndex := KeyIndex;
  if Assigned(FOnShow) then
    FOnShow(Self);
end;

{ the row with the field's value }
function TDBLookup.KeyIndex: Integer;
var
  V: Variant;
  F: TField;
begin
  F := MasterField;
  Result := -1;
  if (F = nil) or F.IsNull then
    Exit;
  V := F.Value;
  for Result := 0 to FKeyCount - 1 do
    if VarSameValue(FKeys[Result], V) then
      Exit;
  Result := -1;
end;

{ the user chose a row: its key into the field }
procedure TDBLookup.Choose(Index: Integer);
var
  F: TField;
begin
  F := MasterField;
  if (F <> nil) and (Index >= 0) and (Index < FKeyCount) and not FDataLink.ReadOnly and F.CanModify then
  begin
    FDataLink.DataSource.Edit;
    if FDataLink.Editing then
      F.Value := FKeys[Index];
  end;
  if F = nil then
    FListIndex := Index
  else
    FListIndex := KeyIndex;
  if Assigned(FOnShow) then
    FOnShow(Self);
end;

procedure TDBLookup.SetKeyField(const Value: string);
begin
  FKeyField := Value;
  ListChange(Self);
end;

procedure TDBLookup.SetListField(const Value: string);
begin
  FListField := Value;
  ListChange(Self);
end;

{ --- TDBLookupComboBox --- }

constructor TDBLookupComboBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FLookup := TDBLookup.Create(nil);
  FLookup.FDataLink.Control := Self;
  FLookup.FOnShow := ShowKey;
end;

destructor TDBLookupComboBox.Destroy;
begin
  FLookup.Free;
  FLookup := nil;
  inherited Destroy;
end;

class function TDBLookupComboBox.NCWord: string;
begin
  Result := 'popup';
end;

procedure TDBLookupComboBox.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if FLookup = nil then
    Exit;
  SourceGoes(FLookup.FDataLink, AComponent, Operation);
  SourceGoes(FLookup.FListLink, AComponent, Operation);
end;

procedure TDBLookupComboBox.ShowKey(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  FLoading := True;
  try
    ItemIndex := FLookup.FListIndex;
  finally
    FLoading := False;
  end;
end;

procedure TDBLookupComboBox.Click;
begin
  if FLoading then
    Exit;
  FLookup.Choose(ItemIndex);
  inherited Click;
end;

procedure TDBLookupComboBox.DoExit;
begin
  Leave(FLookup.FDataLink, Self);
  inherited DoExit;
end;

function TDBLookupComboBox.GetDataField: string;
begin
  Result := FLookup.FDataLink.FieldName;
end;

procedure TDBLookupComboBox.SetDataField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.FDataLink.FieldName := Value;
end;

function TDBLookupComboBox.GetDataSource: TDataSource;
begin
  Result := FLookup.FDataLink.DataSource;
end;

procedure TDBLookupComboBox.SetDataSource(Value: TDataSource);
begin
  FLookup.FItems := Items;
  LinkTo(FLookup.FDataLink, Self, Value);
end;

function TDBLookupComboBox.GetField: TField;
begin
  Result := FLookup.FDataLink.Field;
end;

function TDBLookupComboBox.GetKeyField: string;
begin
  Result := FLookup.FKeyField;
end;

procedure TDBLookupComboBox.SetKeyField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.SetKeyField(Value);
end;

function TDBLookupComboBox.GetListField: string;
begin
  Result := FLookup.FListField;
end;

procedure TDBLookupComboBox.SetListField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.SetListField(Value);
end;

function TDBLookupComboBox.GetListSource: TDataSource;
begin
  Result := FLookup.FListLink.DataSource;
end;

procedure TDBLookupComboBox.SetListSource(Value: TDataSource);
begin
  FLookup.FItems := Items;
  LinkTo(FLookup.FListLink, Self, Value);
end;

function TDBLookupComboBox.GetKeyValue: Variant;
begin
  Result := Null;
  if (FLookup.FListIndex >= 0) and (FLookup.FListIndex < FLookup.FKeyCount) then
    Result := FLookup.FKeys[FLookup.FListIndex]
  else if FLookup.MasterField <> nil then
    Result := FLookup.MasterField.Value;
end;

procedure TDBLookupComboBox.SetKeyValue(const Value: Variant);
var
  I, At: Integer;
begin
  At := -1;
  for I := 0 to FLookup.FKeyCount - 1 do
    if VarSameValue(FLookup.FKeys[I], Value) then
      At := I;
  FLookup.Choose(At);
end;

function TDBLookupComboBox.GetReadOnly: Boolean;
begin
  Result := FLookup.FDataLink.ReadOnly;
end;

procedure TDBLookupComboBox.SetReadOnly(Value: Boolean);
begin
  FLookup.FDataLink.ReadOnly := Value;
end;

{ --- TDBLookupListBox --- }

constructor TDBLookupListBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FLookup := TDBLookup.Create(nil);
  FLookup.FDataLink.Control := Self;
  FLookup.FOnShow := ShowKey;
end;

destructor TDBLookupListBox.Destroy;
begin
  FLookup.Free;
  FLookup := nil;
  inherited Destroy;
end;

procedure TDBLookupListBox.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if FLookup = nil then
    Exit;
  SourceGoes(FLookup.FDataLink, AComponent, Operation);
  SourceGoes(FLookup.FListLink, AComponent, Operation);
end;

procedure TDBLookupListBox.ShowKey(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  FLoading := True;
  try
    ItemIndex := FLookup.FListIndex;
  finally
    FLoading := False;
  end;
end;

procedure TDBLookupListBox.Click;
begin
  if FLoading then
    Exit;
  FLookup.Choose(ItemIndex);
  inherited Click;
end;

procedure TDBLookupListBox.DoExit;
begin
  Leave(FLookup.FDataLink, Self);
  inherited DoExit;
end;

function TDBLookupListBox.GetDataField: string;
begin
  Result := FLookup.FDataLink.FieldName;
end;

procedure TDBLookupListBox.SetDataField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.FDataLink.FieldName := Value;
end;

function TDBLookupListBox.GetDataSource: TDataSource;
begin
  Result := FLookup.FDataLink.DataSource;
end;

procedure TDBLookupListBox.SetDataSource(Value: TDataSource);
begin
  FLookup.FItems := Items;
  LinkTo(FLookup.FDataLink, Self, Value);
end;

function TDBLookupListBox.GetField: TField;
begin
  Result := FLookup.FDataLink.Field;
end;

function TDBLookupListBox.GetKeyField: string;
begin
  Result := FLookup.FKeyField;
end;

procedure TDBLookupListBox.SetKeyField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.SetKeyField(Value);
end;

function TDBLookupListBox.GetListField: string;
begin
  Result := FLookup.FListField;
end;

procedure TDBLookupListBox.SetListField(const Value: string);
begin
  FLookup.FItems := Items;
  FLookup.SetListField(Value);
end;

function TDBLookupListBox.GetListSource: TDataSource;
begin
  Result := FLookup.FListLink.DataSource;
end;

procedure TDBLookupListBox.SetListSource(Value: TDataSource);
begin
  FLookup.FItems := Items;
  LinkTo(FLookup.FListLink, Self, Value);
end;

function TDBLookupListBox.GetKeyValue: Variant;
begin
  Result := Null;
  if (FLookup.FListIndex >= 0) and (FLookup.FListIndex < FLookup.FKeyCount) then
    Result := FLookup.FKeys[FLookup.FListIndex]
  else if FLookup.MasterField <> nil then
    Result := FLookup.MasterField.Value;
end;

procedure TDBLookupListBox.SetKeyValue(const Value: Variant);
var
  I, At: Integer;
begin
  At := -1;
  for I := 0 to FLookup.FKeyCount - 1 do
    if VarSameValue(FLookup.FKeys[I], Value) then
      At := I;
  FLookup.Choose(At);
end;

function TDBLookupListBox.GetReadOnly: Boolean;
begin
  Result := FLookup.FDataLink.ReadOnly;
end;

procedure TDBLookupListBox.SetReadOnly(Value: Boolean);
begin
  FLookup.FDataLink.ReadOnly := Value;
end;

{ --- TDBImage --- }

constructor TDBImage.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FAutoDisplay := True;
  FDataLink := NewLink(Self, DataChange, UpdateData);
end;

destructor TDBImage.Destroy;
begin
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBImage.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

{ a blob's picture: the file as it is, or after Delphi's own header (a graphic field's 8 bytes) }
procedure TDBImage.LoadPicture;
var
  M: TMemoryStream;
  F: TField;
  Done: Boolean;
begin
  F := FDataLink.Field;
  Done := False;
  if (F is TBlobField) and not F.IsNull then
  begin
    M := TMemoryStream.Create;
    try
      TBlobField(F).SaveToStream(M);
      M.Position := 0;
      try
        if M.Size > 0 then
        begin
          Picture.LoadFromStream(M);
          Done := True;
        end;
      except
        on EInvalidGraphic do
          if M.Size > 8 then
          begin
            M.Position := 8;
            try
              Picture.LoadFromStream(M);
              Done := True;
            except
              on EInvalidGraphic do ;
            end;
          end;
      end;
    finally
      M.Free;
    end;
  end;
  if not Done then
    Picture.Bitmap.SetSize(0, 0);
end;

procedure TDBImage.DataChange(Sender: TObject);
begin
  if csDestroying in ComponentState then
    Exit;
  if FAutoDisplay then
    LoadPicture
  else
    Picture.Bitmap.SetSize(0, 0);
end;

procedure TDBImage.UpdateData(Sender: TObject);
var
  M: TMemoryStream;
begin
  if Picture.Width = 0 then
  begin
    FDataLink.Field.Clear;
    Exit;
  end;
  M := TMemoryStream.Create;
  try
    Picture.SaveToStream(M);
    M.Position := 0;
    TBlobField(FDataLink.Field).LoadFromStream(M);
  finally
    M.Free;
  end;
end;

procedure TDBImage.PictureChanged;
var
  B: TBitmap;
begin
  if not (FDataLink.Field is TBlobField) then
    Exit;
  { edit mode shows the field again: the new picture kept meanwhile }
  B := TBitmap.Create;
  try
    B.Assign(Picture.Bitmap);
    if FDataLink.Edit then
    begin
      Picture.Bitmap.Assign(B);
      FDataLink.Modified;
    end
    else
      FDataLink.Reset;
  finally
    B.Free;
  end;
end;

procedure TDBImage.DblClick;
begin
  LoadPicture;
  inherited DblClick;
end;

procedure TDBImage.SetAutoDisplay(Value: Boolean);
begin
  FAutoDisplay := Value;
  if Value then
    LoadPicture;
end;

function TDBImage.GetDataField: string;
begin
  Result := FDataLink.FieldName;
end;

procedure TDBImage.SetDataField(const Value: string);
begin
  FDataLink.FieldName := Value;
end;

function TDBImage.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBImage.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
end;

function TDBImage.GetField: TField;
begin
  Result := FDataLink.Field;
end;

function TDBImage.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TDBImage.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

{ --- TDBNavigator --- }

procedure TNavDataLink.ActiveChanged;
begin
  inherited ActiveChanged;
  if FNavigator <> nil then
    FNavigator.DataChanged;
end;

procedure TNavDataLink.DataSetChanged;
begin
  if FNavigator <> nil then
    FNavigator.DataChanged;
end;

procedure TNavDataLink.EditingChanged;
begin
  if FNavigator <> nil then
    FNavigator.DataChanged;
end;

constructor TDBNavigator.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConfirmDelete := True;
  FVisibleButtons := [nbFirst .. nbRefresh];
  FDataLink := TNavDataLink.Create;
  FDataLink.FNavigator := Self;
end;

destructor TDBNavigator.Destroy;
begin
  FDataLink.FNavigator := nil;
  FDataLink.Free;
  FDataLink := nil;
  inherited Destroy;
end;

procedure TDBNavigator.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  DataChanged;
end;

procedure TDBNavigator.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  SourceGoes(FDataLink, AComponent, Operation);
end;

procedure TDBNavigator.DataChanged;
var
  B: TNavigateBtn;
  Can: TNavigatorButtonSet;
  Shown, Enabled: Integer;
  D: TDataSet;
  Edits: Boolean;
begin
  if csDestroying in ComponentState then
    Exit;
  Can := [];
  if FDataLink.Active then
  begin
    D := FDataLink.DataSet;
    Edits := D.CanModify;
    if not D.BOF then
      Can := Can + [nbFirst, nbPrior];
    if not D.EOF then
      Can := Can + [nbNext, nbLast];
    if Edits then
    begin
      Include(Can, nbInsert);
      if not (D.BOF and D.EOF) then
        Include(Can, nbDelete);
      if FDataLink.Editing then
        Can := Can + [nbPost, nbCancel]
      else if not (D.BOF and D.EOF) then
        Include(Can, nbEdit);
    end;
    Include(Can, nbRefresh);
  end;
  Shown := 0;
  Enabled := 0;
  for B := nbFirst to nbRefresh do
  begin
    if B in FVisibleButtons then
      Shown := Shown or (2 shl Ord(B));
    if B in Can then
      Enabled := Enabled or (2 shl Ord(B));
  end;
  { (none shown: a bar with nothing on it, not VB6's four) }
  if Shown = 0 then
    Shown := 1 shl 30;
  ax_set_data_buttons(Handle, Shown, Enabled);
end;

procedure TDBNavigator.SetVisibleButtons(Value: TNavigatorButtonSet);
begin
  FVisibleButtons := Value;
  DataChanged;
end;

procedure TDBNavigator.Click;
begin
  if (Button >= 1) and (Button <= 10) then
    BtnClick(TNavigateBtn(Button - 1));
end;

procedure TDBNavigator.BtnClick(Index: TNavigateBtn);
begin
  if (DataSource <> nil) and (DataSource.State <> dsInactive) then
  begin
    if Assigned(FBeforeAction) then
      FBeforeAction(Self, Index);
    with DataSource.DataSet do
      case Index of
        nbFirst: First;
        nbPrior: Prior;
        nbNext: Next;
        nbLast: Last;
        nbInsert: Insert;
        nbEdit: Edit;
        nbCancel: Cancel;
        nbPost: Post;
        nbRefresh: Refresh;
        nbDelete:
          if not FConfirmDelete or (MessageDlg(SDeleteRecordQuestion, mtConfirmation, mbOKCancel, 0) = mrOk) then
            Delete;
      end;
  end;
  if Assigned(FOnNavClick) then
    FOnNavClick(Self, Index);
end;

function TDBNavigator.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TDBNavigator.SetDataSource(Value: TDataSource);
begin
  LinkTo(FDataLink, Self, Value);
  DataChanged;
end;

end.
