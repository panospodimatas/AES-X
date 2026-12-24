program ssockets1;
// not: web tos (they have no sockets)

{ SSockets: a TInetServer and a TInetSocket in one program (the connection waits in the server's queue until
  StartAccepting takes it): streams, addresses, OnConnectQuery, MaxConnections, a handler of the program's own, a
  name instead of an address, and the errors' texts }

uses
  SysUtils, Classes, Sockets, SSockets;

type
  { Every byte's bits turned over on its way }
  TNotHandler = class(TSocketHandler)
  public
    function Connect: Boolean; override;
    function Recv(const Buffer; Count: Integer): Integer; override;
    function Send(const Buffer; Count: Integer): Integer; override;
  end;

  TApp = class
    Asked: Integer;
    procedure Echo(Sender: TObject; Data: TSocketStream);
    procedure Refuse(Sender: TObject; ASocket: LongInt; var Allow: Boolean);
    procedure Idle(Sender: TObject);
  end;

function TNotHandler.Connect: Boolean;
begin
  WriteLn('handler: connected');
  Result := inherited Connect;
end;

function TNotHandler.Recv(const Buffer; Count: Integer): Integer;
var
  I: Integer;
  P: PByte;
begin
  Result := inherited Recv(Buffer, Count);
  P := @Buffer;
  for I := 1 to Result do
  begin
    P^ := not P^;
    Inc(P);
  end;
end;

function TNotHandler.Send(const Buffer; Count: Integer): Integer;
var
  I: Integer;
  B: array of Byte;
begin
  SetLength(B, Count);
  Move(Buffer, B[0], Count);
  for I := 0 to Count - 1 do
    B[I] := not B[I];
  Result := inherited Send(B[0], Count);
end;

procedure TApp.Echo(Sender: TObject; Data: TSocketStream);
var
  Buf: array[0..99] of Char;
  N, I: Integer;
begin
  WriteLn('server: from ', NetAddrToStr(Data.RemoteAddress.sin_addr), ', ', Data.ClassName);
  N := Data.Read(Buf, SizeOf(Buf));
  for I := 0 to N - 1 do
    Buf[I] := UpCase(Buf[I]);
  WriteLn('server: ', N, ' bytes');
  Data.WriteBuffer(Buf, N);
  Data.Free;
end;

procedure TApp.Refuse(Sender: TObject; ASocket: LongInt; var Allow: Boolean);
begin
  Inc(Asked);
  Allow := Asked > 1;
  WriteLn('server: allowed ', Allow);
end;

procedure TApp.Idle(Sender: TObject);
begin
  Inc(Asked);
  if Asked = 3 then
  begin
    WriteLn('server: idle three times');
    (Sender as TInetServer).StopAccepting;
  end;
end;

{ The port the system chose }
function PortOf(Server: TSocketServer): Word;
var
  A: TInetSockAddr;
  L: TSockLen;
begin
  L := SizeOf(A);
  fpGetSockName(Server.Socket, @A, @L);
  Result := ntohs(A.sin_port);
end;

procedure Say(S: TSocketStream; const T: string);
begin
  S.WriteBuffer(T[1], Length(T));
end;

function Hear(S: TSocketStream): string;
var
  Buf: array[0..99] of Char;
  N: Integer;
begin
  Result := '';
  repeat
    N := S.Read(Buf, SizeOf(Buf));
    if N > 0 then
    begin
      SetLength(Result, Length(Result) + N);
      Move(Buf, Result[Length(Result) - N + 1], N);
    end;
  until N <= 0;
end;

var
  App: TApp;
  Server: TInetServer;
  C, D: TInetSocket;
  Port: Word;
begin
  App := TApp.Create;
  Server := TInetServer.Create('127.0.0.1', 0);
  Server.OnConnect := App.Echo;
  Server.Listen;
  Port := PortOf(Server);
  WriteLn(Server.Host, ' ', Server.Port, ' ', Server.Bound, ' ', Server.QueueSize, ' ', Server.MaxConnections);
  { one connection }
  C := TInetSocket.Create('127.0.0.1', Port);
  WriteLn(C.Host, ' ', C.Port = Port, ' ', ntohs(C.RemoteAddress.sin_port) = Port, ' ',
    NetAddrToStr(C.LocalAddress.sin_addr), ' ', C.IOTimeout);
  Say(C, 'hello there');
  Server.MaxConnections := 1;
  Server.StartAccepting;
  WriteLn('client: ', Hear(C), ' ', C.LastError);
  C.Free;
  { by name; the first of two refused }
  Server.OnConnectQuery := App.Refuse;
  C := TInetSocket.Create('localhost', Port, 5000);
  D := TInetSocket.Create('127.0.0.1', Port);
  Say(D, 'second');
  Server.StartAccepting;
  WriteLn('client 2: ', Hear(D));
  C.Free;
  D.Free;
  { nobody comes }
  Server.OnConnectQuery := nil;
  App.Asked := 0;
  Server.OnIdle := App.Idle;
  Server.AcceptIdleTimeOut := 20;
  Server.StartAccepting;
  Server.Free;
  { a handler on both sides: the server makes one of its own's class for each connection }
  Server := TInetServer.Create('127.0.0.1', 0, TNotHandler.Create);
  Server.OnConnect := App.Echo;
  Server.MaxConnections := 1;
  Server.Listen;
  C := TInetSocket.Create('127.0.0.1', PortOf(Server), TNotHandler.Create);
  C.Connect;
  Say(C, 'through handlers');
  Server.StartAccepting;
  WriteLn('client: ', Hear(C));
  C.Free;
  Port := PortOf(Server);
  Server.Free;
  { errors }
  try
    C := TInetSocket.Create('no.such.host.invalid', 80);
    WriteLn('?');
  except
    on E: ESocketError do
      WriteLn(E.ClassName, ' ', Ord(E.Code), ' ', E.Message);
  end;
  try
    C := TInetSocket.Create('127.0.0.1', Port);
    WriteLn('?');
  except
    on E: ESocketError do
      WriteLn(E.ClassName, ' ', Ord(E.Code), ' ', E.Message = Format('Connect to 127.0.0.1:%d failed.', [Port]));
  end;
  Server := TInetServer.Create('127.0.0.1', 0);
  Server.Listen;
  Port := PortOf(Server);
  try
    with TInetServer.Create('127.0.0.1', Port) do
    try
      Listen;
      WriteLn('?');
    finally
      Free;
    end;
  except
    on E: ESocketError do
      WriteLn(E.ClassName, ' ', Ord(E.Code), ' ', E.Message = Format('Binding of socket failed: %d', [Port]));
  end;
  Server.Free;
  App.Free;
end.
