program httpprotocol1;

{ HTTPProtocol: the headers' names, who sends them, form encoding. As Free Pascal, but one of its names (see the unit) }

uses
  SysUtils, HTTPProtocol;

var
  H: THeader;
  S: string;
  I: Integer;
begin
  for H := Low(THeader) to High(THeader) do
    if not (H in [hhIfModifiedSince, hhIfUnModifiedSince]) then     { (there both have one name) }
      WriteLn(Ord(H), ' ', HeaderName(H), ' ', hdRequest in HTTPHeaderDirections[H], ' ',
        hdResponse in HTTPHeaderDirections[H], ' ', HeaderType(LowerCase(HeaderName(H))) = H);
  WriteLn(HeaderIfUnModifiedSince, ' ', HeaderSetCookie, ' ', HeaderWWWAuthenticate, ' ', Ord(HeaderType('X-Mine')));
  WriteLn(HTTPMonths[2], ' ', HTTPDays[7]);
  WriteLn(Format(FormatDateTime(HTTPDateFmt, EncodeDate(2026, 2, 7) + EncodeTime(8, 9, 10, 0)),
    [HTTPDays[7], HTTPMonths[2]]));
  S := '';
  for I := 1 to 255 do
    S := S + Chr(I);
  WriteLn(HTTPEncode(S));
  WriteLn(HTTPDecode(HTTPEncode(S)) = S, ' ', HTTPDecode('a+b%20c%2b%%d'), ' ', HTTPEncode('') = '');
  WriteLn(IncludeHTTPPathDelimiter('a'), IncludeHTTPPathDelimiter('b/'), IncludeHTTPPathDelimiter(''), ' ',
    ExcludeHTTPPathDelimiter('a/'), ExcludeHTTPPathDelimiter('b'), ExcludeHTTPPathDelimiter('/'));
end.
