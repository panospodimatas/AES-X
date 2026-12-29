{ ncforms.inc - Forms's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TScrollBox (VB6's ScrollBox, .nform scrollbox): Its own layout, larger than its place, scrolled }
  TCustomScrollBox = class(TWinControl)
  private
  public
    class function NCWord: string; override;
  end;

{$IFNDEF NC_OWN_TScrollBox}
  TScrollBox = class(TCustomScrollBox)
  end;
{$ENDIF}

