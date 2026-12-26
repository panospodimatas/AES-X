unit httpprotocol;

{ The names of HTTP's headers, and form encoding (a blank is '+'): Free Pascal's unit, written anew. The client itself
  is fpHTTPClient; EncodeURLElement there is the encoding for a part of an address.
  Not as Free Pascal: HTTPHeaderNames[hhIfUnModifiedSince] is that header's name (there it is If-Modified-Since's);
  HTTPDecode leaves a '%' that no two hexadecimal digits follow as it is. }

interface

uses
  Classes, SysUtils;

type
  THeader = (hhUnknown, hhAccept, hhAcceptCharset, hhAcceptEncoding, hhAcceptLanguage, hhAcceptRanges, hhAge, hhAllow,
    hhAuthorization, hhCacheControl, hhConnection, hhContentEncoding, hhContentLanguage, hhContentLength,
    hhContentLocation, hhContentMD5, hhContentRange, hhContentType, hhDate, hhETag, hhExpires, hhExpect, hhFrom,
    hhHost, hhIfMatch, hhIfModifiedSince, hhIfNoneMatch, hhIfRange, hhIfUnModifiedSince, hhLastModified, hhLocation,
    hhMaxForwards, hhPragma, hhProxyAuthenticate, hhProxyAuthorization, hhRange, hhReferer, hhRetryAfter, hhServer,
    hhTE, hhTrailer, hhTransferEncoding, hhUpgrade, hhUserAgent, hhVary, hhVia, hhWarning, hhWWWAuthenticate);
  THeaders = set of THeader;
  THeaderDirection = (hdRequest, hdResponse);
  THeaderDirections = set of THeaderDirection;
  THeadersArray = array[THeader] of string;

