/* bsd_posix.c - (A8 L6) bsd_compat.h's readlink(): Linux's /proc/self/exe, the program's own path, from the
 * kernel (FreeBSD, DragonFly: KERN_PROC_PATHNAME; NetBSD: KERN_PROC_ARGS's PATHNAME); any other path the system's.
 * And its getsockopt(): Linux's SO_PEERCRED, FreeBSD's LOCAL_PEERCRED, NetBSD's LOCAL_PEEREID.  Nothing on Linux.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#if defined(__FreeBSD__) || defined(__DragonFly__) || defined(__NetBSD__) || defined(__OpenBSD__)
#undef readlink
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/sysctl.h>

ssize_t axl_readlink(const char *path, char *buf, size_t room)
{
    if (path && !strcmp(path, "/proc/self/exe")) {
#if defined(__NetBSD__)
        int mib[4] = { CTL_KERN, KERN_PROC_ARGS, -1, KERN_PROC_PATHNAME };
#elif defined(KERN_PROC_PATHNAME)
        int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1 };
#endif
#if defined(__NetBSD__) || defined(KERN_PROC_PATHNAME)
        char p[1024];
        size_t n = sizeof(p);
        if (sysctl(mib, 4, p, &n, NULL, 0) == 0 && n > 1) {
            n = strlen(p);          /* (readlink's: no NUL, the length) */
            if (n > room)
                n = room;
            memcpy(buf, p, n);
            return (ssize_t)n;
        }
#endif
        errno = ENOENT;             /* (OpenBSD: no such thing -- the callers fall back as on a Linux without /proc) */
        return -1;
    }
    return readlink(path, buf, room);
}

#ifndef SO_PEERCRED
#error bsd_compat.h not included (build.sh's -include)
#endif
#if SO_PEERCRED == 0x7ff10001
#undef getsockopt
#include <sys/un.h>
#include <sys/ucred.h>

/* (bsd_compat.h) Linux's SO_PEERCRED: the peer's pid, uid and gid -- FreeBSD's LOCAL_PEERCRED (its xucred: cr_pid
 * since FreeBSD 13), NetBSD's LOCAL_PEEREID (its unpcbid, A8 L8), elsewhere getpeereid() (no pid) */
int axl_getsockopt(int fd, int level, int name, void *value, socklen_t *len)
{
    if (level == SOL_SOCKET && name == SO_PEERCRED) {
        struct ucred cr = { -1, (uid_t)-1, (gid_t)-1 };
        if (!value || !len || *len < sizeof(cr)) {
            errno = EINVAL;
            return -1;
        }
#if defined(LOCAL_PEERCRED) && defined(XUCRED_VERSION) && defined(__FreeBSD__)
        struct xucred x;
        socklen_t n = sizeof(x);
        if (getsockopt(fd, SOL_LOCAL, LOCAL_PEERCRED, &x, &n) < 0)
            return -1;
        cr.pid = x.cr_pid;
        cr.uid = x.cr_uid;
        cr.gid = x.cr_ngroups > 0 ? x.cr_groups[0] : (gid_t)-1;
#elif defined(LOCAL_PEEREID) && defined(__NetBSD__)
        struct unpcbid u;
        socklen_t n = sizeof(u);
        if (getsockopt(fd, 0, LOCAL_PEEREID, &u, &n) < 0)      /* (NetBSD's local sockets' level: 0) */
            return -1;
        cr.pid = u.unp_pid;
        cr.uid = u.unp_euid;
        cr.gid = u.unp_egid;
#else
        if (getpeereid(fd, &cr.uid, &cr.gid) < 0)
            return -1;
#endif
        memcpy(value, &cr, sizeof(cr));
        *len = sizeof(cr);
        return 0;
    }
    return getsockopt(fd, level, name, value, len);
}
#endif
#else
typedef int axl_bsd_posix_unused;
#endif
