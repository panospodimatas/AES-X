/* The few TOS calls libvdi makes, for Windows (gemsys_win.c implements them). */
#ifndef AESXCL_WIN_OSBIND_H
#define AESXCL_WIN_OSBIND_H
#include <stddef.h>
typedef struct
{
    char            dta_reserved[23];
    unsigned char   dta_attribute;
    unsigned short  dta_time;
    unsigned short  dta_date;
    unsigned int    dta_size;
    char            dta_name[96];
} __attribute__((packed)) _DTA;
void Fsetdta(_DTA *dta);
long Fsfirst(const char *pattern, int attr);
long Fsnext(void);
long Fopen(const char *name, int mode);
long Fread(int h, long n, void *buf);
long Fclose(int h);
long Fselect(unsigned short ms, long *rfds, long *wfds, long *xfds);
long Kbshift(int mode);
void *Keytbl(void *unshift, void *shift, void *caps);   /* (A8 L6: linux\aes_x11.c's; undeclared, C cut its pointer to an int) */
long Setexc(int vec, long addr);
long Sremote(int op, void *p, long a, long b);
long Crawio(long w);
long Syield(void);
#endif