const
  HeaderAccept = 'Accept';
  HeaderAcceptCharset = 'Accept-Charset';
  HeaderAcceptEncoding = 'Accept-Encoding';
  HeaderAcceptLanguage = 'Accept-Language';
  HeaderAcceptRanges = 'Accept-Ranges';
  HeaderAge = 'Age';
  HeaderAllow = 'Allow';
  HeaderAuthorization = 'Authorization';
  HeaderCacheControl = 'Cache-Control';
  HeaderConnection = 'Connection';
  HeaderContentEncoding = 'Content-Encoding';
  HeaderContentLanguage = 'Content-Language';
  HeaderContentLength = 'Content-Length';
  HeaderContentLocation = 'Content-Location';
  HeaderContentMD5 = 'Content-MD5';
  HeaderContentRange = 'Content-Range';
  HeaderContentType = 'Content-Type';
  HeaderDate = 'Date';
  HeaderETag = 'ETag';
  HeaderExpires = 'Expires';
  HeaderExpect = 'Expect';
  HeaderFrom = 'From';
  HeaderHost = 'Host';
  HeaderIfMatch = 'If-Match';
  HeaderIfModifiedSince = 'If-Modified-Since';
  HeaderIfNoneMatch = 'If-None-Match';
  HeaderIfRange = 'If-Range';
  HeaderIfUnModifiedSince = 'If-Unmodified-Since';
  HeaderLastModified = 'Last-Modified';
  HeaderLocation = 'Location';
  HeaderMaxForwards = 'Max-Forwards';
  HeaderPragma = 'Pragma';
  HeaderProxyAuthenticate = 'Proxy-Authenticate';
  HeaderProxyAuthorization = 'Proxy-Authorization';
  HeaderRange = 'Range';
  HeaderReferer = 'Referer';
  HeaderRetryAfter = 'Retry-After';
  HeaderServer = 'Server';
  HeaderTE = 'TE';
  HeaderTrailer = 'Trailer';
  HeaderTransferEncoding = 'Transfer-Encoding';
  HeaderUpgrade = 'Upgrade';
  HeaderUserAgent = 'User-Agent';
  HeaderVary = 'Vary';
  HeaderVia = 'Via';
  HeaderWarning = 'Warning';
  HeaderWWWAuthenticate = 'WWW-Authenticate';
  { these are not HTTP 1.1's own }
  HeaderXRequestedWith = 'X-Requested-With';
  HeaderCookie = 'Cookie';
  HeaderSetCookie = 'Set-Cookie';

  { for FormatDateTime, with the day's and the month's name put in by Format }
  HTTPDateFmt = '"%s", dd "%s" yyyy hh:mm:ss';
  SCookieExpire = ' "Expires="' + HTTPDateFmt + ' "GMT"';
  SCookieDomain = ' Domain=%s';
  SCookiePath = ' Path=%s';
  SCookieSecure = ' Secure';
  SCookieHttpOnly = ' HttpOnly';
  SCookieSameSite = ' SameSite';

  HTTPMonths: array[1..12] of string[3] = ('Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct',
    'Nov', 'Dec');
  HTTPDays: array[1..7] of string[3] = ('Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat');

  HTTPHeaderNames: THeadersArray = ('',
    HeaderAccept, HeaderAcceptCharset, HeaderAcceptEncoding, HeaderAcceptLanguage, HeaderAcceptRanges, HeaderAge,
    HeaderAllow, HeaderAuthorization, HeaderCacheControl, HeaderConnection, HeaderContentEncoding,
    HeaderContentLanguage, HeaderContentLength, HeaderContentLocation, HeaderContentMD5, HeaderContentRange,
    HeaderContentType, HeaderDate, HeaderETag, HeaderExpires, HeaderExpect, HeaderFrom, HeaderHost, HeaderIfMatch,
    HeaderIfModifiedSince, HeaderIfNoneMatch, HeaderIfRange, HeaderIfUnModifiedSince, HeaderLastModified,
    HeaderLocation, HeaderMaxForwards, HeaderPragma, HeaderProxyAuthenticate, HeaderProxyAuthorization, HeaderRange,
    HeaderReferer, HeaderRetryAfter, HeaderServer, HeaderTE, HeaderTrailer, HeaderTransferEncoding, HeaderUpgrade,
    HeaderUserAgent, HeaderVary, HeaderVia, HeaderWarning, HeaderWWWAuthenticate);

  { who sends each one }
  HTTPHeaderDirections: array[THeader] of THeaderDirections = ([],
    [hdRequest], [hdRequest], [hdRequest], [hdRequest], [hdResponse], [hdResponse], [hdResponse], [hdRequest],
    [hdRequest, hdResponse], [hdRequest, hdResponse], [hdRequest, hdResponse], [hdRequest, hdResponse],
    [hdRequest, hdResponse], [hdRequest, hdResponse], [hdRequest, hdResponse], [hdRequest, hdResponse],
    [hdRequest, hdResponse], [hdRequest, hdResponse], [hdResponse], [hdRequest, hdResponse], [hdRequest],
    [hdRequest], [hdRequest], [hdRequest], [hdRequest], [hdRequest], [hdRequest], [hdRequest],
    [hdRequest, hdResponse], [hdResponse], [hdRequest], [hdRequest, hdResponse], [hdResponse], [hdRequest],
    [hdRequest, hdResponse], [hdRequest], [hdResponse], [hdResponse], [hdRequest], [hdRequest, hdResponse],
    [hdRequest, hdResponse], [hdRequest, hdResponse], [hdRequest], [hdRequest, hdResponse], [hdRequest, hdResponse],
    [hdRequest, hdResponse], [hdResponse]);

function HeaderName(AHeader: THeader): string;
{ hhUnknown when it is none of them; upper and lower case are the same }
function HeaderType(AHeader: string): THeader;
function HTTPDecode(const AStr: string): string;
function HTTPEncode(const AStr: string): string;
{ with a '/' at the end (nothing stays nothing), and without }
function IncludeHTTPPathDelimiter(const AStr: string): string;
function ExcludeHTTPPathDelimiter(const AStr: string): string;

implementation

function HeaderName(AHeader: THeader): string;
begin
  Result := HTTPHeaderNames[AHeader];
end;

function HeaderType(AHeader: string): THeader;
var
  H: THeader;
begin
  for H := Succ(hhUnknown) to High(THeader) do
    if SameText(HTTPHeaderNames[H], AHeader) then
      Exit(H);
  Result := hhUnknown;
end;

function HexValue(C: Char): Integer;
begin
  case C of
    '0'..'9': Result := Ord(C) - Ord('0');
    'A'..'F': Result := Ord(C) - Ord('A') + 10;
    'a'..'f': Result := Ord(C) - Ord('a') + 10;
  else
    Result := -1;
  end;
end;

function HTTPDecode(const AStr: string): string;
var
  I, N, L: Integer;
begin
  L := Length(AStr);
  SetLength(Result, L);
  I := 1;
  N := 0;
  while I <= L do
  begin
    Inc(N);
    Result[N] := AStr[I];
    if AStr[I] = '+' then
      Result[N] := ' '
    else if AStr[I] = '%' then
    begin
      if (I < L) and (AStr[I + 1] = '%') then
        Inc(I)
      else if (I + 2 <= L) and (HexValue(AStr[I + 1]) >= 0) and (HexValue(AStr[I + 2]) >= 0) then
      begin
        Result[N] := Chr(HexValue(AStr[I + 1]) * 16 + HexValue(AStr[I + 2]));
        Inc(I, 2);
      end;
    end;
    Inc(I);
  end;
  SetLength(Result, N);
end;

function HTTPEncode(const AStr: string): string;
const
  Plain = ['A'..'Z', 'a'..'z', '0'..'9', '*', '@', '.', '_', '-', '$', '!', '''', '(', ')'];
  Hex: array[0..15] of Char = '0123456789ABCDEF';
var
  I, N: Integer;
  C: Char;
begin
  SetLength(Result, Length(AStr) * 3);
  N := 0;
  for I := 1 to Length(AStr) do
  begin
    C := AStr[I];
    Inc(N);
    if C in Plain then
      Result[N] := C
    else if C = ' ' then
      Result[N] := '+'
    else
    begin
      Result[N] := '%';
      Result[N + 1] := Hex[Ord(C) shr 4];
      Result[N + 2] := Hex[Ord(C) and 15];
      Inc(N, 2);
    end;
  end;
  SetLength(Result, N);
end;

function IncludeHTTPPathDelimiter(const AStr: string): string;
begin
  Result := AStr;
  if (Result <> '') and (Result[Length(Result)] <> '/') then
    Result := Result + '/';
end;

function ExcludeHTTPPathDelimiter(const AStr: string): string;
begin
  Result := AStr;
  if (Result <> '') and (Result[Length(Result)] = '/') then
    SetLength(Result, Length(Result) - 1);
end;

end.
