program Events;
{ method pointers (procedure of object), as events are; with on a class; Self; class var }

type
  TNotifyEvent = procedure(Sender: TObject) of object;

  TButton = class
  private
    FOnClick: TNotifyEvent;
    FCaption: string;
  public
    class var Made: Integer;
    constructor Create(const ACaption: string);
    procedure Click;
    property Caption: string read FCaption;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

  TForm = class
    Clicks: Integer;
    procedure ButtonClick(Sender: TObject);
  end;

constructor TButton.Create(const ACaption: string);
begin
  FCaption := ACaption;
  Inc(Made);
end;

procedure TButton.Click;
begin
  if Assigned(FOnClick) then
    FOnClick(Self)
  else
    WriteLn(Caption, ': nobody listens');
end;

procedure TForm.ButtonClick(Sender: TObject);
begin
  Inc(Clicks);
  WriteLn('clicked ', (Sender as TButton).Caption, ' ', Clicks);
end;

var
  B, B2: TButton;
  F: TForm;
begin
  F := TForm.Create;
  B := TButton.Create('OK');
  B2 := TButton.Create('Cancel');
  B.Click;
  B.OnClick := F.ButtonClick;
  B2.OnClick := B.OnClick;
  B.Click;
  B2.Click;
  WriteLn(Assigned(B.OnClick), ' ', TButton.Made);
  B.OnClick := nil;
  B.Click;
  with B2 do
  begin
    Click;
    WriteLn(Caption);
  end;
  B.Free;
  B2.Free;
  F.Free;
end.
