/* AUTORUN.PRG (A12): tos\hatari\run.py's hand in the Atari -- XaAES starts it (xaaes.cnf's "run u:\d\autorun.prg"),
 * it does what D:\AUTORUN.TXT says, line by line, then ends Hatari (NatFeats' NF_SHUTDOWN) for run.py to read D:
 *   env NAME=VALUE          the programs' environment gets it (AESW_INJECT ...)
 *   unset NAME              and loses it
 *   split on|off            a program's stderr in D:\OUT\N.ERR, apart from its stdout (off: both in N.TXT)
 *   run SECONDS PROG ARGS   PROG (D:\'s, in a folder of its own or not) run in its folder, waited for SECONDS at most
 *                           (then killed); its output (stdout and stderr) in D:\OUT\N.TXT, N its line's number, its
 *                           stdin one empty line; "N PROG CODE" in D:\OUT\RESULT.TXT (CODE -1: killed, -3: not
 *                           started, -1NN: ended by signal NN)
 *   start PROG ARGS         the same, not waited for (the next lines' while it runs)
 *   sleep SECONDS
 *   shot NAME               the screen as Hatari sees it: run.py's NAME.png (XBIOS's Scrdmp, Hatari's screenshot)
 *   wait SECONDS            the started program waited for, as run's
 * Each line also told on Hatari's own stderr (NF_STDERR).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/wait.h>
#include <osbind.h>
#include <gem.h>

/* ---- NatFeats (Hatari's): an ID by name, a call by ID ---------------------------------------------------- */

long nf_id(const char *name) __asm__("aesx_nf_id");
long nf_call(long id, ...) __asm__("aesx_nf_call");
__asm__(".text\n\t.even\naesx_nf_id:\n\t.dc.w 0x7300\n\trts\naesx_nf_call:\n\t.dc.w 0x7301\n\trts\n");

extern char **environ;
static long nf_stderr;

static void say(const char *s)
{
    if (nf_stderr > 0)
        nf_call(nf_stderr, s);
}

static long shutdown_now(void)
{
    long id = nf_id("NF_SHUTDOWN");
    if (id > 0)
        nf_call(id);
    return 0;
}

/* ---- the screen: Hatari's own picture of it (XBIOS Scrdmp, --bios-intercept: the next of its grabNNNN.png) ---- */

static void shot(const char *name)
{
    FILE *f = fopen("d:\\OUT\\SHOTS.TXT", "a");     /* (run.py names grab N by the N-th line) */
    if (f) {
        fprintf(f, "%s\n", name);
        fclose(f);
    }
    Scrdmp();
}

/* ---- the programs: a GEM program (.PRG, .APP) by the AES (shel_write: a GEM program's Pexec'd child is not an
 * application of XaAES's -- its first AES call is its SIGILL), any other (.TOS, .TTP) by vfork and execve ---------- */

static char *env[64];
static int nenv, split;
struct prog {
    int n;              /* its line's */
    char name[64];
    int gem;
    short apid;         /* (gem) */
    pid_t pid;          /* (not gem) */
};

static void result(int n, const char *prog, int code)
{
    FILE *f = fopen("d:\\OUT\\RESULT.TXT", "a");
    if (f) {
        fprintf(f, "%d %s %d\n", n, prog, code);
        fclose(f);
    }
    char msg[160];
    snprintf(msg, sizeof(msg), "autorun: %d %s %d\n", n, prog, code);
    say(msg);
}

static int is_gem(const char *name)
{
    const char *dot = strrchr(name, '.');
    return dot && (!strcasecmp(dot, ".PRG") || !strcasecmp(dot, ".APP") || !strcasecmp(dot, ".GTP"));
}

