unit DataFormU;


interface
uses SysUtils, Classes, Graphics, Controls, StdCtrls, Forms, DB, BufDataset, Grids, DBGrids, DBCtrls;
type
  TWordItem = class(TCollectionItem)
  private
    FWord: string; FTimes: Integer; FAlign: TAlignment; FInner: TStringList;
    function GetInner: TStrings;
  public
    destructor Destroy; override;
  published
    property Word: string read FWord write FWord;
    property Times: Integer read FTimes write FTimes;
    property Align: TAlignment read FAlign write FAlign;
    property Inner: TStrings read GetInner;
  end;
  TWords = class(TCollection)
  public
    function Add: TWordItem;
  end;
  TWordEdit = class(TEdit)
  private
    FWords: TWords; FSource: TDataSource; FOnFound: TNotifyEvent; FCount: Integer;
  protected
    procedure Loaded; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  published
    property Words: TWords read FWords write FWords;
    property Source: TDataSource read FSource write FSource;
    property OnFound: TNotifyEvent read FOnFound write FOnFound;
  end;
  TMain = class(TForm)
    People: TBufDataset;
    PeopleName: TStringField;
    PeopleId: TLongintField;
    Grid1: TDBGrid;
    Navigator1: TDBNavigator;
    NameEdit: TDBEdit;
    Source1: TDataSource;
    WordEdit1: TWordEdit;
    Edit1: TEdit;
    procedure Found(Sender: TObject);
    procedure SourceData(Sender: TObject; Field: TField);
    procedure FormCreate(Sender: TObject);
    procedure Grid1TitleClick(Column: TColumn);
    procedure Navigator1Click(Sender: TObject; Button: TNavigateBtn);
  end;
var Main: TMain;
implementation
{$R *.xfm}
destructor TWordItem.Destroy; begin FInner.Free; inherited Destroy; end;
function TWordItem.GetInner: TStrings; begin if FInner = nil then FInner := TStringList.Create; Result := FInner; end;
function TWords.Add: TWordItem; begin Result := TWordItem(inherited Add); end;
constructor TWordEdit.Create(AOwner: TComponent); begin inherited Create(AOwner); FWords := TWords.Create(TWordItem); end;
destructor TWordEdit.Destroy; begin FWords.Free; inherited Destroy; end;
procedure TWordEdit.Loaded; begin inherited Loaded; Inc(FCount); WriteLn('loaded ', Name, ' ', FWords.Count, ' ', FCount); if Assigned(FOnFound) then FOnFound(Self); end;
procedure TMain.Found(Sender: TObject); begin WriteLn('found by ', (Sender as TComponent).Name); end;
procedure TMain.SourceData(Sender: TObject; Field: TField); begin if Field = nil then WriteLn('data ', Source1.DataSet.RecNo); end;
procedure TMain.FormCreate(Sender: TObject);
var I: Integer;
begin
  WriteLn('create ', People.Active, ' ', Source1.DataSet.Name, ' ', People.FieldDefs.Count);
  for I := 0 to WordEdit1.Words.Count - 1 do with TWordItem(WordEdit1.Words.Items[I]) do WriteLn(Word, ' ', Times, ' ', Ord(Align), ' ', Inner.Count);
  WriteLn(WordEdit1.Text, ' ', WordEdit1.Left, ' ', WordEdit1.Width, ' ', WordEdit1.Source.Name, ' ', WordEdit1.Color = $00FF0000);
  People.CreateDataset;
  People.AppendRecord([1, 'Ann']);
  People.AppendRecord([2, 'Bob']);
  People.First;
  while not People.EOF do begin WriteLn(PeopleId.AsInteger, ' ', PeopleName.AsString, ' ', PeopleName.DisplayLabel, ' ', People.Fields[0].Name); People.Next; end;
  for I := 0 to Grid1.Columns.Count - 1 do
    with Grid1.Columns[I] do
      WriteLn(FieldName, ' ', Width, ' ', Title.Caption, ' ', Ord(Alignment), ' ', Ord(Title.Alignment), ' ', Visible, ' ', Color = clYellow, ' ', PickList.Count, ' ', ReadOnly);
  WriteLn(dgRowSelect in Grid1.Options, ' ', dgIndicator in Grid1.Options, ' ', Grid1.ColCount, ' ', Grid1.RowCount, ' ', Grid1.Cells[0, 0], ' ', Grid1.Cells[1, 2]);
  WriteLn(nbInsert in Navigator1.VisibleButtons, ' ', nbLast in Navigator1.VisibleButtons, ' ', NameEdit.Text, ' ', NameEdit.Field = PeopleName);
  Navigator1.BtnClick(nbFirst);
  Grid1.OnTitleClick(Grid1.Columns[1]);
end;
procedure TMain.Grid1TitleClick(Column: TColumn); begin WriteLn('title ', Column.Title.Caption); end;
procedure TMain.Navigator1Click(Sender: TObject; Button: TNavigateBtn); begin WriteLn((Sender as TComponent).Name, ' ', Ord(Button), ' ', NameEdit.Text); end;
end.
