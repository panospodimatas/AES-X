unit Menus;
{ gxPascal's Menus: the items of a form's menu bar (a .nform's menu and item) and
  popup menus: the components' classes (ncmenus.inc, ncompgen's). Setting Checked
  does not run OnClick; Click does. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$I ncmenus.inc}

implementation

{$I ncmenus_imp.inc}

end.
