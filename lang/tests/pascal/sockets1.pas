program sockets1;
// not: web tos (they have no sockets)

{ Sockets on this computer alone (127.0.0.1): a TCP connection both ways, its ends' addresses, MSG_PEEK, half
  closed, options; UDP; the errors' numbers }

uses
  Sockets;

procedure Check(const What: string; Ok: Boolean);
begin
  if Ok then
    WriteLn(What, ': ok')
  else
    WriteLn(What, ': FAILED, ', SocketError);
end;

procedure Local(var A: TInetSockAddr; Port: Word);
begin
  FillChar(A, SizeOf(A), 0);
  A.sin_family := AF_INET;
  A.sin_port := htons(Port);
  A.sin_addr := StrToNetAddr('127.0.0.1');
end;

procedure Tcp;
var
  L, C, S, N, V: LongInt;
  A, B: TInetSockAddr;
  Len: TSockLen;
  Port: Word;
  Buf: array[0..63] of Char;
  Big: array of Byte;
  I, Got, Sent, Sum: LongInt;
begin
  L := fpSocket(AF_INET, SOCK_STREAM, 0);
  Check('socket', L >= 0);
  Local(A, 0);
  Check('bind', fpBind(L, @A, SizeOf(A)) = 0);
  Check('listen', fpListen(L, 2) = 0);
  Len := SizeOf(A);
  Check('getsockname', fpGetSockName(L, @A, @Len) = 0);
  Port := ntohs(A.sin_port);
  WriteLn(Len, ' ', A.sin_family = AF_INET, ' ', NetAddrToStr(A.sin_addr), ' ', Port <> 0);
  C := fpSocket(AF_INET, SOCK_STREAM, 0);
  Local(B, Port);
  Check('connect', fpConnect(C, @B, SizeOf(B)) = 0);
  FillChar(B, SizeOf(B), 0);
  Len := SizeOf(B);
  S := fpAccept(L, @B, @Len);
  Check('accept', S >= 0);
  Len := SizeOf(A);
  Check('client name', fpGetSockName(C, @A, @Len) = 0);
  WriteLn('the server sees the client''s port: ', A.sin_port = B.sin_port, ' ', NetAddrToStr(B.sin_addr));
  Len := SizeOf(A);
  Check('client peer', fpGetPeerName(C, @A, @Len) = 0);
  WriteLn('the client sees the server''s port: ', ntohs(A.sin_port) = Port);
  { text both ways }
  Buf := 'Hello, server';
  WriteLn('sent ', fpSend(C, @Buf, 13, 0));
  FillChar(Buf, SizeOf(Buf), 0);
  N := fpRecv(S, @Buf, 5, MSG_PEEK);
  WriteLn('peeked ', N, ' ', Buf);
  FillChar(Buf, SizeOf(Buf), 0);
  N := fpRecv(S, @Buf, SizeOf(Buf), 0);
  WriteLn('got ', N, ' ', Buf);
  { options }
  V := 1;
  Check('nodelay', fpSetSockOpt(C, IPPROTO_TCP, TCP_NODELAY, @V, SizeOf(V)) = 0);
  V := 0;
  Len := SizeOf(V);
  Check('nodelay read', (fpGetSockOpt(C, IPPROTO_TCP, TCP_NODELAY, @V, @Len) = 0) and (V <> 0));
  Len := SizeOf(V);
  Check('type', (fpGetSockOpt(C, SOL_SOCKET, SO_TYPE, @V, @Len) = 0) and (V = SOCK_STREAM));
  Len := SizeOf(V);
  Check('no error', (fpGetSockOpt(C, SOL_SOCKET, SO_ERROR, @V, @Len) = 0) and (V = 0));
  { more than one read's worth }
  SetLength(Big, 50000);
  for I := 0 to High(Big) do
    Big[I] := I * 7 mod 251;
  Sent := 0;
  Got := 0;
  Sum := 0;
  while Got < Length(Big) do
  begin
    if Sent < Length(Big) then
    begin
      N := Length(Big) - Sent;
      if N > 4096 then
        N := 4096;
      N := fpSend(S, @Big[Sent], N, 0);
      if N <= 0 then
        Break;
      Inc(Sent, N);
    end;
    N := fpRecv(C, @Buf, SizeOf(Buf), 0);
    if N <= 0 then
      Break;
    for I := 0 to N - 1 do
      if Ord(Buf[I]) = (Got + I) * 7 mod 251 then
        Inc(Sum);
    Inc(Got, N);
  end;
  WriteLn('big: ', Sent, ' ', Got, ' ', Sum);
  { one way closed, the other still open }
  Check('shutdown', fpShutdown(C, SHUT_WR) = 0);
  WriteLn('the server gets ', fpRecv(S, @Buf, SizeOf(Buf), 0));
  Buf := 'Bye';
  WriteLn('and sends ', fpSend(S, @Buf, 3, 0));
  FillChar(Buf, SizeOf(Buf), 0);
  WriteLn('the client gets ', fpRecv(C, @Buf, SizeOf(Buf), 0), ' ', Buf);
  Check('close', (CloseSocket(S) = 0) and (CloseSocket(C) = 0) and (CloseSocket(L) = 0));
  { nobody listens there now }
  C := fpSocket(AF_INET, SOCK_STREAM, 0);
  Local(B, Port);
  WriteLn('connect to a closed port: ', fpConnect(C, @B, SizeOf(B)), ' ', SocketError <> 0);
  CloseSocket(C);
end;

procedure Udp;
var
  X, Y, N: LongInt;
  A, B: TInetSockAddr;
  Len: TSockLen;
  Buf: array[0..31] of Char;
begin
  X := fpSocket(AF_INET, SOCK_DGRAM, 0);
  Y := fpSocket(AF_INET, SOCK_DGRAM, 0);
  Local(A, 0);
  Check('udp bind', (fpBind(X, @A, SizeOf(A)) = 0) and (fpBind(Y, @A, SizeOf(A)) = 0));
  Len := SizeOf(A);
  fpGetSockName(X, @A, @Len);
  Buf := 'one two';
  WriteLn('udp sent ', fpSendTo(Y, @Buf, 7, 0, @A, SizeOf(A)), ' ', fpSendTo(Y, @Buf, 3, 0, @A, SizeOf(A)));
  { a datagram a read }
  FillChar(Buf, SizeOf(Buf), 0);
  FillChar(B, SizeOf(B), 0);
  Len := SizeOf(B);
  N := fpRecvFrom(X, @Buf, SizeOf(Buf), 0, @B, @Len);
  WriteLn('udp got ', N, ' ', Buf, ' from ', NetAddrToStr(B.sin_addr));
  FillChar(Buf, SizeOf(Buf), 0);
  N := fpRecv(X, @Buf, SizeOf(Buf), 0);
  WriteLn('udp got ', N, ' ', Buf);
  { and an answer to where it came from }
  Buf := 'back';
  WriteLn('udp sent ', fpSendTo(X, @Buf, 4, 0, @B, Len));
  FillChar(Buf, SizeOf(Buf), 0);
  N := fpRecvFrom(Y, @Buf, SizeOf(Buf), 0, nil, nil);
  WriteLn('udp got ', N, ' ', Buf);
  CloseSocket(X);
  CloseSocket(Y);
end;

procedure Errors;
var
  L, M: LongInt;
  A: TInetSockAddr;
  Len: TSockLen;
  C: Char;
begin
  WriteLn('no socket: ', CloseSocket(-1), ' ', (SocketError = EsockENOTSOCK) or (SocketError = EsockEBADF));
  L := fpSocket(AF_INET, SOCK_STREAM, 0);
  C := 'x';
  WriteLn('not connected: ', fpRecv(L, @C, 1, 0), ' ', SocketError = EsockENOTCONN);
  Local(A, 0);
  fpBind(L, @A, SizeOf(A));
  fpListen(L, 1);
  Len := SizeOf(A);
  fpGetSockName(L, @A, @Len);
  M := fpSocket(AF_INET, SOCK_STREAM, 0);
  WriteLn('port taken: ', fpBind(M, @A, SizeOf(A)), ' ', SocketError = EsockADDRINUSE);
  WriteLn('no such type: ', fpSocket(AF_INET, 77, 0), ' ', SocketError <> 0);
  CloseSocket(L);
  CloseSocket(M);
end;

begin
  Tcp;
  Udp;
  Errors;
end.
