unit fphttpclient;

{ gxPascal's RTL: Free Pascal's fpHTTPClient unit -- TFPHTTPClient fetches pages and files by http and https, and sends
  forms and files.

    S := TFPHTTPClient.SimpleGet('https://example.com/');

  HTTP/1.1 over SSockets; https through SSLSockets, which needs no OpenSSLSockets in the program's uses (that unit is
  there for programs that have it).

  Not as Free Pascal's:
  - https checks the server's certificate, unless VerifySSLCertificate is False.
  - An answer that breaks off is an error, not a short file.
  - Another host a redirect leads to gets no password and no cookies; a form that is redirected to a GET (303) isn't
    sent again.
  - KeepConnection reads each answer to its end, sees when the server closes, and never sends one host's request on
    another's connection.
  - https goes through a proxy (CONNECT).
  - Cookies has name=value of each cookie, all that came on the way through redirects; not their Path and so on.
  - EHTTPClient has the server's StatusCode and StatusText.

  Not decoded: an answer the server has compressed (it does only if Accept-Encoding asks for it). Not on the web and
  the Atari, which have no sockets. Written from the RFCs and Free Pascal's documentation and declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, SSockets, HTTPDefs, URIParser, Base64;

const
  ReadBufLen = 4096;
  DefMaxRedirects = 16;

