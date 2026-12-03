/*
 * AES Everywhere
 * nbrt: helpers shared inside the runtime
 */

#include "nbrt.h"

/* Strings and arrays alive: NBRT_LEAKS=1 reports what a program left */
extern int64_t i_live;

void *i_alloc(size_t size);

int32_t i_nchars(const char *s, int32_t len);

int32_t i_offset(NBStr s, int32_t index);

int32_t i_decode(const char *s, uint32_t *cp);

int32_t i_encode(uint32_t cp, char *out);

void i_release(NBArray *a);

/* One dimension from lb, count elements (0 allowed) */
NBArray *i_anew(int32_t type, int32_t elsize, int32_t lb, int32_t count);

NBStr i_numout(NBStr s);

NBStr i_dinv(double d);

/* The locale (nbloc.c): UTF-8 strings; day names from Sunday */
typedef struct _nblocale_t NBLocale;
struct _nblocale_t
{
    char dec[8];
    char thou[8];
    char cur[16];
    int curpos;    /* LOCALE_ICURRENCY */
    int curneg;    /* LOCALE_INEGCURR */
    int curdigits;
    char shortdate[80]; /* Windows pictures: d M y h H m s t */
    char longdate[80];
    char timefmt[80];
    char am[16];
    char pm[16];
    char months[12][64];
    char gmonths[12][64]; /* genitive: 31 Οκτωβρίου */
    char amonths[12][32];
    char days[7][64];
    char adays[7][32];
    int order; /* short date: 0 month first, 1 day first, 2 year first */
};

extern NBLocale i_loc;

void i_locale(void);

NBStr i_locnum(NBStr s);

int i_cnum(const char *s, int32_t len, char *out, size_t n);

/* Dates in the locale's pictures (nbfmt.c): 0 short date and time as CStr, 1 short, 2 long, 3 time */
NBStr i_locdate(double d, int what);

/* Files flushed and closed: the program ends */
void i_files_end(void);

#if defined(__EMSCRIPTEN__)
/* The web: the browser's alert, confirm and prompt for MsgBox and InputBox (nbapp.c) */
void i_web_dialogs(void);
#endif

/* Dates: day number from a civil date and back, the text CStr gives */
long i_days(long y, int m, int d);

void i_civil(long days, long *y, int *m, int *d);

int i_parse_date(const char *s, int32_t len, double *out, int *has_date, int *has_time);

NBStr i_datetext(double d, int iso);
