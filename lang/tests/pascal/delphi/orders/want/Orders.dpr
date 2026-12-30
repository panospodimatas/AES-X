program Orders;

uses
  Forms,
  Main in 'Main.pas' {OrdersForm};

begin
  Application.Initialize;
  Application.CreateForm(TOrdersForm, OrdersForm);
  Application.Run;
end.
