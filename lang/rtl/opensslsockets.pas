unit opensslsockets;

{ gxPascal's RTL: Free Pascal's OpenSSLSockets unit. Programs name it to have https there; here SSLSockets has it by
  itself, with OpenSSL or with what the system has instead, so this is only the handler's other name. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, Sockets, SSockets, SSLSockets, SSLBase;

type
  TOpenSSLSocketHandler = class(TSSLSocketHandler);

implementation

end.
