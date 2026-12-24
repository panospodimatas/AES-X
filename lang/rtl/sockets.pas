unit sockets;

{ gxPascal's RTL: Free Pascal's Sockets unit -- the systems' sockets under one set of names (fpSocket, fpBind,
  fpConnect, fpSend ...), Internet addresses as text and back. A socket is a number, not a SysUtils file handle on
  Windows: CloseSocket closes it. A call that fails gives -1 and SocketError says why (Esock... constants).

  The calls are nprt's npsock.c: the system's own on Linux, BSD and GemX, Winsock 2 on Windows (loaded and started
  at the first call). The web page and the Atari have no sockets: every call fails there; the address routines work
  everywhere. The numbers (AF_INET, SO_REUSEADDR ...) are sockconst.inc's, from the systems' own headers.

  Not here: Free Pascal's deprecated Text and File calls (Sock2Text, Accept and Connect with SockIn and SockOut);
  SSockets' TSocketStream does that work. Written from Free Pascal's documentation and declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  CTypes;

{$I sockconst.inc}

const
  { Is a socket for reading or for writing }
  S_IN = 0;
  S_OUT = 1;

  INADDR_ANY = Cardinal(0);
  INADDR_NONE = Cardinal($FFFFFFFF);

type
{$IFDEF WINDOWS}
  { (as Free Pascal has them there: Winsock's lengths are 32 bits) }
  size_t = cuint32;
  ssize_t = cint32;
  TSockLen = cint;
{$ELSE}
  size_t = PtrUInt;
  ssize_t = PtrInt;
  TSockLen = cuint32;
{$ENDIF}
  PSockLen = ^TSockLen;

{$IFDEF BSD}
  { (an address starts with its length there: the system fills it in) }
  sa_family_t = cuchar;
{$ELSE}
  sa_family_t = cushort;
{$ENDIF}

  pin_addr = ^in_addr;
  in_addr = packed record
    case Boolean of
      True: (s_addr: cuint32);
      False: (s_bytes: packed array[1..4] of Byte);
  end;
  TIn_addr = in_addr;
  TInAddr = in_addr;
  PInAddr = pin_addr;

  psockaddr_in = ^sockaddr_in;
  sockaddr_in = packed record
{$IFDEF BSD}
    sin_len: cuchar;
{$ENDIF}
    sin_family: sa_family_t;
    sin_port: cushort;
    sin_addr: in_addr;
    xpad: array[0..7] of Char;
  end;
  TInetSockAddr = sockaddr_in;
  PInetSockAddr = psockaddr_in;

  psockaddr = ^sockaddr;
  sockaddr = packed record
{$IFDEF BSD}
    sa_len: cuchar;
{$ENDIF}
    case Integer of
      0: (sa_family: sa_family_t;
          sa_data: packed array[0..13] of cuint8);
      1: (sin_family: sa_family_t;
          sin_port: cushort;
          sin_addr: in_addr;
          sin_zero: packed array[0..7] of cuint8);
  end;
  TSockAddr = sockaddr;

  plinger = ^linger;
{$IFDEF WINDOWS}
  { (Winsock's struct linger is two 16-bit numbers. Free Pascal's Sockets has two cints there too: Windows takes the
    first one's halves, so the seconds are lost) }
  linger = packed record
    l_onoff: cushort;
    l_linger: cushort;
  end;
{$ELSE}
  linger = packed record
    l_onoff: cint;
    l_linger: cint;
  end;
{$ENDIF}
  TLinger = linger;

  pin6_addr = ^in6_addr;
  in6_addr = packed record
    case Byte of
      0: (u6_addr8: array[0..15] of Byte);
      1: (u6_addr16: array[0..7] of Word);
      2: (u6_addr32: array[0..3] of Cardinal);
      3: (s6_addr8: array[0..15] of ShortInt);
      4: (s6_addr: array[0..15] of ShortInt);
      5: (s6_addr16: array[0..7] of SmallInt);
      6: (s6_addr32: array[0..3] of LongInt);
  end;
  Tin6_addr = in6_addr;
  TIn6Addr = in6_addr;
  PIn6Addr = pin6_addr;

  psockaddr_in6 = ^sockaddr_in6;
  sockaddr_in6 = packed record
{$IFDEF BSD}
    sin6_len: cuint8;
{$ENDIF}
    sin6_family: sa_family_t;
    sin6_port: cuint16;
    sin6_flowinfo: cuint32;
    sin6_addr: in6_addr;
    sin6_scope_id: cuint32;
  end;
  TInetSockAddr6 = sockaddr_in6;
  PInetSockAddr6 = psockaddr_in6;
  TSockAddr6 = sockaddr_in6;
  PSockAddr6 = ^TSockAddr6;

  psockaddr_un = ^sockaddr_un;
  sockaddr_un = packed record
{$IFDEF BSD}
    sun_len: cuint8;
{$ENDIF}
    sun_family: sa_family_t;
    sun_path: array[0..107] of Char;
  end;

{$IFDEF UNIX}
  TUnixSockAddr = packed record
{$IFDEF BSD}
    sa_len: cuchar;
{$ENDIF}
    family: sa_family_t;
    path: array[0..107] of Char;
  end;
{$ENDIF}

  TSockPairArray = array[0..1] of LongInt;
  TSockArray = array[1..2] of LongInt;
  TSocket = LongInt;

function socketerror: cint;

function fpsocket(domain: cint; xtype: cint; protocol: cint): cint;
function fprecv(s: cint; buf: Pointer; len: size_t; flags: cint): ssize_t;
function fprecvfrom(s: cint; buf: Pointer; len: size_t; flags: cint; from: psockaddr; fromlen: PSockLen): ssize_t;
function fpsend(s: cint; msg: Pointer; len: size_t; flags: cint): ssize_t;
function fpsendto(s: cint; msg: Pointer; len: size_t; flags: cint; tox: psockaddr; tolen: TSockLen): ssize_t;
function fpbind(s: cint; addrx: psockaddr; addrlen: TSockLen): cint;
function fplisten(s: cint; backlog: cint): cint;
function fpaccept(s: cint; addrx: psockaddr; addrlen: PSockLen): cint;
function fpconnect(s: cint; name: psockaddr; namelen: TSockLen): cint;
function fpshutdown(s: cint; how: cint): cint;
function fpgetsockname(s: cint; name: psockaddr; namelen: PSockLen): cint;
function fpgetpeername(s: cint; name: psockaddr; namelen: PSockLen): cint;
function fpgetsockopt(s: cint; level: cint; optname: cint; optval: Pointer; optlen: PSockLen): cint;
function fpsetsockopt(s: cint; level: cint; optname: cint; optval: Pointer; optlen: TSockLen): cint;
{ (Unix alone: Windows has no pairs) }
function fpsocketpair(d: cint; xtype: cint; protocol: cint; sv: pcint): cint;

function CloseSocket(Sock: LongInt): LongInt;

{$IFDEF UNIX}
{ A file's name as an AF_UNIX address, and its length for fpBind and fpConnect }
procedure Str2UnixSockAddr(const addr: string; var t: TUnixSockAddr; var len: LongInt);
function Bind(Sock: LongInt; const addr: string): Boolean;
{$ENDIF}

{ Numbers in the network's byte order (the highest byte first), and back }
function htonl(host: Cardinal): Cardinal;
function ntohl(net: Cardinal): Cardinal;
function htons(host: Word): Word;
function ntohs(net: Word): Word;

{ Addresses as text. Net: the network's byte order, as sin_addr has it. Host: this CPU's. A text that is no address
  gives 0 (the Try functions: False) }
function NetAddrToStr(Entry: in_addr): AnsiString;
function HostAddrToStr(Entry: in_addr): AnsiString;
function StrToHostAddr(IP: AnsiString): in_addr;
function StrToNetAddr(IP: AnsiString): in_addr;
function TryStrToHostAddr(IP: AnsiString; out ip4: in_addr): Boolean;

function HostToNet(Host: in_addr): in_addr; overload;
function NetToHost(Net: in_addr): in_addr; overload;
function HostToNet(Host: LongInt): LongInt; overload;
function NetToHost(Net: LongInt): LongInt; overload;
function ShortHostToNet(Host: Word): Word;
function ShortNetToHost(Net: Word): Word;

{ IPv6: always in the network's order }
function HostAddrToStr6(Entry: Tin6_addr): AnsiString;
function StrToHostAddr6(IP: AnsiString): Tin6_addr;
function NetAddrToStr6(Entry: Tin6_addr): AnsiString;
function StrToNetAddr6(IP: AnsiString): Tin6_addr;
function TryStrToHostAddr6(IP: AnsiString; out ip6: in6_addr): Boolean;

const
  NoAddress: in_addr = (s_addr: 0);
  NoNet: in_addr = (s_addr: 0);
  NoAddress6: in6_addr = (u6_addr16: (0, 0, 0, 0, 0, 0, 0, 0));
  NoNet6: in6_addr = (u6_addr16: (0, 0, 0, 0, 0, 0, 0, 0));

{$IFDEF WINDOWS}
var
  { (Free Pascal's: Winsock is not cleaned up. gxPascal never does: Windows does, when the program ends) }
  NoWinsockCleanupCall: Boolean = False;
{$ENDIF}

implementation

function np_sock_error: LongInt; external;
function np_sock_socket(Domain, Kind, Protocol: LongInt): LongInt; external;
function np_sock_pair(Domain, Kind, Protocol: LongInt; Sv: Pointer): LongInt; external;
function np_sock_close(S: LongInt): LongInt; external;
function np_sock_recv(S: LongInt; Buf: Pointer; Len: PtrInt; Flags: LongInt): PtrInt; external;
function np_sock_recvfrom(S: LongInt; Buf: Pointer; Len: PtrInt; Flags: LongInt; Addr, AddrLen: Pointer): PtrInt;
  external;
function np_sock_send(S: LongInt; Buf: Pointer; Len: PtrInt; Flags: LongInt): PtrInt; external;
function np_sock_sendto(S: LongInt; Buf: Pointer; Len: PtrInt; Flags: LongInt; Addr: Pointer; AddrLen: LongInt): PtrInt;
  external;
function np_sock_bind(S: LongInt; Addr: Pointer; Len: LongInt): LongInt; external;
function np_sock_connect(S: LongInt; Addr: Pointer; Len: LongInt): LongInt; external;
function np_sock_listen(S, Backlog: LongInt): LongInt; external;
function np_sock_accept(S: LongInt; Addr, Len: Pointer): LongInt; external;
function np_sock_shutdown(S, How: LongInt): LongInt; external;
function np_sock_name(S: LongInt; Addr, Len: Pointer; Peer: LongInt): LongInt; external;
function np_sock_getopt(S, Level, Opt: LongInt; Val, Len: Pointer): LongInt; external;
function np_sock_setopt(S, Level, Opt: LongInt; Val: Pointer; Len: LongInt): LongInt; external;

{ ---- the calls ---- }

function socketerror: cint;
begin
  Result := np_sock_error;
end;

function fpsocket(domain: cint; xtype: cint; protocol: cint): cint;
begin
  Result := np_sock_socket(domain, xtype, protocol);
end;

function fprecv(s: cint; buf: Pointer; len: size_t; flags: cint): ssize_t;
begin
  Result := np_sock_recv(s, buf, len, flags);
end;

function fprecvfrom(s: cint; buf: Pointer; len: size_t; flags: cint; from: psockaddr; fromlen: PSockLen): ssize_t;
begin
  Result := np_sock_recvfrom(s, buf, len, flags, from, fromlen);
end;

function fpsend(s: cint; msg: Pointer; len: size_t; flags: cint): ssize_t;
begin
  Result := np_sock_send(s, msg, len, flags);
end;

function fpsendto(s: cint; msg: Pointer; len: size_t; flags: cint; tox: psockaddr; tolen: TSockLen): ssize_t;
begin
  Result := np_sock_sendto(s, msg, len, flags, tox, tolen);
end;

function fpbind(s: cint; addrx: psockaddr; addrlen: TSockLen): cint;
begin
  Result := np_sock_bind(s, addrx, addrlen);
end;

function fplisten(s: cint; backlog: cint): cint;
begin
  Result := np_sock_listen(s, backlog);
end;

function fpaccept(s: cint; addrx: psockaddr; addrlen: PSockLen): cint;
begin
  Result := np_sock_accept(s, addrx, addrlen);
end;

function fpconnect(s: cint; name: psockaddr; namelen: TSockLen): cint;
begin
  Result := np_sock_connect(s, name, namelen);
end;

function fpshutdown(s: cint; how: cint): cint;
begin
  Result := np_sock_shutdown(s, how);
end;

function fpgetsockname(s: cint; name: psockaddr; namelen: PSockLen): cint;
begin
  Result := np_sock_name(s, name, namelen, 0);
end;

function fpgetpeername(s: cint; name: psockaddr; namelen: PSockLen): cint;
begin
  Result := np_sock_name(s, name, namelen, 1);
end;

function fpgetsockopt(s: cint; level: cint; optname: cint; optval: Pointer; optlen: PSockLen): cint;
begin
  Result := np_sock_getopt(s, level, optname, optval, optlen);
end;

function fpsetsockopt(s: cint; level: cint; optname: cint; optval: Pointer; optlen: TSockLen): cint;
begin
  Result := np_sock_setopt(s, level, optname, optval, optlen);
end;

function fpsocketpair(d: cint; xtype: cint; protocol: cint; sv: pcint): cint;
begin
  Result := np_sock_pair(d, xtype, protocol, sv);
end;

function CloseSocket(Sock: LongInt): LongInt;
begin
  Result := np_sock_close(Sock);
end;

{$IFDEF UNIX}
procedure Str2UnixSockAddr(const addr: string; var t: TUnixSockAddr; var len: LongInt);
const
  { (the BSDs' path is 104 bytes, the zero with it; Linux's 108) }
  Room = {$IFDEF BSD} 103 {$ELSE} 107 {$ENDIF};
var
  N: LongInt;
begin
  FillChar(t, SizeOf(t), 0);
  N := Length(addr);
  if N > Room then
    N := Room;
  t.family := AF_UNIX;
  if N > 0 then
    Move(addr[1], t.path[0], N);
  len := 2 + N + 1;             { (the family, or the length and the family; the path; its zero) }
{$IFDEF BSD}
  t.sa_len := len;
{$ENDIF}
end;

function Bind(Sock: LongInt; const addr: string): Boolean;
var
  A: TUnixSockAddr;
  L: LongInt;
begin
  Str2UnixSockAddr(addr, A, L);
  Result := fpbind(Sock, psockaddr(@A), L) = 0;
end;
{$ENDIF}

{ ---- byte order ---- }

function htonl(host: Cardinal): Cardinal;
begin
{$IFDEF ENDIAN_BIG}
  Result := host;
{$ELSE}
  Result := SwapEndian(host);
{$ENDIF}
end;

function ntohl(net: Cardinal): Cardinal;
begin
  Result := htonl(net);
end;

function htons(host: Word): Word;
begin
{$IFDEF ENDIAN_BIG}
  Result := host;
{$ELSE}
  Result := SwapEndian(host);
{$ENDIF}
end;

function ntohs(net: Word): Word;
begin
  Result := htons(net);
end;

function HostToNet(Host: in_addr): in_addr;
begin
  Result.s_addr := htonl(Host.s_addr);
end;

function NetToHost(Net: in_addr): in_addr;
begin
  Result.s_addr := ntohl(Net.s_addr);
end;

function HostToNet(Host: LongInt): LongInt;
begin
  Result := LongInt(htonl(Cardinal(Host)));
end;

function NetToHost(Net: LongInt): LongInt;
begin
  Result := LongInt(ntohl(Cardinal(Net)));
end;

function ShortHostToNet(Host: Word): Word;
begin
  Result := htons(Host);
end;

function ShortNetToHost(Net: Word): Word;
begin
  Result := ntohs(Net);
end;

{ ---- IPv4 as text ---- }

function NetAddrToStr(Entry: in_addr): AnsiString;
var
  I: Integer;
  S: string[3];
begin
  Result := '';
  for I := 1 to 4 do
  begin
    Str(Entry.s_bytes[I], S);
    if I > 1 then
      Result := Result + '.';
    Result := Result + S;
  end;
end;

function HostAddrToStr(Entry: in_addr): AnsiString;
begin
  Result := NetAddrToStr(HostToNet(Entry));
end;

{ The decimal byte IP has at P, one to three digits: its value, P after it; -1 no byte }
function DecByte(const IP: AnsiString; var P: Integer): Integer;
var
  N: Integer;
begin
  Result := 0;
  N := 0;
  while (P <= Length(IP)) and (IP[P] in ['0'..'9']) and (N < 4) do
  begin
    Result := Result * 10 + Ord(IP[P]) - Ord('0');
    Inc(P);
    Inc(N);
  end;
  if (N = 0) or (N > 3) or (Result > 255) then
    Result := -1;
end;

{ a.b.c.d, from P to the end of IP }
function DottedQuad(const IP: AnsiString; P: Integer; out Net: in_addr): Boolean;
var
  I, V: Integer;
begin
  Result := False;
  Net.s_addr := 0;
  for I := 1 to 4 do
  begin
    if I > 1 then
    begin
      if (P > Length(IP)) or (IP[P] <> '.') then
        Exit;
      Inc(P);
    end;
    V := DecByte(IP, P);
    if V < 0 then
      Exit;
    Net.s_bytes[I] := V;
  end;
  Result := P > Length(IP);
end;

function TryStrToHostAddr(IP: AnsiString; out ip4: in_addr): Boolean;
var
  Net: in_addr;
begin
  ip4.s_addr := 0;
  Result := DottedQuad(IP, 1, Net);
  if Result then
    ip4 := NetToHost(Net);
end;

function StrToHostAddr(IP: AnsiString): in_addr;
begin
  TryStrToHostAddr(IP, Result);
end;

function StrToNetAddr(IP: AnsiString): in_addr;
begin
  Result := HostToNet(StrToHostAddr(IP));
end;

{ ---- IPv6 as text ---- }

{ Eight groups of four hexadecimal digits, the longest run of zero groups (the first of equal ones) as '::' }
function HostAddrToStr6(Entry: Tin6_addr): AnsiString;
const
  Hex: array[0..15] of Char = '0123456789ABCDEF';
var
  I, Start, Best, BestLen: Integer;
  W: Word;
begin
  Best := -1;
  BestLen := 0;
  Start := -1;
  for I := 0 to 7 do
    if Entry.u6_addr16[I] <> 0 then
      Start := -1
    else
    begin
      if Start < 0 then
        Start := I;
      if I - Start + 1 > BestLen then
      begin
        Best := Start;
        BestLen := I - Start + 1;
      end;
    end;
  Result := '';
  I := 0;
  while I < 8 do
    if I = Best then
    begin
      Result := Result + '::';
      Inc(I, BestLen);
    end
    else
    begin
      if (I > 0) and (I <> Best + BestLen) then
        Result := Result + ':';
      W := ntohs(Entry.u6_addr16[I]);
      Result := Result + Hex[W shr 12] + Hex[(W shr 8) and 15] + Hex[(W shr 4) and 15] + Hex[W and 15];
      Inc(I);
    end;
end;

function TryStrToHostAddr6(IP: AnsiString; out ip6: in6_addr): Boolean;
var
  Groups: array[0..7] of Word;
  N, Gap, P, D, I: Integer;
  V: LongInt;
  C: Char;
  Quad: in_addr;
begin
  Result := False;
  FillChar(ip6, SizeOf(ip6), 0);
  if (Length(IP) < 2) or (Length(IP) > 45) then
    Exit;
  N := 0;
  Gap := -1;                    { the group '::' stands before }
  P := 1;
  if IP[1] = ':' then
  begin
    if IP[2] <> ':' then
      Exit;
    Gap := 0;
    P := 3;
  end;
  while P <= Length(IP) do
  begin
    { a group, or the IPv4 address that may end it all }
    V := 0;
    D := 0;
    I := P;
    while (P <= Length(IP)) and (D < 5) do
    begin
      C := UpCase(IP[P]);
      case C of
        '0'..'9': V := V * 16 + Ord(C) - Ord('0');
        'A'..'F': V := V * 16 + Ord(C) - Ord('A') + 10;
      else
        Break;
      end;
      Inc(P);
      Inc(D);
    end;
    if (D = 0) or (D > 4) then
      Exit;
    if (P <= Length(IP)) and (IP[P] = '.') then
    begin
      if (N > 6) or not DottedQuad(IP, I, Quad) then
        Exit;
      Groups[N] := Quad.s_bytes[1] shl 8 + Quad.s_bytes[2];
      Groups[N + 1] := Quad.s_bytes[3] shl 8 + Quad.s_bytes[4];
      Inc(N, 2);
      P := Length(IP) + 1;
      Break;
    end;
    if N > 7 then
      Exit;
    Groups[N] := V;
    Inc(N);
    if P > Length(IP) then
      Break;
    { ':' and another group, or '::' }
    if IP[P] <> ':' then
      Exit;
    Inc(P);
    if P > Length(IP) then
      Exit;
    if IP[P] = ':' then
    begin
      if Gap >= 0 then
        Exit;
      Gap := N;
      Inc(P);
    end;
  end;
  { '::' is one group of zeros at least }
  if (Gap < 0) and (N <> 8) or (Gap >= 0) and (N > 7) then
    Exit;
  if Gap < 0 then
    Gap := 8;
  for I := 0 to N - 1 do
    if I < Gap then
      ip6.u6_addr16[I] := htons(Groups[I])
    else
      ip6.u6_addr16[8 - N + I] := htons(Groups[I]);
  Result := True;
end;

function StrToHostAddr6(IP: AnsiString): Tin6_addr;
begin
  TryStrToHostAddr6(IP, Result);
end;

function NetAddrToStr6(Entry: Tin6_addr): AnsiString;
begin
  Result := HostAddrToStr6(Entry);
end;

function StrToNetAddr6(IP: AnsiString): Tin6_addr;
begin
  TryStrToHostAddr6(IP, Result);
end;

end.
