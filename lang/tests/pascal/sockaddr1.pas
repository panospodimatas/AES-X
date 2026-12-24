program sockaddr1;

{ Sockets' routines without a socket: byte order, IPv4 and IPv6 addresses as text and back, what is no address }

uses
  Sockets;

procedure V4(const S: string);
var
  A: in_addr;
begin
  if TryStrToHostAddr(S, A) then
    WriteLn('"', S, '" ', A.s_addr, ' ', HostAddrToStr(A), ' ', NetAddrToStr(StrToNetAddr(S)))
  else
    WriteLn('"', S, '" no address, ', A.s_addr, ' ', StrToHostAddr(S).s_addr);
end;

procedure V6(const S: string);
var
  A: in6_addr;
  I: Integer;
begin
  if TryStrToHostAddr6(S, A) then
  begin
    Write('"', S, '"');
    for I := 0 to 15 do
      Write(' ', A.u6_addr8[I]);
    WriteLn(' = ', HostAddrToStr6(A), ' ', NetAddrToStr6(StrToNetAddr6(S)));
  end
  else
    WriteLn('"', S, '" no address');
end;

var
  A: in_addr;
  W: Word;
  C: Cardinal;
begin
  { what goes on the wire: the highest byte first }
  W := htons($1234);
  WriteLn(PByte(@W)^, ' ', ntohs(W) = $1234, ' ', ShortNetToHost(ShortHostToNet(8080)));
  C := htonl($01020304);
  WriteLn(PByte(@C)^, ' ', ntohl(C) = $01020304, ' ', NetToHost(HostToNet(LongInt(77))));
  A := StrToNetAddr('10.20.30.40');
  WriteLn(A.s_bytes[1], ' ', A.s_bytes[4], ' ', NetAddrToStr(A), ' ', HostAddrToStr(NetToHost(A)));
  WriteLn(SizeOf(TInetSockAddr), ' ', SizeOf(TSockAddr), ' ', SizeOf(TInetSockAddr6), ' ', SizeOf(in6_addr));
  WriteLn(NoAddress.s_addr, ' ', NoAddress6.u6_addr32[0], ' ', INADDR_NONE);
  V4('127.0.0.1');
  V4('255.255.255.255');
  V4('0.0.0.0');
  V4('1.2.3.004');
  V4('');
  V4('1.2.3');
  V4('1.2.3.4.5');
  V4('1.2.3.256');
  V4('1..2.3');
  V4('1.2.3.0004');
  V4(' 1.2.3.4');
  V4('example.com');
  V6('::');
  V6('::1');
  V6('1::');
  V6('2001:db8::ff00:42:8329');
  V6('2001:0DB8:0000:0000:0000:0000:0000:0001');
  V6('1:2:3:4:5:6:7:8');
  V6('fe80::1:0:0:2');
  V6('::ffff:10.1.2.3');
  V6('1:2:3:4:5:6:9.8.7.6');
  V6('1:2:3:4:5:6:7::');
  V6('');
  V6(':');
  V6(':1');
  V6('1:');
  V6('1::2::3');
  V6('1:2:3:4:5:6:7');
  V6('1:2:3:4:5:6:7:8:9');
  V6('12345::');
  V6('::1.2.3');
  V6('::1.2.3.4.5');
  V6('::g');
end.
