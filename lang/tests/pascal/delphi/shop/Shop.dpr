program Shop;

uses
  Vcl.Forms,
  Main in 'Main.pas' {MainForm},
  Stock in 'Stock.pas' {StockData: TDataModule},
  Address in 'Address.pas' {AddressFrame: TFrame};

{$R *.res}

begin
  Application.Initialize;
  Application.MainFormOnTaskbar := True;
  Application.CreateForm(TStockData, StockData);
  Application.CreateForm(TMainForm, MainForm);
  Application.Run;
end.
