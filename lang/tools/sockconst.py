"""
AES-X: lang\\rtl\\sockconst.inc, the numbers of gxPascal's Sockets unit (AF_INET, SO_REUSEADDR, EsockEWOULDBLOCK ...)

  py -I lang\\tools\\sockconst.py [-check]

They differ from system to system, so each comes from the system's own C headers: every kit's sysroot (AXL_SYSROOTS)
and Windows's (AXL_LLVM, llvm-mingw's). The kits of one system must agree, or the script stops and says where. A name
a system's headers lack isn't in the unit there. The names are those of Free Pascal's Sockets, and a few newer ones.
-check: writes nothing, says whether the file is what the headers give.
"""

import concurrent.futures
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(REPO, 'lang', 'rtl', 'sockconst.inc')
SYSROOTS = os.environ.get('AXL_SYSROOTS', r'D:\claudelocal\sysroots')
LLVM = os.environ.get('AXL_LLVM', r'D:\claudelocal\llvm-all-win')       # (every target: cross.py's RISC-V one)
MINGW = os.environ.get('AXL_MINGW', r'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64')

sys.path.insert(0, os.path.join(REPO, 'linux'))
import cross    # noqa: E402  (its TARGETS and their flags)

NAMES = """
AF_ALG AF_APPLETALK AF_ARP AF_ASH AF_ATM AF_ATMPVC AF_ATMSVC AF_AX25 AF_BAN AF_BLUETOOTH AF_BRIDGE AF_CAIF AF_CAN
AF_CCITT AF_CHAOS AF_CNT AF_COIP AF_DATAKIT AF_DECnet AF_DLI AF_E164 AF_ECMA AF_ECONET AF_FIREFOX AF_HYLINK AF_IB
AF_IEEE80211 AF_IEEE802154 AF_IMPLINK AF_INET AF_INET6 AF_IPX AF_IRDA AF_ISDN AF_ISO AF_IUCV AF_KCM AF_KEY AF_LAT
AF_LINK AF_LLC AF_LOCAL AF_MAX AF_MPLS AF_NATM AF_NETBEUI AF_NETBIOS AF_NETGRAPH AF_NETLINK AF_NETROM AF_NFC AF_NS
AF_OSI AF_PACKET AF_PHONET AF_PPPOX AF_PUP AF_QIPCRTR AF_RDS AF_ROSE AF_ROUTE AF_RXRPC AF_SCLUSTER AF_SECURITY
AF_SIP AF_SLOW AF_SMC AF_SNA AF_TIPC AF_UNIX AF_UNKNOWN1 AF_UNSPEC AF_VOICEVIEW AF_VSOCK AF_WANPIPE AF_X25 AF_XDP
IPPORT_BIFFUDP IPPORT_CMDSERVER IPPORT_DAYTIME IPPORT_DISCARD IPPORT_ECHO IPPORT_EFSSERVER IPPORT_EXECSERVER
IPPORT_FINGER IPPORT_FTP IPPORT_LOGINSERVER IPPORT_MTP IPPORT_NAMESERVER IPPORT_NETSTAT IPPORT_RESERVED IPPORT_RJE
IPPORT_ROUTESERVER IPPORT_SMTP IPPORT_SUPDUP IPPORT_SYSTAT IPPORT_TELNET IPPORT_TFTP IPPORT_TIMESERVER
IPPORT_TTYLINK IPPORT_WHOIS IPPORT_WHOSERVER IPPROTO_3PC IPPROTO_ADFS IPPROTO_AH IPPROTO_AHIP IPPROTO_APES
IPPROTO_ARGUS IPPROTO_AX25 IPPROTO_BHA IPPROTO_BLT IPPROTO_BRSATMON IPPROTO_CARP IPPROTO_CFTP IPPROTO_CHAOS
IPPROTO_CMTP IPPROTO_COMP IPPROTO_CPHB IPPROTO_CPNX IPPROTO_DDP IPPROTO_DGP IPPROTO_DONE IPPROTO_DSTOPTS IPPROTO_EGP
IPPROTO_EMCON IPPROTO_ENCAP IPPROTO_EON IPPROTO_ESP IPPROTO_ETHERIP IPPROTO_FRAGMENT IPPROTO_GGP IPPROTO_GMTP
IPPROTO_GRE IPPROTO_HELLO IPPROTO_HMP IPPROTO_HOPOPTS IPPROTO_ICMP IPPROTO_ICMPV6 IPPROTO_IDP IPPROTO_IDPR
IPPROTO_IDRP IPPROTO_IGMP IPPROTO_IGP IPPROTO_IGRP IPPROTO_IL IPPROTO_INLSP IPPROTO_INP IPPROTO_IP IPPROTO_IPCOMP
IPPROTO_IPCV IPPROTO_IPEIP IPPROTO_IPIP IPPROTO_IPPC IPPROTO_IPV4 IPPROTO_IPV6 IPPROTO_IRTP IPPROTO_KRYPTOLAN
IPPROTO_LARP IPPROTO_LEAF1 IPPROTO_LEAF2 IPPROTO_MAX IPPROTO_MEAS IPPROTO_MHRP IPPROTO_MICP IPPROTO_MOBILE
IPPROTO_MTP IPPROTO_MUX IPPROTO_ND IPPROTO_NHRP IPPROTO_NONE IPPROTO_NSP IPPROTO_NVPII IPPROTO_OSPFIGP
IPPROTO_PFSYNC IPPROTO_PGM IPPROTO_PIGP IPPROTO_PIM IPPROTO_PRM IPPROTO_PUP IPPROTO_PVP IPPROTO_RAW IPPROTO_RCCMON
IPPROTO_RDP IPPROTO_ROUTING IPPROTO_RSVP IPPROTO_RVD IPPROTO_SATEXPAK IPPROTO_SATMON IPPROTO_SCCSP IPPROTO_SCTP
IPPROTO_SDRP IPPROTO_SEP IPPROTO_SKIP IPPROTO_SRPC IPPROTO_ST IPPROTO_SVMTP IPPROTO_SWIPE IPPROTO_TCF IPPROTO_TCP
IPPROTO_TLSP IPPROTO_TP IPPROTO_TPXX IPPROTO_TRUNK1 IPPROTO_TRUNK2 IPPROTO_TTP IPPROTO_UDP IPPROTO_VINES
IPPROTO_VISA IPPROTO_VMTP IPPROTO_WBEXPAK IPPROTO_WBMON IPPROTO_WSN IPPROTO_XNET IPPROTO_XTP IPV6_ADDRFORM
IPV6_ADD_MEMBERSHIP IPV6_AUTHHDR IPV6_CHECKSUM IPV6_DROP_MEMBERSHIP IPV6_DSTOPTS IPV6_HOPLIMIT IPV6_HOPOPTS
IPV6_IPSEC_POLICY IPV6_JOIN_ANYCAST IPV6_JOIN_GROUP IPV6_LEAVE_ANYCAST IPV6_LEAVE_GROUP IPV6_MTU IPV6_MTU_DISCOVER
IPV6_MULTICAST_HOPS IPV6_MULTICAST_IF IPV6_MULTICAST_LOOP IPV6_NEXTHOP IPV6_PKTINFO IPV6_PKTOPTIONS IPV6_PMTUDISC_DO
IPV6_PMTUDISC_DONT IPV6_PMTUDISC_WANT IPV6_PORTRANGE IPV6_RECVERR IPV6_ROUTER_ALERT IPV6_RTHDR IPV6_RTHDR_LOOSE
IPV6_RTHDR_STRICT IPV6_RTHDR_TYPE_0 IPV6_RXDSTOPTS IPV6_RXHOPOPTS IPV6_RXSRCRT IPV6_SOCKOPT_RESERVED1
IPV6_UNICAST_HOPS IPV6_V6ONLY IPV6_XFRM_POLICY IP_ADD_MEMBERSHIP IP_ADD_SOURCE_MEMBERSHIP IP_BLOCK_SOURCE
IP_DEFAULT_MULTICAST_LOOP IP_DEFAULT_MULTICAST_TTL IP_DONTFRAGMENT IP_DROP_MEMBERSHIP IP_DROP_SOURCE_MEMBERSHIP
IP_DUMMYNET_CONFIGURE IP_DUMMYNET_DEL IP_DUMMYNET_FLUSH IP_DUMMYNET_GET IP_FAITH IP_FW_ADD IP_FW_DEL IP_FW_FLUSH
IP_FW_GET IP_FW_RESETLOG IP_FW_TABLE_ADD IP_FW_TABLE_DEL IP_FW_TABLE_FLUSH IP_FW_TABLE_GETSIZE IP_FW_TABLE_LIST
IP_FW_ZERO IP_HDRINCL IP_IPSEC_POLICY IP_MAX_MEMBERSHIPS IP_MSFILTER IP_MTU_DISCOVER IP_MULTICAST_IF
IP_MULTICAST_LOOP IP_MULTICAST_TTL IP_MULTICAST_VIF IP_ONESBCAST IP_OPTIONS IP_PKTINFO IP_PKTOPTIONS IP_PMTUDISC
IP_PMTUDISC_DO IP_PMTUDISC_DONT IP_PMTUDISC_WANT IP_PORTRANGE IP_RECVDSTADDR IP_RECVERR IP_RECVIF IP_RECVOPTS
IP_RECVRETOPTS IP_RECVTOS IP_RECVTTL IP_RETOPTS IP_ROUTER_ALERT IP_RSVP_OFF IP_RSVP_ON IP_RSVP_VIF_OFF
IP_RSVP_VIF_ON IP_SENDSRCADDR IP_TOS IP_TTL IP_UNBLOCK_SOURCE MCAST_BLOCK_SOURCE MCAST_EXCLUDE MCAST_INCLUDE
MCAST_JOIN_GROUP MCAST_JOIN_SOURCE_GROUP MCAST_LEAVE_GROUP MCAST_LEAVE_SOURCE_GROUP MCAST_MSFILTER
MCAST_UNBLOCK_SOURCE MSG_BATCH MSG_CMSG_CLOEXEC MSG_CMSG_COMPAT MSG_COMPAT MSG_CONFIRM MSG_CTRUNC MSG_DONTROUTE
MSG_DONTWAIT MSG_EOF MSG_EOR MSG_ERRQUERE MSG_FASTOPEN MSG_FIN MSG_INTERRUPT MSG_MAXIOVLEN MSG_MORE MSG_NBIO
MSG_NOSIGNAL MSG_NO_SHARED_FRAGS MSG_OOB MSG_PARTIAL MSG_PEEK MSG_PROBE MSG_PROXY MSG_RST MSG_SENDPAGE_DECRYPTED
MSG_SENDPAGE_NOPOLICY MSG_SENDPAGE_NOTLAST MSG_SOCALLBCK MSG_SYN MSG_TRUNC MSG_TRYHARD MSG_WAITALL MSG_WAITFORONE
MSG_ZEROCOPY PF_ALG PF_APPLETALK PF_ARP PF_ASH PF_ATM PF_ATMPVC PF_ATMSVC PF_AX25 PF_BAN PF_BLUETOOTH PF_BRIDGE
PF_CAIF PF_CAN PF_CCITT PF_CHAOS PF_CNT PF_COIP PF_DATAKIT PF_DECnet PF_DLI PF_E164 PF_ECMA PF_ECONET PF_FIREFOX
PF_HYLINK PF_IB PF_IEEE802154 PF_IMPLINK PF_INET PF_INET6 PF_IPX PF_IRDA PF_ISDN PF_ISO PF_IUCV PF_KCM PF_KEY PF_LAT
PF_LINK PF_LLC PF_LOCAL PF_MAX PF_MPLS PF_NATM PF_NETBEUI PF_NETBIOS PF_NETGRAPH PF_NETLINK PF_NETROM PF_NFC PF_NS
PF_OSI PF_PACKET PF_PHONET PF_PIP PF_PPPOX PF_PUP PF_QIPCRTR PF_RDS PF_ROSE PF_ROUTE PF_RTIP PF_RXRPC PF_SCLUSTER
PF_SECURITY PF_SIP PF_SLOW PF_SMC PF_SNA PF_TIPC PF_UNIX PF_UNKNOWN1 PF_UNSPEC PF_VOICEVIEW PF_VSOCK PF_WANPIPE
PF_X25 PF_XDP PF_XTP SCM_CREDENTIALS SCM_RIGHTS SCM_SECURITY SCM_SRCRT SCM_TIMESTAMP SHUT_RD SHUT_RDWR SHUT_WR
SOCK_CLOEXEC SOCK_DGRAM SOCK_NONBLOCK SOCK_RAW SOCK_RDM SOCK_SEQPACKET SOCK_STREAM SOL_AAL SOL_ALG SOL_ATALK SOL_ATM
SOL_AX25 SOL_BLUETOOTH SOL_CAIF SOL_DCCP SOL_DECNET SOL_ICMPV6 SOL_IP SOL_IPV6 SOL_IPX SOL_IRDA SOL_IUCV SOL_KCM
SOL_LLC SOL_NETBEUI SOL_NETLINK SOL_NETROM SOL_NFC SOL_PACKET SOL_PNPIPE SOL_PPPOL2TP SOL_RAW SOL_RDS SOL_ROSE
SOL_RXRPC SOL_SCTP SOL_SOCKET SOL_TCP SOL_TIPC SOL_TLS SOL_UDP SOL_UDPLITE SOL_X25 SOL_XDP SOMAXCONN SO_ACCEPTCONN
SO_ATTACH_FILTER SO_BINDTODEVICE SO_BROADCAST SO_BSDCOMPAT SO_CONNDATA SO_CONNDATALEN SO_CONNECT_TIME SO_CONNOPT
SO_CONNOPTLEN SO_DEBUG SO_DETACH_FILTER SO_DISCDATA SO_DISCDATALEN SO_DISCOPT SO_DISCOPTLEN SO_DONTLINGER
SO_DONTROUTE SO_ERROR SO_EXCLUSIVEADDRUSE SO_KEEPALIVE SO_LINGER SO_MAXDG SO_MAXPATHDG SO_NO_CHECK SO_OOBINLINE
SO_OPENTYPE SO_PASSCRED SO_PEERCRED SO_PEERNAME SO_PRIORITY SO_RCVBUF SO_RCVLOWAT SO_RCVTIMEO SO_REUSEADDR
SO_REUSEPORT SO_SECURITY_AUTHENTICATION SO_SECURITY_ENCRYPTION_NETWORK SO_SECURITY_ENCRYPTION_TRANSPORT SO_SNDBUF
SO_SNDLOWAT SO_SNDTIMEO SO_SYNCHRONOUS_ALERT SO_SYNCHRONOUS_NONALERT SO_TIMESTAMP SO_TYPE SO_UPDATE_ACCEPT_CONTEXT
SO_USELOOPBACK TCP_BSDURGENT TCP_CONGCTL TCP_CONGESTION TCP_CORK TCP_DEFER_ACCEPT TCP_INFO TCP_KEEPALIVE TCP_KEEPCNT
TCP_KEEPIDLE TCP_KEEPINIT TCP_KEEPINTVL TCP_LINGER2 TCP_MAXSEG TCP_MD5SIG TCP_NODELAY TCP_NOOPT TCP_NOPUSH
TCP_QUICKACK TCP_SYNCNT TCP_WINDOW_CLAMP
""".split()

