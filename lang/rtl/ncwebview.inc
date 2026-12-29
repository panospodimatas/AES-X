{ ncwebview.inc - WebView's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TWebBrowser (VB6's WebBrowser, .nform webview): A web page }
  TCustomWebBrowser = class(TWinControl)
  private
  public
    class function NCWord: string; override;
    procedure Navigate(const AURL: string);
  end;

{$IFNDEF NC_OWN_TWebBrowser}
  TWebBrowser = class(TCustomWebBrowser)
  end;
{$ENDIF}

