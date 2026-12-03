unit Mask;
{ gxPascal's Mask: TMaskEdit: an edit that takes only what its mask lets in; the components' classes (ncmask.inc, ncompgen's from the
  descriptors in src/ncomp/ncdesc.c) }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$I ncmask.inc}

implementation

{$I ncmask_imp.inc}

end.
