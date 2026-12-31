unit CodeForm;
{ A TCodeEdit of a form's file: its properties and events there (codetest); typed into, its menu (codeinput) }

interface

uses
  SysUtils, Classes, Types, Controls, StdCtrls, Menus, Forms, CodeEdit;

type
  TEditForm = class(TForm)
    Code: TCodeEdit;
    Where: TLabel;
    Pop: TPopupMenu;
    WordItem, AllItem: TMenuItem;
    procedure FormCreate(Sender: TObject);
    procedure CodeChange(Sender: TObject);
    procedure CodeStatus(Sender: TObject);
    procedure CodeEnter(Sender: TObject);
    procedure WordClick(Sender: TObject);
    procedure AllClick(Sender: TObject);
  public
    Changes: Integer;
  end;

var
  EditForm: TEditForm;

implementation

{$R *.xfm}

procedure TEditForm.FormCreate(Sender: TObject);
begin
  WriteLn(Code.Language = lgPascal, ' ', Code.TabWidth, ' ', Code.WindowBars, ' ', Code.ReadOnly, ' ', Code.Lines.Count,
    ' ', Code.Modified);
  WriteLn(Code.PopupMenu = Pop, ' ', Code.Width, 'x', Code.Height);
end;

procedure TEditForm.CodeChange(Sender: TObject);
begin
  Inc(Changes);
end;

procedure TEditForm.CodeStatus(Sender: TObject);
begin
  Where.Caption := Format('%d:%d', [Code.Line, Code.Column]);
end;

procedure TEditForm.CodeEnter(Sender: TObject);
begin
  WriteLn('enter ', Sender = Code);
end;

procedure TEditForm.WordClick(Sender: TObject);
begin
  WriteLn('word at ', Where.Caption, ' line [', Code.Lines[Code.Line - 1], ']');
end;

procedure TEditForm.AllClick(Sender: TObject);
begin
  Code.SelectAll;
  WriteLn('all ', Code.SelLength);
end;

end.
