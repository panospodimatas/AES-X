unit ssockets;

{ gxPascal's RTL: Free Pascal's SSockets unit -- sockets as streams: TInetSocket connects to a host and port,
  TInetServer accepts connections and gives each to OnConnect as a TSocketStream; TUnixSocket and TUnixServer do it
  with a file's name (Linux, BSD, GemX). A TSocketHandler between the stream and the socket does the reading and
  writing: a descendant can do it another way (TLS).

  Better than Free Pascal's where that one's is plainly a slip: Linger keeps the seconds it is given, ConnectTimeout
  counts milliseconds (not whole seconds), SetNonBlocking works on Windows too, BytesAvailable says how many bytes
  there are, and writing to a connection the other side has closed is an error, not the program's end by SIGPIPE.
  IPv4 only, as there. Written from Free Pascal's documentation and declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes, CTypes, Sockets;

type
  TSocketErrorType = (seHostNotFound, seCreationFailed, seBindFailed, seListenFailed, seConnectFailed,
    seConnectTimeOut, seAcceptFailed, seAcceptWouldBlock, seIOTimeOut);

  TSocketOption = (soDebug, soReuseAddr, soKeepAlive, soDontRoute, soBroadcast, soOOBinline);
  TSocketOptions = set of TSocketOption;

  ESocketError = class(Exception)
  public
    Code: TSocketErrorType;
    constructor Create(ACode: TSocketErrorType; const MsgArgs: array of const); overload;
  end;

  TAcceptErrorAction = (aeaRaise, aeaIgnore, aeaStop);
  TSocketStream = class;
  TSocketServer = class;

  { What a TSocketStream reads and writes with }
  TSocketHandler = class(TObject)
  private
    FSocket: TSocketStream;
  protected
    FLastError: Integer;
    procedure SetSocket(const AStream: TSocketStream); virtual;
    procedure CheckSocket;
  public
    constructor Create; virtual;
    { After the connection is made (a client), or accepted (the server's new socket): False ends it }
    function Connect: Boolean; virtual;
    function Accept: Boolean; virtual;
    function Close: Boolean; virtual;
    function Shutdown(BiDirectional: Boolean): Boolean; virtual;
    function Recv(const Buffer; Count: Integer): Integer; virtual;
    function Send(const Buffer; Count: Integer): Integer; virtual;
    { What Recv gets without waiting }
    function BytesAvailable: Integer; virtual;
    property Socket: TSocketStream read FSocket;
    property LastError: Integer read FLastError;
  end;
  TSocketHandlerClass = class of TSocketHandler;

  { A connected socket. Read gives 0 when the other side has ended the connection, -1 on an error (LastError);
    the stream owns the socket and the handler }
  TSocketStream = class(THandleStream)
  private
    FReadFlags: Integer;
    FSocketInitialized: Boolean;
    FSocketOptions: TSocketOptions;
    FWriteFlags: Integer;
    FHandler: TSocketHandler;
    FIOTimeout: Integer;
    FConnectTimeout: Integer;
    function GetLastError: Integer;
    procedure SetSocketOptions(Value: TSocketOptions);
    function GetLocalAddress: TSockAddr;
    function GetRemoteAddress: TSockAddr;
    procedure SetIOTimeout(AValue: Integer);
  public
    constructor Create(AHandle: LongInt; AHandler: TSocketHandler = nil); virtual;
    destructor Destroy; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    function Read(var Buffer; Count: LongInt): LongInt; override;
    function Write(const Buffer; Count: LongInt): LongInt; override;
    property SocketOptions: TSocketOptions read FSocketOptions write SetSocketOptions;
    property LocalAddress: TSockAddr read GetLocalAddress;
    property RemoteAddress: TSockAddr read GetRemoteAddress;
    property LastError: Integer read GetLastError;
    property ReadFlags: Integer read FReadFlags write FReadFlags;
    property WriteFlags: Integer read FWriteFlags write FWriteFlags;
    { Milliseconds, 0 no limit: for each Read and Write, and for the connecting }
    property IOTimeout: Integer read FIOTimeout write SetIOTimeout;
    property ConnectTimeout: Integer read FConnectTimeout write FConnectTimeout;
    property Handler: TSocketHandler read FHandler;
  end;

  TConnectEvent = procedure(Sender: TObject; Data: TSocketStream) of object;
  TConnectQuery = procedure(Sender: TObject; ASocket: LongInt; var Allow: Boolean) of object;
  TOnAcceptError = procedure(Sender: TObject; ASocket: LongInt; E: Exception; var ErrorAction: TAcceptErrorAction)
    of object;
  TGetClientSocketHandlerEvent = procedure(Sender: TObject; out AHandler: TSocketHandler) of object;

  { A listening socket. StartAccepting runs until StopAccepting, or MaxConnections were made; each connection's
    stream is OnConnect's to free }
  TSocketServer = class(TObject)
  private
    FIdleTimeOut: Cardinal;
    FOnAcceptError: TOnAcceptError;
    FOnCreateClientSocketHandler: TGetClientSocketHandlerEvent;
    FOnIdle: TNotifyEvent;
    FNonBlocking: Boolean;
    FSocket: LongInt;
    FAccepting: Boolean;
    FMaxConnections: LongInt;
    FQueueSize: LongInt;
    FOnConnect: TConnectEvent;
    FOnConnectQuery: TConnectQuery;
    FHandler: TSocketHandler;
    procedure DoOnIdle;
    function GetReuseAddress: Boolean;
    function GetKeepAlive: Boolean;
    function GetLinger: Integer;
    procedure SetReuseAddress(AValue: Boolean);
    procedure SetKeepAlive(AValue: Boolean);
    procedure SetLinger(ALinger: Integer);
    function AcceptOne(Addr: Pointer; AddrSize: LongInt): LongInt;
  protected
    FSockType: LongInt;
    FBound: Boolean;
    procedure DoConnect(ASocket: TSocketStream); virtual;
    function DoConnectQuery(ASocket: LongInt): Boolean; virtual;
    procedure Bind; virtual; abstract;
    function Accept: LongInt; virtual; abstract;
    function SockToStream(ASocket: LongInt): TSocketStream; virtual; abstract;
    procedure Close; virtual;
    procedure Abort;
    function RunIdleLoop: Boolean;
    function GetConnection: TSocketStream; virtual;
    function HandleAcceptError(E: ESocketError): TAcceptErrorAction;
    function GetClientSocketHandler(ASocket: LongInt): TSocketHandler; virtual;
    property Handler: TSocketHandler read FHandler;
  public
    constructor Create(ASocket: LongInt; AHandler: TSocketHandler);
    destructor Destroy; override;
    procedure Listen;
    function GetSockopt(ALevel, AOptName: cint; var optval; var optlen: TSockLen): Boolean;
    function SetSockopt(ALevel, AOptName: cint; var optval; optlen: TSockLen): Boolean;
    procedure StartAccepting;
    { DoAbort: a StartAccepting that waits (in another thread) is woken }
    procedure StopAccepting(DoAbort: Boolean = False);
    { StartAccepting then calls OnIdle when no connection waits, again and again }
    procedure SetNonBlocking;
    property Bound: Boolean read FBound;
    { Connections in all, not at a time; -1 no limit }
    property MaxConnections: LongInt read FMaxConnections write FMaxConnections;
    property QueueSize: LongInt read FQueueSize write FQueueSize default 5;
    property OnConnect: TConnectEvent read FOnConnect write FOnConnect;
    property OnConnectQuery: TConnectQuery read FOnConnectQuery write FOnConnectQuery;
    property OnAcceptError: TOnAcceptError read FOnAcceptError write FOnAcceptError;
    property OnIdle: TNotifyEvent read FOnIdle write FOnIdle;
    property NonBlocking: Boolean read FNonBlocking;
    property Socket: LongInt read FSocket;
    property SockType: LongInt read FSockType;
    property KeepAlive: Boolean read GetKeepAlive write SetKeepAlive;
    property ReuseAddress: Boolean read GetReuseAddress write SetReuseAddress;
    { Seconds; -1 no lingering }
    property Linger: Integer read GetLinger write SetLinger;
    { Milliseconds; not 0: OnIdle is called each time no connection came in them }
    property AcceptIdleTimeOut: Cardinal read FIdleTimeOut write FIdleTimeOut;
    property OnCreateClientSocketHandler: TGetClientSocketHandlerEvent read FOnCreateClientSocketHandler
      write FOnCreateClientSocketHandler;
  end;

  TInetServer = class(TSocketServer)
  protected
    FAddr: TInetSockAddr;
    FPort: Word;
    FHost: string;
    function SockToStream(ASocket: LongInt): TSocketStream; override;
    function Accept: LongInt; override;
  public
    procedure Bind; override;
    constructor Create(APort: Word); overload;
    constructor Create(const AHost: string; const APort: Word; AHandler: TSocketHandler = nil); overload;
    property Port: Word read FPort;
    property Host: string read FHost;
  end;

{$IFDEF UNIX}
  TUnixServer = class(TSocketServer)
  private
    FUnixAddr: TUnixSockAddr;
    FFileName: string;
  protected
    procedure Bind; override;
    function Accept: LongInt; override;
    function SockToStream(ASocket: LongInt): TSocketStream; override;
    procedure Close; override;
  public
    constructor Create(AFileName: string; AHandler: TSocketHandler = nil);
    property FileName: string read FFileName;
  end;
{$ENDIF}

  TBlockingMode = (bmBlocking, bmNonBlocking);
  TBlockingModes = set of TBlockingMode;
  TCheckTimeoutResult = (ctrTimeout, ctrError, ctrOK);

  { Create connects at once, but with a handler of the program's own: call Connect then }
  TInetSocket = class(TSocketStream)
  private
    FHost: string;
    FPort: Word;
  protected
    { (AFDSPtr, ATimeVPtr: Free Pascal's fpSelect sets, not used here) }
    function SetSocketBlockingMode(ASocket: cint; ABlockMode: TBlockingMode; AFDSPtr: Pointer): Boolean; virtual;
    function CheckSocketConnectTimeout(ASocket: cint; AFDSPtr: Pointer; ATimeVPtr: Pointer): TCheckTimeoutResult;
      virtual;
  public
    constructor Create(const AHost: string; APort: Word; AHandler: TSocketHandler = nil); overload;
    constructor Create(const AHost: string; APort: Word; AConnectTimeout: Integer; AHandler: TSocketHandler = nil);
      overload;
    procedure Connect; virtual;
    property Host: string read FHost;
    property Port: Word read FPort;
  end;

{$IFDEF UNIX}
  TUnixSocket = class(TSocketStream)
  private
    FFileName: string;
  protected
    procedure DoConnect(ASocket: LongInt); virtual;
  public
    constructor Create(ASocket: LongInt); overload;
    constructor Create(AFileName: string); overload;
    property FileName: string read FFileName;
  end;
{$ENDIF}

implementation

resourcestring
  strHostNotFound = 'Host name resolution for "%s" failed.';
  strSocketCreationFailed = 'Creation of socket failed: %s';
  strSocketBindFailed = 'Binding of socket failed: %s';
  strSocketListenFailed = 'Listening on port #%d failed, error: %d';
  strSocketConnectFailed = 'Connect to %s failed.';
  strSocketAcceptFailed = 'Could not accept a client connection on socket: %d, error %d';
  strSocketAcceptWouldBlock = 'Accept would block on socket: %d';
  strSocketIOTimeOut = 'Failed to set IO Timeout to %d';
  strErrNoStream = 'Socket stream not assigned';
  strSocketConnectTimeOut = 'Connection to %s timed out.';

const
  { connect on a non-blocking socket: under way }
{$IFDEF WINDOWS}
  ErrInProgress = EsockEWOULDBLOCK;
{$ELSE}
  ErrInProgress = {$IFDEF BSD} 36 {$ELSE} 115 {$ENDIF};
{$ENDIF}
  { fpSend's flag for no SIGPIPE, where there is that signal }
  NoSignal = {$IFDEF UNIX} MSG_NOSIGNAL {$ELSE} 0 {$ENDIF};

function np_sock_wait(S, What, Ms: LongInt): LongInt; external;
function np_sock_blocking(S, IsOn: LongInt): LongInt; external;
function np_sock_avail(S: LongInt): LongInt; external;
function np_sock_gettimeout(S: LongInt): LongInt; external;
function np_sock_settimeout(S, Ms: LongInt): LongInt; external;
function np_sock_lookup(const Name: AnsiString; Addr: Pointer): LongInt; external;

constructor ESocketError.Create(ACode: TSocketErrorType; const MsgArgs: array of const);
var
  S: string;
begin
  Code := ACode;
  case ACode of
    seHostNotFound: S := strHostNotFound;
    seCreationFailed: S := strSocketCreationFailed;
    seBindFailed: S := strSocketBindFailed;
    seListenFailed: S := strSocketListenFailed;
    seConnectFailed: S := strSocketConnectFailed;
    seConnectTimeOut: S := strSocketConnectTimeOut;
    seAcceptFailed: S := strSocketAcceptFailed;
    seAcceptWouldBlock: S := strSocketAcceptWouldBlock;
    seIOTimeOut: S := strSocketIOTimeOut;
  end;
  inherited Create(Format(S, MsgArgs));
end;

{ ---- TSocketHandler ---- }

constructor TSocketHandler.Create;
begin
  inherited Create;
  FSocket := nil;
end;

procedure TSocketHandler.SetSocket(const AStream: TSocketStream);
begin
  FSocket := AStream;
end;

procedure TSocketHandler.CheckSocket;
begin
  if FSocket = nil then
    raise ESocketError.Create(strErrNoStream);
end;

function TSocketHandler.Connect: Boolean;
begin
  Result := True;
end;

function TSocketHandler.Accept: Boolean;
begin
  Result := True;
end;

function TSocketHandler.Close: Boolean;
begin
  Result := True;
end;

function TSocketHandler.Shutdown(BiDirectional: Boolean): Boolean;
begin
  CheckSocket;
  Result := False;
end;

function TSocketHandler.Recv(const Buffer; Count: Integer): Integer;
begin
  repeat
    Result := fpRecv(FSocket.Handle, @Buffer, Count, FSocket.FReadFlags);
    if Result < 0 then
      FLastError := SocketError
    else
      FLastError := 0;
  until {$IFDEF UNIX} FLastError <> EsockEINTR {$ELSE} True {$ENDIF};
end;

function TSocketHandler.Send(const Buffer; Count: Integer): Integer;
begin
  repeat
    Result := fpSend(FSocket.Handle, @Buffer, Count, FSocket.FWriteFlags or NoSignal);
    if Result < 0 then
      FLastError := SocketError
    else
      FLastError := 0;
  until {$IFDEF UNIX} FLastError <> EsockEINTR {$ELSE} True {$ENDIF};
end;

function TSocketHandler.BytesAvailable: Integer;
begin
  Result := 0;
  if FSocket <> nil then
    Result := np_sock_avail(FSocket.Handle);
  if Result < 0 then
    Result := 0;
end;

{ ---- TSocketStream ---- }

constructor TSocketStream.Create(AHandle: LongInt; AHandler: TSocketHandler = nil);
begin
  inherited Create(AHandle);
  FSocketInitialized := True;
  FIOTimeout := np_sock_gettimeout(AHandle);
  if FIOTimeout < 0 then
    FIOTimeout := 0;
  FHandler := AHandler;
  if FHandler = nil then
    FHandler := TSocketHandler.Create;
  FHandler.SetSocket(Self);
end;

destructor TSocketStream.Destroy;
begin
  if FSocketInitialized then
  begin
    if FHandler <> nil then
      FHandler.Close;
    FreeAndNil(FHandler);
    if Handle >= 0 then
      CloseSocket(Handle);
  end;
  inherited Destroy;
end;

function TSocketStream.GetLastError: Integer;
begin
  Result := FHandler.LastError;
end;

procedure TSocketStream.SetSocketOptions(Value: TSocketOptions);
begin
  { (Free Pascal's does nothing: fpSetSockOpt is there) }
end;

function TSocketStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  Result := 0;
end;

function TSocketStream.Read(var Buffer; Count: LongInt): LongInt;
begin
  Result := FHandler.Recv(Buffer, Count);
end;

function TSocketStream.Write(const Buffer; Count: LongInt): LongInt;
begin
  Result := FHandler.Send(Buffer, Count);
end;

function TSocketStream.GetLocalAddress: TSockAddr;
var
  L: TSockLen;
begin
  FillChar(Result, SizeOf(Result), 0);
  L := SizeOf(Result);
  if fpGetSockName(Handle, @Result, @L) <> 0 then
    FillChar(Result, SizeOf(Result), 0);
end;

function TSocketStream.GetRemoteAddress: TSockAddr;
var
  L: TSockLen;
begin
  FillChar(Result, SizeOf(Result), 0);
  L := SizeOf(Result);
  if fpGetPeerName(Handle, @Result, @L) <> 0 then
    FillChar(Result, SizeOf(Result), 0);
end;

procedure TSocketStream.SetIOTimeout(AValue: Integer);
begin
  if FIOTimeout = AValue then
    Exit;
  FIOTimeout := AValue;
  if np_sock_settimeout(Handle, AValue) <> 0 then
    raise ESocketError.Create(seIOTimeOut, [AValue]);
end;

{ ---- TSocketServer ---- }

constructor TSocketServer.Create(ASocket: LongInt; AHandler: TSocketHandler);
begin
  inherited Create;
  FSocket := ASocket;
  FQueueSize := 5;
  FMaxConnections := -1;
  FHandler := AHandler;
  if FHandler = nil then
    FHandler := TSocketHandler.Create;
end;

destructor TSocketServer.Destroy;
begin
  Close;
  FreeAndNil(FHandler);
  inherited Destroy;
end;

procedure TSocketServer.Close;
begin
  if FSocket <> -1 then
    CloseSocket(FSocket);
  FSocket := -1;
end;

procedure TSocketServer.Abort;
{$IFNDEF UNIX}
var
  S: LongInt;
{$ENDIF}
begin
{$IFDEF UNIX}
  fpShutdown(FSocket, SHUT_RDWR);
{$ELSE}
  { (Winsock: accept returns when its socket is closed. -1 first, so that no one closes it again) }
  S := FSocket;
  FSocket := -1;
  if S <> -1 then
    CloseSocket(S);
{$ENDIF}
end;

{ OnIdle each time FIdleTimeOut passes: True a connection waits, False StopAccepting was called }
function TSocketServer.RunIdleLoop: Boolean;
begin
  repeat
    Result := np_sock_wait(FSocket, 0, FIdleTimeOut) <> 0;
    if not Result then
      DoOnIdle;
  until Result or not FAccepting;
end;

procedure TSocketServer.Listen;
begin
  if not FBound then
    Bind;
  if fpListen(FSocket, FQueueSize) <> 0 then
    raise ESocketError.Create(seListenFailed, [FSocket, SocketError]);
end;

function TSocketServer.GetSockopt(ALevel, AOptName: cint; var optval; var optlen: TSockLen): Boolean;
begin
  Result := fpGetSockOpt(FSocket, ALevel, AOptName, @optval, @optlen) <> -1;
end;

function TSocketServer.SetSockopt(ALevel, AOptName: cint; var optval; optlen: TSockLen): Boolean;
begin
  Result := fpSetSockOpt(FSocket, ALevel, AOptName, @optval, optlen) <> -1;
end;

{ fpAccept; no connection: an ESocketError, but -1 when StopAccepting was called }
function TSocketServer.AcceptOne(Addr: Pointer; AddrSize: LongInt): LongInt;
var
  L: TSockLen;
  E: LongInt;
begin
  repeat
    L := AddrSize;
    E := 0;
    Result := fpAccept(FSocket, Addr, @L);
    if Result < 0 then
      E := SocketError;
  until {$IFDEF UNIX} E <> EsockEINTR {$ELSE} True {$ENDIF};
  if Result < 0 then
  begin
    if E = EsockEWOULDBLOCK then
      raise ESocketError.Create(seAcceptWouldBlock, [FSocket]);
    if FAccepting then
      raise ESocketError.Create(seAcceptFailed, [FSocket, E]);
  end
  else if not FAccepting then
  begin
    CloseSocket(Result);
    Result := -1;
  end
  else if FNonBlocking then
    { (on Windows and the BSDs the new socket has it from the server's) }
    np_sock_blocking(Result, 1);
end;

function TSocketServer.GetConnection: TSocketStream;
var
  S: LongInt;
begin
  Result := nil;
  S := Accept;
  if S < 0 then
    Exit;                       { (StopAccepting) }
  if FAccepting and DoConnectQuery(S) then
    Result := SockToStream(S)
  else
    CloseSocket(S);
end;

function TSocketServer.HandleAcceptError(E: ESocketError): TAcceptErrorAction;
begin
  if FAccepting then
    Result := aeaRaise
  else
    Result := aeaStop;
  if Assigned(FOnAcceptError) then
    FOnAcceptError(Self, FSocket, E, Result);
end;

function TSocketServer.GetClientSocketHandler(ASocket: LongInt): TSocketHandler;
begin
  Result := nil;
  if Assigned(FOnCreateClientSocketHandler) then
    FOnCreateClientSocketHandler(Self, Result)
  else if FHandler <> nil then
    Result := TSocketHandlerClass(FHandler.ClassType).Create;
end;

procedure TSocketServer.StartAccepting;
var
  Count: Integer;
  Stream: TSocketStream;
begin
  FAccepting := True;
  Count := 0;
  Listen;
  repeat
    Stream := nil;
    try
      if (FIdleTimeOut = 0) or RunIdleLoop then
        Stream := GetConnection;
      if Stream <> nil then
      begin
        Inc(Count);
        DoConnect(Stream);
      end;
    except
      on E: ESocketError do
        if E.Code = seAcceptWouldBlock then
          DoOnIdle
        else
          case HandleAcceptError(E) of
            aeaIgnore: ;
            aeaStop: FAccepting := False;
            aeaRaise: raise;
          end;
    end;
  until not FAccepting or (FMaxConnections <> -1) and (Count >= FMaxConnections);
end;

procedure TSocketServer.StopAccepting(DoAbort: Boolean = False);
begin
  FAccepting := False;
  if DoAbort then
    Abort;
end;

procedure TSocketServer.DoOnIdle;
begin
  if Assigned(FOnIdle) then
    FOnIdle(Self);
end;

procedure TSocketServer.DoConnect(ASocket: TSocketStream);
begin
  if Assigned(FOnConnect) then
    FOnConnect(Self, ASocket);
end;

function TSocketServer.DoConnectQuery(ASocket: LongInt): Boolean;
begin
  Result := True;
  if Assigned(FOnConnectQuery) then
    FOnConnectQuery(Self, ASocket, Result);
end;

procedure TSocketServer.SetNonBlocking;
begin
  np_sock_blocking(FSocket, 0);
  FNonBlocking := True;
end;

{ (Windows: True, and setting them does nothing, as Free Pascal's -- SO_REUSEADDR there would let a second program
  take the port over) }
function TSocketServer.GetReuseAddress: Boolean;
{$IFDEF UNIX}
var
  V: cint;
  L: TSockLen;
begin
  V := 0;
  L := SizeOf(V);
  if not GetSockopt(SOL_SOCKET, SO_REUSEADDR, V, L) then
    raise ESocketError.CreateFmt('Failed to get SO_REUSEADDR: %d', [SocketError]);
  Result := V <> 0;
end;
{$ELSE}
begin
  Result := True;
end;
{$ENDIF}

procedure TSocketServer.SetReuseAddress(AValue: Boolean);
{$IFDEF UNIX}
var
  V: cint;
begin
  V := Ord(AValue);
  if not SetSockopt(SOL_SOCKET, SO_REUSEADDR, V, SizeOf(V)) then
    raise ESocketError.CreateFmt('Failed to set SO_REUSEADDR to %d: %d', [V, SocketError]);
end;
{$ELSE}
begin
end;
{$ENDIF}

function TSocketServer.GetKeepAlive: Boolean;
{$IFDEF UNIX}
var
  V: cint;
  L: TSockLen;
begin
  V := 0;
  L := SizeOf(V);
  if not GetSockopt(SOL_SOCKET, SO_KEEPALIVE, V, L) then
    raise ESocketError.CreateFmt('Failed to get SO_KEEPALIVE: %d', [SocketError]);
  Result := V <> 0;
end;
{$ELSE}
begin
  Result := True;
end;
{$ENDIF}

procedure TSocketServer.SetKeepAlive(AValue: Boolean);
{$IFDEF UNIX}
var
  V: cint;
begin
  V := Ord(AValue);
  if not SetSockopt(SOL_SOCKET, SO_KEEPALIVE, V, SizeOf(V)) then
    raise ESocketError.CreateFmt('Failed to set SO_KEEPALIVE to %d: %d', [V, SocketError]);
end;
{$ELSE}
begin
end;
{$ENDIF}

function TSocketServer.GetLinger: Integer;
var
  G: TLinger;
  L: TSockLen;
begin
  G.l_onoff := 0;
  G.l_linger := 0;
  L := SizeOf(G);
  if not GetSockopt(SOL_SOCKET, SO_LINGER, G, L) then
    raise ESocketError.CreateFmt('Failed to get linger: %d', [SocketError]);
  if G.l_onoff = 0 then
    Result := -1
  else
    Result := G.l_linger;
end;

procedure TSocketServer.SetLinger(ALinger: Integer);
var
  G: TLinger;
begin
  G.l_onoff := Ord(ALinger >= 0);
  if ALinger >= 0 then
    G.l_linger := ALinger
  else
    G.l_linger := 0;
  if not SetSockopt(SOL_SOCKET, SO_LINGER, G, SizeOf(G)) then
    raise ESocketError.CreateFmt('Failed to set linger: %d', [SocketError]);
end;

{ ---- TInetServer ---- }

constructor TInetServer.Create(APort: Word);
begin
  Create('0.0.0.0', APort);
end;

constructor TInetServer.Create(const AHost: string; const APort: Word; AHandler: TSocketHandler = nil);
var
  S: LongInt;
begin
  FHost := AHost;
  FPort := APort;
  S := fpSocket(AF_INET, SOCK_STREAM, 0);
  if S = -1 then
    raise ESocketError.Create(seCreationFailed, [IntToStr(APort)]);
  inherited Create(S, AHandler);
end;

procedure TInetServer.Bind;
begin
  FillChar(FAddr, SizeOf(FAddr), 0);
  FAddr.sin_family := AF_INET;
  FAddr.sin_port := htons(FPort);
  FAddr.sin_addr := StrToNetAddr(FHost);
  if fpBind(FSocket, psockaddr(@FAddr), SizeOf(FAddr)) <> 0 then
    raise ESocketError.Create(seBindFailed, [IntToStr(FPort)]);
  FBound := True;
end;

function TInetServer.Accept: LongInt;
begin
  Result := AcceptOne(@FAddr, SizeOf(FAddr));
end;

function TInetServer.SockToStream(ASocket: LongInt): TSocketStream;
var
  H: TSocketHandler;
  S: TInetSocket;
begin
  H := GetClientSocketHandler(ASocket);
  { (by its handle: the class's own Create would connect) }
  S := TInetSocket.Create(ASocket, H);
  S.FPort := FPort;
  Result := S;
  if (H <> nil) and not H.Accept then
  begin
    H.Shutdown(False);
    FreeAndNil(Result);
  end;
end;

{$IFDEF UNIX}
{ ---- TUnixServer ---- }

constructor TUnixServer.Create(AFileName: string; AHandler: TSocketHandler = nil);
var
  S: LongInt;
begin
  FFileName := AFileName;
  S := fpSocket(AF_UNIX, SOCK_STREAM, 0);
  if S = -1 then
    raise ESocketError.Create(seCreationFailed, [AFileName]);
  inherited Create(S, AHandler);
end;

procedure TUnixServer.Close;
begin
  inherited Close;
  { (its own file alone: not one another server has bound) }
  if FBound then
    DeleteFile(FFileName);
  FBound := False;
end;

procedure TUnixServer.Bind;
var
  L: LongInt;
begin
  Str2UnixSockAddr(FFileName, FUnixAddr, L);
  if fpBind(FSocket, psockaddr(@FUnixAddr), L) <> 0 then
    raise ESocketError.Create(seBindFailed, [FFileName]);
  FBound := True;
end;

function TUnixServer.Accept: LongInt;
begin
  Result := AcceptOne(@FUnixAddr, SizeOf(FUnixAddr));
end;

function TUnixServer.SockToStream(ASocket: LongInt): TSocketStream;
var
  S: TUnixSocket;
begin
  S := TUnixSocket.Create(ASocket);
  S.FFileName := FFileName;
  Result := S;
end;
{$ENDIF}

{ ---- TInetSocket ---- }

constructor TInetSocket.Create(const AHost: string; APort: Word; AHandler: TSocketHandler = nil);
begin
  Create(AHost, APort, 0, AHandler);
end;

constructor TInetSocket.Create(const AHost: string; APort: Word; AConnectTimeout: Integer;
  AHandler: TSocketHandler = nil);
var
  S: LongInt;
begin
  FHost := AHost;
  FPort := APort;
  FConnectTimeout := AConnectTimeout;
  S := fpSocket(AF_INET, SOCK_STREAM, 0);
  if S = -1 then
    raise ESocketError.Create(seCreationFailed, [Format('%s:%d', [AHost, APort])]);
  inherited Create(S, AHandler);
  if AHandler = nil then
    Connect;
end;

function TInetSocket.SetSocketBlockingMode(ASocket: cint; ABlockMode: TBlockingMode; AFDSPtr: Pointer): Boolean;
begin
  Result := np_sock_blocking(ASocket, Ord(ABlockMode = bmBlocking)) = 0;
end;

function TInetSocket.CheckSocketConnectTimeout(ASocket: cint; AFDSPtr: Pointer; ATimeVPtr: Pointer):
  TCheckTimeoutResult;
var
  Err: cint;
  L: TSockLen;
begin
  Result := ctrError;
  case np_sock_wait(ASocket, 1, FConnectTimeout) of
    0: Result := ctrTimeout;
    1:
      begin
        Err := 0;
        L := SizeOf(Err);
        if (fpGetSockOpt(ASocket, SOL_SOCKET, SO_ERROR, @Err, @L) = 0) and (Err = 0) then
          Result := ctrOK;
      end;
  end;
end;

procedure TInetSocket.Connect;
var
  A: TInetSockAddr;
  H: in_addr;
  Ok: Boolean;
  Res: TCheckTimeoutResult;
begin
  FillChar(A, SizeOf(A), 0);
  A.sin_family := AF_INET;
  A.sin_port := htons(FPort);
  if TryStrToHostAddr(FHost, H) then
    A.sin_addr := HostToNet(H)
  else if np_sock_lookup(FHost, @A.sin_addr) = 0 then
    raise ESocketError.Create(seHostNotFound, [FHost]);
  Res := ctrError;
  if FConnectTimeout > 0 then
    SetSocketBlockingMode(Handle, bmNonBlocking, nil);
  Ok := fpConnect(Handle, psockaddr(@A), SizeOf(A)) = 0;
{$IFDEF UNIX}
  { (a signal came: the connecting goes on by itself, and a second connect would fail) }
  if not Ok and (FConnectTimeout <= 0) and (SocketError = EsockEINTR) then
    Ok := (np_sock_wait(Handle, 1, -1) = 1) and (CheckSocketConnectTimeout(Handle, nil, nil) = ctrOK);
{$ENDIF}
  if FConnectTimeout > 0 then
  begin
    if not Ok and ((SocketError = ErrInProgress) or (SocketError = EsockEINTR)) then
    begin
      Res := CheckSocketConnectTimeout(Handle, nil, nil);
      Ok := Res = ctrOK;
    end;
    SetSocketBlockingMode(Handle, bmBlocking, nil);
  end;
  if Ok then
    Ok := FHandler.Connect;
  if not Ok then
    if Res = ctrTimeout then
      raise ESocketError.Create(seConnectTimeOut, [Format('%s:%d', [FHost, FPort])])
    else
      raise ESocketError.Create(seConnectFailed, [Format('%s:%d', [FHost, FPort])]);
end;

{$IFDEF UNIX}
{ ---- TUnixSocket ---- }

constructor TUnixSocket.Create(ASocket: LongInt);
begin
  inherited Create(ASocket);
end;

constructor TUnixSocket.Create(AFileName: string);
var
  S: LongInt;
begin
  FFileName := AFileName;
  S := fpSocket(AF_UNIX, SOCK_STREAM, 0);
  if S = -1 then
    raise ESocketError.Create(seCreationFailed, [AFileName]);
  { (first the stream, which then owns the socket whatever happens) }
  inherited Create(S);
  DoConnect(S);
end;

procedure TUnixSocket.DoConnect(ASocket: LongInt);
var
  A: TUnixSockAddr;
  L: LongInt;
begin
  Str2UnixSockAddr(FFileName, A, L);
  if fpConnect(ASocket, psockaddr(@A), L) <> 0 then
    raise ESocketError.Create(seConnectFailed, [FFileName]);
end;
{$ENDIF}

end.
