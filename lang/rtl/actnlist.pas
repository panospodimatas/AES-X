unit ActnList;
{ gxPascal's ActnList: TActionList: named actions, each enabled or not, run by its OnExecute; the components' classes (ncactnlist.inc, ncompgen's from the
  descriptors in src/ncomp/ncdesc.c) }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$I ncactnlist.inc}

implementation

{$I ncactnlist_imp.inc}

end.
