{ ncwebview_imp.inc - the code of ncwebview.inc's classes; made by ncompgen, do not edit }

{ TCustomWebBrowser }

class function TCustomWebBrowser.NCWord: string;
begin
  Result := 'webview';
end;

procedure TCustomWebBrowser.Navigate(const AURL: string);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AURL);
  V := NCCall(Self, 'Navigate', @A[0], 1);
end;

