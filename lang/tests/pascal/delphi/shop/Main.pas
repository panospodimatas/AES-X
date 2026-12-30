unit Main;

interface

uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Variants, System.Classes, Vcl.Graphics, Vcl.Controls,
  Vcl.Forms, Vcl.Dialogs, Vcl.StdCtrls, Vcl.Menus, Vcl.ActnList, Vcl.StdActns, Vcl.AppEvnts, Address;

type
  TMainForm = class(TForm)
    MainMenu1: TMainMenu;
    Orders1: TMenuItem;
    Order1: TMenuItem;
    N1: TMenuItem;
    Exit1: TMenuItem;
    ActionList1: TActionList;
    FileExit1: TFileExit;
    EditCut1: TEditCut;
    btOrder: TButton;
    cbRush: TCheckBox;
    frBill: TAddressFrame;
    frShip: TAddressFrame;
    ApplicationEvents1: TApplicationEvents;
    procedure FormCreate(Sender: TObject);
    procedure frShipbtClearClick(Sender: TObject);
    procedure ApplicationEvents1Idle(Sender: TObject; var Done: Boolean);
    procedure ApplicationEvents1Exception(Sender: TObject; E: Exception);
  end;

var
  MainForm: TMainForm;

implementation

uses Stock;

{$R *.dfm}

procedure TMainForm.FormCreate(Sender: TObject);
begin
  WriteLn(frBill.Text, ' / ', frShip.Text);
  WriteLn(btOrder.Caption, ' ', Order1.Caption, ' ', ShortCutToText(Order1.ShortCut), ' ', N1.IsLine, ' ',
    Orders1.Count, ' ', Exit1.Caption, ' ', Menu = MainMenu1);
  frShip.btClear.Click;
  frBill.btClear.Click;
  WriteLn(frBill.Text, ' / ', frShip.Text);
  cbRush.Checked := True;
  btOrder.Click;
end;

procedure TMainForm.frShipbtClearClick(Sender: TObject);
begin
  WriteLn('clearing where it goes');
  frShip.btClearClick(Sender);
end;

procedure TMainForm.ApplicationEvents1Idle(Sender: TObject; var Done: Boolean);
begin
  Done := False;
  if StockData.Items > 0 then
    StockData.acOrder.Execute
  else
  begin
    StockData.acOrder.Execute;
    WriteLn('sold out: ', btOrder.Enabled, ' ', Order1.Enabled);
    ApplicationEvents1.OnIdle := nil;
    try
      raise Exception.Create('nothing left');
    except
      Application.HandleException(Self);
    end;
    FileExit1.Execute;
  end;
end;

procedure TMainForm.ApplicationEvents1Exception(Sender: TObject; E: Exception);
begin
  WriteLn('told: ', E.Message);
end;

end.
