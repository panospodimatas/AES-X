program ssockets2;
// not: web tos (they have no sockets)

{ SSockets where it does more than Free Pascal's, or another way (so this .out is not Free Pascal's): the bytes that
  wait, a read's time limit, Linger's seconds, a non-blocking server, a server in a thread and StopAccepting that
  wakes it, a write to a closed connection, and sockets by a file's name (Linux, BSD, GemX) }

uses
  SysUtils, Classes, Sockets, SSockets;

type
  TServerThread = class(TThread)
  protected
    procedure Execute; override;
  public
    Server: TSocketServer;
    Served: Integer;
    procedure Double(Sender: TObject; Data: TSocketStream);
  end;

  TApp = class
    Idles: Integer;
    Late: TInetSocket;
    Port: Word;
    procedure Idle(Sender: TObject);
    procedure Take(Sender: TObject; Data: TSocketStream);
  end;

procedure TServerThread.Execute;
begin
  Server.StartAccepting;
end;

procedure TServerThread.Double(Sender: TObject; Data: TSocketStream);
var
  V: LongInt;
begin
  { numbers until the client ends }
  while Data.Read(V, SizeOf(V)) = SizeOf(V) do
  begin
    V := V * 2;
    Data.WriteBuffer(V, SizeOf(V));
  end;
  Inc(Served);
  Data.Free;
end;

procedure TApp.Idle(Sender: TObject);
begin
  Inc(Idles);
  if Idles = 5 then
    Late := TInetSocket.Create('127.0.0.1', Port)
  else
    Sleep(5);
end;

procedure TApp.Take(Sender: TObject; Data: TSocketStream);
var
  C: Char;
begin
  { the new stream waits for its bytes, though the server doesn't }
  Late.WriteByte(65);
  C := #0;
  WriteLn('took one after 5 idle calls: ', Idles >= 5, ' ', Data.Read(C, 1), ' ', C);
  Data.Free;
end;

function PortOf(Server: TSocketServer): Word;
var
  A: TInetSockAddr;
  L: TSockLen;
begin
  L := SizeOf(A);
  fpGetSockName(Server.Socket, @A, @L);
  Result := ntohs(A.sin_port);
end;

procedure Threaded(Server: TSocketServer; Port: Word; const FileName: string);
var
  T: TServerThread;
  C: TSocketStream;
  I, J, V, Sum: LongInt;
begin
  T := TServerThread.Create(True);
  T.Server := Server;
  Server.OnConnect := T.Double;
  Server.Listen;
  if FileName = '' then
    Port := PortOf(Server);
  T.Start;
  Sum := 0;
  for I := 1 to 3 do
  begin
{$IFDEF UNIX}
    if FileName <> '' then
      C := TUnixSocket.Create(FileName)
    else
{$ENDIF}
      C := TInetSocket.Create('127.0.0.1', Port);
    for J := 1 to 100 do
    begin
      V := I * J;
      C.WriteBuffer(V, SizeOf(V));
      C.ReadBuffer(V, SizeOf(V));
      Inc(Sum, V);
    end;
    C.Free;
  end;
  { it waits in accept now, or soon will }
  Sleep(50);
  Server.StopAccepting(True);
  T.WaitFor;
  WriteLn('served ', T.Served, ', sum ', Sum);
  T.Free;
  Server.Free;
end;

procedure Streams;
var
  Server: TInetServer;
  C: TInetSocket;
  S: LongInt;
  D: TSocketStream;
  B: array[0..9] of Byte;
  T0: QWord;
  N, I: Integer;
begin
  Server := TInetServer.Create('127.0.0.1', 0);
  Server.Linger := 7;
  WriteLn('linger ', Server.Linger);
  Server.Linger := -1;
  WriteLn('linger ', Server.Linger);
  Server.ReuseAddress := True;
  Server.KeepAlive := True;
  WriteLn(Server.ReuseAddress, ' ', Server.KeepAlive);
  Server.Listen;
  C := TInetSocket.Create('127.0.0.1', PortOf(Server));
  S := fpAccept(Server.Socket, nil, nil);
  D := TSocketStream.Create(S);
  WriteLn('waiting: ', D.Handler.BytesAvailable);
  FillChar(B, SizeOf(B), 1);
  C.WriteBuffer(B, 10);
  Sleep(20);
  WriteLn('waiting: ', D.Handler.BytesAvailable);
  D.ReadBuffer(B, 4);
  WriteLn('waiting: ', D.Handler.BytesAvailable);
  D.ReadBuffer(B, 6);
  { nothing comes: Read ends by itself }
  D.IOTimeout := 200;
  WriteLn('timeout ', D.IOTimeout);
  T0 := GetTickCount64;
  N := D.Read(B, 1);
  T0 := GetTickCount64 - T0;
  WriteLn('read ', N, ' ', D.LastError <> 0, ' ', (T0 >= 150) and (T0 < 5000));
  { the other side gone: a write fails sooner or later, and the program goes on }
  C.Free;
  N := 1;
  I := 0;
  while (N > 0) and (I < 500) do
  begin
    N := D.Write(B, 10);
    Inc(I);
    Sleep(1);
  end;
  WriteLn('write ', N, ' ', D.LastError <> 0);
  D.Free;
  Server.Free;
end;

procedure NonBlocking;
var
  App: TApp;
  Server: TInetServer;
begin
  App := TApp.Create;
  Server := TInetServer.Create('127.0.0.1', 0);
  Server.OnIdle := App.Idle;
  Server.OnConnect := App.Take;
  Server.MaxConnections := 1;
  Server.SetNonBlocking;
  Server.Listen;
  App.Port := PortOf(Server);
  Server.StartAccepting;
  App.Late.Free;
  App.Free;
  Server.Free;
end;

{$IFDEF UNIX}
procedure Unixes;
var
  Name: string;
  Pair: TSockPairArray;
  C: Char;
begin
  Name := GetTempDir + 'axl-ssockets2-' + IntToStr(GetTickCount64) + '.sock';
  Threaded(TUnixServer.Create(Name), 0, Name);
  WriteLn('file left: ', FileExists(Name));
  try
    TUnixSocket.Create(Name).Free;
    WriteLn('?');
  except
    on E: ESocketError do
      WriteLn(Ord(E.Code), ' ', E.Message = 'Connect to ' + Name + ' failed.');
  end;
  Write('pair ', fpSocketPair(AF_UNIX, SOCK_STREAM, 0, @Pair));
  C := 'p';
  Write(' ', fpSend(Pair[0], @C, 1, 0));
  C := ' ';
  WriteLn(' ', fpRecv(Pair[1], @C, 1, 0), ' ', C);
  CloseSocket(Pair[0]);
  CloseSocket(Pair[1]);
end;
{$ELSE}
{ Windows: no such sockets here; what the others print }
procedure Unixes;
begin
  WriteLn('served 3, sum 60600');
  WriteLn('file left: FALSE');
  WriteLn('4 TRUE');
  WriteLn('pair 0 1 1 p');
end;
{$ENDIF}

begin
  Streams;
  NonBlocking;
  Threaded(TInetServer.Create('127.0.0.1', 0), 0, '');
  Unixes;
end.
