unit MdiForm;

{$mode delphi}

interface

uses
  SysUtils, Classes, Controls, Forms, StdCtrls, Menus, MdiSheet;

type
  TDesk = class(TForm)
    File1: TMenuItem;
    New1: TMenuItem;
    Window1: TMenuItem;
    Tile1: TMenuItem;
    procedure FormCreate(Sender: TObject);
    procedure FormShow(Sender: TObject);
    procedure FormCloseQuery(Sender: TObject; var CanClose: Boolean);
    procedure New1Click(Sender: TObject);
    procedure Tile1Click(Sender: TObject);
  public
    Made: Integer;
    procedure Names(const What: string);
  end;

var
  Desk: TDesk;

implementation

{$R mdiform.xfm}

procedure TDesk.Names(const What: string);
var
  I: Integer;
begin
  Write(What, ':');
  for I := 0 to MDIChildCount - 1 do
    Write(' ', MDIChildren[I].Caption);
  if ActiveMDIChild <> nil then
    Write(', active ', ActiveMDIChild.Caption);
  WriteLn;
end;

procedure TDesk.New1Click(Sender: TObject);
var
  S: TSheet;
begin
  S := TSheet.Create(Application);
  Inc(Made);
  S.Caption := 'Sheet ' + IntToStr(Made);
  S.Note.Text := 'note ' + IntToStr(Made);
end;

procedure TDesk.FormCreate(Sender: TObject);
begin
  WriteLn('desk made, style ', Ord(FormStyle), ', list in ', WindowMenu.Name);
  New1.Click;
  Names('one');
end;

procedure TDesk.FormShow(Sender: TObject);
begin
  New1.Click;
  New1.Click;
  Names('three');
  Tile1.Click;
  Cascade;
  MDIChildren[1].Close;
  WriteLn('closed: state ', Ord(MDIChildren[1].WindowState));
  Names('it is smaller only');
  TSheet(MDIChildren[2]).Free;
  Names('two');
  MDIChildren[0].Tag := 1;
  Close;
  Names('stays');
  MDIChildren[0].Tag := 0;
  Close;
end;

procedure TDesk.FormCloseQuery(Sender: TObject; var CanClose: Boolean);
begin
  WriteLn('desk asked');
end;

procedure TDesk.Tile1Click(Sender: TObject);
begin
  TileMode := tbVertical;
  Tile;
  WriteLn('tiled');
end;

end.