/* PROG ARGS started, its output (stdout, stderr) in D:\OUT\N.TXT: 0, or -1 */
static int start(struct prog *p, int n, char *line)
{
    char *argv[32];
    int argc = 0;
    for (char *t = strtok(line, " \t"); t && argc < 31; t = strtok(NULL, " \t"))
        argv[argc++] = t;
    argv[argc] = NULL;
    memset(p, 0, sizeof(*p));
    p->n = n, p->pid = -1, p->apid = -1;
    if (!argc)
        return -1;
    snprintf(p->name, sizeof(p->name), "%s", argv[0]);
    p->gem = is_gem(argv[0]);
    char out[64], prog[128];
    snprintf(out, sizeof(out), "d:\\OUT\\%d.TXT", n);
    snprintf(prog, sizeof(prog), "d:\\%s", argv[0]);
    char *envp[100];
    int k = 0;
    for (char **e = environ; *e && k < 32; e++)
        envp[k++] = *e;
    for (int i = 0; i < nenv; i++)
        envp[k++] = env[i];
    envp[k] = NULL;
    char dir[128], err[64];
    snprintf(dir, sizeof(dir), "%s", prog);
    char *bs = strrchr(dir, '\\'), *fs = strrchr(dir, '/'), *sep = fs && (!bs || fs > bs) ? fs : bs;
    sep[1] = 0;                                     /* (its folder, D:\ or its own: "d:\" always has one) */
    snprintf(err, sizeof(err), "d:\\OUT\\%d.ERR", n);
    int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int fe = split ? open(err, O_WRONLY | O_CREAT | O_TRUNC, 0644) : -1;
    int fi = open("d:\\OUT\\STDIN.TXT", O_RDONLY);
    if (!p->gem) {
        p->pid = vfork();
        if (p->pid == 0) {
            chdir(dir);
            if (fi >= 0)
                dup2(fi, 0), close(fi);
            if (fd >= 0) {
                dup2(fd, 1);
                dup2(fe >= 0 ? fe : fd, 2);
                close(fd);
            }
            if (fe >= 0)
                close(fe);
            execve(prog, argv, envp);
            _exit(127);
        }
        if (fd >= 0)
            close(fd);
        if (fe >= 0)
            close(fe);
        if (fi >= 0)
            close(fi);
        return p->pid > 0 ? 0 : -1;
    }
    /* the AES's: its command tail (a length, the arguments), its environment (NAME=VALUE\0 ... \0), D:\ its folder;
     * its output this program's while shel_write starts it (the child's handles are its parent's) */
    static char tail[128], envs[4096];
    int t = 0;
    for (int i = 1; i < argc && t < 120; i++)
        t += snprintf(tail + 1 + t, sizeof(tail) - 1 - (size_t)t, "%s%s", i > 1 ? " " : "", argv[i]);
    tail[0] = (char)t;
    size_t e = 0;
    for (int i = 0; i < k; i++) {
        size_t l = strlen(envp[i]) + 1;
        if (e + l + 1 < sizeof(envs))
            memcpy(envs + e, envp[i], l), e += l;
    }
    envs[e] = 0;
    SHELW sw;
    memset(&sw, 0, sizeof(sw));
    sw.newcmd = prog, sw.defdir = dir, sw.env = envs;
    int o0 = dup(0), o1 = dup(1), o2 = dup(2);
    if (fi >= 0)
        dup2(fi, 0), close(fi);
    if (fd >= 0) {
        dup2(fd, 1);
        dup2(fe >= 0 ? fe : fd, 2);
        close(fd);
    }
    if (fe >= 0)
        close(fe);
    p->apid = shel_write(SHW_EXEC | SW_DEFDIR | SW_ENVIRON, GEMAPP, SHW_PARALLEL, (char *)&sw, tail);
    short plain = 0;
    if (p->apid <= 0)
        p->apid = plain = shel_write(SHW_EXEC, GEMAPP, SHW_PARALLEL, prog, tail);
    dup2(o0, 0), dup2(o1, 1), dup2(o2, 2), close(o0), close(o1), close(o2);
    char msg[96];
    snprintf(msg, sizeof(msg), "autorun: shel_write: %d (plain %d)\n", p->apid, plain);
    say(msg);
    return p->apid > 0 ? 0 : -1;
}