# Free Pascal's names for the errors (EsockADDRINUSE as it spells it), and the headers'
ERRORS = {'EsockEINTR': 'EINTR', 'EsockEBADF': 'EBADF', 'EsockEFAULT': 'EFAULT', 'EsockEINVAL': 'EINVAL',
          'EsockEACCESS': 'EACCES', 'EsockEMFILE': 'EMFILE', 'EsockEMSGSIZE': 'EMSGSIZE', 'EsockENOBUFS': 'ENOBUFS',
          'EsockENOTCONN': 'ENOTCONN', 'EsockENOTSOCK': 'ENOTSOCK', 'EsockEPROTONOSUPPORT': 'EPROTONOSUPPORT',
          'EsockEWOULDBLOCK': 'EWOULDBLOCK', 'EsockADDRINUSE': 'EADDRINUSE'}

UNIX_H = ('sys/types.h', 'sys/socket.h', 'netinet/in.h', 'netinet/tcp.h', 'errno.h')
WIN_H = ('winsock2.h', 'ws2tcpip.h', 'mswsock.h')
WIN_AS = {'SHUT_RD': 'SD_RECEIVE', 'SHUT_WR': 'SD_SEND', 'SHUT_RDWR': 'SD_BOTH'}
# 32-bit Linux whose C library has 64-bit time alone (glibc on riscv32; musl, GemX's, on every 32-bit CPU): its own
# numbers for these, linux-riscv32's
TIME64 = ('SCM_TIMESTAMP', 'SO_RCVTIMEO', 'SO_SNDTIMEO', 'SO_TIMESTAMP')
TIME64_IF = 'DEFINED(CPURISCV32) OR (DEFINED(GEMX) AND DEFINED(CPU32))'
SYSTEMS = ('WINDOWS', 'LINUX', 'FREEBSD', 'NETBSD')


