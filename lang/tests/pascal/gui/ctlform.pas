unit CtlForm;
{ P4: the controls of a .nform as objects: lists, combos, track and progress bars,
  up-downs, memos, a radio array, menu items, timers; a modal form }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ComCtrls, Menus, ExtCtrls, Forms, Dialogs;

type
  TCtls = class(TForm)
    Colors: TListBox;
    Sizes: TComboBox;
    Search: TComboBox;
    Level: TTrackBar;
    Done: TProgressBar;
    Spin: TUpDown;
    Log: TMemo;
    Status: TLabel;
    Pick: array[0..1] of TRadioButton;
    Go: TButton;
    Save, Wrap, Quit: TMenuItem;
    Tick: TTimer;
    procedure FormCreate(Sender: TObject);
    procedure ColorsSelect(Sender: TObject);
    procedure SizesSelect(Sender: TObject);
    procedure SearchChange(Sender: TObject);
    procedure LevelMoved(Sender: TObject);
    procedure SpinClick(Sender: TObject; Button: TUDBtnType);
    procedure SaveClick(Sender: TObject);
  end;

  { a form with no .nform }
  TAsk = class(TForm)
  public
    constructor Create(AOwner: TComponent); override;
    procedure AskShow(Sender: TObject);
  end;

var
  Ctls: TCtls;

implementation

{$R *.nform}

procedure TCtls.FormCreate(Sender: TObject);
var
  I: Integer;
  A: TAsk;
begin
  WriteLn(Caption, ': ', ComponentCount, ' components');
  { list box }
  WriteLn('colors: ', Colors.Items.Count, ' ', Colors.Items[0], ' ', Colors.ItemIndex);
  Colors.Items.Add('blue');
  Colors.Items.Insert(0, 'black');
  Colors.Items.Delete(1);
  Colors.Items[1] := 'GREEN';
  Write('colors:');
  for I := 0 to Colors.Items.Count - 1 do
    Write(' ', Colors.Items[I]);
  WriteLn(' ', Colors.Items.IndexOf('blue'));
  Colors.ItemIndex := 2;
  WriteLn('selected: ', Colors.ItemIndex, ' ', Colors.Text);
  { popup and combo }
  WriteLn('sizes: ', Ord(Sizes.Style), ' ', Sizes.ItemIndex, ' ', Sizes.Text, ' ', Sizes.Items.Count);
  Sizes.ItemIndex := 2;
  WriteLn('sizes: ', Sizes.Text);
  Search.Text := 'thr';
  Search.Items.Add('three');
  WriteLn('search: ', Ord(Search.Style), ' ', Search.Text, ' ', Search.Items.Count, ' ', Search.Items[2]);
  { track bar, progress bar, up-down }
  Level.Max := 100;
  Level.Position := 25;
  WriteLn('level: ', Level.Position);
  Done.Position := 40;
  Done.StepBy(100);
  WriteLn('done: ', Done.Position, ' of ', Done.Max);
  Spin.Max := 2;
  Spin.NPEvent(neClick);
  Spin.NPEvent(neClick);
  Spin.NPEvent(neClick);
  Spin.NPEvent(neChange);
  WriteLn('spin: ', Spin.Position);
  { memo }
  Log.Lines.Add('one');
  Log.Lines.Add('two');
  Log.Lines.Insert(0, 'zero');
  Log.Lines.Delete(1);
  WriteLn('log: ', Log.Lines.Count, ' ', Log.Lines[0], ' ', Log.Lines[1], ' [', StringReplace(Log.Text, sLineBreak, '|', [rfReplaceAll]), ']');
  Log.Clear;
  WriteLn('log: ', Log.Lines.Count);
  { label, radios, a disabled button }
  Status.Caption := 'busy';
  WriteLn('status: ', Status.Caption);
  Pick[1].Checked := True;
  WriteLn('pick: ', Pick[0].Checked, ' ', Pick[1].Checked, ' ', Pick[1].Name, ' ', Pick[1].Caption);
  WriteLn('go: ', Go.Enabled, ' ', Go.Visible);
  Go.Enabled := True;
  Go.Visible := False;
  WriteLn('go: ', Go.Enabled, ' ', Go.Visible);
  { menu items and timers }
  WriteLn('menu: ', Save.Caption, ' ', Wrap.Checked, ' ', Quit.Enabled, ' ', FindComponent('file') <> nil);
  Wrap.Checked := False;
  Save.Click;
  Quit.Enabled := False;
  WriteLn('menu: ', Wrap.Checked, ' ', Quit.Enabled);
  WriteLn('tick: ', Tick.Interval, ' ', Tick.Enabled, ' ', Assigned(Tick.OnTimer));
  { a modal form: hidden, it answers at once }
  A := TAsk.Create(nil);
  try
    I := A.ShowModal;
    WriteLn('ask: ', A.Caption, ' ', I, ' ', A.Visible);
  finally
    A.Free;
  end;
end;

procedure TCtls.ColorsSelect(Sender: TObject);
begin
  WriteLn('ColorsSelect');
end;

procedure TCtls.SizesSelect(Sender: TObject);
begin
  WriteLn('SizesSelect');
end;

procedure TCtls.SearchChange(Sender: TObject);
begin
  WriteLn('SearchChange');
end;

procedure TCtls.LevelMoved(Sender: TObject);
begin
  WriteLn('LevelMoved ', Level.Position);
end;

procedure TCtls.SpinClick(Sender: TObject; Button: TUDBtnType);
begin
  WriteLn('SpinClick ', Ord(Button), ' ', Spin.Position);
end;

procedure TCtls.SaveClick(Sender: TObject);
begin
  WriteLn('SaveClick ', (Sender as TMenuItem).Name);
end;

constructor TAsk.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  Caption := 'Ask';
  OnShow := AskShow;
end;

procedure TAsk.AskShow(Sender: TObject);
begin
  WriteLn('ask shows');
  ModalResult := mrYes;
end;

end.
