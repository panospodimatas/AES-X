program smallwin;
{ inject: wait:900;clickw:140,12;wait:300;clickw:225,12;wait:300;downw:98,12;wait:100;movew:128,12;wait:100;upw:128,12;wait:300;clickw:90,131;wait:300;nkey:53,0,1F73;wait:200;nkey:51,2,1011;wait:200;nkey:74,1,3F00;wait:200;nkey:08,0,0E08;wait:200;nkey:26,0,4800;wait:200;clickw:90,172;wait:400;nkey:28,0,5000;wait:200;nkey:28,0,5000;wait:200;nkey:0D,0,1C0D;wait:400;close }
{ drawn too: the header, the hot key's field and the combo box with pictures, by the user's hand }

uses
  SysUtils, Classes, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Menus,
  smallformu in 'smallformu.pas';

begin
  Application.Initialize;
  Application.CreateForm(TSmallForm, SmallForm);
  SmallForm.Key.InvalidKeys := [hcNone, hcShift];
  SmallForm.Box.ItemIndex := 0;
  Application.Run;
  WriteLn(ShortCutToText(SmallForm.Key.HotKey), ' ', SmallForm.Box.ItemIndex);
end.