def ask(cc, flags, headers, exprs):
    """{name: value} of the EXPRS (name: C expression) HEADERS know"""
    left = dict(exprs)
    for _ in range(3):
        src = '#define _GNU_SOURCE 1\n#define __BSD_VISIBLE 1\n' + ''.join('#include <%s>\n' % h for h in headers)
        first = src.count('\n') + 1
        order = list(left)
        src += ''.join('const long long v_%s = (long long)(%s);\n' % (n, left[n]) for n in order)
        r = subprocess.run([cc] + flags + ['-w', '-ferror-limit=0', '-fno-color-diagnostics', '-S', '-emit-llvm', '-o',
                                           '-', '-x', 'c', '-'], input=src, capture_output=True, text=True, cwd=REPO)
        if r.returncode == 0:
            return {n: int(v) for n, v in re.findall(r'@v_(\w+) = .*constant i64 (-?\d+)', r.stdout)}
        bad = {order[int(k) - first] for k in re.findall(r'<stdin>:(\d+):\d+: error', r.stderr) if int(k) >= first}
        if not bad:
            sys.exit('sockconst: %s\n%s' % (' '.join(flags), r.stderr[:2000]))
        for n in bad:
            del left[n]
    sys.exit('sockconst: %s: still not compiling' % ' '.join(flags))


