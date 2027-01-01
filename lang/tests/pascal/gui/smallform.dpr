{ hidden: 5000 }
program smallform;
{ flow and grid panels, a header's sections, a hot key, a combo box with pictures, from a form file }

uses
  SysUtils, Classes, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Menus,
  smallformu in 'smallformu.pas';

function At(C: TControl): string;
begin
  Result := Format('%s %d,%d %dx%d', [C.Name, C.Left, C.Top, C.Width, C.Height]);
end;

var
  I: Integer;
begin
  Application.Initialize;
  Application.CreateForm(TSmallForm, SmallForm);
  with SmallForm do
  begin
    WriteLn(At(One), '; ', At(Two), '; ', At(Three));
    WriteLn(Grid.ColumnCollection.Count, 'x', Grid.RowCollection.Count, ' ', Grid.ControlCollection.Count);
    WriteLn(At(Name1), '; ', At(Text1), '; ', At(Wide));
    for I := 0 to Header.Sections.Count - 1 do
      with Header.Sections[I] do
        WriteLn(Text, ' ', Left, '..', Right, ' ', MinWidth, ' ', MaxWidth, ' ', Ord(Alignment), ' ', AllowClick, ' ', ImageIndex);
    Header.Sections[0].Width := 200;
    Header.Sections[1].MinWidth := 95;
    WriteLn(Header.Sections[0].Width, ' ', Header.Sections[1].Width);
    Header.Sections.Insert(1).Text := 'New';
    Header.Sections[3].Free;
    WriteLn(Header.SectionCount, ' ', Header.SectionText[1], ' ', Header.SectionText[2], ' ', Header.Sections[2].AllowClick);
    WriteLn(ShortCutToText(Key.HotKey), ' ', Key.Text, ' ', Key.InvalidKeys = [hcNone], ' ', hkCtrl in Key.Modifiers);
    Key.HotKey := TextToShortCut('Shift+Alt+F5');
    WriteLn(Key.Text);
    Key.HotKey := 0;
    WriteLn(Key.Text, ' ', Key.HotKey);
    WriteLn(Box.ItemsEx.Count, ' ', Box.Items.Count, ' ', Box.Items[1], ' ', Box.ItemsEx[1].Indent, ' ', Box.ItemsEx[2].SelectedImageIndex, ' ',
      Ord(Box.Style));
    Box.ItemIndex := 1;
    Box.ItemsEx[1].Caption := 'Dark green';
    WriteLn(Box.ItemIndex, ' ', Box.Text);
    Box.ItemsEx.AddItem('Black', -1, -1, -1, 0, nil);
    Box.Items.Add('White');
    WriteLn(Box.Items.Count, ' ', Box.ItemsEx.Count, ' ', Box.ItemsEx[4].Caption, ' ', Box.ItemIndex);
    Box.ItemsEx.Delete(0);
    WriteLn(Box.Items[0], ' ', Box.Items.Count);
  end;
end.
