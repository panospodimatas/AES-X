/* bsd_compat.h - (A8 L6) what the BSDs lack of Linux, for GemX's and AESXCL's sources as they are: build.sh gives
 * it to every source on a BSD (-include).
 * - Their own program's path is Linux's /proc/self/exe (gemsys.c's own_path, Notepad's lang/, AESXCL's trace and its
 *   VCL's ExeName): readlink() of it is answered by the kernel's (KERN_PROC_PATHNAME, bsd_posix.c), any other path
 *   by the system's readlink().
 * - gemsys.c's server side (GEM.PRG's; not the X11 shell's, which is in the program) asks its socket's peer by
 *   Linux's SO_PEERCRED and its struct ucred: the same here, answered by FreeBSD's LOCAL_PEERCRED, NetBSD's
 *   LOCAL_PEEREID (bsd_posix.c).
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AXL_BSD_COMPAT_H
#define AXL_BSD_COMPAT_H
#if defined(__FreeBSD__) || defined(__DragonFly__) || defined(__NetBSD__) || defined(__OpenBSD__)
#include <sys/types.h>
#include <sys/socket.h>
#ifdef __cplusplus
extern "C" {
#endif
ssize_t axl_readlink(const char *path, char *buf, size_t room);
#define readlink(p, b, n) axl_readlink(p, b, n)
#ifndef SO_PEERCRED
struct ucred { pid_t pid; uid_t uid; gid_t gid; };     /* (Linux's; the kernel's own struct ucred is _KERNEL's) */
#define SO_PEERCRED 0x7ff10001                          /* (no such option of the system's: axl_getsockopt's) */
int axl_getsockopt(int fd, int level, int name, void *value, socklen_t *len);
#define getsockopt(f, l, o, v, n) axl_getsockopt(f, l, o, v, n)
#endif
#ifdef __cplusplus
}
#endif
#endif
#endif