def unix(name):
    t = cross.Target(name)
    x = {n: n for n in NAMES}
    x.update(ERRORS)
    return name, ask(os.path.join(LLVM, 'bin', 'clang.exe'), t.base, UNIX_H, x)


def windows(cpu):
    x = {n: WIN_AS.get(n, n) for n in NAMES}
    x.update({k: 'WSA' + v for k, v in ERRORS.items()})
    return 'windows-' + cpu, ask(os.path.join(MINGW, 'bin', cpu + '-w64-mingw32-clang.exe'), [], WIN_H, x)


def main():
    jobs = [(windows, c) for c in ('x86_64', 'i686', 'aarch64')] + [(unix, t) for t in cross.TARGETS]
    with concurrent.futures.ThreadPoolExecutor(6) as ex:
        got = dict(ex.map(lambda j: j[0](j[1]), jobs))
    sysv, time64 = {}, {}
    for s in SYSTEMS:
        kits = {k: v for k, v in got.items() if k.startswith(s.lower())}
        vals, src = {}, {}
        for k, v in kits.items():
            for n in sorted(v):
                if k == 'linux-riscv32' and n in TIME64:
                    time64[n] = v[n]
                elif vals.setdefault(n, v[n]) != v[n]:
                    print('sockconst: %s: %s is %s, %s has %s' % (n, k, v[n], src[n], vals[n]))
                    sysv['bad'] = 1
                src.setdefault(n, k)    # (a name only the newer headers have is there for all)
        sysv[s] = vals
    if sysv.pop('bad', 0):
        sys.exit(1)
    lines = ['{ gxPascal\'s RTL: Sockets\' numbers. Made by lang\\tools\\sockconst.py from each system\'s own C headers: change',
             '  the script, not this. }', '']

    def block(vals):
        row = ' '
        for n in sorted(vals):
            one = ' %s = %d;' % (n, vals[n])
            if len(row) + len(one) > 116:
                lines.append(row)
                row = ' '
            row += one
        lines.append(row)

    every = {n: v for n, v in sysv['LINUX'].items() if all(sysv[s].get(n) == v for s in SYSTEMS)}
    lines.append('const')
    block(every)
    for s in SYSTEMS:
        # (the Atari and the web page have no sockets: Linux's numbers, so that programs compile)
        lines.append('{$IF DEFINED(LINUX) OR NOT (DEFINED(WINDOWS) OR DEFINED(BSD))}' if s == 'LINUX' else '{$IFDEF %s}' % s)
        block({n: v for n, v in sysv[s].items() if n not in every and (s != 'LINUX' or n not in time64)})
        if s == 'LINUX':
            lines.append('{$IF %s}' % TIME64_IF)
            block(time64)
            lines.append('{$ELSE}')
            block({n: sysv[s][n] for n in time64})
            lines.append('{$IFEND}')
        lines.append('{$IFEND}' if s == 'LINUX' else '{$ENDIF}')
    text = '\n'.join(lines) + '\n'
    print('sockconst: %d kits; %d names the same everywhere; %s' % (
        len(got), len(every), ', '.join('%s %d' % (s, len(sysv[s])) for s in SYSTEMS)))
    if '-check' in sys.argv:
        same = os.path.exists(OUT) and open(OUT, encoding='utf-8').read() == text
        print('sockconst: ' + ('the file is as the headers' if same else 'the file DIFFERS'))
        sys.exit(0 if same else 1)
    open(OUT, 'w', encoding='utf-8', newline='\n').write(text)


main()
