/*
 * AES-X
 * gxrt: the locale, as VB6 follows it
 *
 * CStr, Print, Format, CDbl and CDate use the system's (the user's) locale:
 * separators, currency, date order and pictures, month and day names. Str, Val,
 * Write #, Input # and #date# literals do not, as in VB6. GXRT_LOCALE=<name>
 * (en-US, el-GR...) puts another locale in its place, for tests.
 *
 * On Linux the locale is glibc's (LANG, LC_ALL; GXRT_LOCALE el-GR is el_GR.UTF-8,
 * which the system must have): its date and time formats become VB6's pictures,
 * and as glibc has no long date, the long one is the short one's order with the
 * day's and the month's names. en-US, C and POSIX are VB6's own, as above.
 *
 * On the web the locale is the browser's language (node's under node), from Intl:
 * its separators, its region's currency, its date and time formats as VB6's
 * pictures, its month and day names. en-US is VB6's own.
 *
 * On GemX (musl has no locale data) the locale is LANG's (el_GR.UTF-8), as the
 * Desktop's Settings set it: the region's numbers and money as Settings lists them,
 * the date's order and separator and the 12 or 24 hours _IDT's (libtos's, the
 * session's; the region's own for GXRT_LOCALE), the month and day names English or
 * Greek.
 */

#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "gxrt.h"
#include "gxrt.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#elif defined(GX_ATARI)
#include <mint/cookie.h>
#else
#include <langinfo.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif
#include <locale.h>
#if defined(__FreeBSD__)
#include <xlocale.h>                        /* (localeconv_l) */
#endif
#endif

GxLocale i_loc;
static int i_READY = 0;

