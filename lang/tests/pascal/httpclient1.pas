program httpclient1;
// not: web tos (they have no sockets)

{ fpHTTPClient against a server in a thread of the program: the methods, headers, forms, content by length, in chunks
  and until the end, redirects, passwords, a proxy's request line. As Free Pascal }

uses
  {$IFDEF UNIX} cthreads, {$ENDIF} SysUtils, Classes, Sockets, SSockets, fpHTTPClient;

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
      else if Path = '/chunks' then
        Say('HTTP/1.1 200 Fine'#13#10'Transfer-Encoding: chunked'#13#10#13#10'6'#13#10'first'#10#13#10 +
          '0000C;x=y'#13#10'second line'#10#13#10'1'#13#10'3'#13#10'0'#13#10#13#10)
      else if Path = '/end' then
        Say('HTTP/1.0 200 OK'#13#10#13#10 + StringOfChar('e', 10000))
      else if Path = '/old/moved' then
        Answer('302 Over There', 'Location: ../echo?new'#13#10, 'moved')
      else if Path = '/round' then
        Answer('307 Round', 'Location: /round'#13#10, '')
      else if Path = '/private' then
      begin
        if Pos('Authorization: Basic bWU6c2VjcmV0', Head) > 0 then
          Answer('200 OK', '', 'Come in')
        else
          Answer('401 No', 'WWW-Authenticate: Basic realm="x"'#13#10, 'Go away');
      end
      else if Pos('http://', Path) = 1 then
        Answer('200 Proxy', '', StringReplace(Head, #13, '', [rfReplaceAll]))
      else
        Answer('404 Not Here', '', 'nothing');
    until Pos(#10'connection: close', LowerCase(Head)) > 0;
  finally
    Data.Free;
  end;
end;

type
  TApp = class
    Client: TFPHTTPClient;
    procedure Moved(Sender: TObject; const ASrc: string; var ADest: string);
    procedure Ask(Sender: TObject; var RepeatRequest: Boolean);
    procedure Heads(Sender: TObject);
  end;

var
  Web: TWeb;
  App: TApp;
  C: TFPHTTPClient;
  Base: string;
  L: TStringList;
  M: TMemoryStream;
  S: TStringStream;
  T, Sep: string;

{ (#13 out: how a line's end is written differs) }
procedure Show(const What, Text: string);
begin
  WriteLn('-- ', What, ': ', C.ResponseStatusCode, ' ', C.ResponseStatusText, ', HTTP ', C.ServerHTTPVersion);
  WriteLn(StringReplace(StringReplace(Text, IntToStr(Web.Port), 'PORT', [rfReplaceAll]), #13, '', [rfReplaceAll]));
end;

procedure TApp.Moved(Sender: TObject; const ASrc: string; var ADest: string);
begin
  WriteLn('to ', ADest);
end;

procedure TApp.Ask(Sender: TObject; var RepeatRequest: Boolean);
begin
  WriteLn('password?');
  Client.UserName := 'me';
  Client.Password := 'secret';
  RepeatRequest := True;
end;

procedure TApp.Heads(Sender: TObject);
begin
  WriteLn('headers: ', Client.ResponseHeaders.Count);
end;

begin
  Web := TWeb.Create;
  Base := 'http://127.0.0.1:' + IntToStr(Web.Port);
  App := TApp.Create;
  C := TFPHTTPClient.Create(nil);
  App.Client := C;
  L := TStringList.Create;
  M := TMemoryStream.Create;
  Show('get', C.Get(Base + '/echo?a=1&b=%20'));
  Show('chunks', C.Get(Base + '/chunks'));
  Show('to the end', C.Get(Base + '/end'));
  C.OnHeaders := App.Heads;
  C.Get(Base + '/chunks', L);
  C.OnHeaders := nil;
  WriteLn(L.Count, ' ', L[1]);
  C.Get(Base + '/end', M);
  WriteLn(M.Size);
  try
    C.Get(Base + '/none');
  except
    on E: EHTTPClient do
      WriteLn(E.ClassName, ' ', E.Message);
  end;
  try
    C.Get('gopher://x/');
  except
    on E: EHTTPClient do
      WriteLn(E.ClassName, ' ', E.Message);
  end;
  { headers and cookies }
  C.AddHeader('X-One', '1');
  C.AddHeader('x-one', 'two');
  WriteLn(C.IndexOfHeader('X-ONE'), ' ', C.GetHeader('X-One'), ' [', C.GetHeader('X-Two'), ']');
  C.Cookies.Add('a=b');
  C.Cookies.Add('c=d');
  Show('headers', C.Get(Base + '/echo'));
  C.RequestHeaders.Clear;
  { bodies }
  C.AddHeader('Connection', 'close');
  L.Clear;
  L.Add('name=Bonnie & Clyde');
  L.Add('empty=');
  L.Add('sum=1+1=2');
  C.RequestHeaders.Add('Content-Length: 46');
  Show('form', C.FormPost(Base + '/echo', L));
  C.RequestHeaders.Clear;
  S := TStringStream.Create('a file''s text');
  M.Clear;
  C.StreamFormPost(Base + '/echo', L, 'up', 'some.txt', S, M);
  SetLength(T, M.Size);
  Move(M.Memory^, T[1], M.Size);
  T := Copy(T, Pos('boundary=', T), MaxInt);
  Sep := Copy(T, 10, Pos(#10, T) - 10);
  T := Copy(T, Pos('--' + Sep, T), MaxInt);
  T := StringReplace(T, 'octet-string', 'octet-stream', []);
  Show('file', StringReplace(T, Sep, 'BOUNDARY', [rfReplaceAll]));
  S.Free;
  C.RequestHeaders.Clear;
  Show('delete', C.Delete(Base + '/echo'));
  TFPHTTPClient.Head(Base + '/echo', L);
  WriteLn(L[0], ', ', L.Count);
  WriteLn(TFPHTTPClient.SimpleGet(Base + '/end') = C.Get(Base + '/end'));
  { redirects and passwords }
  C.AllowRedirect := True;
  C.OnRedirect := App.Moved;
  Show('redirect', C.Get(Base + '/old/moved'));
  C.MaxRedirects := 3;
  try
    C.Get(Base + '/round');
  except
    on E: EHTTPClient do
      WriteLn(E.ClassName, ' ', E.Message);
  end;
  C.OnPassword := App.Ask;
  Show('password', StringReplace(C.Get(Base + '/private'), 'Go away', '', []));
  C.UserName := '';
  { the server as a proxy }
  C.Proxy.Host := '127.0.0.1';
  C.Proxy.Port := Web.Port;
  C.Proxy.UserName := 'u';
  C.Proxy.Password := 'p';
  Show('proxy', C.Get('http://far.away.invalid:81/x?y'));
  WriteLn(EncodeURLElement('a b/c?d=e&f_g%' + #1), ' ', DecodeURLElement('a%20b%2Fc%'));
  Web.Stop;
  Web.Free;
  M.Free;
  L.Free;
  C.Free;
  App.Free;
end.
