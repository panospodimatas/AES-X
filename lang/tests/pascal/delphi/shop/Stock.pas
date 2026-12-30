unit Stock;

interface

uses
  System.SysUtils, System.Classes, Vcl.ActnList, Vcl.ImgList, Vcl.Controls, Vcl.ExtCtrls;

type
  TStockData = class(TDataModule)
    ActionList1: TActionList;
    acOrder: TAction;
    acRush: TAction;
    Timer1: TTimer;
    procedure DataModuleCreate(Sender: TObject);
    procedure acOrderExecute(Sender: TObject);
    procedure acOrderUpdate(Sender: TObject);
    procedure acRushExecute(Sender: TObject);
  private
    FItems: Integer;
  public
    property Items: Integer read FItems write FItems;
  end;

var
  StockData: TStockData;

implementation

{%CLASSGROUP 'Vcl.Controls.TControl'}

{$R *.dfm}

procedure TStockData.DataModuleCreate(Sender: TObject);
begin
  FItems := 2;
  WriteLn('stock ready, ', ActionList1.ActionCount, ' actions, ', acOrder.Category);
end;

procedure TStockData.acOrderExecute(Sender: TObject);
begin
  Dec(FItems);
  WriteLn('ordered, ', FItems, ' left');
end;

procedure TStockData.acOrderUpdate(Sender: TObject);
begin
  acOrder.Enabled := FItems > 0;
end;

procedure TStockData.acRushExecute(Sender: TObject);
begin
  WriteLn('rush: ', acRush.Checked);
end;

end.
