unit Main;

{ A Delphi form with data controls and a client dataset, with fields, an index and aggregates of its own }

interface

uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Classes, Vcl.Graphics, Vcl.Controls, Vcl.Forms,
  Vcl.StdCtrls, Vcl.Mask, Vcl.ExtCtrls, Vcl.Grids, Vcl.DBGrids, Vcl.DBCtrls, Data.DB, Datasnap.DBClient,
  Datasnap.Provider;

type
  TOrdersForm = class(TForm)
    ClientDataSet1: TClientDataSet;
    ClientDataSet1Id: TIntegerField;
    ClientDataSet1Customer: TStringField;
    ClientDataSet1Price: TFloatField;
    ClientDataSet1Tax: TFloatField;
    ClientDataSet1Sum: TAggregateField;
    DataSetProvider1: TDataSetProvider;
    DataSource1: TDataSource;
    DBGrid1: TDBGrid;
    DBNavigator1: TDBNavigator;
    DBEdit1: TDBEdit;
    procedure FormCreate(Sender: TObject);
    procedure DBGrid1TitleClick(Column: TColumn);
    procedure DBGrid1KeyPress(Sender: TObject; var Key: Char);
    procedure DataSource1StateChange(Sender: TObject);
    procedure ClientDataSet1AfterPost(DataSet: TDataSet);
    procedure ClientDataSet1CalcFields(DataSet: TDataSet);
    procedure ClientDataSet1CustomerChange(Sender: TField);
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
  ClientDataSet1.CreateDataSet;
  ClientDataSet1.AppendRecord([1, 'Papadopoulos', 12.5]);
  ClientDataSet1.AppendRecord([2, 'adams', 7.25]);
  ClientDataSet1.First;
  WriteLn(ClientDataSet1Customer.AsString, ' ', DBEdit1.Text, ' ', ClientDataSet1Tax.AsString, ' ', ClientDataSet1Sum.DisplayText, ' ',
    ClientDataSet1.Aggregates.Find('Highest').Value, ' ', DataSetProvider1.DataSet = ClientDataSet1);
end;

procedure TOrdersForm.ClientDataSet1AfterPost(DataSet: TDataSet);
begin
  WriteLn('posted ', DataSet.RecordCount);
end;

procedure TOrdersForm.ClientDataSet1CalcFields(DataSet: TDataSet);
begin
  ClientDataSet1Tax.AsFloat := ClientDataSet1Price.AsFloat * 0.24;
end;

procedure TOrdersForm.ClientDataSet1CustomerChange(Sender: TField);
begin
  WriteLn('changed ', Sender.AsString);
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
