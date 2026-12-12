/* AES-X A12: posix_spawn on Atari TOS (MiNTLib has vfork and execve, not posix_spawn): its file_actions and attrp
 * none.  (tos\build.py: its gx libraries.)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_TOS_SPAWN_H
#define AESX_TOS_SPAWN_H
#include <sys/types.h>

typedef struct { int unused; } posix_spawn_file_actions_t;
typedef struct { int unused; } posix_spawnattr_t;

int posix_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *at,
                char *const argv[], char *const envp[]);
#define posix_spawnp posix_spawn
#endif
