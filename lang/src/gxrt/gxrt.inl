/*
 * AES-X
 * gxrt: helpers shared inside the runtime
 */

#include "gxrt.h"

/* Strings and arrays alive: GXRT_LEAKS=1 reports what a program left */
extern int64_t i_live;

void *i_alloc(size_t size);

int32_t i_nchars(const char *s, int32_t len);

int32_t i_offset(GxStr s, int32_t index);

int32_t i_decode(const char *s, uint32_t *cp);

int32_t i_encode(uint32_t cp, char *out);

/* A value that the run time holds during a call that may raise an error: released then (gxerr.c). h is a variable of
 * the C function, i_unhold comes before it returns */
typedef struct i_hold_s i_Hold;
struct i_hold_s
{
    GxVar v;
    void *frame;
    i_Hold *prev;
};

void i_hold(i_Hold *h, GxVar v);

void i_unhold(i_Hold *h);

/* One character in upper or lower case (gxstr.c) */
uint32_t i_case(uint32_t cp, int upper);

void i_release(GxArray *a);

/* One dimension from lb, count elements (0 allowed) */
GxArray *i_anew(int32_t type, int32_t elsize, int32_t lb, int32_t count);

GxStr i_numout(GxStr s);

GxStr i_dinv(double d);

/* The locale (gxloc.c): UTF-8 strings; day names from Sunday */
typedef struct _gxlocale_t GxLocale;
struct _gxlocale_t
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

extern GxLocale i_loc;

void i_locale(void);

GxStr i_locnum(GxStr s);

int i_cnum(const char *s, int32_t len, char *out, size_t n);

/* Dates in the locale's pictures (gxfmt.c): 0 short date and time as CStr, 1 short, 2 long, 3 time */
GxStr i_locdate(double d, int what);

/* Files flushed and closed: the program ends */
void i_files_end(void);

#if defined(__EMSCRIPTEN__)
/* The web: the browser's alert, confirm and prompt for MsgBox and InputBox (gxapp.c) */
void i_web_dialogs(void);
#endif

/* Dates: day number from a civil date and back, the text CStr gives */
long i_days(long y, int m, int d);

void i_civil(long days, long *y, int *m, int *d);

int i_parse_date(const char *s, int32_t len, double *out, int *has_date, int *has_time);

GxStr i_datetext(double d, int iso);

/* Decimals (gxdec.c): the digits with a '.'; as a Double; times 10 ^ places, half to even; two numbers, one of them
 * one: compared, and GXOP_ADD, SUB, MUL, DIV */
GxStr i_decstr(GxVar v);

double i_dec2d(GxVar v);

int64_t i_dec2ll(GxVar v, int places);

int i_deccmp(GxVar x, GxVar y);

GxVar i_decop(int32_t op, GxVar x, GxVar y);

/* App's log (gxlang.c): the program ends */
void i_applog_end(void);
