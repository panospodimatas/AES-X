program httpclient2;
// not: web tos (they have no sockets)

{ fpHTTPClient where ours does more than Free Pascal's: an answer that breaks off is an error, 1xx answers are passed
  over, connections are kept and made anew when the server has closed them, another host gets no password and no
  cookies, a 303 sends no body, the server's status in the exception, time limits; and https to what is no https }

uses
  {$IFDEF UNIX} cthreads, {$ENDIF} SysUtils, Classes, Sockets, SSockets, SSLSockets, fpHTTPClient;

type
  { One answer a connection, or until the client closes (KEEP): what it is depends on the address }
  TWeb = class(TThread)
  private
    FServer: TInetServer;
    procedure Serve(Sender: TObject; Data: TSocketStream);
  protected
    procedure Execute; override;
  public
    Port: Word;
    Connections: Integer;
    constructor Create;
    procedure Stop;
  end;

constructor TWeb.Create;
var
  A: TInetSockAddr;
  L: TSockLen;
begin
  FServer := TInetServer.Create('127.0.0.1', 0);
  FServer.OnConnect := Serve;
  FServer.Listen;
  L := SizeOf(A);
  fpGetSockName(FServer.Socket, @A, @L);
  Port := ntohs(A.sin_port);
  inherited Create(False);
end;

procedure TWeb.Execute;
begin
  FServer.StartAccepting;
end;

{ (a last connection wakes the one that waits) }
procedure TWeb.Stop;
begin
  FServer.StopAccepting;
  TInetSocket.Create('127.0.0.1', Port).Free;
  WaitFor;
  FServer.Free;
end;

procedure TWeb.Serve(Sender: TObject; Data: TSocketStream);
var
  Head, Body, Path, S: string;
  Len, P: Integer;
  C: Char;

  procedure Say(const T: string);
  begin
    Data.WriteBuffer(T[1], Length(T));
  end;

  procedure Answer(const Status, Headers, Text: string);
  begin
    S := 'HTTP/1.1 ' + Status + #13#10 + Headers + 'Content-Length: ' + IntToStr(Length(Text)) + #13#10#13#10;
    if Copy(Head, 1, 4) <> 'HEAD' then
      S := S + Text;
    Say(S);
  end;

begin
  Inc(Connections);
  try
    repeat
      Head := '';
      while Pos(#13#10#13#10, Head) = 0 do
      begin
        if Data.Read(C, 1) <> 1 then
          Exit;
        Head := Head + C;
        if Head = #22 then
          Exit;                 { (TLS) }
      end;
      Len := 0;
      P := Pos('content-length:', LowerCase(Head));
      if P > 0 then
      begin
        S := Copy(Head, P + 15, 20);
        Len := StrToInt(Trim(Copy(S, 1, Pos(#13, S) - 1)));
      end;
      SetLength(Body, Len);
      if Len > 0 then
        Data.ReadBuffer(Body[1], Len);
      Path := Copy(Head, Pos(' ', Head) + 1, MaxInt);
      Path := Copy(Path, 1, Pos(' ', Path) - 1);
      Head := StringReplace(Head, IntToStr(Port), 'PORT', [rfReplaceAll]);
      if Pos('/echo', Path) = 1 then
        Answer('200 OK', 'Content-Type: text/plain'#13#10, StringReplace(Head, #13, '', [rfReplaceAll]) + Body)
      else if Path = '/short' then
      begin
        Say('HTTP/1.1 200 OK'#13#10'Content-Length: 100'#13#10#13#10'only this');
        Exit;
      end
      else if Path = '/short-chunk' then
      begin
        Say('HTTP/1.1 200 OK'#13#10'Transfer-Encoding: chunked'#13#10#13#10'20'#13#10'only this');
        Exit;
      end
      else if Path = '/bad-chunk' then
      begin
        Say('HTTP/1.1 200 OK'#13#10'Transfer-Encoding: chunked'#13#10#13#10'zz'#13#10#13#10);
        Exit;
      end
      else if Path = '/shut' then
        Exit
      else if Path = '/early' then
      begin
        Say('HTTP/1.1 100 Continue'#13#10#13#10'HTTP/1.1 103 Early Hints'#13#10'Link: x'#13#10#13#10);
        Answer('200 OK', '', 'after two others');
      end
      else if Path = '/slow' then
      begin
        Sleep(1000);
        Exit;
      end
      else if Path = '/login' then
        Answer('302 Found', 'Location: /echo'#13#10'Set-Cookie: id=7; Path=/; HttpOnly'#13#10 +
          'Set-Cookie: x=y'#13#10'Set-Cookie: id=8'#13#10, 'on with you')
      else if Path = '/abroad' then
        Answer('302 Found', 'Location: http://localhost:' + IntToStr(Port) + '/echo'#13#10, '')
      else if Path = '/see' then
        Answer('303 See Other', 'Location: /echo'#13#10, '')
      else if Path = '/again' then
        Answer('307 Again', 'Location: /echo'#13#10, '')
      else if Path = '/last' then
        Answer('200 OK', 'Connection: close'#13#10, 'I close, as I say')
      else if Path = '/bye' then
      begin
        Answer('200 OK', '', 'I close without a word');
        Exit;
      end
      else
        Answer('404 Not Here', '', 'nothing');
    until Pos(#10'connection: close', LowerCase(Head)) > 0;
  finally
    Data.Free;
  end;
end;

var
  Web: TWeb;
  C: TFPHTTPClient;
  Base: string;

function Clean(const Text: string): string;
begin
  Result := StringReplace(Text, IntToStr(Web.Port), 'PORT', [rfReplaceAll]);
end;

procedure Get(const Path: string);
var
  At: Integer;
begin
  At := Web.Connections;
  WriteLn('-- ', Path);
  try
    WriteLn(Clean(C.Get(Base + Path)));
    WriteLn('(', C.ResponseStatusCode, ', new connections: ', Web.Connections - At, ')');
  except
    on E: EHTTPClient do
      WriteLn(E.ClassName, ' ', E.StatusCode, ' ', E.StatusText, ': ', E.Message);
  end;
end;

begin
  Web := TWeb.Create;
  Base := 'http://127.0.0.1:' + IntToStr(Web.Port);
  C := TFPHTTPClient.Create(nil);
  Get('/short');
  Get('/short-chunk');
  Get('/bad-chunk');
  Get('/shut');
  Get('/none');
  Get('/early');
  C.IOTimeout := 200;
  Get('/slow');
  C.IOTimeout := 0;
  { the cookies: names and values; all that came on the way }
  C.AllowRedirect := True;
  Get('/login');
  WriteLn(C.Cookies.CommaText);
  C.Cookies.Clear;
  { another host (another name is one): no password, no cookies }
  C.UserName := 'me';
  C.Password := 'secret';
  C.Cookies.Add('mine=1');
  C.AddHeader('Cookie', 'also=2');
  Get('/abroad');
  C.UserName := '';
  C.RequestHeaders.Clear;
  C.Cookies.Clear;
  { a form's answer is elsewhere }
  C.RequestBody := TStringStream.Create('the form');
  C.AddHeader('Content-Type', 'text/plain');
  WriteLn(Clean(C.Post(Base + '/see')));
  WriteLn(Clean(C.Post(Base + '/again')));
  C.RequestBody.Free;
  C.RequestBody := nil;
  C.RequestHeaders.Clear;
  { an address with what can't be in one }
  WriteLn(Clean(C.Get(Base + '/echo/a b'#13#10'X: y')));
  { (Free Pascal's adds a '/' to this one) }
  WriteLn(Clean(C.Get(Base + '/echo/Special:Page')));
  { one connection for many; and the server closes one }
  C.KeepConnection := True;
  Get('/echo');
  Get('/early');
  Get('/login');
  Get('/echo');
  Get('/last');
  Get('/echo');
  Get('/bye');
  Get('/echo');
  WriteLn(C.Connected);
  C.KeepConnection := False;
  WriteLn(C.Connected);
  { no TLS there: an exception that says more than "failed" }
  try
    C.Get('https://127.0.0.1:' + IntToStr(Web.Port) + '/');
    WriteLn('?');
  except
    on E: ESSLSocketError do
      WriteLn(E.ClassName, ' ', Ord(E.Code), ' ', Pos('Connect to 127.0.0.1:PORT failed. ', Clean(E.Message)), ' ',
        Length(E.Message) > 45);
  end;
  C.Free;
  Web.Stop;
  Web.Free;
end.