/* P waited for, SECONDS at most (then killed); its result */
static void wait_for(struct prog *p, int seconds)
{
    int status = 0;
    if (!p->gem) {
        for (int t = 0; t < seconds * 10; t++) {
            if (waitpid(p->pid, &status, WNOHANG) == p->pid) {
                result(p->n, p->name, WIFEXITED(status) ? WEXITSTATUS(status) :
                                      WIFSIGNALED(status) ? -100 - WTERMSIG(status) : -2);
                return;
            }
            usleep(100000);
        }
        kill(p->pid, SIGKILL);
        waitpid(p->pid, &status, 0);
        result(p->n, p->name, -1);
        return;
    }
    short msg[8], d;
    for (int t = 0; t < seconds * 10; t++) {        /* (CH_EXIT: the AES's word that a child ended, its code) */
        short ev = evnt_multi(MU_MESAG | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 100, &d, &d, &d, &d,
                              &d, &d);
        if ((ev & MU_MESAG) && msg[0] == CH_EXIT && msg[3] == p->apid) {
            result(p->n, p->name, msg[4]);
            return;
        }
    }
    long pid = appl_find((const char *)(0xFFFE0000L | (unsigned short)p->apid));     /* (its MiNT pid) */
    if (pid > 0)
        kill((pid_t)pid, SIGKILL);
    for (int t = 0; t < 50; t++) {
        short ev = evnt_multi(MU_MESAG | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 100, &d, &d, &d, &d,
                              &d, &d);
        if ((ev & MU_MESAG) && msg[0] == CH_EXIT && msg[3] == p->apid)
            break;
    }
    result(p->n, p->name, -1);
}

static struct prog started;
static int have_started;

int main(void)
{
    nf_stderr = nf_id("NF_STDERR");
    short ap = appl_init();
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "autorun: apid %d, AES %04x, pid %d, free %ld KB\n", ap, (unsigned short)aes_global[0], getpid(),
                 (long)(Mxalloc(-1, 3) / 1024));      /* (the largest block, any RAM) */
        say(msg);
    }
    chdir("d:\\");
    Dcreate("d:\\OUT");
    FILE *in = fopen("d:\\OUT\\STDIN.TXT", "w");    /* (a program's stdin: one empty line, as "echo |" gives) */
    if (in)
        fputs("\n", in), fclose(in);
    FILE *f = fopen("d:\\AUTORUN.TXT", "r");
    char line[512];
    int n = 0;
    say("autorun: begins\n");
    while (f && fgets(line, sizeof(line), f)) {
        n++;
        line[strcspn(line, "\r\n")] = 0;
        char msg[600];
        snprintf(msg, sizeof(msg), "autorun: %d: %s\n", n, line);
        say(msg);
        if (!strncmp(line, "env ", 4)) {    /* (NAME=VALUE: a NAME given before, its value replaced) */
            const char *eq = strchr(line + 4, '=');
            size_t l = eq ? (size_t)(eq - line - 4) + 1 : strlen(line + 4);
            int i = 0;
            while (i < nenv && strncmp(env[i], line + 4, l))
                i++;
            if (i < nenv)
                free(env[i]), env[i] = strdup(line + 4);
            else if (nenv < 64)
                env[nenv++] = strdup(line + 4);
        } else if (!strncmp(line, "unset ", 6)) {
            size_t l = strlen(line + 6);
            for (int i = 0; i < nenv; i++)
                if (!strncmp(env[i], line + 6, l) && env[i][l] == '=') {
                    free(env[i]);
                    env[i] = env[--nenv];
                    break;
                }
        } else if (!strncmp(line, "split ", 6)) {
            split = !strcmp(line + 6, "on");
        } else if (!strncmp(line, "run ", 4)) {
            char *rest;
            int secs = (int)strtol(line + 4, &rest, 10);
            struct prog p;
            if (start(&p, n, rest) == 0)
                wait_for(&p, secs > 0 ? secs : 60);
            else
                result(n, p.name, -3);
        } else if (!strncmp(line, "start ", 6)) {
            if (start(&started, n, line + 6) == 0)
                have_started = 1;
            else
                result(n, started.name, -3);
        } else if (!strncmp(line, "sleep ", 6)) {
            sleep((unsigned)atoi(line + 6));
        } else if (!strncmp(line, "shot ", 5)) {
            shot(line + 5);
        } else if (!strncmp(line, "wait ", 5)) {
            if (have_started)
                wait_for(&started, atoi(line + 5));
            have_started = 0;
        }
    }
    if (f)
        fclose(f);
    say("autorun: done\n");
    if (ap >= 0)
        appl_exit();
    Supexec(shutdown_now);
    return 0;
}