static const char *i_EN_MONTHS[12] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
static const char *i_EN_DAYS[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

/*---------------------------------------------------------------------------*/

static void i_set(char *dst, size_t n, const char *src)
{
    snprintf(dst, n, "%s", src);
}

/*---------------------------------------------------------------------------*/

/* en-US, where nothing else is known */
static void i_defaults(void)
{
    int i;
    i_set(i_loc.dec, sizeof(i_loc.dec), ".");
    i_set(i_loc.thou, sizeof(i_loc.thou), ",");
    i_set(i_loc.cur, sizeof(i_loc.cur), "$");
    i_loc.curpos = 0;
    i_loc.curneg = 0;
    i_loc.curdigits = 2;
    i_set(i_loc.shortdate, sizeof(i_loc.shortdate), "M/d/yyyy");
    i_set(i_loc.longdate, sizeof(i_loc.longdate), "dddd, MMMM d, yyyy");
    i_set(i_loc.timefmt, sizeof(i_loc.timefmt), "h:mm:ss tt");
    i_set(i_loc.am, sizeof(i_loc.am), "AM");
    i_set(i_loc.pm, sizeof(i_loc.pm), "PM");
    for (i = 0; i < 12; ++i)
    {
        i_set(i_loc.months[i], sizeof(i_loc.months[i]), i_EN_MONTHS[i]);
        i_set(i_loc.gmonths[i], sizeof(i_loc.gmonths[i]), i_EN_MONTHS[i]);
        snprintf(i_loc.amonths[i], sizeof(i_loc.amonths[i]), "%.3s", i_EN_MONTHS[i]);
    }
    for (i = 0; i < 7; ++i)
    {
        i_set(i_loc.days[i], sizeof(i_loc.days[i]), i_EN_DAYS[i]);
        snprintf(i_loc.adays[i], sizeof(i_loc.adays[i]), "%.3s", i_EN_DAYS[i]);
    }
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static const wchar_t *i_NAME = NULL; /* NULL: the user's */

static void i_info(LCTYPE what, char *dst, size_t n)
{
    wchar_t w[128];
    if (GetLocaleInfoEx(i_NAME, what, w, 128) > 0)
        WideCharToMultiByte(CP_UTF8, 0, w, -1, dst, (int)n, NULL, NULL);
}

/*---------------------------------------------------------------------------*/

static int i_infoint(LCTYPE what, int def)
{
    DWORD v = 0;
    if (GetLocaleInfoEx(i_NAME, what | LOCALE_RETURN_NUMBER, (LPWSTR)&v, sizeof(v) / sizeof(wchar_t)) > 0)
        return (int)v;
    return def;
}

#elif defined(__EMSCRIPTEN__)

/*
 * The browser's locale (node's under node), from Intl: name "" the user's language.
 * One field a line: decimal, thousands, currency, ICURRENCY, INEGCURR, its digits, the
 * short date, the long date, the time (as VB6's pictures), AM, PM, the 12 months, their
 * genitives, their short names, the 7 days from Sunday, their short names. 0: VB6's own
 * (en-US, or no Intl).
 */
EM_JS(int, nbw_locale, (const char *name, char *out, int size), {
    if (typeof Intl === "undefined")
        return 0;
    var loc = UTF8ToString(name), lines = [];
    if (loc === "")
        loc = typeof navigator !== "undefined" && navigator.language ? navigator.language : Intl.DateTimeFormat().resolvedOptions().locale;
    try {
        loc = Intl.getCanonicalLocales(loc)[0];
    } catch (e) {
        return 0;
    }
    if (loc === "en-US")
        return 0;
    var dec = ".", thou = "";
    new Intl.NumberFormat(loc, { minimumFractionDigits: 1 }).formatToParts(1234567.5).forEach(function (p) {
        if (p.type === "decimal")
            dec = p.value;
        else if (p.type === "group")
            thou = p.value;
    });
    /* The region's currency (Intl knows no locale's own) */
    var region = "";
    try {
        region = new Intl.Locale(loc).maximize().region || "";
    } catch (e) {}
    var CUR = { US: "USD", GB: "GBP", JP: "JPY", CN: "CNY", IN: "INR", CA: "CAD", AU: "AUD", NZ: "NZD", CH: "CHF", RU: "RUB", BR: "BRL", KR: "KRW",
        MX: "MXN", SE: "SEK", NO: "NOK", DK: "DKK", PL: "PLN", TR: "TRY", CZ: "CZK", HU: "HUF", RO: "RON", BG: "BGN", UA: "UAH", IL: "ILS", ZA: "ZAR",
        AR: "ARS", CL: "CLP", CO: "COP", TW: "TWD", HK: "HKD", SG: "SGD", TH: "THB", ID: "IDR", MY: "MYR", PH: "PHP", VN: "VND", EG: "EGP", SA: "SAR",
        AE: "AED", IS: "ISK", RS: "RSD" };
    var EUR = "AT BE CY DE EE ES FI FR GR HR IE IT LT LU LV MT NL PT SI SK".split(" ");
    var cf = new Intl.NumberFormat(loc, { style: "currency", currency: EUR.indexOf(region) >= 0 ? "EUR" : (CUR[region] || "USD") });
    var cur = "$", pre = 1, sep = 0, number = false;
    cf.formatToParts(1).forEach(function (p) {
        if (p.type === "currency") {
            cur = p.value;
            pre = number ? 0 : 1;
        } else if (p.type === "integer")
            number = true;
        else if (p.type === "literal" && p.value.trim().length < p.value.length)
            sep = 1;
    });
    lines.push(dec, thou, cur, pre ? (sep ? 2 : 0) : (sep ? 3 : 1), pre ? (sep ? 9 : 1) : (sep ? 8 : 5), cf.resolvedOptions().minimumFractionDigits);
    /* Pictures from a date whose fields have one digit: 5 January 2006, 9:07:03 */
    var at = new Date(Date.UTC(2006, 0, 5, 9, 7, 3));
    var h12 = /h1[12]/.test(new Intl.DateTimeFormat(loc, { hour: "numeric" }).resolvedOptions().hourCycle || "");
    /* Letters in a literal go in quotes: String.fromCharCode(39), as a quote here is a C character
     * constant. Intl's no-break spaces (U+00A0, U+202F before AM) are plain ones, as Windows' pictures have */
    var q = String.fromCharCode(39), nbsp = new RegExp("[" + String.fromCharCode(160, 8239) + "]", "g");
    var pic = function (opts) {
        var s = "";
        opts.timeZone = "UTC";
        new Intl.DateTimeFormat(loc, opts).formatToParts(at).forEach(function (p) {
            var v = p.value.replace(nbsp, " "), h = h12 ? "h" : "H";
            if (p.type === "day")
                s += v.length > 1 ? "dd" : "d";
            else if (p.type === "month")
                s += /^[0-9]+$/.test(v) ? (v.length > 1 ? "MM" : "M") : "MMMM";
            else if (p.type === "year")
                s += v.length > 2 ? "yyyy" : "yy";
            else if (p.type === "weekday")
                s += "dddd";
            else if (p.type === "hour")
                s += v.length > 1 ? h + h : h;
            else if (p.type === "minute")
                s += "mm";
            else if (p.type === "second")
                s += "ss";
            else if (p.type === "dayPeriod")
                s += "tt";
            else if (p.type === "literal")
                s += /[A-Za-z]/.test(v) ? q + v.split(q).join("") + q : v;
        });
        return s;
    };
    lines.push(pic({ year: "numeric", month: "numeric", day: "numeric" }), pic({ weekday: "long", year: "numeric", month: "long", day: "numeric" }),
        pic({ hour: "numeric", minute: "2-digit", second: "2-digit" }));
    var period = function (hour) {
        var s = "";
        new Intl.DateTimeFormat(loc, { hour: "numeric", hour12: true, timeZone: "UTC" }).formatToParts(new Date(Date.UTC(2006, 0, 5, hour))).forEach(function (p) {
            if (p.type === "dayPeriod")
                s = p.value;
        });
        return s;
    };
    lines.push(period(9), period(21));
    var names = function (opts, n, day, part) {
        var f = new Intl.DateTimeFormat(loc, Object.assign({ timeZone: "UTC" }, opts)), r = [];
        for (var i = 0; i < n; ++i) {
            var d = new Date(day ? Date.UTC(2006, 0, 1 + i) : Date.UTC(2006, i, 5)), s = "";
            if (part)
                f.formatToParts(d).forEach(function (p) {
                    if (p.type === part)
                        s = p.value;
                });
            else
                s = f.format(d);
            r.push(s);
        }
        return r;
    };
    /* A month on its own as a month and year say it (a month alone is the genitive in some, Greek's);
     * 1 January 2006 was a Sunday */
    lines = lines.concat(names({ month: "long", year: "numeric" }, 12, false, "month"), names({ day: "numeric", month: "long" }, 12, false, "month"),
        names({ month: "short", year: "numeric" }, 12, false, "month"),
        names({ weekday: "long" }, 7, true), names({ weekday: "short" }, 7, true));
    stringToUTF8(lines.join("\n"), out, size);
    return 1;
});

/*---------------------------------------------------------------------------*/

/* The next of nbw_locale's lines into dst (nothing when it is empty) */
static char *i_line(char *p, char *dst, size_t n)
{
    char *e = strchr(p, '\n');
    size_t len = e != NULL ? (size_t)(e - p) : strlen(p);
    if (len > 0 && len < n)
    {
        memcpy(dst, p, len);
        dst[len] = '\0';
    }
    return e != NULL ? e + 1 : p + len;
}

/*---------------------------------------------------------------------------*/

static void i_web(const char *name)
{
    char text[8192], num[16], *p = text;
    int i;
    if (nbw_locale(name, text, sizeof(text)) == 0)
        return;
    p = i_line(p, i_loc.dec, sizeof(i_loc.dec));
    /* A locale may have no thousands' separator */
    i_loc.thou[0] = '\0';
    p = i_line(p, i_loc.thou, sizeof(i_loc.thou));
    p = i_line(p, i_loc.cur, sizeof(i_loc.cur));
    num[0] = '\0';
    p = i_line(p, num, sizeof(num));
    i_loc.curpos = atoi(num);
    p = i_line(p, num, sizeof(num));
    i_loc.curneg = atoi(num);
    p = i_line(p, num, sizeof(num));
    i_loc.curdigits = atoi(num);
    p = i_line(p, i_loc.shortdate, sizeof(i_loc.shortdate));
    p = i_line(p, i_loc.longdate, sizeof(i_loc.longdate));
    p = i_line(p, i_loc.timefmt, sizeof(i_loc.timefmt));
    p = i_line(p, i_loc.am, sizeof(i_loc.am));
    p = i_line(p, i_loc.pm, sizeof(i_loc.pm));
    for (i = 0; i < 12; ++i)
        p = i_line(p, i_loc.months[i], sizeof(i_loc.months[i]));
    for (i = 0; i < 12; ++i)
        p = i_line(p, i_loc.gmonths[i], sizeof(i_loc.gmonths[i]));
    for (i = 0; i < 12; ++i)
        p = i_line(p, i_loc.amonths[i], sizeof(i_loc.amonths[i]));
    for (i = 0; i < 7; ++i)
        p = i_line(p, i_loc.days[i], sizeof(i_loc.days[i]));
    for (i = 0; i < 7; ++i)
        p = i_line(p, i_loc.adays[i], sizeof(i_loc.adays[i]));
}

#elif defined(GX_ATARI)

/*
 * The regions as GemX's Settings list them (its gem/desktop/deskset.c): the
 * decimal mark, the thousands' separator, money's sign and where it goes (0 before,
 * 1 before with a blank, 2 after with a blank), and the date and time as _IDT has
 * them (1000h 24 hours, 100h the day first, 200h the year first, the low byte the
 * separator)
 */
static const struct
{
    const char *name, *dec, *thou, *cur;
    int pos;
    unsigned idt;
} i_REGIONS[] = {
    {"en_US", ".", ",", "$", 0, 0x002F}, {"en_GB", ".", ",", "\xC2\xA3", 0, 0x112F}, {"en_IE", ".", ",", "\xE2\x82\xAC", 0, 0x112F},
    {"en_CA", ".", ",", "$", 0, 0x022D}, {"en_AU", ".", ",", "$", 0, 0x012F}, {"en_NZ", ".", ",", "$", 0, 0x012F},
    {"el_GR", ",", ".", "\xE2\x82\xAC", 2, 0x112F}, {"el_CY", ",", ".", "\xE2\x82\xAC", 2, 0x112F}, {"de_DE", ",", ".", "\xE2\x82\xAC", 2, 0x112E},
    {"de_AT", ",", " ", "\xE2\x82\xAC", 1, 0x112E}, {"de_CH", ".", "\xE2\x80\x99", "CHF", 1, 0x112E}, {"fr_FR", ",", " ", "\xE2\x82\xAC", 2, 0x112F},
    {"fr_BE", ",", " ", "\xE2\x82\xAC", 2, 0x112F}, {"fr_CH", ".", "\xE2\x80\x99", "CHF", 1, 0x112E}, {"fr_CA", ",", " ", "$", 2, 0x122D},
    {"nl_NL", ",", ".", "\xE2\x82\xAC", 1, 0x112D}, {"nl_BE", ",", ".", "\xE2\x82\xAC", 1, 0x112F}, {"es_ES", ",", ".", "\xE2\x82\xAC", 2, 0x112F},
    {"es_MX", ".", ",", "$", 0, 0x112F}, {"es_US", ".", ",", "$", 0, 0x002F}, {"es_AR", ",", ".", "$", 1, 0x112F},
    {"es_BO", ",", ".", "Bs", 1, 0x112F}, {"es_CL", ",", ".", "$", 1, 0x112D}, {"es_CO", ",", ".", "$", 1, 0x112F},
    {"es_CR", ",", " ", "\xE2\x82\xA1", 0, 0x112F}, {"es_CU", ",", ".", "$", 1, 0x112F}, {"es_DO", ".", ",", "RD$", 0, 0x112F},
    {"es_EC", ",", ".", "$", 1, 0x112F}, {"es_SV", ".", ",", "$", 0, 0x112F}, {"es_GT", ".", ",", "Q", 0, 0x112F},
    {"es_HN", ".", ",", "L", 0, 0x112F}, {"es_NI", ".", ",", "C$", 0, 0x112F}, {"es_PA", ".", ",", "B/.", 0, 0x112F},
    {"es_PY", ",", ".", "Gs.", 1, 0x112F}, {"es_PE", ".", ",", "S/", 1, 0x112F}, {"es_PR", ".", ",", "$", 0, 0x012F},
    {"es_UY", ",", ".", "$", 1, 0x112F}, {"es_VE", ",", ".", "Bs.S", 1, 0x112F}, {"ca_ES", ",", ".", "\xE2\x82\xAC", 2, 0x112F},
    {"ca_AD", ",", ".", "\xE2\x82\xAC", 2, 0x112F}, {"eu_ES", ",", ".", "\xE2\x82\xAC", 2, 0x122F}, {"gl_ES", ",", ".", "\xE2\x82\xAC", 2, 0x112F},
    {"it_IT", ",", ".", "\xE2\x82\xAC", 2, 0x112F}, {"it_CH", ".", "\xE2\x80\x99", "CHF", 1, 0x112E}, {"pt_PT", ",", " ", "\xE2\x82\xAC", 2, 0x112F},
    {"pt_BR", ",", ".", "R$", 1, 0x112F}, {"da_DK", ",", ".", "kr.", 2, 0x112E}, {"sv_SE", ",", " ", "kr", 2, 0x122D},
    {"sv_FI", ",", " ", "\xE2\x82\xAC", 2, 0x112E}, {"no_NO", ",", " ", "kr", 1, 0x112E}, {"fi_FI", ",", " ", "\xE2\x82\xAC", 2, 0x112E},
    {"is_IS", ",", ".", "kr.", 2, 0x112E}, {"ga_IE", ".", ",", "\xE2\x82\xAC", 0, 0x112F}, {"cy_GB", ".", ",", "\xC2\xA3", 0, 0x112F},
    {"lb_LU", ",", ".", "\xE2\x82\xAC", 2, 0x112E}, {"mt_MT", ".", ",", "\xE2\x82\xAC", 0, 0x112F}, {"et_EE", ",", " ", "\xE2\x82\xAC", 2, 0x112E},
    {"lv_LV", ",", " ", "\xE2\x82\xAC", 2, 0x112E}, {"lt_LT", ",", " ", "\xE2\x82\xAC", 2, 0x122D}, {"cs_CZ", ",", " ", "K\xC4\x8D", 2, 0x112E},
    {"sk_SK", ",", " ", "\xE2\x82\xAC", 2, 0x112E}, {"pl_PL", ",", " ", "z\xC5\x82", 2, 0x112E}, {"csb_PL", ",", " ", "z\xC5\x82", 2, 0x112E},
    {"szl_PL", ",", " ", "z\xC5\x82", 2, 0x112E}, {"hsb_DE", ",", ".", "\xE2\x82\xAC", 2, 0x112E}, {"dsb_DE", ",", ".", "\xE2\x82\xAC", 2, 0x112E},
    {"hu_HU", ",", " ", "Ft", 2, 0x122E}, {"ro_RO", ",", ".", "lei", 2, 0x112E}, {"sl_SI", ",", ".", "\xE2\x82\xAC", 2, 0x112E},
    {"hr_HR", ",", ".", "\xE2\x82\xAC", 2, 0x112E}, {"bs_BA", ",", ".", "KM", 2, 0x112E}, {"cnr_ME", ",", ".", "\xE2\x82\xAC", 2, 0x112E},
    {"sr_RS", ",", ".", "\xD0\xB4\xD0\xB8\xD0\xBD.", 2, 0x112E}, {"mk_MK", ",", ".", "\xD0\xB4\xD0\xB5\xD0\xBD", 2, 0x112E}, {"bg_BG", ",", " ", "\xD0\xBB\xD0\xB2.", 2, 0x112E},
    {"sq_AL", ",", " ", "Lek\xC3\xAB", 2, 0x112E}, {"ru_RU", ",", " ", "\xE2\x82\xBD", 2, 0x112E}, {"uk_UA", ",", " ", "\xE2\x82\xB4", 2, 0x112E},
    {"rue_UA", ",", " ", "\xE2\x82\xB4", 2, 0x112E}, {"be_BY", ",", " ", "Br", 2, 0x112E}, {"tr_TR", ",", ".", "\xE2\x82\xBA", 0, 0x112E},
    {"he_IL", ".", ",", "\xE2\x82\xAA", 2, 0x112E}, {"ar_SA", ".", ",", "\xD8\xB1.\xD8\xB3", 2, 0x112F}, {"ar_AE", ".", ",", "\xD8\xAF.\xD8\xA5", 2, 0x112F},
    {"ar_BH", ".", ",", "\xD8\xAF.\xD8\xA8", 2, 0x112F}, {"ar_DZ", ",", ".", "\xD8\xAF.\xD8\xAC", 2, 0x112F}, {"ar_EG", ".", ",", "\xD8\xAC.\xD9\x85", 2, 0x112F},
    {"ar_IQ", ".", ",", "\xD8\xAF.\xD8\xB9", 2, 0x112F}, {"ar_JO", ".", ",", "\xD8\xAF.\xD8\xA3", 2, 0x112F}, {"ar_KW", ".", ",", "\xD8\xAF.\xD9\x83", 2, 0x112F},
    {"ar_LB", ".", ",", "\xD9\x84.\xD9\x84", 2, 0x112F}, {"ar_LY", ",", ".", "\xD8\xAF.\xD9\x84", 2, 0x112F}, {"ar_MA", ",", ".", "\xD8\xAF.\xD9\x85", 2, 0x112F},
    {"ar_OM", ".", ",", "\xD8\xB1.\xD8\xB9", 2, 0x112F}, {"ar_QA", ".", ",", "\xD8\xB1.\xD9\x82", 2, 0x112F}, {"ar_SD", ".", ",", "\xD8\xAC.\xD8\xB3", 2, 0x112F},
    {"ar_SY", ".", ",", "\xD9\x84.\xD8\xB3", 2, 0x112F}, {"ar_TN", ",", ".", "\xD8\xAF.\xD8\xAA", 2, 0x112F}, {"ar_YE", ".", ",", "\xD8\xB1.\xD9\x8A", 2, 0x112F}};

/* Greek's names, as Windows has them: the months, their genitive (a date's), short ones, the days from Sunday */
static const char *i_EL_MONTHS[12] = {"Ιανουάριος", "Φεβρουάριος", "Μάρτιος", "Απρίλιος", "Μάιος", "Ιούνιος", "Ιούλιος", "Αύγουστος", "Σεπτέμβριος", "Οκτώβριος", "Νοέμβριος", "Δεκέμβριος"};
static const char *i_EL_GMONTHS[12] = {"Ιανουαρίου", "Φεβρουαρίου", "Μαρτίου", "Απριλίου", "Μαΐου", "Ιουνίου", "Ιουλίου", "Αυγούστου", "Σεπτεμβρίου", "Οκτωβρίου", "Νοεμβρίου", "Δεκεμβρίου"};
static const char *i_EL_AMONTHS[12] = {"Ιαν", "Φεβ", "Μαρ", "Απρ", "Μαΐ", "Ιουν", "Ιουλ", "Αυγ", "Σεπ", "Οκτ", "Νοε", "Δεκ"};
static const char *i_EL_DAYS[7] = {"Κυριακή", "Δευτέρα", "Τρίτη", "Τετάρτη", "Πέμπτη", "Παρασκευή", "Σάββατο"};
static const char *i_EL_ADAYS[7] = {"Κυρ", "Δευ", "Τρί", "Τετ", "Πέμ", "Παρ", "Σάβ"};

/*---------------------------------------------------------------------------*/

/*
 * name (el_GR, el-GR, el_GR.UTF-8): its region's numbers and money, its language's
 * names; the date and time _IDT's when system (the user's locale), else the region's
 */
static void i_gemx(const char *name, const int system)
{
    char ll[8];
    long idt = -1;
    size_t i, k;
    for (k = 0; k < sizeof(ll) - 1 && name[k] != '\0' && name[k] != '.' && name[k] != '@'; ++k)
        ll[k] = name[k] == '-' ? '_' : name[k];
    ll[k] = '\0';
    for (i = 0; i < sizeof(i_REGIONS) / sizeof(i_REGIONS[0]); ++i)
    {
        if (strcmp(ll, i_REGIONS[i].name) == 0)
        {
            static const int curpos[3] = {0, 2, 3}, curneg[3] = {1, 9, 8};
            i_set(i_loc.dec, sizeof(i_loc.dec), i_REGIONS[i].dec);
            i_set(i_loc.thou, sizeof(i_loc.thou), i_REGIONS[i].thou);
            i_set(i_loc.cur, sizeof(i_loc.cur), i_REGIONS[i].cur);
            i_loc.curpos = curpos[i_REGIONS[i].pos];
            i_loc.curneg = curneg[i_REGIONS[i].pos];
            idt = (long)i_REGIONS[i].idt;
            break;
        }
    }
    if (strncmp(ll, "el", 2) == 0)
    {
        for (i = 0; i < 12; ++i)
        {
            i_set(i_loc.months[i], sizeof(i_loc.months[i]), i_EL_MONTHS[i]);
            i_set(i_loc.gmonths[i], sizeof(i_loc.gmonths[i]), i_EL_GMONTHS[i]);
            i_set(i_loc.amonths[i], sizeof(i_loc.amonths[i]), i_EL_AMONTHS[i]);
        }
        for (i = 0; i < 7; ++i)
        {
            i_set(i_loc.days[i], sizeof(i_loc.days[i]), i_EL_DAYS[i]);
            i_set(i_loc.adays[i], sizeof(i_loc.adays[i]), i_EL_ADAYS[i]);
        }
        i_set(i_loc.am, sizeof(i_loc.am), "πμ");
        i_set(i_loc.pm, sizeof(i_loc.pm), "μμ");
    }
    if (system)
    {
        long v = 0;
        if (Getcookie(C__IDT, &v) == C_FOUND)
            idt = v;
    }
    if (idt >= 0)
    {
        char sep = (char)(idt & 0xFF) >= ' ' ? (char)(idt & 0xFF) : '/';
        if (idt & 0x200)
        {
            snprintf(i_loc.shortdate, sizeof(i_loc.shortdate), "yyyy%cM%cd", sep, sep);
            i_set(i_loc.longdate, sizeof(i_loc.longdate), "dddd, yyyy MMMM d");
        }
        else if (idt & 0x100)
        {
            snprintf(i_loc.shortdate, sizeof(i_loc.shortdate), "d%cM%cyyyy", sep, sep);
            i_set(i_loc.longdate, sizeof(i_loc.longdate), "dddd, d MMMM yyyy");
        }
        else
        {
            snprintf(i_loc.shortdate, sizeof(i_loc.shortdate), "M%cd%cyyyy", sep, sep);
        }
        i_set(i_loc.timefmt, sizeof(i_loc.timefmt), idt & 0x1000 ? "H:mm:ss" : "h:mm:ss tt");
    }
}

#else

/* A strftime format (D_FMT, T_FMT) as VB6's picture: %d dd, %e d, %m MM, %Y yyyy, %H HH, %I hh, %p tt ... appended to dst */
static void i_picture(const char *fmt, char *dst, size_t n, locale_t loc, int depth)
{
    size_t len = strlen(dst);
    const char *f = fmt;
    for (; *f != '\0'; ++f)
    {
        const char *add = NULL;
        char lit[2] = {0, 0};
        if (*f != '%' || f[1] == '\0')
        {
            lit[0] = *f;
            add = lit;
        }
        else
        {
            ++f;
            /* %-d, %Od, %Ey ...: the same field */
            while ((*f == '-' || *f == '_' || *f == '0' || *f == '^' || *f == 'O' || *f == 'E') && f[1] != '\0')
                ++f;
            switch (*f)
            {
            case 'd':
                add = "dd";
                break;
            case 'e':
                add = "d";
                break;
            case 'm':
                add = "MM";
                break;
            case 'Y':
                add = "yyyy";
                break;
            case 'y':
                add = "yy";
                break;
            case 'b':
            case 'h':
                add = "MMM";
                break;
            case 'B':
                add = "MMMM";
                break;
            case 'a':
                add = "ddd";
                break;
            case 'A':
                add = "dddd";
                break;
            case 'H':
                add = "HH";
                break;
            case 'k':
                add = "H";
                break;
            case 'I':
                add = "hh";
                break;
            case 'l':
                add = "h";
                break;
            case 'M':
                add = "mm";
                break;
            case 'S':
                add = "ss";
                break;
            case 'p':
            case 'P':
                add = "tt";
                break;
            case '%':
                add = "%";
                break;
            case 'r':
            case 'T':
            case 'R':
            case 'D':
            case 'F':
            case 'x':
            case 'X':
                /* Formats made of others */
                if (depth < 2)
                {
                    const char *sub = *f == 'r' ? nl_langinfo_l(T_FMT_AMPM, loc) : *f == 'T' ? "%H:%M:%S" : *f == 'R' ? "%H:%M" : *f == 'D' ? "%m/%d/%y" : *f == 'F' ? "%Y-%m-%d" : *f == 'x' ? nl_langinfo_l(D_FMT, loc) : nl_langinfo_l(T_FMT, loc);
                    i_picture(sub, dst, n, loc, depth + 1);
                    len = strlen(dst);
                }
                break;
            default:
                break;
            }
        }
        if (add != NULL && len + strlen(add) < n)
        {
            memcpy(dst + len, add, strlen(add) + 1);
            len += strlen(add);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* One of glibc's strings, when it has one */
static void i_lang(char *dst, size_t n, const char *src)
{
    if (src != NULL && src[0] != '\0')
        i_set(dst, n, src);
}

/*---------------------------------------------------------------------------*/

static void i_glibc(locale_t loc)
{
    const char *cur = nl_langinfo_l(CRNCYSTR, loc), *d = nl_langinfo_l(D_FMT, loc), *f = d;
#if defined(__GLIBC__)
    int pre = *nl_langinfo_l(P_CS_PRECEDES, loc) == 1, sep = *nl_langinfo_l(P_SEP_BY_SPACE, loc) == 1;
    int digits = (unsigned char)*nl_langinfo_l(FRAC_DIGITS, loc), i;
#else
    /* (A11: the BSDs' -- the currency's place, its space and its digits in localeconv_l's, not nl_langinfo's) */
    struct lconv *lc = localeconv_l(loc);
    int pre = lc->p_cs_precedes == 1, sep = lc->p_sep_by_space == 1, digits = (unsigned char)lc->frac_digits, i;
#endif
    char first = 'm';
    i_lang(i_loc.dec, sizeof(i_loc.dec), nl_langinfo_l(RADIXCHAR, loc));
    i_set(i_loc.thou, sizeof(i_loc.thou), nl_langinfo_l(THOUSEP, loc));
    /* "-$": before the number, "+€" after it */
    if (cur[0] == '-' || cur[0] == '+' || cur[0] == '.')
        i_lang(i_loc.cur, sizeof(i_loc.cur), cur + 1);
#if !defined(__GLIBC__)
    i_lang(i_loc.cur, sizeof(i_loc.cur), lc->currency_symbol);     /* (NetBSD's CRNCYSTR has none) */
#endif
    i_loc.curpos = pre ? (sep ? 2 : 0) : (sep ? 3 : 1);
    i_loc.curneg = pre ? (sep ? 9 : 1) : (sep ? 8 : 5);
    i_loc.curdigits = digits <= 9 ? digits : 2;
    i_loc.shortdate[0] = '\0';
    i_picture(d, i_loc.shortdate, sizeof(i_loc.shortdate), loc, 0);
    i_loc.timefmt[0] = '\0';
    i_picture(nl_langinfo_l(T_FMT, loc), i_loc.timefmt, sizeof(i_loc.timefmt), loc, 0);
    /* The long date: the short one's order */
    for (; *f != '\0'; ++f)
    {
        if (f[0] == '%' && f[1] != '\0' && strchr("deYym", f[1]) != NULL)
        {
            first = f[1];
            break;
        }
    }
    i_set(i_loc.longdate, sizeof(i_loc.longdate), first == 'm' ? "dddd, MMMM d, yyyy" : first == 'Y' || first == 'y' ? "dddd, yyyy MMMM d" : "dddd, d MMMM yyyy");
    i_set(i_loc.am, sizeof(i_loc.am), nl_langinfo_l(AM_STR, loc));
    i_set(i_loc.pm, sizeof(i_loc.pm), nl_langinfo_l(PM_STR, loc));
    /* MON_ is the month as a date says it (genitive), ALTMON_ on its own */
    for (i = 0; i < 12; ++i)
    {
#if defined(__GLIBC__) || defined(__FreeBSD__)
        i_lang(i_loc.months[i], sizeof(i_loc.months[i]), nl_langinfo_l(ALTMON_1 + i, loc));
#else
        i_lang(i_loc.months[i], sizeof(i_loc.months[i]), nl_langinfo_l(MON_1 + i, loc));   /* (NetBSD: none other) */
#endif
        i_lang(i_loc.gmonths[i], sizeof(i_loc.gmonths[i]), nl_langinfo_l(MON_1 + i, loc));
#if defined(__GLIBC__)
        i_lang(i_loc.amonths[i], sizeof(i_loc.amonths[i]), nl_langinfo_l(_NL_ABALTMON_1 + i, loc));
#else
        i_lang(i_loc.amonths[i], sizeof(i_loc.amonths[i]), nl_langinfo_l(ABMON_1 + i, loc));
#endif
    }
    for (i = 0; i < 7; ++i)
    {
        i_lang(i_loc.days[i], sizeof(i_loc.days[i]), nl_langinfo_l(DAY_1 + i, loc));
        i_lang(i_loc.adays[i], sizeof(i_loc.adays[i]), nl_langinfo_l(ABDAY_1 + i, loc));
    }
}
#endif

/*---------------------------------------------------------------------------*/

void i_locale(void)
{
    const char *env;
    int i;
    if (i_READY)
        return;
    i_READY = 1;
    i_defaults();
    env = getenv("GXRT_LOCALE");
#if defined(_WIN32)
    {
        static wchar_t name[LOCALE_NAME_MAX_LENGTH];
        if (env != NULL && env[0] != '\0')
        {
            MultiByteToWideChar(CP_UTF8, 0, env, -1, name, LOCALE_NAME_MAX_LENGTH);
            i_NAME = name;
        }
        i_info(LOCALE_SDECIMAL, i_loc.dec, sizeof(i_loc.dec));
        i_info(LOCALE_STHOUSAND, i_loc.thou, sizeof(i_loc.thou));
        i_info(LOCALE_SCURRENCY, i_loc.cur, sizeof(i_loc.cur));
        i_loc.curpos = i_infoint(LOCALE_ICURRENCY, 0);
        i_loc.curneg = i_infoint(LOCALE_INEGCURR, 0);
        i_loc.curdigits = i_infoint(LOCALE_ICURRDIGITS, 2);
        i_info(LOCALE_SSHORTDATE, i_loc.shortdate, sizeof(i_loc.shortdate));
        i_info(LOCALE_SLONGDATE, i_loc.longdate, sizeof(i_loc.longdate));
        i_info(LOCALE_STIMEFORMAT, i_loc.timefmt, sizeof(i_loc.timefmt));
        i_info(LOCALE_S1159, i_loc.am, sizeof(i_loc.am));
        i_info(LOCALE_S2359, i_loc.pm, sizeof(i_loc.pm));
        for (i = 0; i < 12; ++i)
        {
            i_info(LOCALE_SMONTHNAME1 + i, i_loc.months[i], sizeof(i_loc.months[i]));
            i_info((LOCALE_SMONTHNAME1 + i) | LOCALE_RETURN_GENITIVE_NAMES, i_loc.gmonths[i], sizeof(i_loc.gmonths[i]));
            i_info(LOCALE_SABBREVMONTHNAME1 + i, i_loc.amonths[i], sizeof(i_loc.amonths[i]));
        }
        /* Windows starts the week on Monday (SDAYNAME1); VB6 on Sunday */
        for (i = 0; i < 7; ++i)
        {
            i_info(LOCALE_SDAYNAME1 + (i + 6) % 7, i_loc.days[i], sizeof(i_loc.days[i]));
            i_info(LOCALE_SABBREVDAYNAME1 + (i + 6) % 7, i_loc.adays[i], sizeof(i_loc.adays[i]));
        }
    }
#elif defined(__EMSCRIPTEN__)
    /* GXRT_LOCALE's, or the browser's language */
    (void)i;
    i_web(env != NULL ? env : "");
#elif defined(GX_ATARI)
    /* GXRT_LOCALE's (en-US: VB6's own), or LANG's, the user's */
    (void)i;
    if (env != NULL && env[0] != '\0')
    {
        if (strcmp(env, "en-US") != 0)
            i_gemx(env, 0);
    }
    else if (getenv("LANG") != NULL && getenv("LANG")[0] != '\0')
    {
        i_gemx(getenv("LANG"), 1);
    }
#else
    {
        const char *sys = getenv("LC_ALL");
        locale_t loc = (locale_t)0;
        (void)i;
        if (sys == NULL || sys[0] == '\0')
            sys = getenv("LANG");
        if (env != NULL && env[0] != '\0')
        {
            /* en-US: VB6's own; el-GR: el_GR.UTF-8 */
            if (strcmp(env, "en-US") != 0)
            {
                char name[64];
                size_t k;
                i_set(name, sizeof(name) - 8, env);
                for (k = 0; name[k] != '\0'; ++k)
                {
                    if (name[k] == '-')
                        name[k] = '_';
                }
                strcat(name, ".UTF-8");
                loc = newlocale(LC_ALL_MASK, name, (locale_t)0);
            }
        }
        else if (sys != NULL && sys[0] != '\0' && strcmp(sys, "C") != 0 && strcmp(sys, "POSIX") != 0 && strncmp(sys, "C.", 2) != 0)
        {
            loc = newlocale(LC_ALL_MASK, "", (locale_t)0);
        }
        if (loc != (locale_t)0)
        {
            i_glibc(loc);
            freelocale(loc);
        }
    }
#endif
    /* The order of day, month and year in a short date */
    {
        const char *p = i_loc.shortdate;
        int seen = 0;
        i_loc.order = 0;
        for (; *p != '\0' && seen < 1; ++p)
        {
            if (*p == 'd')
                i_loc.order = 1, seen = 1;
            else if (*p == 'M')
                i_loc.order = 0, seen = 1;
            else if (*p == 'y')
                i_loc.order = 2, seen = 1;
        }
    }
}

/*---------------------------------------------------------------------------*/

/* A number C wrote ('.' for the point) in the locale's way */
GxStr i_locnum(GxStr s)
{
    char b[96];
    int32_t i, n = 0, dl;
    GxStr r;
    i_locale();
    dl = (int32_t)strlen(i_loc.dec);
    if (s == NULL || strchr(s->s, '.') == NULL || strcmp(i_loc.dec, ".") == 0 || s->len > 40)
        return s;
    for (i = 0; i < s->len; ++i)
    {
        if (s->s[i] == '.')
        {
            memcpy(b + n, i_loc.dec, (size_t)dl);
            n += dl;
        }
        else
        {
            b[n++] = s->s[i];
        }
    }
    r = gx_snew(b, n);
    gx_sfree(&s);
    return r;
}

/*---------------------------------------------------------------------------*/

/*
 * A number in the locale's way as C reads it: the point made '.', thousands separators
 * gone. 0 when it is not a number at all.
 */
int i_cnum(const char *s, int32_t len, char *out, size_t n)
{
    int32_t i = 0, o = 0, dl, tl;
    i_locale();
    dl = (int32_t)strlen(i_loc.dec);
    tl = (int32_t)strlen(i_loc.thou);
    while (i < len)
    {
        if (o + 4 >= (int32_t)n)
            return 0;
        if (dl > 0 && len - i >= dl && memcmp(s + i, i_loc.dec, (size_t)dl) == 0)
        {
            out[o++] = '.';
            i += dl;
        }
        else if (tl > 0 && len - i >= tl && memcmp(s + i, i_loc.thou, (size_t)tl) == 0 && strcmp(i_loc.thou, i_loc.dec) != 0)
        {
            i += tl;
        }
        else if ((unsigned char)s[i] == 0xC2 && i + 1 < len && (unsigned char)s[i + 1] == 0xA0)
        {
            /* a no-break space as thousands separator */
            i += 2;
        }
        else
        {
            char c = s[i++];
            if (c == '.' || c == ',')
                return 0;
            out[o++] = (c == 'd' || c == 'D') ? 'E' : c;
        }
    }
    out[o] = '\0';
    return 1;
}