type
  { ADest may be changed; '' ends it there }
  TRedirectEvent = procedure(Sender: TObject; const ASrc: string; var ADest: string) of object;
  { The server wants a password (401): set UserName and Password, and RepeatRequest }
  TPasswordEvent = procedure(Sender: TObject; var RepeatRequest: Boolean) of object;
  { ContentLength: 0 while the headers come, -1 the server didn't say. CurrentPos: of the content }
  TDataEvent = procedure(Sender: TObject; const ContentLength, CurrentPos: Int64) of object;
  TGetSocketHandlerEvent = procedure(Sender: TObject; const UseSSL: Boolean; out AHandler: TSocketHandler) of object;
  TSocketHandlerCreatedEvent = procedure(Sender: TObject; AHandler: TSocketHandler) of object;

  TFPCustomHTTPClient = class;

  TProxyData = class(TPersistent)
  private
    FHost: string;
    FPassword: string;
    FPort: Word;
    FUserName: string;
    FHTTPClient: TFPCustomHTTPClient;
  protected
    function GetProxyHeaders: string; virtual;
    function GetOwner: TPersistent; override;
    property HTTPClient: TFPCustomHTTPClient read FHTTPClient;
  public
    procedure Assign(Source: TPersistent); override;
    property Host: string read FHost write FHost;
    property Port: Word read FPort write FPort;
    property UserName: string read FUserName write FUserName;
    property Password: string read FPassword write FPassword;
  end;

  TFPCustomHTTPClient = class(TComponent)
  private
    FDataRead: Int64;
    FContentLength: Int64;
    FAllowRedirect: Boolean;
    FKeepConnection: Boolean;
    FVerifySSLCertificate: Boolean;
    FMaxChunkSize: SizeUInt;
    FMaxRedirects: Byte;
    FOnDataReceived: TDataEvent;
    FOnHeaders: TNotifyEvent;
    FOnPassword: TPasswordEvent;
    FOnRedirect: TRedirectEvent;
    FPassword: string;
    FIOTimeout: Integer;
    FConnectTimeout: Integer;
    FCookies: TStrings;
    FHTTPVersion: string;
    FRequestBody: TStream;
    FRequestHeaders: TStrings;
    FResponseHeaders: TStrings;
    FResponseStatusCode: Integer;
    FResponseStatusText: string;
    FServerHTTPVersion: string;
    FSocket: TInetSocket;
    FBuffer: AnsiString;
    FBufPos: Integer;             { FBuffer's next character }
    FTerminated: Boolean;
    FUserName: string;
    FOnGetSocketHandler: TGetSocketHandlerEvent;
    FAfterSocketHandlerCreated: TSocketHandlerCreatedEvent;
    FProxy: TProxyData;
    FConnection: string;          { whom FSocket is connected to }
    FTarget: string;              { host:port the proxy is asked to connect to }
    FTargetHost: string;
    FAnswered: Boolean;           { something came back on this connection }
    FForeign: Boolean;            { redirected to another host: no password, no cookies }
    FNoBody: Boolean;             { redirected to a GET }
    FSecure: Boolean;
    FWaiting: TMemoryStream;      { a 401's page, until OnPassword has decided }
    function CheckContentLength: Int64;
    function CheckTransferEncoding: string;
    function GetCookies: TStrings;
    function GetProxy: TProxyData;
    procedure ResetResponse;
    procedure SetCookies(const AValue: TStrings);
    procedure SetHTTPVersion(const AValue: string);
    procedure SetKeepConnection(AValue: Boolean);
    procedure SetProxy(AValue: TProxyData);
    procedure SetRequestHeaders(const AValue: TStrings);
    procedure SetIOTimeout(AValue: Integer);
    procedure ExtractHostPort(AURI: TURI; out AHost: string; out APort: Word);
    procedure CheckConnectionCloseHeader;
    procedure Failed(const AText: string);
    function FillBuffer: Boolean;
    procedure ReadBody(Stream: TStream);
    procedure Tunnel(Sender: TObject);
    procedure ToFile(const AMethod, AURL, LocalFileName: string; const AllowedResponseCodes: array of Integer);
    function ToRaw(const AMethod, AURL: string; const AllowedResponseCodes: array of Integer): RawByteString;
    function EncodeForm(FormData: TStrings): RawByteString;
  protected
    function NoContentAllowed(ACode: Integer): Boolean;
    { A request on a connection of its own, and one that keeps the connection }
    procedure DoNormalRequest(const AURI: TURI; const AMethod: string; AStream: TStream;
      const AAllowedResponseCodes: array of Integer; AHeadersOnly, AIsHttps: Boolean); virtual;
    procedure DoKeepConnectionRequest(const AURI: TURI; const AMethod: string; AStream: TStream;
      const AAllowedResponseCodes: array of Integer; AHeadersOnly, AIsHttps: Boolean); virtual;
    function IsConnected: Boolean; virtual;
    function ProxyActive: Boolean;
    function CreateProxyData: TProxyData;
    procedure DoDataRead; virtual;
    function ParseStatusLine(AStatusLine: string): Integer;
    { What the request's first line names }
    function GetServerURL(URI: TURI): string;
    function ReadString(out S: string): Boolean;
    function CheckResponseCode(ACode: Integer; const AllowedResponseCodes: array of Integer): Boolean; virtual;
    { False: the server closed the connection without a word }
    function ReadResponse(Stream: TStream; const AllowedResponseCodes: array of Integer; HeadersOnly: Boolean = False):
      Boolean; virtual;
    function ReadResponseHeaders: Integer; virtual;
    function AllowHeader(var AHeader: string): Boolean; virtual;
    function HasConnectionClose: Boolean; virtual;
    procedure ConnectToServer(const AHost: string; APort: Integer; UseSSL: Boolean = False); virtual;
    procedure ReconnectToServer(const AHost: string; APort: Integer; UseSSL: Boolean = False); virtual;
    procedure DisconnectFromServer; virtual;
    { One request, no redirects }
    procedure DoMethod(const AMethod, AURL: string; Stream: TStream; const AllowedResponseCodes: array of Integer);
      virtual;
    procedure SendRequest(const AMethod: string; URI: TURI); virtual;
    function GetSocketHandler(const UseSSL: Boolean): TSocketHandler; virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    { Lines "Name: value"; the name's case doesn't matter }
    class procedure AddHeader(HTTPHeaders: TStrings; const AHeader, AValue: string); overload;
    class function IndexOfHeader(HTTPHeaders: TStrings; const AHeader: string): Integer; overload;
    class function GetHeader(HTTPHeaders: TStrings; const AHeader: string): string; overload;
    { The same of RequestHeaders }
    function IndexOfHeader(const AHeader: string): Integer; overload;
    procedure AddHeader(const AHeader, AValue: string); overload;
    function GetHeader(const AHeader: string): string; overload;
    { From an event or another thread: the request ends at the next piece of data }
    procedure Terminate;
    { Any method: the answer's content into Stream (nil: nowhere). AllowedResponseCodes: others raise EHTTPClient;
      empty, all are right }
    procedure HTTPMethod(const AMethod, AURL: string; Stream: TStream; const AllowedResponseCodes: array of Integer);
      virtual;
    class function IsRedirect(ACode: Integer): Boolean; virtual;
    class function RedirectForcesGET(ACode: Integer): Boolean; virtual;
    { GET. The answer into a stream, a file, lines or a string; Simple...: with a client made for it }
    procedure Get(const AURL: string; const Response: TStream); overload;
    procedure Get(const AURL: string; const LocalFileName: string); overload;
    procedure Get(const AURL: string; Response: TStrings); overload;
    function Get(const AURL: string): RawByteString; overload;
    class procedure SimpleGet(const AURL: string; const Response: TStream); overload;
    class procedure SimpleGet(const AURL: string; const LocalFileName: string); overload;
    class procedure SimpleGet(const AURL: string; Response: TStrings); overload;
    class function SimpleGet(const AURL: string): RawByteString; overload;
    { POST: RequestBody goes with it. The answer into a stream, a file, lines or a string }
    procedure Post(const URL: string; const Response: TStream); overload;
    procedure Post(const URL: string; const LocalFileName: string); overload;
    procedure Post(const URL: string; Response: TStrings); overload;
    function Post(const URL: string): RawByteString; overload;
    class procedure SimplePost(const URL: string; const Response: TStream); overload;
    class procedure SimplePost(const URL: string; const LocalFileName: string); overload;
    class procedure SimplePost(const URL: string; Response: TStrings); overload;
    class function SimplePost(const URL: string): RawByteString; overload;
    { PUT, with RequestBody. The answer into a stream, a file, lines or a string }
    procedure Put(const URL: string; const Response: TStream); overload;
    procedure Put(const URL: string; const LocalFileName: string); overload;
    procedure Put(const URL: string; Response: TStrings); overload;
    function Put(const URL: string): RawByteString; overload;
    class procedure SimplePut(const URL: string; const Response: TStream); overload;
    class procedure SimplePut(const URL: string; const LocalFileName: string); overload;
    class procedure SimplePut(const URL: string; Response: TStrings); overload;
    class function SimplePut(const URL: string): RawByteString; overload;
    { DELETE. The answer into a stream, a file, lines or a string }
    procedure Delete(const URL: string; const Response: TStream); overload;
    procedure Delete(const URL: string; const LocalFileName: string); overload;
    procedure Delete(const URL: string; Response: TStrings); overload;
    function Delete(const URL: string): RawByteString; overload;
    class procedure SimpleDelete(const URL: string; const Response: TStream); overload;
    class procedure SimpleDelete(const URL: string; const LocalFileName: string); overload;
    class procedure SimpleDelete(const URL: string; Response: TStrings); overload;
    class function SimpleDelete(const URL: string): RawByteString; overload;
    { OPTIONS. The answer into a stream, a file, lines or a string }
    procedure Options(const URL: string; const Response: TStream); overload;
    procedure Options(const URL: string; const LocalFileName: string); overload;
    procedure Options(const URL: string; Response: TStrings); overload;
    function Options(const URL: string): RawByteString; overload;
    class procedure SimpleOptions(const URL: string; const Response: TStream); overload;
    class procedure SimpleOptions(const URL: string; const LocalFileName: string); overload;
    class procedure SimpleOptions(const URL: string; Response: TStrings); overload;
    class function SimpleOptions(const URL: string): RawByteString; overload;
    class procedure Head(AURL: string; Headers: TStrings);
    { POST of a form, as application/x-www-form-urlencoded: FormData encoded already, or lines name=value as they are }
    procedure FormPost(const URL: string; const FormData: RawByteString; const Response: TStream); overload;
    procedure FormPost(const URL: string; FormData: TStrings; const Response: TStream); overload;
    procedure FormPost(const URL: string; const FormData: RawByteString; const Response: TStrings); overload;
    procedure FormPost(const URL: string; FormData: TStrings; const Response: TStrings); overload;
    function FormPost(const URL: string; const FormData: RawByteString): RawByteString; overload;
    function FormPost(const URL: string; FormData: TStrings): RawByteString; overload;
    class procedure SimpleFormPost(const URL: string; const FormData: RawByteString; const Response: TStream); overload;
    class procedure SimpleFormPost(const URL: string; FormData: TStrings; const Response: TStream); overload;
    class procedure SimpleFormPost(const URL: string; const FormData: RawByteString; const Response: TStrings); overload;
    class procedure SimpleFormPost(const URL: string; FormData: TStrings; const Response: TStrings); overload;
    class function SimpleFormPost(const URL: string; const FormData: RawByteString): RawByteString; overload;
    class function SimpleFormPost(const URL: string; FormData: TStrings): RawByteString; overload;
    { POST of a form with a file in it, as multipart/form-data }
    procedure FileFormPost(const AURL, AFieldName, AFileName: string; const Response: TStream); overload;
    procedure FileFormPost(const AURL: string; FormData: TStrings; AFieldName, AFileName: string;
      const Response: TStream); overload;
    procedure StreamFormPost(const AURL, AFieldName, AFileName: string; const AStream: TStream;
      const Response: TStream); overload;
    procedure StreamFormPost(const AURL: string; FormData: TStrings; const AFieldName, AFileName: string;
      const AStream: TStream; const Response: TStream); overload;
    class procedure SimpleFileFormPost(const AURL, AFieldName, AFileName: string; const Response: TStream);
    property Terminated: Boolean read FTerminated;
  protected
    { Milliseconds, 0 no limit: for each read and write, and for the connecting }
    property IOTimeout: Integer read FIOTimeout write SetIOTimeout;
    property ConnectTimeout: Integer read FConnectTimeout write FConnectTimeout;
    property RequestHeaders: TStrings read FRequestHeaders write SetRequestHeaders;
    { Before a request what is sent, after it what the server has set: name=value }
    property Cookies: TStrings read GetCookies write SetCookies;
    { The program's to free }
    property RequestBody: TStream read FRequestBody write FRequestBody;
    { '1.1' or '1.0', which keeps no connection }
    property HTTPversion: string read FHTTPVersion write SetHTTPVersion;
    property ResponseHeaders: TStrings read FResponseHeaders;
    property ServerHTTPVersion: string read FServerHTTPVersion;
    property ResponseStatusCode: Integer read FResponseStatusCode;
    property ResponseStatusText: string read FResponseStatusText;
    { Go where the server says (301, 302, 303, 307, 308); False at first }
    property AllowRedirect: Boolean read FAllowRedirect write FAllowRedirect;
    property MaxRedirects: Byte read FMaxRedirects write FMaxRedirects default DefMaxRedirects;
    { 0: any }
    property MaxChunkSize: SizeUInt read FMaxChunkSize write FMaxChunkSize;
    property OnRedirect: TRedirectEvent read FOnRedirect write FOnRedirect;
    property Proxy: TProxyData read GetProxy write SetProxy;
    { Basic authentication; before those in the address, and before an Authorization header }
    property UserName: string read FUserName write FUserName;
    property Password: string read FPassword write FPassword;
    property Connected: Boolean read IsConnected;
    property KeepConnection: Boolean read FKeepConnection write SetKeepConnection;
    { https: the server's certificate must be right (True at first) }
    property VerifySSLCertificate: Boolean read FVerifySSLCertificate write FVerifySSLCertificate default True;
    property OnPassword: TPasswordEvent read FOnPassword write FOnPassword;
    property OnDataReceived: TDataEvent read FOnDataReceived write FOnDataReceived;
    property OnHeaders: TNotifyEvent read FOnHeaders write FOnHeaders;
    { A socket handler of the program's own; nil: the usual one }
    property OnGetSocketHandler: TGetSocketHandlerEvent read FOnGetSocketHandler write FOnGetSocketHandler;
    { The handler that will be used, to set what it has (TSSLSocketHandler.CertCA ...) }
    property AfterSocketHandlerCreate: TSocketHandlerCreatedEvent read FAfterSocketHandlerCreated
      write FAfterSocketHandlerCreated;
  end;

  TFPHTTPClient = class(TFPCustomHTTPClient)
  published
    property KeepConnection;
    property Connected;
    property IOTimeout;
    property ConnectTimeout;
    property RequestHeaders;
    property RequestBody;
    property ResponseHeaders;
    property HTTPversion;
    property ServerHTTPVersion;
    property ResponseStatusCode;
    property ResponseStatusText;
    property Cookies;
    property AllowRedirect;
    property MaxRedirects;
    property OnRedirect;
    property UserName;
    property Password;
    property OnPassword;
    property OnDataReceived;
    property OnHeaders;
    property OnGetSocketHandler;
    property AfterSocketHandlerCreate;
    property VerifySSLCertificate;
    property Proxy;
  end;

  EHTTPClient = class(EHTTP);

{ %XX for what can't stand in a form's value or a query, and back }
function EncodeURLElement(S: string): string;
function DecodeURLElement(const S: string): string;

implementation

uses
  Sockets, SSLSockets;

resourcestring
  SErrInvalidProtocol = 'Invalid protocol : "%s"';
  SErrInvalidHost = 'Invalid host in "%s"';
  SErrReadingSocket = 'Error reading data from socket';
  SErrTimeout = 'The server sent nothing for %d ms';
  SErrInvalidProtocolVersion = 'Invalid protocol version in response: "%s"';
  SErrInvalidStatusCode = 'Invalid response status code: %s';
  SErrUnexpectedResponse = 'Unexpected response status code: %d';
  SErrChunkTooBig = 'Chunk too big: Got %d, maximum allowed size: %d';
  SErrChunkLineEndMissing = 'Chunk line end missing';
  SErrMaxRedirectsReached = 'Maximum allowed redirects reached : %d';
  SErrNoAnswer = 'The server closed the connection without an answer';
  SErrCutOff = 'The connection ended before the whole answer had come';
  SErrProxy = 'The proxy refused to connect to %s: %s';
  SErrProxyHandler = 'https through a proxy needs a TSSLSocketHandler';

const
  CRLF = #13#10;

function EncodeURLElement(S: string): string;
const
  Hex: array[0..15] of Char = '0123456789ABCDEF';
var
  I, N: Integer;
begin
  SetLength(Result, Length(S) * 3);
  N := 0;
  for I := 1 to Length(S) do
    if (S[I] <= ' ') or (S[I] >= #127) or (S[I] in [';', '/', '?', ':', '@', '=', '&', '#', '+', '_', '<', '>', '"',
      '%', '{', '}', '|', '\', '^', '~', '[', ']', '`']) then
    begin
      Result[N + 1] := '%';
      Result[N + 2] := Hex[Ord(S[I]) shr 4];
      Result[N + 3] := Hex[Ord(S[I]) and 15];
      Inc(N, 3);
    end
    else
    begin
      Inc(N);
      Result[N] := S[I];
    end;
  SetLength(Result, N);
end;

function DecodeURLElement(const S: string): string;
var
  I, N, C: Integer;
begin
  SetLength(Result, Length(S));
  N := 0;
  I := 1;
  while I <= Length(S) do
  begin
    if S[I] <> '%' then
    begin
      Inc(N);
      Result[N] := S[I];
    end
    else if I + 2 <= Length(S) then
    begin
      C := StrToIntDef('$' + Copy(S, I + 1, 2), -1);
      if (C >= 0) and (C <= 255) then
      begin
        Inc(N);
        Result[N] := Chr(C);
        Inc(I, 2);
      end;
    end;
    Inc(I);
  end;
  SetLength(Result, N);
end;

{ ---- TProxyData ---- }

function TProxyData.GetProxyHeaders: string;
begin
  Result := '';
  if FUserName <> '' then
    Result := 'Proxy-Authorization: Basic ' + EncodeStringBase64(FUserName + ':' + FPassword);
end;

function TProxyData.GetOwner: TPersistent;
begin
  Result := FHTTPClient;
end;

procedure TProxyData.Assign(Source: TPersistent);
begin
  if Source is TProxyData then
  begin
    FHost := TProxyData(Source).Host;
    FPort := TProxyData(Source).Port;
    FUserName := TProxyData(Source).UserName;
    FPassword := TProxyData(Source).Password;
  end
  else
    inherited Assign(Source);
end;

{ ---- TFPCustomHTTPClient ---- }

constructor TFPCustomHTTPClient.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnectTimeout := 3000;
  FRequestHeaders := TStringList.Create;
  FRequestHeaders.NameValueSeparator := ':';
  FResponseHeaders := TStringList.Create;
  FResponseHeaders.NameValueSeparator := ':';
  FHTTPVersion := '1.1';
  FMaxRedirects := DefMaxRedirects;
  FVerifySSLCertificate := True;
end;

destructor TFPCustomHTTPClient.Destroy;
begin
  if IsConnected then
    DisconnectFromServer;
  FreeAndNil(FProxy);
  FreeAndNil(FCookies);
  FreeAndNil(FWaiting);
  FreeAndNil(FRequestHeaders);
  FreeAndNil(FResponseHeaders);
  inherited Destroy;
end;

procedure TFPCustomHTTPClient.SetRequestHeaders(const AValue: TStrings);
begin
  if AValue <> FRequestHeaders then
    FRequestHeaders.Assign(AValue);
end;

procedure TFPCustomHTTPClient.SetIOTimeout(AValue: Integer);
begin
  FIOTimeout := AValue;
  if FSocket <> nil then
    FSocket.IOTimeout := AValue;
end;

function TFPCustomHTTPClient.GetCookies: TStrings;
begin
  if FCookies = nil then
    FCookies := TStringList.Create;
  Result := FCookies;
end;

procedure TFPCustomHTTPClient.SetCookies(const AValue: TStrings);
begin
  if AValue <> GetCookies then
    FCookies.Assign(AValue);
end;

function TFPCustomHTTPClient.CreateProxyData: TProxyData;
begin
  Result := TProxyData.Create;
end;

function TFPCustomHTTPClient.GetProxy: TProxyData;
begin
  if FProxy = nil then
  begin
    FProxy := CreateProxyData;
    FProxy.FHTTPClient := Self;
  end;
  Result := FProxy;
end;

procedure TFPCustomHTTPClient.SetProxy(AValue: TProxyData);
begin
  if AValue <> FProxy then
    GetProxy.Assign(AValue);
end;

function TFPCustomHTTPClient.ProxyActive: Boolean;
begin
  Result := (FProxy <> nil) and (FProxy.Host <> '') and (FProxy.Port > 0);
end;

procedure TFPCustomHTTPClient.SetHTTPVersion(const AValue: string);
begin
  if FHTTPVersion = AValue then
    Exit;
  FHTTPVersion := AValue;
  if AValue <> '1.1' then
    KeepConnection := False;
end;

procedure TFPCustomHTTPClient.SetKeepConnection(AValue: Boolean);
begin
  if FKeepConnection = AValue then
    Exit;
  FKeepConnection := AValue;
  if AValue then
    HTTPVersion := '1.1'
  else if IsConnected then
    DisconnectFromServer;
  CheckConnectionCloseHeader;
end;

procedure TFPCustomHTTPClient.CheckConnectionCloseHeader;
var
  I: Integer;
begin
  if not FKeepConnection then
    AddHeader('Connection', 'close')
  else if SameText(Trim(GetHeader('Connection')), 'close') then
  begin
    I := IndexOfHeader('Connection');
    FRequestHeaders.Delete(I);
  end;
end;

procedure TFPCustomHTTPClient.Failed(const AText: string);
var
  E: EHTTPClient;
begin
  E := EHTTPClient.Create(AText);
  E.StatusCode := FResponseStatusCode;
  E.StatusText := FResponseStatusText;
  raise E;
end;

procedure TFPCustomHTTPClient.Terminate;
begin
  FTerminated := True;
end;

procedure TFPCustomHTTPClient.DoDataRead;
begin
  if Assigned(FOnDataReceived) then
    FOnDataReceived(Self, FContentLength, FDataRead);
end;

{ ---- Headers }

class function TFPCustomHTTPClient.IndexOfHeader(HTTPHeaders: TStrings; const AHeader: string): Integer;
begin
  Result := HTTPHeaders.Count - 1;
  while (Result >= 0) and not SameText(Copy(HTTPHeaders[Result], 1, Length(AHeader) + 1), AHeader + ':') do
    Dec(Result);
end;

class procedure TFPCustomHTTPClient.AddHeader(HTTPHeaders: TStrings; const AHeader, AValue: string);
var
  I: Integer;
begin
  I := IndexOfHeader(HTTPHeaders, AHeader);
  if I >= 0 then
    HTTPHeaders[I] := AHeader + ': ' + AValue
  else
    HTTPHeaders.Add(AHeader + ': ' + AValue);
end;

class function TFPCustomHTTPClient.GetHeader(HTTPHeaders: TStrings; const AHeader: string): string;
var
  I: Integer;
begin
  Result := '';
  I := IndexOfHeader(HTTPHeaders, AHeader);
  if I >= 0 then
    Result := TrimLeft(Copy(HTTPHeaders[I], Length(AHeader) + 2, MaxInt));
end;

function TFPCustomHTTPClient.IndexOfHeader(const AHeader: string): Integer;
begin
  Result := IndexOfHeader(FRequestHeaders, AHeader);
end;

procedure TFPCustomHTTPClient.AddHeader(const AHeader, AValue: string);
begin
  AddHeader(FRequestHeaders, AHeader, AValue);
end;

function TFPCustomHTTPClient.GetHeader(const AHeader: string): string;
begin
  Result := GetHeader(FRequestHeaders, AHeader);
end;

function TFPCustomHTTPClient.AllowHeader(var AHeader: string): Boolean;
begin
  Result := Pos(':', AHeader) > 0;
end;

{ Is 'close' in the Connection header, a list }
function SaysClose(const Value: string): Boolean;
begin
  Result := Pos(',close,', ',' + StringReplace(LowerCase(Value), ' ', '', [rfReplaceAll]) + ',') > 0;
end;

{ Ours or the server's; HTTP/1.0 closes unless it says otherwise }
function TFPCustomHTTPClient.HasConnectionClose: Boolean;
var
  V: string;
begin
  V := GetHeader(FResponseHeaders, 'Connection');
  Result := SaysClose(GetHeader('Connection')) or SaysClose(V)
    or (FServerHTTPVersion = '1.0') and (Pos('keep-alive', LowerCase(V)) = 0);
end;

{ ---- The connection }

function TFPCustomHTTPClient.IsConnected: Boolean;
begin
  Result := FSocket <> nil;
end;

function TFPCustomHTTPClient.GetSocketHandler(const UseSSL: Boolean): TSocketHandler;
begin
  Result := nil;
  if Assigned(FOnGetSocketHandler) then
    FOnGetSocketHandler(Self, UseSSL, Result);
  if Result = nil then
    if UseSSL then
    begin
      Result := TSSLSocketHandler.GetDefaultHandler;
      TSSLSocketHandler(Result).VerifyPeerCert := FVerifySSLCertificate;
    end
    else
      Result := TSocketHandler.Create;
  if Assigned(FAfterSocketHandlerCreated) then
    FAfterSocketHandlerCreated(Self, Result);
end;

procedure TFPCustomHTTPClient.ConnectToServer(const AHost: string; APort: Integer; UseSSL: Boolean = False);
var
  H: TSocketHandler;
begin
  if IsConnected then
    DisconnectFromServer;
  if APort = 0 then
    if UseSSL then
      APort := 443
    else
      APort := 80;
  H := GetSocketHandler(UseSSL);
  if UseSSL and (FTarget <> '') then
  begin
    if not (H is TSSLSocketHandler) then
    begin
      H.Free;
      Failed(SErrProxyHandler);
    end;
    TSSLSocketHandler(H).PeerName := FTargetHost;
    TSSLSocketHandler(H).BeforeHandshake := @Tunnel;
  end;
  FBuffer := '';
  FBufPos := 1;
  FAnswered := False;
  FSocket := TInetSocket.Create(AHost, APort, H);
  try
    if FIOTimeout <> 0 then
      FSocket.IOTimeout := FIOTimeout;
    FSocket.ConnectTimeout := FConnectTimeout;
    FSocket.Connect;
  except
    FreeAndNil(FSocket);
    raise;
  end;
end;

procedure TFPCustomHTTPClient.ReconnectToServer(const AHost: string; APort: Integer; UseSSL: Boolean = False);
begin
  DisconnectFromServer;
  ConnectToServer(AHost, APort, UseSSL);
end;

procedure TFPCustomHTTPClient.DisconnectFromServer;
begin
  FreeAndNil(FSocket);
  FConnection := '';
end;

{ https through a proxy: ask it for a connection to the server, before the TLS begins }
procedure TFPCustomHTTPClient.Tunnel(Sender: TObject);
var
  H: TSSLSocketHandler;
  S, L: string;
  N, Done, Code: Integer;
  C: Char;
begin
  H := TSSLSocketHandler(Sender);
  S := 'CONNECT ' + FTarget + ' HTTP/1.1' + CRLF + 'Host: ' + FTarget + CRLF;
  L := FProxy.GetProxyHeaders;
  if L <> '' then
    S := S + L + CRLF;
  S := S + CRLF;
  Done := 0;
  while Done < Length(S) do
  begin
    N := H.PlainSend(S[Done + 1], Length(S) - Done);
    if N <= 0 then
      Failed(Format(SErrProxy, [FTarget, SErrCutOff]));
    Inc(Done, N);
  end;
  { (a character at a time: what follows the empty line is the server's TLS) }
  S := '';
  repeat
    if (Length(S) > 65536) or (H.PlainRecv(C, 1) <> 1) then
      Failed(Format(SErrProxy, [FTarget, SErrCutOff]));
    S := S + C;
  until (C = #10) and ((Copy(S, Length(S) - 3, 4) = CRLF + CRLF) or (Copy(S, Length(S) - 1, 2) = #10#10));
  L := Copy(S, 1, Pos(#10, S) - 1);
  Code := ParseStatusLine(Trim(L));
  if Code div 100 <> 2 then
  begin
    FResponseStatusCode := Code;
    Failed(Format(SErrProxy, [FTarget, Trim(IntToStr(Code) + ' ' + FResponseStatusText)]));
  end;
  FResponseStatusText := '';
  FServerHTTPVersion := '';
end;

{ ---- The request }

procedure TFPCustomHTTPClient.ExtractHostPort(AURI: TURI; out AHost: string; out APort: Word);
begin
  FTarget := '';
  FTargetHost := AURI.Host;
  if not ProxyActive then
  begin
    AHost := AURI.Host;
    APort := AURI.Port;
    Exit;
  end;
  AHost := FProxy.Host;
  APort := FProxy.Port;
  if FSecure then
    if AURI.Port <> 0 then
      FTarget := AURI.Host + ':' + IntToStr(AURI.Port)
    else
      FTarget := AURI.Host + ':443';
end;

{ A proxy gets the whole address, but for https it is only the way to the server }
function TFPCustomHTTPClient.GetServerURL(URI: TURI): string;
const
  Hex: array[0..15] of Char = '0123456789ABCDEF';
var
  S: string;
  I: Integer;
begin
  S := URI.Path;
  if (S = '') or (S[1] <> '/') then
    S := '/' + S;
  { (without a document the path is all of it: ParseURI has /wiki/Special:Random so) }
  if (URI.Document <> '') and (S[Length(S)] <> '/') then
    S := S + '/';
  S := S + URI.Document;
  if URI.Params <> '' then
    S := S + '?' + URI.Params;
  if ProxyActive and not FSecure then
  begin
    if URI.Port > 0 then
      S := ':' + IntToStr(URI.Port) + S;
    S := URI.Protocol + '://' + URI.Host + S;
  end;
  { (blanks and the like would end the line's part, or the line) }
  Result := '';
  for I := 1 to Length(S) do
    if (S[I] <= ' ') or (S[I] >= #127) then
      Result := Result + '%' + Hex[Ord(S[I]) shr 4] + Hex[Ord(S[I]) and 15]
    else
      Result := Result + S[I];
end;

procedure TFPCustomHTTPClient.SendRequest(const AMethod: string; URI: TURI);
var
  S, L, User, Pass, M: string;
  I: Integer;
  HasBody, AddLength, Authorized: Boolean;
begin
  M := UpperCase(AMethod);
  S := M + ' ' + GetServerURL(URI) + ' HTTP/' + FHTTPVersion + CRLF;
  User := URI.Username;
  Pass := URI.Password;
  if (FUserName <> '') and not FForeign then
  begin
    User := FUserName;
    Pass := FPassword;
  end;
  Authorized := User <> '';
  if Authorized then
    S := S + 'Authorization: Basic ' + EncodeStringBase64(User + ':' + Pass) + CRLF;
  if ProxyActive and not FSecure then
  begin
    L := FProxy.GetProxyHeaders;
    if L <> '' then
      S := S + L + CRLF;
  end;
  S := S + 'Host: ' + URI.Host;
  if URI.Port <> 0 then
    S := S + ':' + IntToStr(URI.Port);
  S := S + CRLF;
  CheckConnectionCloseHeader;
  HasBody := (FRequestBody <> nil) and not FNoBody;
  AddLength := IndexOfHeader('Content-Length') < 0;
  for I := 0 to FRequestHeaders.Count - 1 do
  begin
    L := FRequestHeaders[I];
    if (Authorized or FForeign) and SameText(Copy(L, 1, 14), 'Authorization:') or FForeign and
      SameText(Copy(L, 1, 7), 'Cookie:') or FNoBody and SameText(Copy(L, 1, 8), 'Content-') then
      Continue;
    if AllowHeader(L) then
      S := S + L + CRLF;
  end;
  if HasBody and AddLength then
    S := S + 'Content-Length: ' + IntToStr(FRequestBody.Size) + CRLF
  else if AddLength and ((M = 'POST') or (M = 'PUT')) then
    S := S + 'Content-Length: 0' + CRLF;
  if (FCookies <> nil) and (FCookies.Count > 0) then
  begin
    L := 'Cookie: ' + FCookies[0];
    for I := 1 to FCookies.Count - 1 do
      L := L + '; ' + FCookies[I];
    if AllowHeader(L) then
      S := S + L + CRLF;
  end;
  S := S + CRLF;
  if not Terminated then
    FSocket.WriteBuffer(S[1], Length(S));
  if HasBody and not Terminated and (FRequestBody.Size > 0) then
  begin
    FRequestBody.Position := 0;
    FSocket.CopyFrom(FRequestBody, FRequestBody.Size);
  end;
end;

{ ---- The answer }

{ The next piece of the connection into FBuffer: False at its end }
function TFPCustomHTTPClient.FillBuffer: Boolean;
var
  N: Integer;
  S: string;
begin
  Result := False;
  FBufPos := 1;
  FBuffer := '';
  if Terminated then
    Exit;
  SetLength(FBuffer, ReadBufLen);
  N := FSocket.Read(FBuffer[1], ReadBufLen);
  if N < 0 then
  begin
    FBuffer := '';
    S := SErrReadingSocket;
    { (what a socket's read time limit gives) }
    if (FIOTimeout > 0) and (FSocket.LastError = {$IFDEF WINDOWS} 10060 {$ELSE} EsockEWOULDBLOCK {$ENDIF}) then
      S := Format(SErrTimeout, [FIOTimeout])
    else
    if (FSocket.Handler is TSSLSocketHandler) and (TSSLSocketHandler(FSocket.Handler).SSLLastErrorString <> '') then
      S := S + '. ' + TSSLSocketHandler(FSocket.Handler).SSLLastErrorString;
    Failed(S);
  end;
  SetLength(FBuffer, N);
  Result := N > 0;
  if Result then
    FAnswered := True;
end;

{ A line, without its end (CR LF, or LF alone): False the connection ended first }
function TFPCustomHTTPClient.ReadString(out S: string): Boolean;
var
  P: Integer;
begin
  S := '';
  Result := False;
  repeat
    if FBufPos > Length(FBuffer) then
    begin
      if not FillBuffer then
        Exit;
      Inc(FDataRead, Length(FBuffer));
      DoDataRead;
    end;
    P := FBufPos;
    while (P <= Length(FBuffer)) and (FBuffer[P] <> #10) do
      Inc(P);
    S := S + Copy(FBuffer, FBufPos, P - FBufPos);
    Result := P <= Length(FBuffer);
    FBufPos := P + 1;
  until Result or Terminated;
  if Result and (S <> '') and (S[Length(S)] = #13) then
    SetLength(S, Length(S) - 1);
end;

function NextWord(var S: string): string;
var
  P: Integer;
begin
  S := TrimLeft(S);
  P := 1;
  while (P <= Length(S)) and not (S[P] in [' ', #9]) do
    Inc(P);
  Result := Copy(S, 1, P - 1);
  System.Delete(S, 1, P);
end;

function TFPCustomHTTPClient.ParseStatusLine(AStatusLine: string): Integer;
var
  S: string;
begin
  S := UpperCase(NextWord(AStatusLine));
  if Copy(S, 1, 5) <> 'HTTP/' then
    raise EHTTPClient.CreateFmt(SErrInvalidProtocolVersion, [S]);
  FServerHTTPVersion := Copy(S, 6, MaxInt);
  S := NextWord(AStatusLine);
  Result := StrToIntDef(S, -1);
  if Result = -1 then
    raise EHTTPClient.CreateFmt(SErrInvalidStatusCode, [S]);
  FResponseStatusText := AStatusLine;
end;

function CookieName(const S: string): string;
var
  P: Integer;
begin
  P := Pos('=', S);
  if P = 0 then
    P := Length(S) + 1;
  Result := Copy(S, 1, P - 1);
end;

{ In place of the one with its name }
procedure PutCookie(List: TStrings; const Cookie: string);
var
  I: Integer;
begin
  for I := 0 to List.Count - 1 do
    if CookieName(List[I]) = CookieName(Cookie) then
    begin
      List[I] := Cookie;
      Exit;
    end;
  List.Add(Cookie);
end;

{ The status line and the headers: the status, 0 nothing came }
function TFPCustomHTTPClient.ReadResponseHeaders: Integer;
var
  S: string;
  P: Integer;
begin
  repeat
    FResponseHeaders.Clear;
    if not ReadString(S) then
      Exit(0);
    Result := ParseStatusLine(S);
    repeat
      if not ReadString(S) then
      begin
        if not Terminated then
          Failed(SErrCutOff);
        Break;
      end;
      if S <> '' then
        FResponseHeaders.Add(S);
    until S = '';
    { (100, 103: the answer itself is still to come) }
  until (Result div 100 <> 1) or (Result = 101) or Terminated;
  if FCookies <> nil then
    FCookies.Clear;
  for P := 0 to FResponseHeaders.Count - 1 do
    if SameText(Copy(FResponseHeaders[P], 1, 11), 'Set-Cookie:') then
    begin
      S := Copy(FResponseHeaders[P], 12, MaxInt) + ';';
      S := Trim(Copy(S, 1, Pos(';', S) - 1));
      if S <> '' then
        PutCookie(Cookies, S);
    end;
  if Assigned(FOnHeaders) and not Terminated then
    FOnHeaders(Self);
end;

function TFPCustomHTTPClient.CheckResponseCode(ACode: Integer; const AllowedResponseCodes: array of Integer): Boolean;
var
  I: Integer;
begin
  Result := (Length(AllowedResponseCodes) = 0) or FAllowRedirect and IsRedirect(ACode)
    or (ACode = 401) and Assigned(FOnPassword);
  for I := 0 to High(AllowedResponseCodes) do
    if AllowedResponseCodes[I] = ACode then
      Result := True;
end;

{ -1: it doesn't say }
function TFPCustomHTTPClient.CheckContentLength: Int64;
begin
  Result := StrToInt64Def(Trim(GetHeader(FResponseHeaders, 'Content-Length')), -1);
  if Result < 0 then
    Result := -1;
  FContentLength := Result;
end;

function TFPCustomHTTPClient.CheckTransferEncoding: string;
begin
  Result := LowerCase(Trim(GetHeader(FResponseHeaders, 'Transfer-Encoding')));
end;

function TFPCustomHTTPClient.NoContentAllowed(ACode: Integer): Boolean;
begin
  Result := (ACode div 100 = 1) or (ACode = 204) or (ACode = 304);
end;

{ The content: in chunks, or as long as Content-Length says, or until the connection ends }
procedure TFPCustomHTTPClient.ReadBody(Stream: TStream);

  { Count bytes (-1: all there are) to Stream }
  procedure Take(Count: Int64);
  var
    N: Integer;
  begin
    while (Count <> 0) and not Terminated do
    begin
      if FBufPos > Length(FBuffer) then
        if not FillBuffer then
        begin
          if (Count > 0) and not Terminated then
            Failed(SErrCutOff);
          Exit;
        end;
      N := Length(FBuffer) - FBufPos + 1;
      if (Count > 0) and (N > Count) then
        N := Count;
      if Stream <> nil then
        Stream.WriteBuffer(FBuffer[FBufPos], N);
      Inc(FBufPos, N);
      Inc(FDataRead, N);
      if Count > 0 then
        Dec(Count, N);
      DoDataRead;
    end;
  end;

  { (ReadString counts what it reads, and the content's place is to be counted) }
  function Line: string;
  var
    At: Int64;
    Told: TDataEvent;
    Ok: Boolean;
  begin
    At := FDataRead;
    Told := FOnDataReceived;
    FOnDataReceived := nil;
    try
      Ok := ReadString(Result);
    finally
      FOnDataReceived := Told;
      FDataRead := At;
    end;
    if not Ok and not Terminated then
      Failed(SErrCutOff);
  end;

var
  S: string;
  I: Integer;
  Size, D: QWord;
begin
  FDataRead := 0;
  FContentLength := -1;
  if Pos('chunked', CheckTransferEncoding) = 0 then
  begin
    Take(CheckContentLength);
    Exit;
  end;
  repeat
    { the size in hexadecimal, then maybe a ';' and more }
    S := Trim(Line);
    if Terminated then
      Exit;
    Size := 0;
    I := 1;
    while (I <= Length(S)) and (S[I] in ['0'..'9', 'a'..'f', 'A'..'F']) do
    begin
      D := StrToInt('$' + S[I]);
      if Size > QWord(High(Int64)) div 16 - 1 then
        Failed(Format(SErrChunkTooBig, [High(Int64), High(Int64) div 16]));
      Size := Size * 16 + D;
      if (FMaxChunkSize > 0) and (Size > FMaxChunkSize) then
        Failed(Format(SErrChunkTooBig, [Int64(Size), Int64(FMaxChunkSize)]));
      Inc(I);
    end;
    if (I = 1) or (I <= Length(S)) and not (S[I] in [';', ' ', #9]) then
      Failed(SErrChunkLineEndMissing);
    if Size > 0 then
    begin
      Take(Size);
      if (Line <> '') and not Terminated then
        Failed(SErrChunkLineEndMissing);
    end;
  until (Size = 0) or Terminated;
  { headers may follow, then an empty line }
  while not Terminated do
    if Line = '' then
      Break;
end;

function TFPCustomHTTPClient.ReadResponse(Stream: TStream; const AllowedResponseCodes: array of Integer;
  HeadersOnly: Boolean = False): Boolean;
begin
  FDataRead := 0;
  FContentLength := 0;
  FResponseStatusCode := ReadResponseHeaders;
  Result := FResponseStatusCode > 0;
  if not Result then
    Exit;
  if not CheckResponseCode(FResponseStatusCode, AllowedResponseCodes) then
    Failed(Format(SErrUnexpectedResponse, [FResponseStatusCode]));
  if HeadersOnly or Terminated or NoContentAllowed(FResponseStatusCode) then
    Exit;
  if FAllowRedirect and IsRedirect(FResponseStatusCode) then
    Stream := nil
  else if (FResponseStatusCode = 401) and Assigned(FOnPassword) then
  begin
    FreeAndNil(FWaiting);
    FWaiting := TMemoryStream.Create;
    Stream := FWaiting;
  end;
  { (a redirect's page is of no use; it is read when the connection is to stay) }
  if (Stream <> nil) or FKeepConnection and not HasConnectionClose then
    ReadBody(Stream);
end;

procedure TFPCustomHTTPClient.ResetResponse;
begin
  FResponseStatusCode := 0;
  FResponseStatusText := '';
  FResponseHeaders.Clear;
  FServerHTTPVersion := '';
end;

{ ---- Requests }

procedure TFPCustomHTTPClient.DoNormalRequest(const AURI: TURI; const AMethod: string; AStream: TStream;
  const AAllowedResponseCodes: array of Integer; AHeadersOnly, AIsHttps: Boolean);
var
  H: string;
  P: Word;
begin
  ExtractHostPort(AURI, H, P);
  ConnectToServer(H, P, AIsHttps);
  try
    SendRequest(AMethod, AURI);
    if not Terminated then
      if not ReadResponse(AStream, AAllowedResponseCodes, AHeadersOnly) and not Terminated then
        Failed(SErrNoAnswer);
  finally
    DisconnectFromServer;
  end;
end;

procedure TFPCustomHTTPClient.DoKeepConnectionRequest(const AURI: TURI; const AMethod: string; AStream: TStream;
  const AAllowedResponseCodes: array of Integer; AHeadersOnly, AIsHttps: Boolean);
var
  H, Whom: string;
  P: Word;
  Old, Ok: Boolean;
begin
  ExtractHostPort(AURI, H, P);
  Whom := Format('%s:%d %s %d', [LowerCase(H), P, LowerCase(FTarget), Ord(AIsHttps)]);
  if IsConnected and (FConnection <> Whom) then
    DisconnectFromServer;
  Old := IsConnected;
  Ok := False;
  try
    repeat
      if not IsConnected then
      begin
        ConnectToServer(H, P, AIsHttps);
        FConnection := Whom;
      end;
      FAnswered := False;
      try
        SendRequest(AMethod, AURI);
        if Terminated then
          Exit;
        Ok := ReadResponse(AStream, AAllowedResponseCodes, AHeadersOnly);
        if not Ok and not Old and not Terminated then
          Failed(SErrNoAnswer);
      except
        { (the server may have closed a connection that was idle: then once more, on a new one) }
        if not Old or FAnswered or Terminated then
          raise;
      end;
      if not Ok then
        DisconnectFromServer;
      Old := False;
    until Ok or Terminated;
    { (a body that only the connection's end ends) }
    if not Terminated and not HasConnectionClose and (AHeadersOnly or NoContentAllowed(FResponseStatusCode) or
      (CheckTransferEncoding <> '') or (CheckContentLength >= 0)) then
      Whom := '';
  finally
    if Whom <> '' then
      DisconnectFromServer;
  end;
end;

procedure TFPCustomHTTPClient.DoMethod(const AMethod, AURL: string; Stream: TStream;
  const AllowedResponseCodes: array of Integer);
var
  U: TURI;
  P: string;
  I: Integer;
  HeadersOnly: Boolean;
begin
  ResetResponse;
  U := ParseURI(AURL, False);
  P := LowerCase(U.Protocol);
  if (P <> 'http') and (P <> 'https') then
    raise EHTTPClient.CreateFmt(SErrInvalidProtocol, [U.Protocol]);
  if U.Host = '' then
    raise EHTTPClient.CreateFmt(SErrInvalidHost, [AURL]);
  for I := 1 to Length(U.Host) do
    if U.Host[I] <= ' ' then
      raise EHTTPClient.CreateFmt(SErrInvalidHost, [AURL]);
  FSecure := P = 'https';
  HeadersOnly := SameText(AMethod, 'HEAD');
  if FKeepConnection then
    DoKeepConnectionRequest(U, AMethod, Stream, AllowedResponseCodes, HeadersOnly, FSecure)
  else
    DoNormalRequest(U, AMethod, Stream, AllowedResponseCodes, HeadersOnly, FSecure);
end;

{ May what was meant for Old be told to New? }
function SameServer(const Old, New: string): Boolean;
var
  A, B: TURI;
begin
  A := ParseURI(Old, False);
  B := ParseURI(New, False);
  Result := SameText(A.Host, B.Host);
  if Result then
    if SameText(A.Protocol, B.Protocol) then
      Result := A.Port = B.Port
    else
      Result := SameText(B.Protocol, 'https') and (A.Port = 0) and (B.Port = 0);
end;

procedure TFPCustomHTTPClient.HTTPMethod(const AMethod, AURL: string; Stream: TStream;
  const AllowedResponseCodes: array of Integer);
var
  Method, Url, Next, Whole: string;
  Count, I: Integer;
  Again: Boolean;
  ToSend, Received: TStringList;
begin
  FTerminated := False;
  FForeign := False;
  FNoBody := False;
  Method := AMethod;
  Url := AURL;
  Count := 0;
  ToSend := TStringList.Create;
  Received := TStringList.Create;
  try
    if FCookies <> nil then
      ToSend.Assign(FCookies);
    repeat
      if ToSend.Count > 0 then
        Cookies.Assign(ToSend)
      else if FCookies <> nil then
        FCookies.Clear;
      DoMethod(Method, Url, Stream, AllowedResponseCodes);
      Again := False;
      if FCookies <> nil then
        for I := 0 to FCookies.Count - 1 do
        begin
          PutCookie(ToSend, FCookies[I]);
          PutCookie(Received, FCookies[I]);
        end;
      if Terminated then
        Break;
      if FAllowRedirect and IsRedirect(FResponseStatusCode) then
      begin
        Next := Trim(GetHeader(FResponseHeaders, 'Location'));
        if Next = '' then
          Break;
        Inc(Count);
        if Count > FMaxRedirects then
          Failed(Format(SErrMaxRedirectsReached, [Count]));
        if Assigned(FOnRedirect) then
          FOnRedirect(Self, Url, Next);
        if Next = '' then
          Break;
        if not IsAbsoluteURI(Next) and ResolveRelativeURI(Url, Next, Whole) then
          Next := Whole;
        if RedirectForcesGET(FResponseStatusCode) and not SameText(Method, 'HEAD') then
        begin
          Method := 'GET';
          FNoBody := True;
        end;
        if not SameServer(Url, Next) then
        begin
          FForeign := True;
          ToSend.Clear;
          Received.Clear;
        end;
        Url := Next;
        Again := True;
      end
      else if (FResponseStatusCode = 401) and Assigned(FOnPassword) then
      begin
        FOnPassword(Self, Again);
        if not Again and (FWaiting <> nil) and (Stream <> nil) then
          Stream.CopyFrom(FWaiting, 0);
        FreeAndNil(FWaiting);
      end;
    until not Again or Terminated;
    if (Received.Count > 0) or (FCookies <> nil) then
      Cookies.Assign(Received);
  finally
    ToSend.Free;
    Received.Free;
    FForeign := False;
    FNoBody := False;
  end;
end;

class function TFPCustomHTTPClient.IsRedirect(ACode: Integer): Boolean;
begin
  Result := (ACode = 301) or (ACode = 302) or (ACode = 303) or (ACode = 307) or (ACode = 308);
end;

class function TFPCustomHTTPClient.RedirectForcesGET(ACode: Integer): Boolean;
begin
  Result := ACode = 303;
end;

procedure TFPCustomHTTPClient.ToFile(const AMethod, AURL, LocalFileName: string;
  const AllowedResponseCodes: array of Integer);
var
  F: TFileStream;
begin
  F := TFileStream.Create(LocalFileName, fmCreate);
  try
    HTTPMethod(AMethod, AURL, F, AllowedResponseCodes);
  finally
    F.Free;
  end;
end;

function TFPCustomHTTPClient.ToRaw(const AMethod, AURL: string; const AllowedResponseCodes: array of Integer):
  RawByteString;
var
  S: TRawByteStringStream;
begin
  S := TRawByteStringStream.Create;
  try
    HTTPMethod(AMethod, AURL, S, AllowedResponseCodes);
    Result := S.DataString;
  finally
    S.Free;
  end;
end;

procedure TFPCustomHTTPClient.Get(const AURL: string; const Response: TStream);
begin
  HTTPMethod('GET', AURL, Response, [200]);
end;

procedure TFPCustomHTTPClient.Get(const AURL: string; const LocalFileName: string);
begin
  ToFile('GET', AURL, LocalFileName, [200]);
end;

procedure TFPCustomHTTPClient.Get(const AURL: string; Response: TStrings);
begin
  Response.Text := ToRaw('GET', AURL, [200]);
end;

function TFPCustomHTTPClient.Get(const AURL: string): RawByteString;
begin
  Result := ToRaw('GET', AURL, [200]);
end;

class procedure TFPCustomHTTPClient.SimpleGet(const AURL: string; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Get(AURL, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleGet(const AURL: string; const LocalFileName: string);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Get(AURL, LocalFileName);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleGet(const AURL: string; Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Get(AURL, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimpleGet(const AURL: string): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.Get(AURL);
  finally
    C.Free;
  end;
end;

procedure TFPCustomHTTPClient.Post(const URL: string; const Response: TStream);
begin
  HTTPMethod('POST', URL, Response, []);
end;

procedure TFPCustomHTTPClient.Post(const URL: string; const LocalFileName: string);
begin
  ToFile('POST', URL, LocalFileName, []);
end;

procedure TFPCustomHTTPClient.Post(const URL: string; Response: TStrings);
begin
  Response.Text := ToRaw('POST', URL, []);
end;

function TFPCustomHTTPClient.Post(const URL: string): RawByteString;
begin
  Result := ToRaw('POST', URL, []);
end;

class procedure TFPCustomHTTPClient.SimplePost(const URL: string; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Post(URL, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimplePost(const URL: string; const LocalFileName: string);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Post(URL, LocalFileName);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimplePost(const URL: string; Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Post(URL, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimplePost(const URL: string): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.Post(URL);
  finally
    C.Free;
  end;
end;

procedure TFPCustomHTTPClient.Put(const URL: string; const Response: TStream);
begin
  HTTPMethod('PUT', URL, Response, []);
end;

procedure TFPCustomHTTPClient.Put(const URL: string; const LocalFileName: string);
begin
  ToFile('PUT', URL, LocalFileName, []);
end;

procedure TFPCustomHTTPClient.Put(const URL: string; Response: TStrings);
begin
  Response.Text := ToRaw('PUT', URL, []);
end;

function TFPCustomHTTPClient.Put(const URL: string): RawByteString;
begin
  Result := ToRaw('PUT', URL, []);
end;

class procedure TFPCustomHTTPClient.SimplePut(const URL: string; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Put(URL, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimplePut(const URL: string; const LocalFileName: string);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Put(URL, LocalFileName);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimplePut(const URL: string; Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Put(URL, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimplePut(const URL: string): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.Put(URL);
  finally
    C.Free;
  end;
end;

procedure TFPCustomHTTPClient.Delete(const URL: string; const Response: TStream);
begin
  HTTPMethod('DELETE', URL, Response, []);
end;

procedure TFPCustomHTTPClient.Delete(const URL: string; const LocalFileName: string);
begin
  ToFile('DELETE', URL, LocalFileName, []);
end;

procedure TFPCustomHTTPClient.Delete(const URL: string; Response: TStrings);
begin
  Response.Text := ToRaw('DELETE', URL, []);
end;

function TFPCustomHTTPClient.Delete(const URL: string): RawByteString;
begin
  Result := ToRaw('DELETE', URL, []);
end;

class procedure TFPCustomHTTPClient.SimpleDelete(const URL: string; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Delete(URL, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleDelete(const URL: string; const LocalFileName: string);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Delete(URL, LocalFileName);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleDelete(const URL: string; Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Delete(URL, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimpleDelete(const URL: string): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.Delete(URL);
  finally
    C.Free;
  end;
end;

procedure TFPCustomHTTPClient.Options(const URL: string; const Response: TStream);
begin
  HTTPMethod('OPTIONS', URL, Response, []);
end;

procedure TFPCustomHTTPClient.Options(const URL: string; const LocalFileName: string);
begin
  ToFile('OPTIONS', URL, LocalFileName, []);
end;

procedure TFPCustomHTTPClient.Options(const URL: string; Response: TStrings);
begin
  Response.Text := ToRaw('OPTIONS', URL, []);
end;

function TFPCustomHTTPClient.Options(const URL: string): RawByteString;
begin
  Result := ToRaw('OPTIONS', URL, []);
end;

class procedure TFPCustomHTTPClient.SimpleOptions(const URL: string; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Options(URL, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleOptions(const URL: string; const LocalFileName: string);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Options(URL, LocalFileName);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleOptions(const URL: string; Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.Options(URL, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimpleOptions(const URL: string): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.Options(URL);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.Head(AURL: string; Headers: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.HTTPMethod('HEAD', AURL, nil, [200]);
    Headers.Assign(C.ResponseHeaders);
  finally
    C.Free;
  end;
end;

{ ---- Forms }

function TFPCustomHTTPClient.EncodeForm(FormData: TStrings): RawByteString;
var
  I: Integer;
  N, V: string;
begin
  Result := '';
  for I := 0 to FormData.Count - 1 do
  begin
    FormData.GetNameValue(I, N, V);
    if I > 0 then
      Result := Result + '&';
    Result := Result + EncodeURLElement(N) + '=' + EncodeURLElement(V);
  end;
end;

procedure TFPCustomHTTPClient.FormPost(const URL: string; const FormData: RawByteString; const Response: TStream);
var
  Body: TRawByteStringStream;
begin
  Body := TRawByteStringStream.Create(FormData);
  RequestBody := Body;
  try
    AddHeader('Content-Type', 'application/x-www-form-urlencoded');
    Post(URL, Response);
  finally
    RequestBody := nil;
    Body.Free;
  end;
end;

procedure TFPCustomHTTPClient.FormPost(const URL: string; FormData: TStrings; const Response: TStream);
var
  Body: TRawByteStringStream;
begin
  Body := TRawByteStringStream.Create(EncodeForm(FormData));
  RequestBody := Body;
  try
    AddHeader('Content-Type', 'application/x-www-form-urlencoded');
    Post(URL, Response);
  finally
    RequestBody := nil;
    Body.Free;
  end;
end;

procedure TFPCustomHTTPClient.FormPost(const URL: string; const FormData: RawByteString; const Response: TStrings);
begin
  Response.Text := FormPost(URL, FormData);
end;

procedure TFPCustomHTTPClient.FormPost(const URL: string; FormData: TStrings; const Response: TStrings);
begin
  Response.Text := FormPost(URL, FormData);
end;

function TFPCustomHTTPClient.FormPost(const URL: string; const FormData: RawByteString): RawByteString;
var
  S: TRawByteStringStream;
begin
  S := TRawByteStringStream.Create;
  try
    FormPost(URL, FormData, S);
    Result := S.DataString;
  finally
    S.Free;
  end;
end;

function TFPCustomHTTPClient.FormPost(const URL: string; FormData: TStrings): RawByteString;
var
  S: TRawByteStringStream;
begin
  S := TRawByteStringStream.Create;
  try
    FormPost(URL, FormData, S);
    Result := S.DataString;
  finally
    S.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleFormPost(const URL: string; const FormData: RawByteString; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.FormPost(URL, FormData, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleFormPost(const URL: string; FormData: TStrings; const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.FormPost(URL, FormData, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleFormPost(const URL: string; const FormData: RawByteString; const Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.FormPost(URL, FormData, Response);
  finally
    C.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleFormPost(const URL: string; FormData: TStrings; const Response: TStrings);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.FormPost(URL, FormData, Response);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimpleFormPost(const URL: string; const FormData: RawByteString): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.FormPost(URL, FormData);
  finally
    C.Free;
  end;
end;

class function TFPCustomHTTPClient.SimpleFormPost(const URL: string; FormData: TStrings): RawByteString;
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    Result := C.FormPost(URL, FormData);
  finally
    C.Free;
  end;
end;

procedure TFPCustomHTTPClient.FileFormPost(const AURL, AFieldName, AFileName: string; const Response: TStream);
begin
  FileFormPost(AURL, nil, AFieldName, AFileName, Response);
end;

procedure TFPCustomHTTPClient.FileFormPost(const AURL: string; FormData: TStrings; AFieldName, AFileName: string;
  const Response: TStream);
var
  F: TFileStream;
begin
  F := TFileStream.Create(AFileName, fmOpenRead or fmShareDenyWrite);
  try
    StreamFormPost(AURL, FormData, AFieldName, ExtractFileName(AFileName), F, Response);
  finally
    F.Free;
  end;
end;

procedure TFPCustomHTTPClient.StreamFormPost(const AURL, AFieldName, AFileName: string; const AStream: TStream;
  const Response: TStream);
begin
  StreamFormPost(AURL, nil, AFieldName, AFileName, AStream, Response);
end;

{ A name in a part's header: a quote or a line's end would end it (as browsers write them) }
function QuotedName(const S: string): string;
begin
  Result := StringReplace(S, '"', '%22', [rfReplaceAll]);
  Result := StringReplace(Result, #13, '%0D', [rfReplaceAll]);
  Result := StringReplace(Result, #10, '%0A', [rfReplaceAll]);
end;

procedure TFPCustomHTTPClient.StreamFormPost(const AURL: string; FormData: TStrings; const AFieldName,
  AFileName: string; const AStream: TStream; const Response: TStream);
var
  Body: TRawByteStringStream;
  Sep, N, V: string;
  I: Integer;
begin
  Sep := Format('%.8x_multipart_boundary', [Random($FFFFFF)]);
  AddHeader('Content-Type', 'multipart/form-data; boundary=' + Sep);
  Body := TRawByteStringStream.Create;
  try
    if FormData <> nil then
      for I := 0 to FormData.Count - 1 do
      begin
        FormData.GetNameValue(I, N, V);
        Body.WriteString('--' + Sep + CRLF + 'Content-Disposition: form-data; name="' + QuotedName(N) + '"' + CRLF +
          CRLF + V + CRLF);
      end;
    Body.WriteString('--' + Sep + CRLF + 'Content-Disposition: form-data; name="' + QuotedName(AFieldName) +
      '"; filename="' + QuotedName(ExtractFileName(AFileName)) + '"' + CRLF +
      'Content-Type: application/octet-stream' + CRLF + CRLF);
    AStream.Position := 0;
    if AStream.Size > 0 then
      Body.CopyFrom(AStream, AStream.Size);
    Body.WriteString(CRLF + '--' + Sep + '--' + CRLF);
    RequestBody := Body;
    Post(AURL, Response);
  finally
    RequestBody := nil;
    Body.Free;
  end;
end;

class procedure TFPCustomHTTPClient.SimpleFileFormPost(const AURL, AFieldName, AFileName: string;
  const Response: TStream);
var
  C: TFPCustomHTTPClient;
begin
  C := Self.Create(nil);
  try
    C.FileFormPost(AURL, AFieldName, AFileName, Response);
  finally
    C.Free;
  end;
end;

end.
