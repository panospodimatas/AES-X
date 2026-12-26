unit sslsockets;

{ gxPascal's RTL: Free Pascal's SSLSockets unit -- TLS for SSockets: give a TInetSocket a TSSLSocketHandler, and what
  goes through it is encrypted.

    S := TInetSocket.Create('example.com', 443, TSSLSocketHandler.GetDefaultHandler);
    S.Connect;

  Windows: Windows's own TLS (Schannel). Linux, BSD, GemX: the system's OpenSSL, loaded when it is first needed. So
  one handler does all of it, and no program needs OpenSSLSockets in its uses (that unit is there for those that have
  it).

  Not as Free Pascal's: the server's certificate is checked (VerifyPeerCert is True): it must be valid, for this host,
  and from an issuer the system trusts, or one in CertificateData.CertCA or TrustedCertificate; and a connection that
  fails says why (ESSLSocketError). OnVerifyCertificate gets what the check found and may decide otherwise.

  The client's side only: Accept fails, and so does a certificate of the client's own (Certificate, PrivateKey, PFX).
  Not on the web and the Atari, which have no sockets. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, Sockets, SSockets, SSLBase;

type
  ESSLSocketError = class(ESocketError);
  TSSLSocketHandler = class;
  TVerifyCertificateEvent = procedure(Sender: TObject; var Allow: Boolean) of object;
  TSSLSocketHandlerClass = class of TSSLSocketHandler;

  TSSLSocketHandler = class(TSocketHandler)
  private
    FTls: Pointer;
    FCertificateData: TCertificateData;
    FVerifyPeerCert: Boolean;
    FOnVerifyCertificate: TVerifyCertificateEvent;
    FBeforeHandshake: TNotifyEvent;
    FSSLType: TSSLType;
    FSSLActive: Boolean;
    FSendHostAsSNI: Boolean;
    FPeerName: string;
    FErrorString: string;
    function GetSSLData(AIndex: Integer): TSSLData;
    procedure SetSSLData(AIndex: Integer; AValue: TSSLData);
    function GetString(AIndex: Integer): string;
    procedure SetString(AIndex: Integer; AValue: string);
    procedure SetCertificateData(AValue: TCertificateData);
    procedure Trust(AData: TSSLData);
    procedure Failed(const AText: string);
    function HostOfPeer: string;
    procedure KeepError;
    procedure Done;
  protected
    { The certificate's check, and OnVerifyCertificate: is it accepted? }
    function DoVerifyCert: Boolean; virtual;
    procedure SetSSLActive(AValue: Boolean);
  public
    constructor Create; override;
    destructor Destroy; override;
    class procedure SetDefaultHandlerClass(AClass: TSSLSocketHandlerClass);
    class function GetDefaultHandlerClass: TSSLSocketHandlerClass;
    class function GetDefaultHandler: TSSLSocketHandler;
    function CreateCertificateData: TCertificateData; virtual;
    function Connect: Boolean; override;
    function Accept: Boolean; override;
    function Close: Boolean; override;
    function Shutdown(BiDirectional: Boolean): Boolean; override;
    function Recv(const Buffer; Count: Integer): Integer; override;
    function Send(const Buffer; Count: Integer): Integer; override;
    { Past the TLS, before it has begun (in BeforeHandshake) }
    function PlainRecv(const Buffer; Count: Integer): Integer;
    function PlainSend(const Buffer; Count: Integer): Integer;
    { Decrypted and waiting }
    function BytesAvailable: Integer; override;
    property SSLActive: Boolean read FSSLActive;
    { What went wrong last: the system's number and the words }
    function SSLLastError: Integer;
    property SSLLastErrorString: string read FErrorString;
    { 'TLSv1.3' }
    function SSLProtocol: string;
    { The name the certificate must be for; '': the socket's Host }
    property PeerName: string read FPeerName write FPeerName;
    { Connected, and TLS not begun: what goes through Socket now is plain (a proxy's CONNECT) }
    property BeforeHandshake: TNotifyEvent read FBeforeHandshake write FBeforeHandshake;
  published
    property SSLType: TSSLType read FSSLType write FSSLType;
    property VerifyPeerCert: Boolean read FVerifyPeerCert write FVerifyPeerCert;
    property SendHostAsSNI: Boolean read FSendHostAsSNI write FSendHostAsSNI;
    property CertificateData: TCertificateData read FCertificateData write SetCertificateData;
    property KeyPassword: string index 0 read GetString write SetString;
    property CipherList: string index 1 read GetString write SetString;
    property RemoteHostName: string index 2 read GetString write SetString;
    property Certificate: TSSLData index 0 read GetSSLData write SetSSLData;
    property TrustedCertificate: TSSLData index 1 read GetSSLData write SetSSLData;
    property PrivateKey: TSSLData index 2 read GetSSLData write SetSSLData;
    property PFX: TSSLData index 3 read GetSSLData write SetSSLData;
    property CertCA: TSSLData index 4 read GetSSLData write SetSSLData;
    property OnVerifyCertificate: TVerifyCertificateEvent read FOnVerifyCertificate write FOnVerifyCertificate;
  end;

implementation

resourcestring
  SErrClientOnly = 'TLS for servers, and certificates of the client''s own, are not supported';
  SErrConnectReason = 'Connect to %s failed. %s';
  SErrRefused = 'The server''s certificate was refused';

function np_tls_new: Pointer; external;
procedure np_tls_free(T: Pointer); external;
procedure np_tls_host(T: Pointer; const Host: AnsiString; Sni: LongInt); external;
procedure np_tls_ciphers(T: Pointer; const List: AnsiString); external;
procedure np_tls_version(T: Pointer; Least, Most: LongInt); external;
function np_tls_trust(T: Pointer; Data: Pointer; Len: LongInt): LongInt; external;
function np_tls_connect(T: Pointer; Sock: LongInt): LongInt; external;
function np_tls_verified(T: Pointer): LongInt; external;
function np_tls_recv(T, Buf: Pointer; Len: LongInt): LongInt; external;
function np_tls_send(T, Buf: Pointer; Len: LongInt): LongInt; external;
function np_tls_avail(T: Pointer): LongInt; external;
function np_tls_close(T: Pointer): LongInt; external;
function np_tls_code(T: Pointer): LongInt; external;
function np_tls_error(T: Pointer): AnsiString; external;
function np_tls_protocol(T: Pointer): AnsiString; external;

var
  DefaultHandlerClass: TSSLSocketHandlerClass = nil;

constructor TSSLSocketHandler.Create;
begin
  inherited Create;
  FVerifyPeerCert := True;
  FSendHostAsSNI := True;
  FCertificateData := CreateCertificateData;
end;

destructor TSSLSocketHandler.Destroy;
begin
  Done;
  FreeAndNil(FCertificateData);
  inherited Destroy;
end;

class procedure TSSLSocketHandler.SetDefaultHandlerClass(AClass: TSSLSocketHandlerClass);
begin
  DefaultHandlerClass := AClass;
end;

class function TSSLSocketHandler.GetDefaultHandlerClass: TSSLSocketHandlerClass;
begin
  Result := DefaultHandlerClass;
  if Result = nil then
    Result := TSSLSocketHandler;
end;

class function TSSLSocketHandler.GetDefaultHandler: TSSLSocketHandler;
begin
  Result := GetDefaultHandlerClass.Create;
end;

function TSSLSocketHandler.CreateCertificateData: TCertificateData;
begin
  Result := TCertificateData.Create;
end;

procedure TSSLSocketHandler.SetCertificateData(AValue: TCertificateData);
begin
  if AValue <> FCertificateData then
    FCertificateData.Assign(AValue);
end;

function TSSLSocketHandler.GetSSLData(AIndex: Integer): TSSLData;
begin
  case AIndex of
    0: Result := FCertificateData.Certificate;
    1: Result := FCertificateData.TrustedCertificate;
    2: Result := FCertificateData.PrivateKey;
    3: Result := FCertificateData.PFX;
  else
    Result := FCertificateData.CertCA;
  end;
end;

procedure TSSLSocketHandler.SetSSLData(AIndex: Integer; AValue: TSSLData);
begin
  GetSSLData(AIndex).Assign(AValue);
end;

function TSSLSocketHandler.GetString(AIndex: Integer): string;
begin
  case AIndex of
    0: Result := FCertificateData.KeyPassword;
    1: Result := FCertificateData.CipherList;
  else
    Result := FCertificateData.HostName;
  end;
end;

procedure TSSLSocketHandler.SetString(AIndex: Integer; AValue: string);
begin
  case AIndex of
    0: FCertificateData.KeyPassword := AValue;
    1: FCertificateData.CipherList := AValue;
    2: FCertificateData.HostName := AValue;
  end;
end;

procedure TSSLSocketHandler.SetSSLActive(AValue: Boolean);
begin
  FSSLActive := AValue;
end;

function TSSLSocketHandler.HostOfPeer: string;
begin
  Result := FPeerName;
  if (Result = '') and (Socket is TInetSocket) then
    Result := TInetSocket(Socket).Host;
  { (a name may end with the root's dot; in certificates none does) }
  if (Length(Result) > 1) and (Result[Length(Result)] = '.') then
    SetLength(Result, Length(Result) - 1);
end;

{ An exception, whose text says why (TInetSocket.Connect's says only that it failed) }
procedure TSSLSocketHandler.Failed(const AText: string);
var
  E: ESSLSocketError;
  Where: string;
begin
  FErrorString := AText;
  Where := HostOfPeer;
  if (Socket is TInetSocket) and (FPeerName = '') then
    Where := Where + ':' + IntToStr(TInetSocket(Socket).Port);
  E := ESSLSocketError.CreateFmt(SErrConnectReason, [Where, AText]);
  E.Code := seConnectFailed;
  Done;
  raise E;
end;

procedure TSSLSocketHandler.KeepError;
begin
  FLastError := np_tls_code(FTls);
  FErrorString := np_tls_error(FTls);
end;

procedure TSSLSocketHandler.Trust(AData: TSSLData);
var
  S: TMemoryStream;
begin
  if Length(AData.Value) > 0 then
    np_tls_trust(FTls, @AData.Value[0], Length(AData.Value))
  else if AData.FileName <> '' then
  begin
    S := TMemoryStream.Create;
    try
      S.LoadFromFile(AData.FileName);
      np_tls_trust(FTls, S.Memory, S.Size);
    finally
      S.Free;
    end;
  end;
end;

function TSSLSocketHandler.DoVerifyCert: Boolean;
begin
  Result := not FVerifyPeerCert or (np_tls_verified(FTls) <> 0);
  if Assigned(FOnVerifyCertificate) then
    FOnVerifyCertificate(Self, Result);
end;

function TSSLSocketHandler.Connect: Boolean;
const
  Versions: array[stTLSv1..stTLSv1_3] of LongInt = ($301, $302, $303, $304);
begin
  CheckSocket;
  Done;
  FErrorString := '';
  FLastError := 0;
  Result := inherited Connect;
  if not Result then
    Exit;
  if Assigned(FBeforeHandshake) then
    FBeforeHandshake(Self);
  if not (Certificate.Empty and PrivateKey.Empty and PFX.Empty) then
    Failed(SErrClientOnly);
  FTls := np_tls_new;
  np_tls_host(FTls, HostOfPeer, Ord(FSendHostAsSNI));
  { (as Free Pascal's: a type that is named is that version and no other) }
  if FSSLType >= stTLSv1 then
    np_tls_version(FTls, Versions[FSSLType], Versions[FSSLType]);
  if (CipherList <> '') and (CipherList <> 'DEFAULT') then
    np_tls_ciphers(FTls, CipherList);
  Trust(CertCA);
  Trust(TrustedCertificate);
  if np_tls_connect(FTls, Socket.Handle) = 0 then
  begin
    KeepError;
    Failed(FErrorString);
  end;
  if np_tls_verified(FTls) = 0 then
    KeepError;                  { (for OnVerifyCertificate to look at) }
  if not DoVerifyCert then
  begin
    if FErrorString = '' then
      FErrorString := SErrRefused;
    Failed(FErrorString);
  end;
  FLastError := 0;
  FErrorString := '';
  SetSSLActive(True);
end;

function TSSLSocketHandler.Accept: Boolean;
begin
  FErrorString := SErrClientOnly;
  FLastError := -1;
  Result := False;
end;

procedure TSSLSocketHandler.Done;
begin
  SetSSLActive(False);
  if FTls <> nil then
  begin
    np_tls_close(FTls);
    np_tls_free(FTls);
    FTls := nil;
  end;
end;

function TSSLSocketHandler.Close: Boolean;
begin
  Result := Shutdown(False);
end;

function TSSLSocketHandler.Shutdown(BiDirectional: Boolean): Boolean;
begin
  Result := FTls <> nil;
  Done;
  if Result and BiDirectional then
    Result := fpShutdown(Socket.Handle, 1) = 0;
end;

function TSSLSocketHandler.Recv(const Buffer; Count: Integer): Integer;
begin
  FLastError := 0;
  FErrorString := '';
  Result := np_tls_recv(FTls, @Buffer, Count);
  if Result < 0 then
    KeepError;
end;

function TSSLSocketHandler.Send(const Buffer; Count: Integer): Integer;
begin
  FLastError := 0;
  FErrorString := '';
  Result := np_tls_send(FTls, @Buffer, Count);
  if Result < 0 then
    KeepError;
end;

function TSSLSocketHandler.PlainRecv(const Buffer; Count: Integer): Integer;
begin
  Result := inherited Recv(Buffer, Count);
end;

function TSSLSocketHandler.PlainSend(const Buffer; Count: Integer): Integer;
begin
  Result := inherited Send(Buffer, Count);
end;

function TSSLSocketHandler.BytesAvailable: Integer;
begin
  Result := np_tls_avail(FTls);
end;

function TSSLSocketHandler.SSLLastError: Integer;
begin
  Result := FLastError;
end;

function TSSLSocketHandler.SSLProtocol: string;
begin
  Result := np_tls_protocol(FTls);
end;

end.
