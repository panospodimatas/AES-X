unit Main;

{ A Delphi form with data controls: they stay, the dataset gxPascal has not goes }

interface

uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Classes, Vcl.Graphics, Vcl.Controls, Vcl.Forms,
  Vcl.StdCtrls, Vcl.Mask, Vcl.ExtCtrls, Vcl.Grids, Vcl.DBGrids, Vcl.DBCtrls, Data.DB, Datasnap.DBClient;

type
  TOrdersForm = class(TForm)
    ClientDataSet1: TClientDataSet;
    ClientDataSet1Id: TIntegerField;
    DataSource1: TDataSource;
    DBGrid1: TDBGrid;
    DBNavigator1: TDBNavigator;
    DBEdit1: TDBEdit;
    procedure FormCreate(Sender: TObject);
    procedure DBGrid1TitleClick(Column: TColumn);
    procedure DBGrid1KeyPress(Sender: TObject; var Key: Char);
    procedure DataSource1StateChange(Sender: TObject);
  end;

var
  OrdersForm: TOrdersForm;

implementation

{$R *.dfm}

procedure TOrdersForm.FormCreate(Sender: TObject);
var
  I: Integer;
begin
  for I := 0 to DBGrid1.Columns.Count - 1 do
    WriteLn(DBGrid1.Columns[I].FieldName, ' ', DBGrid1.Columns[I].Width, ' ', DBGrid1.Columns[I].Title.Caption);
  WriteLn(DBGrid1.DataSource = DataSource1, ' ', DBEdit1.DataField, ' ', DataSource1.DataSet = nil, ' ',
    nbInsert in DBNavigator1.VisibleButtons);
end;

procedure TOrdersForm.DBGrid1TitleClick(Column: TColumn);
begin
  WriteLn(Column.FieldName);
end;

procedure TOrdersForm.DBGrid1KeyPress(Sender: TObject; var Key: Char);
begin
  Key := UpCase(Key);
end;

procedure TOrdersForm.DataSource1StateChange(Sender: TObject);
begin
  WriteLn(Ord(DataSource1.State));
end;

end.
