#ifndef AESVCL_WIN_MINTBIND_H
#define AESVCL_WIN_MINTBIND_H
typedef void *SHARED_LIB;
typedef long (*SLB_EXEC)(SHARED_LIB sl, long fn, long nargs, ...);
long Slbopen(const char *name, const char *path, long min_ver, SHARED_LIB *sl, SLB_EXEC *fn);
long Slbclose(SHARED_LIB sl);
#endif
