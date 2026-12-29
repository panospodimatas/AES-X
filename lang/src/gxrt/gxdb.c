/*
 * AES-X
 * gxrt: DBEngine, Workspace, Database, QueryDef, TableDef and Index (A13 V6): DAO's names on SQLite, whose files they
 * read and write (gxsqlite.c); a program links them only when it uses them. gxdbrs.c has Recordset and Field.
 * Atari TOS has no database: there they raise an error.
 */

#include "gxdb.inl"

#if !defined(__atarist__) && !defined(__MINT__)

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

static i_Db *i_OPEN;    /* the open databases, the last opened first */
static int32_t i_LEVEL; /* the transactions begun */

typedef struct
{
    GxObj base;
    int32_t number;
    char *text;
} i_Error;

static int32_t i_ERRNUM; /* what i_fail noted */
static char i_ERRTEXT[600];

/*---------------------------------------------------------------------------*/

int i_fail(int32_t number, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(i_ERRTEXT, sizeof(i_ERRTEXT), fmt, ap);
    va_end(ap);
    i_ERRNUM = number;
    return 0;
}

GX_NORETURN void i_dbraise(void) { gx_errtext(i_ERRNUM, i_ERRTEXT); }

/* What stands behind a message's start; NULL: it is another message */
static const char *i_after(const char *m, const char *start)
{
    size_t n = strlen(start);
    return strncmp(m, start, n) == 0 ? m + n : NULL;
}

int i_dberr(sqlite3 *h, const char *sql)
{
    char m[400];
    const char *p, *q;
    int code = sqlite3_extended_errcode(h);
    snprintf(m, sizeof(m), "%s", sqlite3_errmsg(h));
    if (code == SQLITE_CONSTRAINT_UNIQUE || code == SQLITE_CONSTRAINT_PRIMARYKEY || code == SQLITE_CONSTRAINT_ROWID)
        return i_fail(3022, "The changes you requested to the table were not successful because they would create duplicate values in the index, primary key, or "
                            "relationship.  Change the data in the field or fields that contain duplicate data, remove the index, or redefine the index to permit "
                            "duplicate entries and try again.");
    if (code == SQLITE_CONSTRAINT_NOTNULL)
    {
        p = i_after(m, "NOT NULL constraint failed: ");
        return i_fail(3314, "The field '%s' cannot contain a Null value because the Required property for this field is set to True.  Enter a value in this field.",
                      p != NULL ? p : m);
    }
    if (code == SQLITE_CONSTRAINT_FOREIGNKEY)
        return i_firstword(sql, "DELETE") ? i_fail(3200, "The record cannot be deleted or changed because another table includes related records.")
                                          : i_fail(3201, "You cannot add or change a record because a related record is required in another table.");
    if (code == SQLITE_CONSTRAINT_CHECK)
    {
        p = i_after(m, "CHECK constraint failed: ");
        return i_fail(3317, "One or more values are prohibited by the validation rule '%s'.", p != NULL ? p : m);
    }
    switch (code & 0xFF)
    {
    case SQLITE_CONSTRAINT:
        return i_fail(3022, "%s", m);
    case SQLITE_BUSY:
    case SQLITE_LOCKED:
        return i_fail(3260, "Couldn't update; currently locked by another program.");
    case SQLITE_READONLY:
        return i_fail(3027, "Cannot update.  Database or object is read-only.");
    case SQLITE_FULL:
        return i_fail(3026, "Not enough space on disk.");
    case SQLITE_NOTADB:
    case SQLITE_CORRUPT:
        return i_fail(3343, "Unrecognized database format '%s'.", sqlite3_db_filename(h, "main"));
    default:
        break;
    }
    if ((p = i_after(m, "no such table: ")) != NULL)
    {
        if (i_firstword(sql, "INSERT"))
            return i_fail(3192, "Could not find output table '%s'.", p);
        if (i_firstword(sql, "DROP"))
            return i_fail(3376, "Table '%s' does not exist.", p);
        return i_fail(3078, "The database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", p);
    }
    if ((p = i_after(m, "no such column: ")) != NULL)
        return i_fail(3061, "Too few parameters. Expected 1. ('%s' is neither a field nor a parameter)", p);
    if ((p = strstr(m, " has no column named ")) != NULL)
        return i_fail(3127, "The INSERT INTO statement contains the following unknown field name: '%s'.  Make sure you have typed the name correctly, and try the operation again.",
                      p + 21);
    if (i_after(m, "duplicate column name: ") != NULL)
        return i_fail(3191, "Cannot define field more than once.");
    if ((p = i_after(m, "table ")) != NULL && (q = strstr(p, " already exists")) != NULL)
        return i_fail(3010, "Table '%.*s' already exists.", (int)(q - p), p);
    if (strstr(m, "syntax error") != NULL || strstr(m, "incomplete input") != NULL || strstr(m, "unrecognized token") != NULL)
    {
        if (i_firstword(sql, "INSERT"))
            return i_fail(3134, "Syntax error in INSERT INTO statement. (%s)", m);
        if (i_firstword(sql, "UPDATE"))
            return i_fail(3144, "Syntax error in UPDATE statement. (%s)", m);
        if (i_firstword(sql, "CREATE"))
            return i_fail(3290, "Syntax error in CREATE TABLE statement. (%s)", m);
        if (i_firstword(sql, "ALTER"))
            return i_fail(3293, "Syntax error in ALTER TABLE statement. (%s)", m);
        if (i_twowords(sql, NULL, NULL))
            return i_fail(3078, "The database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", sql);
        if (i_twowords(sql, "SELECT", "FROM"))
            return i_fail(3141, "The SELECT statement includes a reserved word or an argument name that is misspelled or missing, or the punctuation is incorrect.");
        if (!i_firstword(sql, "SELECT") && !i_firstword(sql, "DELETE") && !i_firstword(sql, "DROP") && !i_firstword(sql, "WITH"))
            return i_fail(3129, "Invalid SQL statement; expected 'DELETE', 'INSERT', 'PROCEDURE', 'SELECT', or 'UPDATE'. (%s)", m);
        return i_fail(3075, "Syntax error in query expression. (%s)", m);
    }
    return i_fail(3000, "%s", m);
}

/*---------------------------------------------------------------------------*/

void i_open(const i_Db *db)
{
    if (db == NULL || db->h == NULL)
        i_raise(3420, "Object invalid or no longer set.");
}

int i_prep(i_Db *db, const char *sql, sqlite3_stmt **st, const char **tail)
{
    char *was = NULL;
    int rc, i;
    for (i = 0;; ++i)
    {
        const char *word, *end = NULL;
        char *now;
        rc = sqlite3_prepare_v2(db->h, was != NULL ? was : sql, -1, st, &end);
        if (tail != NULL)
            *tail = was == NULL ? end : sql + strlen(sql) - strlen(end);    /* (what follows has no such word replaced behind it) */
        if (rc == SQLITE_OK || i == 4 || (word = i_after(sqlite3_errmsg(db->h), "no such column: ")) == NULL ||
            (now = i_yesno(was != NULL ? was : sql, word)) == NULL)
            break;
        free(was);
        was = now;
    }
    free(was);
    return rc;
}

sqlite3_stmt *i_prepare(i_Db *db, const char *sql)
{
    sqlite3_stmt *st = NULL;
    if (i_prep(db, sql, &st, NULL) != SQLITE_OK)
    {
        i_dberr(db->h, sql);
        return NULL;
    }
    if (st == NULL)
        i_fail(3078, "The database engine cannot find the input table or query ''.  Make sure it exists and that its name is spelled correctly.");
    return st;
}

int i_bind(sqlite3_stmt *st, int i, GxVar v)
{
    char b[40];
    GxStr s;
    int rc;
    switch (v.vt)
    {
    case GXV_EMPTY:
    case GXV_NULL:
    case GXV_ERROR:
        return sqlite3_bind_null(st, i);
    case GXV_BOOLEAN:
        return sqlite3_bind_int(st, i, v.u.i != 0);
    case GXV_BYTE:
    case GXV_INTEGER:
    case GXV_LONG:
    case GXV_LONGLONG:
        return sqlite3_bind_int64(st, i, v.u.i);
    case GXV_CURRENCY:
        return v.u.i % 10000 == 0 ? sqlite3_bind_int64(st, i, v.u.i / 10000) : sqlite3_bind_double(st, i, (double)v.u.i / 10000.0);
    case GXV_SINGLE:
    case GXV_DOUBLE:
        return sqlite3_bind_double(st, i, v.u.d);
    case GXV_DATE:
        i_dbdate(b, sizeof(b), v.u.d);
        return sqlite3_bind_text(st, i, b, -1, SQLITE_TRANSIENT);
    case GXV_STRING:
        return sqlite3_bind_text(st, i, gx_cstr(v.u.s), v.u.s != NULL ? v.u.s->len : 0, SQLITE_TRANSIENT);
    case GXV_ARRAY | GXV_BYTE:
    {
        int64_t n = v.u.a != NULL ? gx_acount(v.u.a) : 0;
        return n > 0 ? sqlite3_bind_blob64(st, i, v.u.a->data, (sqlite3_uint64)n, SQLITE_TRANSIENT) : sqlite3_bind_zeroblob(st, i, 0);
    }
    default:
        if (GXV_ISDEC(v.vt))
            return sqlite3_bind_double(st, i, gx_v2d(v));
        if (v.vt == GXV_OBJECT || (v.vt & GXV_ARRAY) != 0)
            return sqlite3_bind_null(st, i);
        s = gx_v2s(v);
        rc = sqlite3_bind_text(st, i, gx_cstr(s), s != NULL ? s->len : 0, SQLITE_TRANSIENT);
        gx_sfree(&s);
        return rc;
    }
}

int i_bindall(i_Db *db, sqlite3_stmt *st, const i_Params *pp)
{
    int i, n = sqlite3_bind_parameter_count(st), none = 0;
    (void)db;
    for (i = 1; i <= n; ++i)
    {
        if (pp == NULL || i > pp->n || !pp->p[i - 1].set)
            ++none;
        else
            i_bind(st, i, pp->p[i - 1].v);
    }
    return none == 0 ? 1 : i_fail(3061, "Too few parameters. Expected %d.", none);
}

/*---------------------------------------------------------------------------*/

/* Is there a table (0: a view) of that name: 1 a table, 2 a view, 0 neither */
int i_hastable(i_Db *db, const char *name)
{
    sqlite3_stmt *st = NULL;
    int r = 0;
    if (sqlite3_prepare_v2(db->h, "SELECT type FROM sqlite_master WHERE type IN ('table', 'view') AND name = ?1 COLLATE NOCASE", -1, &st, NULL) == SQLITE_OK)
    {
        sqlite3_bind_text(st, 1, name, -1, SQLITE_TRANSIENT);
        if (sqlite3_step(st) == SQLITE_ROW)
            r = sqlite3_column_text(st, 0)[0] == 't' ? 1 : 2;
    }
    sqlite3_finalize(st);
    return r;
}

char *i_source(i_Db *db, const char *text, i_Params *pp, int32_t *table)
{
    static const char *const words[] = {"SELECT", "WITH", "VALUES", "PARAMETERS", "PRAGMA", "INSERT", "UPDATE", "DELETE", "EXPLAIN", "REPLACE", NULL};
    char *name;
    size_t n;
    int i, is;
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n')
        ++text;
    name = i_dup(text);
    n = strlen(name);
    while (n > 0 && (name[n - 1] == ' ' || name[n - 1] == ';' || name[n - 1] == '\r' || name[n - 1] == '\n'))
        name[--n] = '\0';
    if (n > 2 && name[0] == '[' && strchr(name, ']') == name + n - 1)
    {
        memmove(name, name + 1, n - 2);
        name[n - 2] = '\0';
    }
    is = i_hastable(db, name);
    if (is)
    {
        i_Text t = {NULL, 0, 0};
        *table = is == 1;
        i_tputs(&t, "SELECT * FROM ");
        i_tname(&t, name);
        free(name);
        return t.p;
    }
    *table = 0;
    for (i = 0; words[i] != NULL; ++i)
        if (i_firstword(text, words[i]))
        {
            free(name);
            return i_sql(text, pp);
        }
    i_fail(3078, "The database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", name);
    free(name);
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* Jet's functions that SQLite has not */
enum
{
    F_NOW,
    F_DATE,
    F_TIME,
    F_UCASE,
    F_LCASE,
    F_LEN,
    F_LEFT,
    F_RIGHT,
    F_MID,
    F_NZ,
    F_YEAR,
    F_MONTH,
    F_DAY,
    F_HOUR,
    F_MINUTE,
    F_SECOND,
    F_WEEKDAY,
    F_INT,
    F_FIX,
    F_SGN,
    F_VAL,
    F_CSTR,
    F_CLNG,
    F_CDBL,
    F_CDATE,
    F_ISNULL,
    F_ASC,
    F_CHR,
    F_DATESERIAL,
    F_DATEADD,
    F_DATEDIFF,
    F_DATEPART,
    F_DATEVALUE,
    F_TIMEVALUE,
    F_MONTHNAME,
    F_FORMAT,
    F_CBOOL,
    F_CCUR,
    F_SPACE,
    F_STRCOMP,
    F_CAT,
    F_LIKE,
    F_ADD,
    F_SUB,
    F_MOD,
    F_IDIV,
    F_POW
};

static const struct
{
    const char *name;
    int nargs;
    int id;
} i_FUNCS[] = {{"Now", 0, F_NOW},       {"Date", 0, F_DATE},     {"Time", 0, F_TIME},     {"UCase", 1, F_UCASE},   {"LCase", 1, F_LCASE},     {"Len", 1, F_LEN},
               {"Left", 2, F_LEFT},     {"Right", 2, F_RIGHT},   {"Mid", 2, F_MID},       {"Mid", 3, F_MID},       {"Nz", 1, F_NZ},           {"Nz", 2, F_NZ},
               {"Year", 1, F_YEAR},     {"Month", 1, F_MONTH},   {"Day", 1, F_DAY},       {"Hour", 1, F_HOUR},     {"Minute", 1, F_MINUTE},   {"Second", 1, F_SECOND},
               {"Weekday", 1, F_WEEKDAY}, {"Int", 1, F_INT},     {"Fix", 1, F_FIX},       {"Sgn", 1, F_SGN},       {"Val", 1, F_VAL},         {"CStr", 1, F_CSTR},
               {"CLng", 1, F_CLNG},     {"CInt", 1, F_CLNG},     {"CDbl", 1, F_CDBL},     {"CDate", 1, F_CDATE},   {"IsNull", 1, F_ISNULL},   {"Asc", 1, F_ASC},
               {"Chr", 1, F_CHR},       {"DateSerial", 3, F_DATESERIAL},
               {"DateAdd", 3, F_DATEADD}, {"DateDiff", 3, F_DATEDIFF}, {"DatePart", 2, F_DATEPART}, {"DateValue", 1, F_DATEVALUE}, {"TimeValue", 1, F_TIMEVALUE},
               {"MonthName", 1, F_MONTHNAME}, {"Format", 1, F_FORMAT}, {"Format", 2, F_FORMAT}, {"CBool", 1, F_CBOOL}, {"CCur", 1, F_CCUR}, {"CSng", 1, F_CDBL},
               {"Space", 1, F_SPACE},   {"StrComp", 2, F_STRCOMP}, {"like", 2, F_LIKE},
               /* the operators (gxdbsql.c writes them) */
               {"jet_cat", 2, F_CAT},   {"jet_add", 2, F_ADD},   {"jet_sub", 2, F_SUB},   {"jet_mod", 2, F_MOD},   {"jet_div", 2, F_IDIV},  {"jet_pow", 2, F_POW}};

static void i_retdate(sqlite3_context *c, double d)
{
    char b[40];
    i_dbdate(b, sizeof(b), d);
    sqlite3_result_text(c, b, -1, SQLITE_TRANSIENT);
}

static void i_rettext(sqlite3_context *c, GxStr s)
{
    sqlite3_result_text(c, gx_cstr(s), s != NULL ? s->len : 0, SQLITE_TRANSIENT);
    gx_sfree(&s);
}

static GxStr i_argtext(sqlite3_value *v)
{
    const char *p = (const char *)sqlite3_value_text(v);
    int n = sqlite3_value_bytes(v);
    return n > 0 ? gx_snew(p, n) : NULL;
}

/* A date column's value: 0 it is none */
static int i_argdate(sqlite3_value *v, double *d)
{
    int t = sqlite3_value_type(v);
    double n;
    if (t == SQLITE_TEXT)
        return i_datefrom((const char *)sqlite3_value_text(v), (size_t)sqlite3_value_bytes(v), d);
    if (t != SQLITE_INTEGER && t != SQLITE_FLOAT)
        return 0;
    n = sqlite3_value_double(v);
    *d = n >= 0 && n < 5373484.5 ? n - 2415018.5 : n / 86400.0 + 25569.0;
    return *d > -657435 && *d < 2958466;
}

/* A date's text as a column keeps it (or its day alone); a number is none */
static int i_isdatetext(sqlite3_value *v, double *d)
{
    const char *p;
    int n;
    if (sqlite3_value_type(v) != SQLITE_TEXT)
        return 0;
    p = (const char *)sqlite3_value_text(v);
    n = sqlite3_value_bytes(v);
    return n >= 10 && p[4] == '-' && i_datefrom(p, (size_t)n, d);
}

/* Jet's a + b and a - b: numbers; two texts joined; a date moved by days, the days between two */
static void i_addsub(sqlite3_context *c, sqlite3_value **a, int minus)
{
    double x = 0, y = 0;
    int dx = i_isdatetext(a[0], &x), dy = i_isdatetext(a[1], &y);
    if (dx && dy && minus)
        sqlite3_result_double(c, x - y);
    else if (dx + dy == 1 && (sqlite3_value_numeric_type(a[dx]) != SQLITE_TEXT) && (dx || !minus))
        i_retdate(c, dx ? minus ? x - sqlite3_value_double(a[1]) : x + sqlite3_value_double(a[1]) : y + sqlite3_value_double(a[0]));
    else if (!minus && sqlite3_value_type(a[0]) == SQLITE_TEXT && sqlite3_value_type(a[1]) == SQLITE_TEXT)
    {
        GxStr s = i_argtext(a[0]), t = i_argtext(a[1]);
        i_rettext(c, gx_cat(s, t));
        gx_sfree(&s);
        gx_sfree(&t);
    }
    else
    {
        int64_t k = 0;
        if (sqlite3_value_numeric_type(a[0]) == SQLITE_INTEGER && sqlite3_value_numeric_type(a[1]) == SQLITE_INTEGER &&
            !(minus ? __builtin_sub_overflow(sqlite3_value_int64(a[0]), sqlite3_value_int64(a[1]), &k)
                    : __builtin_add_overflow(sqlite3_value_int64(a[0]), sqlite3_value_int64(a[1]), &k)))
            sqlite3_result_int64(c, k);
        else
            sqlite3_result_double(c, minus ? sqlite3_value_double(a[0]) - sqlite3_value_double(a[1]) : sqlite3_value_double(a[0]) + sqlite3_value_double(a[1]));
    }
}

/* DateAdd's intervals: another raises an error in gx_dateadd, which may not leave SQLite so */
static int i_interval(GxStr s)
{
    static const char *const words[] = {"yyyy", "q", "m", "y", "d", "w", "ww", "h", "n", "s"};
    size_t i;
    for (i = 0; i < sizeof(words) / sizeof(*words); ++i)
        if (gx_ieq(gx_cstr(s), words[i]))
            return 1;
    return 0;
}

/* First and Last: the first and the last row's */
typedef struct
{
    sqlite3_value *v;
    int some;
} i_FirstLast;

static void i_firststep(sqlite3_context *c, int n, sqlite3_value **a)
{
    i_FirstLast *f = sqlite3_aggregate_context(c, sizeof(*f));
    (void)n;
    if (f == NULL || (f->some && sqlite3_user_data(c) == NULL))
        return;
    sqlite3_value_free(f->v);
    f->v = sqlite3_value_dup(a[0]);
    f->some = 1;
}

static void i_firstend(sqlite3_context *c)
{
    i_FirstLast *f = sqlite3_aggregate_context(c, 0);
    if (f == NULL || f->v == NULL)
        return;
    sqlite3_result_value(c, f->v);
    sqlite3_value_free(f->v);
}

/* Like: Jet's * ? # [a-z]; a pattern with none of them and a % is SQL's, % and _ */
static void i_likes(sqlite3_context *c, sqlite3_value **a)
{
    GxStr p = i_argtext(a[0]), s = i_argtext(a[1]);
    const char *t = gx_cstr(p);
    if (strpbrk(t, "*?#[") == NULL && strchr(t, '%') != NULL)
    {
        char *q = i_dup(t), *k;
        for (k = q; *k != '\0'; ++k)
            *k = *k == '%' ? '*' : *k == '_' ? '?' : *k;
        gx_sfree(&p);
        p = gx_snew(q, (int32_t)strlen(q));
        free(q);
    }
    sqlite3_result_int(c, gx_like(s, p, 1) != 0);
    gx_sfree(&p);
    gx_sfree(&s);
}

static void i_func(sqlite3_context *c, int n, sqlite3_value **a)
{
    int id = i_FUNCS[(intptr_t)sqlite3_user_data(c)].id;
    double d = 0;
    GxStr s;
    if (n > 0 && sqlite3_value_type(a[0]) == SQLITE_NULL && id != F_NZ && id != F_ISNULL && id != F_CAT)
        return;     /* (Null) */
    if (n > 1 && id >= F_LIKE && sqlite3_value_type(a[1]) == SQLITE_NULL)
        return;
    switch (id)
    {
    case F_NOW:
        i_retdate(c, gx_now());
        break;
    case F_DATE:
        i_retdate(c, floor(gx_now()));
        break;
    case F_TIME:
        d = gx_now();
        i_retdate(c, d - floor(d));
        break;
    case F_UCASE:
    case F_LCASE:
        s = i_argtext(a[0]);
        i_rettext(c, id == F_UCASE ? gx_ucase(s) : gx_lcase(s));
        gx_sfree(&s);
        break;
    case F_LEN:
        sqlite3_result_int(c, i_nchars((const char *)sqlite3_value_text(a[0]), sqlite3_value_bytes(a[0])));
        break;
    case F_LEFT:
    case F_RIGHT:
    case F_MID:
    {
        int64_t p = sqlite3_value_int64(a[1]), k = n > 2 ? sqlite3_value_int64(a[2]) : INT32_MAX;
        if (p < (id == F_MID ? 1 : 0) || k < 0 || p > INT32_MAX)
        {
            sqlite3_result_error(c, "Invalid procedure call", -1);
            break;
        }
        s = i_argtext(a[0]);
        i_rettext(c, id == F_LEFT ? gx_left(s, (int32_t)p) : id == F_RIGHT ? gx_right(s, (int32_t)p) : gx_mid(s, (int32_t)p, (int32_t)(k > INT32_MAX ? INT32_MAX : k)));
        gx_sfree(&s);
        break;
    }
    case F_NZ:
        if (sqlite3_value_type(a[0]) != SQLITE_NULL)
            sqlite3_result_value(c, a[0]);
        else if (n > 1)
            sqlite3_result_value(c, a[1]);
        else
            sqlite3_result_text(c, "", 0, SQLITE_STATIC);
        break;
    case F_YEAR:
    case F_MONTH:
    case F_DAY:
    case F_HOUR:
    case F_MINUTE:
    case F_SECOND:
    case F_WEEKDAY:
        if (!i_argdate(a[0], &d))
            break;
        sqlite3_result_int(c, id == F_YEAR     ? gx_year(d)
                              : id == F_MONTH  ? gx_month(d)
                              : id == F_DAY    ? gx_day(d)
                              : id == F_HOUR   ? gx_hour(d)
                              : id == F_MINUTE ? gx_minute(d)
                              : id == F_SECOND ? gx_second(d)
                                               : (int)(((int64_t)floor(d) - 1) % 7 + 7) % 7 + 1);
        break;
    case F_INT:
        sqlite3_result_double(c, floor(sqlite3_value_double(a[0])));
        break;
    case F_FIX:
        sqlite3_result_double(c, trunc(sqlite3_value_double(a[0])));
        break;
    case F_SGN:
        d = sqlite3_value_double(a[0]);
        sqlite3_result_int(c, d > 0 ? 1 : d < 0 ? -1 : 0);
        break;
    case F_VAL:
        s = i_argtext(a[0]);
        sqlite3_result_double(c, gx_val(s));
        gx_sfree(&s);
        break;
    case F_CSTR:
        i_rettext(c, i_argtext(a[0]));
        break;
    case F_CLNG:
        d = sqlite3_value_double(a[0]);
        sqlite3_result_int64(c, fabs(d) < 9e18 ? (int64_t)nearbyint(d) : 0);
        break;
    case F_CDBL:
        sqlite3_result_double(c, sqlite3_value_double(a[0]));
        break;
    case F_CDATE:
        if (i_argdate(a[0], &d))
            i_retdate(c, d);
        break;
    case F_ISNULL:
        sqlite3_result_int(c, sqlite3_value_type(a[0]) == SQLITE_NULL);
        break;
    case F_ASC:
        s = i_argtext(a[0]);
        if (s != NULL)
            sqlite3_result_int(c, gx_asc(s));
        gx_sfree(&s);
        break;
    case F_CHR:
    {
        int64_t k = sqlite3_value_int64(a[0]);
        char b[8];
        if (k >= 0 && k < 0x110000)
            sqlite3_result_text(c, b, i_encode((uint32_t)k, b), SQLITE_TRANSIENT);
        break;
    }
    case F_DATESERIAL:
    {
        int64_t y = sqlite3_value_int64(a[0]), m = sqlite3_value_int64(a[1]), k = sqlite3_value_int64(a[2]);
        if (y >= 100 && y <= 9999 && m > -1200 && m < 1200 && k > -36600 && k < 36600)
        {
            /* (its months and days may go over the year's) */
            int64_t mm = y * 12 + m - 1;
            d = gx_dateserial((int32_t)(mm / 12), (int32_t)(mm % 12) + 1, 1) + (double)(k - 1);
            i_retdate(c, d);
        }
        break;
    }
    case F_DATEADD:
        if (!i_argdate(a[2], &d))
            break;
        s = i_argtext(a[0]);
        if (i_interval(s))
            i_retdate(c, gx_dateadd(s, sqlite3_value_double(a[1]), d));
        else
            sqlite3_result_error(c, "Invalid procedure call", -1);
        gx_sfree(&s);
        break;
    case F_DATEDIFF:
    case F_DATEPART:
    {
        double e = 0;
        if (!i_argdate(a[1], &d) || (id == F_DATEDIFF && !i_argdate(a[2], &e)))
            break;
        s = i_argtext(a[0]);
        if (!i_interval(s))
            sqlite3_result_error(c, "Invalid procedure call", -1);
        else
            sqlite3_result_int64(c, id == F_DATEDIFF ? gx_datediff(s, d, e, 1, 1) : gx_datepart(s, d, 1, 1));
        gx_sfree(&s);
        break;
    }
    case F_DATEVALUE:
    case F_TIMEVALUE:
        if (i_argdate(a[0], &d))
            i_retdate(c, id == F_DATEVALUE ? floor(d) : d - floor(d));
        break;
    case F_MONTHNAME:
    {
        int64_t m = sqlite3_value_int64(a[0]);
        if (m >= 1 && m <= 12)
        {
            s = gx_snew("mmmm", 4);
            i_rettext(c, gx_format_date(gx_dateserial(2001, (int32_t)m, 1), s));
            gx_sfree(&s);
        }
        break;
    }
    case F_FORMAT:
        s = n > 1 ? i_argtext(a[1]) : NULL;
        if (i_isdatetext(a[0], &d))
            i_rettext(c, gx_format_date(d, s));
        else if (sqlite3_value_type(a[0]) == SQLITE_TEXT)
        {
            GxStr t = i_argtext(a[0]);
            i_rettext(c, gx_format_s(t, s));
            gx_sfree(&t);
        }
        else
            i_rettext(c, gx_format_n(sqlite3_value_double(a[0]), s));
        gx_sfree(&s);
        break;
    case F_CBOOL:
        sqlite3_result_int(c, sqlite3_value_double(a[0]) != 0);
        break;
    case F_CCUR:
        sqlite3_result_double(c, nearbyint(sqlite3_value_double(a[0]) * 10000.0) / 10000.0);
        break;
    case F_SPACE:
    {
        int64_t k = sqlite3_value_int64(a[0]);
        if (k >= 0 && k <= 65535)
            i_rettext(c, gx_space((int32_t)k));
        break;
    }
    case F_STRCOMP:
    {
        GxStr t = i_argtext(a[1]);
        s = i_argtext(a[0]);
        if (sqlite3_value_type(a[1]) != SQLITE_NULL)
            sqlite3_result_int(c, gx_strcomp(s, t, 1));
        gx_sfree(&s);
        gx_sfree(&t);
        break;
    }
    case F_CAT:
    {
        GxStr t = i_argtext(a[1]);
        s = i_argtext(a[0]);
        i_rettext(c, gx_cat(s, t));
        gx_sfree(&s);
        gx_sfree(&t);
        break;
    }
    case F_LIKE:
        i_likes(c, a);
        break;
    case F_ADD:
    case F_SUB:
        i_addsub(c, a, id == F_SUB);
        break;
    case F_MOD:
    case F_IDIV:
    {
        double x = nearbyint(sqlite3_value_double(a[0])), y = nearbyint(sqlite3_value_double(a[1]));
        if (y != 0 && fabs(x) < 9e15 && fabs(y) < 9e15)
            sqlite3_result_int64(c, id == F_MOD ? (int64_t)x % (int64_t)y : (int64_t)x / (int64_t)y);
        break;
    }
    case F_POW:
        d = pow(sqlite3_value_double(a[0]), sqlite3_value_double(a[1]));
        if (isfinite(d))
            sqlite3_result_double(c, d);
        break;
    default:
        break;
    }
}

/*---------------------------------------------------------------------------*/

/* Closes the file; the object may stay */
static void i_shutdb(i_Db *db)
{
    i_Db **p;
    if (db->h == NULL)
        return;
    for (p = &i_OPEN; *p != NULL; p = &(*p)->next)
        if (*p == db)
        {
            *p = db->next;
            break;
        }
    sqlite3_close_v2(db->h);
    db->h = NULL;
    if (i_OPEN == NULL)
        i_LEVEL = 0;
}

static void i_db_fields(GxObj *o)
{
    i_Db *db = (i_Db *)o;
    i_shutdb(db);
    free(db->name);
    db->name = NULL;
}

static GxVar i_ov(void *o)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    v.vt = GXV_OBJECT;
    v.u.o = o;
    return v;
}

static GxVar i_str(const char *s)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    v.vt = GXV_STRING;
    v.u.s = s != NULL && *s != '\0' ? gx_snew(s, (int32_t)strlen(s)) : NULL;
    return v;
}

/* An argument that is there */
static int i_given(int32_t nargs, const GxVar *args, int32_t i) { return i < nargs && args[i].vt != GXV_ERROR && args[i].vt != GXV_EMPTY; }

/* The database of a file: create a new one (it must not be there), or one that is; NULL failed */
static i_Db *i_opendb(const char *name, int create, int readonly)
{
    i_Db *db;
    sqlite3 *h = NULL;
    sqlite3_stmt *st = NULL;
    int memory = gx_ieq(name, ":memory:"), err = 0, rc;
    size_t i;
    const char *full;
    if (!memory)
    {
        GxStr path = *name != '\0' ? gx_snew(name, (int32_t)strlen(name)) : NULL;
        FILE *f = path != NULL ? i_openfile(path, "rb", &err) : NULL;
        gx_sfree(&path);
        if (f != NULL)
            fclose(f);
        if (create && f != NULL)
            return i_fail(3204, "Database already exists."), NULL;
        if (!create && f == NULL)
            return i_fail(3024, "Could not find file '%s'.", name), NULL;
    }
    rc = sqlite3_open_v2(name, &h, memory || create ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE : readonly ? SQLITE_OPEN_READONLY : SQLITE_OPEN_READWRITE, NULL);
    if (rc != SQLITE_OK)
    {
        sqlite3_close(h);
        return i_fail(create ? 3044 : 3051, "'%s' cannot be %s: is its folder there, and may this program use it?", name, create ? "made" : "opened"), NULL;
    }
    sqlite3_busy_timeout(h, 5000);
    /* (looks at the file: is it a database) */
    rc = sqlite3_prepare_v2(h, "SELECT count(*) FROM sqlite_master", -1, &st, NULL);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(st) == SQLITE_ROW ? SQLITE_OK : sqlite3_errcode(h);
    sqlite3_finalize(st);
    if (rc == SQLITE_OK && create && !memory)
    {
        /* (an empty database's file is made only with its first page) */
        rc = sqlite3_exec(h, "PRAGMA user_version = 1", NULL, NULL, NULL);
    }
    if (rc != SQLITE_OK)
    {
        if (rc == SQLITE_NOTADB)
            i_fail(3343, "Unrecognized database format '%s'.", name);
        else
            i_dberr(h, "");
        sqlite3_close(h);
        return NULL;
    }
    sqlite3_exec(h, "PRAGMA foreign_keys = ON", NULL, NULL, NULL);
    for (i = 0; i < sizeof(i_FUNCS) / sizeof(*i_FUNCS); ++i)
        sqlite3_create_function(h, i_FUNCS[i].name, i_FUNCS[i].nargs,
                                SQLITE_UTF8 | SQLITE_INNOCUOUS | (i_FUNCS[i].id == F_NOW || i_FUNCS[i].id == F_DATE || i_FUNCS[i].id == F_TIME ? 0 : SQLITE_DETERMINISTIC),
                                (void *)(intptr_t)i, i_func, NULL, NULL);
    sqlite3_create_function(h, "First", 1, SQLITE_UTF8 | SQLITE_INNOCUOUS, NULL, NULL, i_firststep, i_firstend);
    sqlite3_create_function(h, "Last", 1, SQLITE_UTF8 | SQLITE_INNOCUOUS, h, NULL, i_firststep, i_firstend);
    db = (i_Db *)gx_onew(&gx_database_class);
    db->h = h;
    full = sqlite3_db_filename(h, "main");
    db->name = i_dup(full != NULL && *full != '\0' ? full : name);
    db->readonly = sqlite3_db_readonly(h, "main") == 1;
    db->next = i_OPEN;
    i_OPEN = db;
    return db;
}

/*---------------------------------------------------------------------------*/

/* BeginTrans, CommitTrans, Rollback: of every open database, one in the other */
static void i_begintrans(void)
{
    char b[40];
    i_Db *db;
    i_LEVEL++;
    snprintf(b, sizeof(b), "SAVEPOINT gx%d", (int)i_LEVEL);
    for (db = i_OPEN; db != NULL; db = db->next)
        if (sqlite3_exec(db->h, b, NULL, NULL, NULL) == SQLITE_OK)
            db->depth = i_LEVEL;
}

static void i_endtrans(int commit)
{
    char b[80];
    i_Db *db;
    if (i_LEVEL == 0)
        i_raise(3034, "You tried to commit or rollback a transaction without first beginning a transaction.");
    if (commit)
        snprintf(b, sizeof(b), "RELEASE gx%d", (int)i_LEVEL);
    else
        snprintf(b, sizeof(b), "ROLLBACK TO gx%d; RELEASE gx%d", (int)i_LEVEL, (int)i_LEVEL);
    for (db = i_OPEN; db != NULL; db = db->next)
    {
        if (db->depth != i_LEVEL)
            continue;
        if (sqlite3_exec(db->h, b, NULL, NULL, NULL) != SQLITE_OK && commit)
        {
            i_dberr(db->h, "");
            i_dbraise();
        }
        db->depth = i_LEVEL - 1;
    }
    i_LEVEL--;
}

/*---------------------------------------------------------------------------*/

/* Runs a statement (or several); 128 (dbFailOnError): a row that breaks a rule is an error, else it is left out. 0 failed */
/* SELECT ... INTO: a new table of the columns' types, with the rows. 0 failed */
static int i_selectinto(i_Db *db, const char *to, const char *sql, const i_Params *pp, int64_t *affected)
{
    sqlite3_stmt *st = i_prepare(db, sql);
    i_Text t = {NULL, 0, 0};
    int i, n, ok;
    if (st == NULL)
        return 0;
    if (i_hastable(db, to))
    {
        sqlite3_finalize(st);
        return i_fail(3010, "Table '%s' already exists.", to);
    }
    i_tputs(&t, "CREATE TABLE ");
    i_tname(&t, to);
    n = sqlite3_column_count(st);
    for (i = 0; i < n; ++i)
    {
        const char *decl = sqlite3_column_decltype(st, i);
        int32_t size, type = i_dbtype(decl, &size);
        i_tputs(&t, i == 0 ? " (" : ", ");
        i_tname(&t, sqlite3_column_name(st, i));
        i_tputs(&t, " ");
        i_tputs(&t, decl == NULL ? "" : gx_ieq(decl, "INTEGER") ? "LONG" : decl);
        if (type == D_TEXT || type == D_MEMO)
            i_tputs(&t, " COLLATE NOCASE");
    }
    i_tputs(&t, ")");
    sqlite3_finalize(st);
    ok = sqlite3_exec(db->h, t.p, NULL, NULL, NULL) == SQLITE_OK;
    if (!ok)
        i_dberr(db->h, t.p);
    free(t.p);
    if (!ok)
        return 0;
    memset(&t, 0, sizeof(t));
    i_tputs(&t, "INSERT INTO ");
    i_tname(&t, to);
    i_tputs(&t, " ");
    i_tputs(&t, sql);
    st = i_prepare(db, t.p);
    ok = st != NULL && i_bindall(db, st, pp);
    if (ok && sqlite3_step(st) != SQLITE_DONE)
        ok = i_dberr(db->h, t.p);
    if (ok)
        *affected = sqlite3_changes(db->h);
    sqlite3_finalize(st);
    free(t.p);
    return ok;
}

static int i_execute(i_Db *db, const char *sql, int32_t options, const i_Params *pp, int64_t *affected)
{
    const char *s = sql, *tail;
    *affected = 0;
    for (;;)
    {
        sqlite3_stmt *st = NULL;
        int rc, before;
        while (*s == ' ' || *s == ';' || *s == '\r' || *s == '\n' || *s == '\t')
            ++s;
        if (*s == '\0' && s != sql)
            return 1;
        if (i_firstword(s, "SELECT"))
        {
            char *rest = NULL, *to = i_into(s, &rest);
            int ok;
            if (to == NULL)
                return i_fail(3065, "Cannot execute a select query.");
            ok = i_selectinto(db, to, rest, pp, affected);
            free(to);
            free(rest);
            return ok;
        }
        rc = i_prep(db, s, &st, &tail);
        if (rc != SQLITE_OK)
            return i_dberr(db->h, s);
        if (st == NULL)
        {
            if (*tail == '\0')
                return s != sql ? 1 : i_fail(3078, "The database engine cannot find the input table or query ''.  Make sure it exists and that its name is spelled correctly.");
            s = tail;
            continue;
        }
        if (!i_bindall(db, st, pp))
        {
            sqlite3_finalize(st);
            return 0;
        }
        before = sqlite3_total_changes(db->h);
        do
            rc = sqlite3_step(st);
        while (rc == SQLITE_ROW);
        if ((rc & 0xFF) == SQLITE_CONSTRAINT && (options & 128) == 0)
        {
            /* the rows that break no rule go in all the same */
            const char *word = i_firstword(s, "INSERT") ? "INSERT" : i_firstword(s, "UPDATE") ? "UPDATE" : NULL;
            sqlite3_finalize(st);
            st = NULL;
            rc = SQLITE_DONE;
            if (word != NULL)
            {
                i_Text t = {NULL, 0, 0};
                const char *p = s;
                while (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')))
                    ++p;    /* (behind a comment: as it is) */
                i_tputs(&t, word);
                i_tputs(&t, " OR IGNORE");
                i_tadd(&t, p + 6, (size_t)(tail - p) - 6);
                if (sqlite3_prepare_v2(db->h, t.p, -1, &st, NULL) == SQLITE_OK && st != NULL)
                {
                    i_bindall(db, st, pp);
                    while (sqlite3_step(st) == SQLITE_ROW)
                        ;
                }
                free(t.p);
            }
        }
        if (rc != SQLITE_DONE)
        {
            i_dberr(db->h, s);
            sqlite3_finalize(st);
            return 0;
        }
        sqlite3_finalize(st);
        if (sqlite3_total_changes(db->h) != before)
            *affected += sqlite3_changes64(db->h);
        s = tail;
    }
}

/* One of our own statements: 0 failed */
static int i_run(i_Db *db, i_Text *t)
{
    int rc = sqlite3_exec(db->h, t->p, NULL, NULL, NULL);
    if (rc != SQLITE_OK)
        i_dberr(db->h, t->p);
    free(t->p);
    t->p = NULL;
    return rc == SQLITE_OK;
}

/*---------------------------------------------------------------------------*/

/* The collections: what they are of, and which */
enum
{
    K_RSFIELDS,
    K_TABLES,
    K_QUERIES,
    K_FIELDS,
    K_INDEXES,
    K_IFIELDS,
    K_PARAMS,
    K_DATABASES,
    K_WORKSPACES
};

typedef struct
{
    GxObj base;
    GxObj *of;
    int32_t kind;
} i_Coll;

typedef struct
{
    char **s;
    int32_t n;
} i_Names;

typedef struct
{
    GxObj base;
    i_Db *db;   /* NULL till it is in one */
    char *name;
    char *table; /* the table's, in the database */
    int32_t primary;
    int32_t unique;
    int32_t required;
    i_Names cols;
} i_Index;

typedef struct
{
    GxObj base;
    i_Db *db;
    int32_t there; /* the table is in the database: its fields are read there */
    char *name;
    GxObj **part; /* a new one's: fields and indexes */
    int32_t nparts;
} i_Table;

typedef struct
{
    GxObj base;
    i_Db *db;
    char *name; /* "": not stored */
    char *text; /* its SQL */
    i_Params pp;
    int64_t affected;
} i_Query;

typedef struct
{
    GxObj base;
    i_Query *of;
    int32_t i;
} i_Parameter;

static void i_nadd(i_Names *l, const char *s)
{
    char **p = i_alloc(sizeof(char *) * (size_t)(l->n + 1));
    if (l->n > 0)
        memcpy(p, l->s, sizeof(char *) * (size_t)l->n);
    free(l->s);
    l->s = p;
    p[l->n++] = i_dup(s);
}

static void i_nfree(i_Names *l)
{
    int32_t i;
    for (i = 0; i < l->n; ++i)
        free(l->s[i]);
    free(l->s);
    l->s = NULL;
    l->n = 0;
}

/* The first column of a query about arg (and arg2) */
static void i_query(i_Db *db, const char *sql, const char *arg, i_Names *l)
{
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db->h, sql, -1, &st, NULL) == SQLITE_OK)
    {
        if (arg != NULL)
            sqlite3_bind_text(st, 1, arg, -1, SQLITE_TRANSIENT);
        while (sqlite3_step(st) == SQLITE_ROW)
            i_nadd(l, sqlite3_column_text(st, 0) != NULL ? (const char *)sqlite3_column_text(st, 0) : "");
    }
    sqlite3_finalize(st);
}

GxVar i_coll(const GxClass *cls, int32_t kind, GxObj *of)
{
    i_Coll *c = (i_Coll *)gx_onew(cls);
    gx_oref(of);
    c->of = of;
    c->kind = kind;
    return i_ov(c);
}

static void i_coll_fields(GxObj *o) { gx_ofree(&((i_Coll *)o)->of); }

/* The names in it */
static void i_names(i_Coll *c, i_Names *l)
{
    int32_t i;
    switch (c->kind)
    {
    case K_TABLES:
        i_open((i_Db *)c->of);
        i_query((i_Db *)c->of, "SELECT name FROM sqlite_master WHERE type = 'table' AND name NOT GLOB 'sqlite_*' ORDER BY name COLLATE NOCASE", NULL, l);
        break;
    case K_QUERIES:
        i_open((i_Db *)c->of);
        i_query((i_Db *)c->of, "SELECT name FROM sqlite_master WHERE type = 'view' ORDER BY name COLLATE NOCASE", NULL, l);
        break;
    case K_FIELDS:
    case K_INDEXES:
    {
        i_Table *t = (i_Table *)c->of;
        if (t->there)
        {
            i_open(t->db);
            if (c->kind == K_FIELDS)
                i_query(t->db, "SELECT name FROM pragma_table_info(?1) ORDER BY cid", t->name, l);
            else
                i_query(t->db,
                        "SELECT 'PrimaryKey' FROM pragma_table_info(?1) WHERE pk = 1 UNION ALL "
                        "SELECT * FROM (SELECT name FROM pragma_index_list(?1) WHERE origin <> 'pk' ORDER BY name)",
                        t->name, l);
            break;
        }
        for (i = 0; i < t->nparts; ++i)
            if ((t->part[i]->cls == &gx_dbfield_class) == (c->kind == K_FIELDS))
                i_nadd(l, c->kind == K_FIELDS ? ((i_Def *)t->part[i])->name : ((i_Index *)t->part[i])->name);
        break;
    }
    case K_IFIELDS:
        for (i = 0; i < ((i_Index *)c->of)->cols.n; ++i)
            i_nadd(l, ((i_Index *)c->of)->cols.s[i]);
        break;
    case K_PARAMS:
        for (i = 0; i < ((i_Query *)c->of)->pp.n; ++i)
            i_nadd(l, ((i_Query *)c->of)->pp.p[i].name);
        break;
    case K_DATABASES:
    {
        const i_Db *db;
        for (db = i_OPEN; db != NULL; db = db->next)
            i_nadd(l, db->name);
        break;
    }
    case K_WORKSPACES:
        i_nadd(l, "#Default Workspace#");
        break;
    default:
        break;
    }
}

/*---------------------------------------------------------------------------*/

/* A table's column as it is in the database */
static GxVar i_tablefield(i_Table *t, const char *name)
{
    i_Def *f = (i_Def *)gx_onew(&gx_dbfield_class);
    sqlite3_stmt *st = NULL;
    f->db = t->db;
    gx_oref((GxObj *)t->db);
    f->table = i_dup(t->name);
    f->name = i_dup(name);
    if (sqlite3_prepare_v2(t->db->h, "SELECT type, \"notnull\", dflt_value, pk, cid FROM pragma_table_info(?1) WHERE name = ?2 COLLATE NOCASE", -1, &st, NULL) == SQLITE_OK)
    {
        sqlite3_bind_text(st, 1, t->name, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 2, name, -1, SQLITE_TRANSIENT);
        if (sqlite3_step(st) == SQLITE_ROW)
        {
            f->decl = i_dup((const char *)sqlite3_column_text(st, 0));
            f->type = i_dbtype(f->decl, &f->size);
            f->required = sqlite3_column_int(st, 1);
            f->dflt = i_dup((const char *)sqlite3_column_text(st, 2));
            f->pk = sqlite3_column_int(st, 3);
            f->pos = sqlite3_column_int(st, 4);
        }
    }
    sqlite3_finalize(st);
    if (f->pk && gx_ieq(f->decl, "INTEGER"))
    {
        i_Names l = {NULL, 0};
        i_query(t->db, "SELECT name FROM pragma_table_info(?1) WHERE pk > 0", t->name, &l);
        f->autoinc = l.n == 1;
        i_nfree(&l);
    }
    return i_ov(f);
}

static GxVar i_tableindex(i_Table *t, const char *name)
{
    i_Index *x = (i_Index *)gx_onew(&gx_dbindex_class);
    x->db = t->db;
    gx_oref((GxObj *)t->db);
    x->table = i_dup(t->name);
    x->name = i_dup(name);
    x->primary = gx_ieq(name, "PrimaryKey");
    if (x->primary)
    {
        x->unique = 1;
        x->required = 1;
        i_query(t->db, "SELECT name FROM pragma_table_info(?1) WHERE pk > 0 ORDER BY pk", t->name, &x->cols);
    }
    else
    {
        i_Names l = {NULL, 0};
        i_query(t->db, "SELECT name FROM pragma_index_info(?1) ORDER BY seqno", name, &x->cols);
        i_query(t->db, "SELECT name FROM pragma_index_list(?1) WHERE \"unique\"", t->name, &l);
        for (; l.n > 0 && !x->unique; --l.n)
        {
            x->unique = gx_ieq(l.s[l.n - 1], name);
            free(l.s[l.n - 1]);
        }
        i_nfree(&l);
    }
    return i_ov(x);
}

static GxVar i_workspace(void) { return i_ov(gx_onew(&gx_workspace_class)); }

static void i_params(i_Query *q);

/* A view's SELECT: behind CREATE VIEW name AS */
static GxVar i_storedquery(i_Db *db, const char *name)
{
    i_Query *q = (i_Query *)gx_onew(&gx_querydef_class);
    i_Names l = {NULL, 0};
    const char *s;
    q->db = db;
    gx_oref((GxObj *)db);
    q->name = i_dup(name);
    i_query(db, "SELECT sql FROM sqlite_master WHERE type = 'view' AND name = ?1", name, &l);
    s = l.n > 0 ? l.s[0] : "";
    while (*s != '\0' && !i_firstword(s, "SELECT") && !i_firstword(s, "WITH") && !i_firstword(s, "VALUES"))
    {
        /* (over a name in quotes at once) */
        char c = *s == '[' ? ']' : *s == '"' || *s == '`' ? *s : '\0';
        ++s;
        if (c != '\0')
            while (*s != '\0' && *s++ != c)
                ;
        else
            while ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || *s == '_')
                ++s;
    }
    q->text = i_dup(s);
    i_nfree(&l);
    i_params(q);
    return i_ov(q);
}

static GxVar i_coll_item(i_Coll *c, int32_t i, const char *name)
{
    int32_t k;
    switch (c->kind)
    {
    case K_TABLES:
    {
        i_Table *t = (i_Table *)gx_onew(&gx_tabledef_class);
        t->db = (i_Db *)c->of;
        gx_oref(c->of);
        t->there = 1;
        t->name = i_dup(name);
        return i_ov(t);
    }
    case K_QUERIES:
        return i_storedquery((i_Db *)c->of, name);
    case K_FIELDS:
    case K_INDEXES:
    {
        i_Table *t = (i_Table *)c->of;
        if (t->there)
            return c->kind == K_FIELDS ? i_tablefield(t, name) : i_tableindex(t, name);
        for (k = 0; k < t->nparts; ++k)
            if ((t->part[k]->cls == &gx_dbfield_class) == (c->kind == K_FIELDS) && i-- == 0)
                return i_ov(gx_oref(t->part[k]));
        break;
    }
    case K_IFIELDS:
    {
        i_Def *f = (i_Def *)gx_onew(&gx_dbfield_class);
        f->name = i_dup(name);
        f->pos = i;
        return i_ov(f);
    }
    case K_PARAMS:
    {
        i_Parameter *p = (i_Parameter *)gx_onew(&gx_dbparameter_class);
        p->of = (i_Query *)c->of;
        gx_oref(c->of);
        p->i = i;
        return i_ov(p);
    }
    case K_DATABASES:
    {
        i_Db *db = i_OPEN;
        while (i-- > 0 && db != NULL)
            db = db->next;
        return i_ov(gx_oref((GxObj *)db));
    }
    default:
        break;
    }
    return i_workspace();
}

/*---------------------------------------------------------------------------*/

/* A column's definition in CREATE TABLE or ADD COLUMN */
static void i_column(i_Text *t, const i_Def *f)
{
    char b[40];
    i_tname(t, f->name != NULL ? f->name : "");
    switch (f->type)
    {
    case D_BOOLEAN: i_tputs(t, " YESNO"); break;
    case D_BYTE: i_tputs(t, " BYTE"); break;
    case D_INTEGER: i_tputs(t, " SHORT"); break;
    case D_LONG: i_tputs(t, f->autoinc ? " INTEGER PRIMARY KEY" : " LONG"); break;
    case D_CURRENCY: i_tputs(t, " CURRENCY"); break;
    case D_SINGLE: i_tputs(t, " SINGLE"); break;
    case D_DATE: i_tputs(t, " DATETIME"); break;
    case D_BINARY:
    case D_LONGBINARY: i_tputs(t, " LONGBINARY"); break;
    case D_MEMO: i_tputs(t, " LONGTEXT COLLATE NOCASE"); break;
    case D_GUID: i_tputs(t, " GUIDTEXT COLLATE NOCASE"); break;
    case D_BIGINT: i_tputs(t, " BIGINT"); break;
    case D_ANY:
    case D_TEXT:
        snprintf(b, sizeof(b), " TEXT(%d) COLLATE NOCASE", (int)(f->size > 0 ? f->size : 255));
        i_tputs(t, b);
        break;
    default: i_tputs(t, " DOUBLE"); break;
    }
    if (f->required && !f->autoinc)
        i_tputs(t, " NOT NULL");
    if (f->dflt != NULL && f->dflt[0] != '\0')
    {
        const char *d = f->dflt;
        size_t n;
        if (*d == '=')
            ++d;
        n = strlen(d);
        i_tputs(t, " DEFAULT (");
        if (gx_ieq(d, "Now()") || gx_ieq(d, "Now"))
            i_tputs(t, "datetime('now', 'localtime')");
        else if (gx_ieq(d, "Date()") || gx_ieq(d, "Date"))
            i_tputs(t, "strftime('%Y-%m-%d 00:00:00', 'now', 'localtime')");
        else if (n >= 2 && d[0] == '"' && d[n - 1] == '"')
        {
            size_t i;
            i_tputs(t, "'");
            for (i = 1; i + 1 < n; ++i)
            {
                if (d[i] == '\'')
                    i_tputs(t, "'");
                i_tadd(t, d + i, 1);
            }
            i_tputs(t, "'");
        }
        else
        {
            char *s = i_sql(d, NULL);
            i_tputs(t, s);
            free(s);
        }
        i_tputs(t, ")");
    }
}

static void i_collist(i_Text *t, const i_Names *l)
{
    int32_t i;
    for (i = 0; i < l->n; ++i)
    {
        i_tputs(t, i > 0 ? ", " : " (");
        i_tname(t, l->s[i]);
    }
    i_tputs(t, ")");
}

static int i_makeindex(i_Db *db, const char *table, const i_Index *x)
{
    i_Text t = {NULL, 0, 0};
    if (x->cols.n == 0)
        return i_fail(3264, "No field defined--cannot append TableDef or Index.");
    i_tputs(&t, x->unique || x->primary ? "CREATE UNIQUE INDEX " : "CREATE INDEX ");
    i_tname(&t, x->name != NULL ? x->name : "");
    i_tputs(&t, " ON ");
    i_tname(&t, table);
    i_collist(&t, &x->cols);
    return i_run(db, &t);
}

/* db.TableDefs.Append: makes the table */
static int i_maketable(i_Db *db, i_Table *d)
{
    i_Text t = {NULL, 0, 0};
    int32_t i, n = 0, counter = 0;
    if (d->there)
        return i_fail(3367, "Cannot append.  An object with that name already exists in the collection.");
    i_tputs(&t, "CREATE TABLE ");
    i_tname(&t, d->name != NULL ? d->name : "");
    for (i = 0; i < d->nparts; ++i)
        if (d->part[i]->cls == &gx_dbfield_class)
        {
            i_tputs(&t, n++ == 0 ? " (" : ", ");
            i_column(&t, (i_Def *)d->part[i]);
            counter |= ((i_Def *)d->part[i])->autoinc && ((i_Def *)d->part[i])->type == D_LONG;
        }
    if (n == 0)
    {
        free(t.p);
        return i_fail(3264, "No field defined--cannot append TableDef or Index.");
    }
    for (i = 0; i < d->nparts; ++i)
    {
        i_Index *x = (i_Index *)d->part[i];
        if (x->base.cls == &gx_dbindex_class && x->primary && x->cols.n > 0 && !counter)
        {
            i_tputs(&t, ", PRIMARY KEY");
            i_collist(&t, &x->cols);
        }
    }
    i_tputs(&t, ")");
    if (!i_run(db, &t))
        return 0;
    for (i = 0; i < d->nparts; ++i)
        if (d->part[i]->cls == &gx_dbindex_class && !((i_Index *)d->part[i])->primary && !i_makeindex(db, d->name, (i_Index *)d->part[i]))
            return 0;
    for (i = 0; i < d->nparts; ++i)
        gx_ofree(&d->part[i]);
    free(d->part);
    d->part = NULL;
    d->nparts = 0;
    d->there = 1;
    if (d->db == NULL)
    {
        d->db = db;
        gx_oref((GxObj *)db);
    }
    return 1;
}

/* Append: 0 failed */
static int i_append(i_Coll *c, GxObj *o)
{
    i_Table *t = (i_Table *)c->of;
    if (c->kind == K_TABLES && o->cls == &gx_tabledef_class)
        return i_maketable((i_Db *)c->of, (i_Table *)o);
    if ((c->kind == K_FIELDS && o->cls == &gx_dbfield_class) || (c->kind == K_INDEXES && o->cls == &gx_dbindex_class))
    {
        if (!t->there)
        {
            GxObj **p = i_alloc(sizeof(GxObj *) * (size_t)(t->nparts + 1));
            if (t->nparts > 0)
                memcpy(p, t->part, sizeof(GxObj *) * (size_t)t->nparts);
            free(t->part);
            t->part = p;
            p[t->nparts++] = gx_oref(o);
            return 1;
        }
        i_open(t->db);
        if (c->kind == K_FIELDS)
        {
            i_Text q = {NULL, 0, 0};
            i_tputs(&q, "ALTER TABLE ");
            i_tname(&q, t->name);
            i_tputs(&q, " ADD COLUMN ");
            i_column(&q, (i_Def *)o);
            return i_run(t->db, &q);
        }
        return i_makeindex(t->db, t->name, (i_Index *)o);
    }
    if (c->kind == K_IFIELDS && o->cls == &gx_dbfield_class)
    {
        i_nadd(&((i_Index *)c->of)->cols, ((i_Def *)o)->name);
        return 1;
    }
    return i_fail(3219, "Invalid operation.");
}

static int i_remove(i_Coll *c, int32_t i, const char *name)
{
    i_Text q = {NULL, 0, 0};
    i_Table *t = (i_Table *)c->of;
    switch (c->kind)
    {
    case K_TABLES:
    case K_QUERIES:
        i_tputs(&q, c->kind == K_TABLES ? "DROP TABLE " : "DROP VIEW ");
        i_tname(&q, name);
        return i_run((i_Db *)c->of, &q);
    case K_FIELDS:
    case K_INDEXES:
        if (t->there)
        {
            if (c->kind == K_FIELDS)
            {
                i_tputs(&q, "ALTER TABLE ");
                i_tname(&q, t->name);
                i_tputs(&q, " DROP COLUMN ");
            }
            else if (gx_ieq(name, "PrimaryKey"))
                return i_fail(3219, "Invalid operation.");
            else
                i_tputs(&q, "DROP INDEX ");
            i_tname(&q, name);
            return i_run(t->db, &q);
        }
        {
            int32_t k;
            for (k = 0; k < t->nparts; ++k)
                if ((t->part[k]->cls == &gx_dbfield_class) == (c->kind == K_FIELDS) && i-- == 0)
                {
                    gx_ofree(&t->part[k]);
                    memmove(&t->part[k], &t->part[k + 1], sizeof(GxObj *) * (size_t)(t->nparts - k - 1));
                    t->nparts--;
                    break;
                }
            return 1;
        }
    default:
        return i_fail(3219, "Invalid operation.");
    }
}

static int i_coll_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Coll *c = (i_Coll *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & (GX_LET | GX_SET)) != 0, wanto = i_wantobj;
    i_Names l = {NULL, 0};
    int32_t i;
    if (c->kind == K_RSFIELDS)
        return i_rsfields(c->of, name, kind, nargs, args, result);
    if (gx_ieq(name, "Refresh") && nargs == 0)
        return 1;
    if (gx_ieq(name, "Append") && nargs == 1)
    {
        if (args[0].vt != GXV_OBJECT || args[0].u.o == NULL)
            gx_err(13);
        if (!i_append(c, (GxObj *)args[0].u.o))
            i_dbraise();
        return 1;
    }
    if (get && nargs == 0 && (gx_ieq(name, "Count") || gx_ieq(name, "_NewEnum")))
    {
        i_names(c, &l);
        if (gx_ieq(name, "Count"))
            *result = gx_vfromi(l.n, GXV_LONG);
        else
        {
            GxVar *v = i_alloc(sizeof(GxVar) * ((size_t)l.n + 1));
            for (i = 0; i < l.n; ++i)
                v[i] = i_coll_item(c, i, l.s[i]);
            result->u.a = gx_varray(l.n, v);
            result->vt = GXV_ARRAY | GXV_VARIANT;
            for (i = 0; i < l.n; ++i)
                gx_vfree(&v[i]);
            free(v);
        }
        i_nfree(&l);
        return 1;
    }
    if ((gx_ieq(name, "Item") && ((get && nargs == 1) || (let && nargs == 2))) || (gx_ieq(name, "Delete") && nargs == 1))
    {
        char *key;
        int ok = 1;
        int64_t at = args[0].vt == GXV_STRING ? -1 : gx_v2ll(args[0]);
        i_names(c, &l);
        for (i = 0; i < l.n; ++i)
            if (args[0].vt == GXV_STRING ? gx_ieq(l.s[i], gx_cstr(args[0].u.s)) : i == at)
                break;
        if (i >= l.n)
        {
            i_nfree(&l);
            i_raise(3265, "Item not found in this collection.");
        }
        key = i_dup(l.s[i]);
        i_nfree(&l);
        if (gx_ieq(name, "Delete"))
            ok = i_remove(c, i, key);
        else if (c->kind == K_PARAMS && (let || !wanto))
        {
            i_Param *p = &((i_Query *)c->of)->pp.p[i];
            if (let)
            {
                gx_vset(&p->v, args[1]);
                p->set = 1;
            }
            else
                gx_vset(result, p->v);
        }
        else if (let)
            ok = i_fail(3219, "Invalid operation.");
        else
            *result = i_coll_item(c, i, key);
        free(key);
        if (!ok)
            i_dbraise();
        return 1;
    }
    return 0;
}

const GxClass gx_dbfields_class = {"Fields", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_tabledefs_class = {"TableDefs", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_querydefs_class = {"QueryDefs", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_dbindexes_class = {"Indexes", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_dbparameters_class = {"Parameters", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_databases_class = {"Databases", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};
const GxClass gx_workspaces_class = {"Workspaces", sizeof(i_Coll), NULL, NULL, i_coll_fields, i_coll_invoke, NULL};

/* x.Fields, or x.Fields(k): the collection, or what its Item gives */
static int i_part(const GxClass *cls, int32_t which, GxObj *of, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxVar c = i_coll(cls, which, of);
    i_Hold h;
    int r;
    if (nargs == 0)
    {
        *result = c;
        return (kind & (GX_GET | GX_METHOD)) != 0;
    }
    i_hold(&h, c);
    r = i_coll_invoke((GxObj *)c.u.o, "Item", kind, nargs, args, result);
    i_unhold(&h);
    return r;
}

/*---------------------------------------------------------------------------*/

/* Its parameters: those it declares, and the names in it that are neither fields nor functions, as Jet has it */
static void i_params(i_Query *q)
{
    int k;
    i_pfree(&q->pp);
    for (k = 0; k < 64; ++k)
    {
        char *sql = i_sql(q->text, &q->pp);
        sqlite3_stmt *st = NULL;
        const char *p;
        int rc = i_prep(q->db, sql, &st, NULL);
        free(sql);
        sqlite3_finalize(st);
        if (rc == SQLITE_OK || (p = i_after(sqlite3_errmsg(q->db->h), "no such column: ")) == NULL)
            return;
        i_pdeclare(&q->pp, p, D_ANY);
    }
}

static void i_query_fields(GxObj *o)
{
    i_Query *q = (i_Query *)o;
    i_pfree(&q->pp);
    free(q->name);
    free(q->text);
    q->name = q->text = NULL;
    gx_ofree((GxObj **)&q->db);
}

/* Stores it: a view. 0 failed */
static int i_store(i_Query *q)
{
    i_Text t = {NULL, 0, 0};
    char *sql;
    if (q->name == NULL || q->name[0] == '\0')
        return 1;
    if (q->pp.n > 0 || (!i_firstword(q->text, "SELECT") && !i_firstword(q->text, "WITH")))
        return i_fail(3219, "A stored query is a SELECT without parameters: give another one no name.");
    if (i_hastable(q->db, q->name) == 2)
    {
        i_tputs(&t, "DROP VIEW ");
        i_tname(&t, q->name);
        if (!i_run(q->db, &t))
            return 0;
        t.n = t.cap = 0;
    }
    else if (i_hastable(q->db, q->name))
        return i_fail(3012, "Object '%s' already exists.", q->name);
    sql = i_sql(q->text, NULL);
    i_tputs(&t, "CREATE VIEW ");
    i_tname(&t, q->name);
    i_tputs(&t, " AS ");
    i_tputs(&t, sql);
    free(sql);
    return i_run(q->db, &t);
}

static int i_query_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Query *q = (i_Query *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & (GX_LET | GX_SET)) != 0;
    i_open(q->db);
    if (gx_ieq(name, "Item") || gx_ieq(name, "Parameters"))
        return i_part(&gx_dbparameters_class, K_PARAMS, o, kind, nargs, args, result);
    if (gx_ieq(name, "SQL") && ((get && nargs == 0) || (let && nargs == 1)))
    {
        GxStr s;
        if (!let)
            return *result = i_str(q->text), 1;
        s = gx_v2s(args[0]);
        free(q->text);
        q->text = i_dup(gx_cstr(s));
        gx_sfree(&s);
        i_params(q);
        if (!i_store(q))
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "Name") && get && nargs == 0)
        return *result = i_str(q->name), 1;
    if (gx_ieq(name, "RecordsAffected") && get && nargs == 0)
        return *result = gx_vfromi(q->affected, GXV_LONG), 1;
    if (gx_ieq(name, "Execute") && nargs <= 1)
    {
        char *sql = i_sql(q->text, &q->pp);
        int ok = i_execute(q->db, sql, i_given(nargs, args, 0) ? (int32_t)gx_v2ll(args[0]) : 0, &q->pp, &q->affected);
        free(sql);
        q->db->affected = q->affected;
        if (!ok)
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "OpenRecordset") && nargs <= 3)
    {
        GxObj *r = i_recordset(q->db, q->text, i_given(nargs, args, 0) ? (int32_t)gx_v2ll(args[0]) : 2, i_given(nargs, args, 1) ? (int32_t)gx_v2ll(args[1]) : 0, &q->pp);
        if (r == NULL)
            i_dbraise();
        *result = i_ov(r);
        return 1;
    }
    if (gx_ieq(name, "Close") && nargs == 0)
        return 1;
    return 0;
}

const GxClass gx_querydef_class = {"QueryDef", sizeof(i_Query), NULL, NULL, i_query_fields, i_query_invoke, NULL};

/*---------------------------------------------------------------------------*/

static void i_parameter_fields(GxObj *o) { gx_ofree((GxObj **)&((i_Parameter *)o)->of); }

static int i_parameter_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Parameter *a = (i_Parameter *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, let = (kind & (GX_LET | GX_SET)) != 0 && nargs == 1;
    i_Param *p;
    if (a->i >= a->of->pp.n)
        i_raise(3420, "Object invalid or no longer set.");
    p = &a->of->pp.p[a->i];
    if (gx_ieq(name, "Value"))
    {
        if (get)
            return gx_vset(result, p->v), 1;
        if (let)
        {
            gx_vset(&p->v, args[0]);
            p->set = 1;
            return 1;
        }
    }
    if (gx_ieq(name, "Name") && get)
        return *result = i_str(p->name), 1;
    if (gx_ieq(name, "Type") && get)
        return *result = gx_vfromi(p->type == D_ANY ? D_TEXT : p->type, GXV_INTEGER), 1;
    return 0;
}

const GxClass gx_dbparameter_class = {"Parameter", sizeof(i_Parameter), NULL, NULL, i_parameter_fields, i_parameter_invoke, NULL};

/*---------------------------------------------------------------------------*/

static void i_keep(char **to, GxVar v)
{
    GxStr s = gx_v2s(v);
    free(*to);
    *to = i_dup(gx_cstr(s));
    gx_sfree(&s);
}

/* CreateField([name[, type[, size]]]) */
static GxVar i_newfield(int32_t nargs, GxVar *args)
{
    i_Def *f = (i_Def *)gx_onew(&gx_dbfield_class);
    GxVar v = i_ov(f);
    i_Hold h;
    i_hold(&h, v);
    f->type = D_TEXT;
    if (i_given(nargs, args, 0))
        i_keep(&f->name, args[0]);
    if (i_given(nargs, args, 1))
        f->type = (int32_t)gx_v2ll(args[1]);
    if (i_given(nargs, args, 2))
        f->size = (int32_t)gx_v2ll(args[2]);
    gx_oref((GxObj *)f);
    i_unhold(&h);
    return v;
}

static void i_index_fields(GxObj *o)
{
    i_Index *x = (i_Index *)o;
    free(x->name);
    free(x->table);
    x->name = x->table = NULL;
    i_nfree(&x->cols);
    gx_ofree((GxObj **)&x->db);
}

static int i_index_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Index *x = (i_Index *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & (GX_LET | GX_SET)) != 0 && nargs == 1;
    int32_t *flag = gx_ieq(name, "Primary") ? &x->primary : gx_ieq(name, "Unique") ? &x->unique : gx_ieq(name, "Required") ? &x->required : NULL;
    if (gx_ieq(name, "Fields"))
    {
        GxStr s;
        const char *p;
        if (!let)
            return i_part(&gx_dbfields_class, K_IFIELDS, o, kind, nargs, args, result);
        /* (as a text: +a;+b) */
        s = gx_v2s(args[0]);
        i_nfree(&x->cols);
        for (p = gx_cstr(s); *p != '\0';)
        {
            char b[256];
            size_t n = 0;
            while (*p == '+' || *p == '-' || *p == ' ' || *p == ';')
                ++p;
            while (*p != '\0' && *p != ';')
            {
                if (n < 255)
                    b[n++] = *p;
                ++p;
            }
            b[n] = '\0';
            if (n > 0)
                i_nadd(&x->cols, b);
        }
        gx_sfree(&s);
        return 1;
    }
    if (gx_ieq(name, "CreateField") && nargs <= 3)
        return *result = i_newfield(nargs, args), 1;
    if (let && x->db != NULL)
        i_raise(3219, "Invalid operation.");
    if (gx_ieq(name, "Name"))
    {
        if (get && nargs == 0)
            return *result = i_str(x->name), 1;
        if (let)
            return i_keep(&x->name, args[0]), 1;
    }
    if (flag != NULL && get && nargs == 0)
        return *result = gx_vfromb(*flag != 0), 1;
    if (flag != NULL && let)
        return *flag = gx_v2ll(args[0]) != 0, 1;
    return 0;
}

const GxClass gx_dbindex_class = {"Index", sizeof(i_Index), NULL, NULL, i_index_fields, i_index_invoke, NULL};

/*---------------------------------------------------------------------------*/

static void i_table_fields(GxObj *o)
{
    i_Table *t = (i_Table *)o;
    int32_t i;
    for (i = 0; i < t->nparts; ++i)
        gx_ofree(&t->part[i]);
    free(t->part);
    t->part = NULL;
    t->nparts = 0;
    free(t->name);
    t->name = NULL;
    gx_ofree((GxObj **)&t->db);
}

static int i_table_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Table *t = (i_Table *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & (GX_LET | GX_SET)) != 0 && nargs == 1;
    if (gx_ieq(name, "Item") || gx_ieq(name, "Fields"))
        return i_part(&gx_dbfields_class, K_FIELDS, o, kind, nargs, args, result);
    if (gx_ieq(name, "Indexes"))
        return i_part(&gx_dbindexes_class, K_INDEXES, o, kind, nargs, args, result);
    if (gx_ieq(name, "Name"))
    {
        if (get && nargs == 0)
            return *result = i_str(t->name), 1;
        if (let)
        {
            if (t->there)
            {
                i_Text q = {NULL, 0, 0};
                GxStr s;
                int ok;
                i_open(t->db);
                s = gx_v2s(args[0]);
                i_tputs(&q, "ALTER TABLE ");
                i_tname(&q, t->name);
                i_tputs(&q, " RENAME TO ");
                i_tname(&q, gx_cstr(s));
                gx_sfree(&s);
                ok = i_run(t->db, &q);
                if (!ok)
                    i_dbraise();
            }
            i_keep(&t->name, args[0]);
            return 1;
        }
    }
    if (gx_ieq(name, "CreateField") && nargs <= 3)
        return *result = i_newfield(nargs, args), 1;
    if (gx_ieq(name, "CreateIndex") && nargs <= 1)
    {
        i_Index *x = (i_Index *)gx_onew(&gx_dbindex_class);
        *result = i_ov(x);
        if (i_given(nargs, args, 0))
            i_keep(&x->name, args[0]);
        return 1;
    }
    if (gx_ieq(name, "RefreshLink") && nargs == 0)
        return 1;
    if (gx_ieq(name, "RecordCount") && get && nargs == 0)
    {
        i_Text q = {NULL, 0, 0};
        i_Names l = {NULL, 0};
        if (t->there)
        {
            i_open(t->db);
            i_tputs(&q, "SELECT count(*) FROM ");
            i_tname(&q, t->name);
            i_query(t->db, q.p, NULL, &l);
            free(q.p);
        }
        *result = gx_vfromi(l.n > 0 ? atoll(l.s[0]) : 0, GXV_LONG);
        i_nfree(&l);
        return 1;
    }
    if (gx_ieq(name, "Updatable") && get && nargs == 0)
        return *result = gx_vfromb(t->db == NULL || !t->db->readonly), 1;
    if (gx_ieq(name, "Attributes") && get && nargs == 0)
        return *result = gx_vfromi(0, GXV_LONG), 1;
    if ((gx_ieq(name, "Connect") || gx_ieq(name, "SourceTableName")) && get && nargs == 0)
        return *result = i_str(NULL), 1;
    if (gx_ieq(name, "OpenRecordset") && nargs <= 2)
    {
        GxObj *r;
        if (!t->there)
            i_raise(3219, "Invalid operation.");
        i_open(t->db);
        r = i_recordset(t->db, t->name, i_given(nargs, args, 0) ? (int32_t)gx_v2ll(args[0]) : 0, i_given(nargs, args, 1) ? (int32_t)gx_v2ll(args[1]) : 0, NULL);
        if (r == NULL)
            i_dbraise();
        *result = i_ov(r);
        return 1;
    }
    return 0;
}

const GxClass gx_tabledef_class = {"TableDef", sizeof(i_Table), NULL, NULL, i_table_fields, i_table_invoke, NULL};

/*---------------------------------------------------------------------------*/

static int i_db_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Db *db = (i_Db *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0, call = (kind & GX_METHOD) != 0;
    i_open(db);
    if (gx_ieq(name, "Close") && nargs == 0)
    {
        i_shutdb(db);
        return 1;
    }
    if (gx_ieq(name, "Item") || gx_ieq(name, "TableDefs"))
        return i_part(&gx_tabledefs_class, K_TABLES, o, kind, nargs, args, result);
    if (gx_ieq(name, "QueryDefs"))
        return i_part(&gx_querydefs_class, K_QUERIES, o, kind, nargs, args, result);
    if (gx_ieq(name, "Execute") && call && (nargs == 1 || nargs == 2))
    {
        i_Args a = {0};
        char *sql = i_sql(gx_cstr(i_argstr(&a, args[0])), NULL);
        int ok = i_execute(db, sql, i_given(nargs, args, 1) ? (int32_t)gx_v2ll(args[1]) : 0, NULL, &db->affected);
        free(sql);
        i_argsdone(&a);
        if (!ok)
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "OpenRecordset") && nargs >= 1 && nargs <= 4)
    {
        i_Args a = {0};
        GxObj *r = i_recordset(db, gx_cstr(i_argstr(&a, args[0])), i_given(nargs, args, 1) ? (int32_t)gx_v2ll(args[1]) : 0,
                               (i_given(nargs, args, 2) ? (int32_t)gx_v2ll(args[2]) : 0) | (i_given(nargs, args, 3) && gx_v2ll(args[3]) == 4 ? 4 : 0), NULL);
        i_argsdone(&a);
        if (r == NULL)
            i_dbraise();
        *result = i_ov(r);
        return 1;
    }
    if (gx_ieq(name, "CreateTableDef") && nargs <= 1)
    {
        i_Table *t = (i_Table *)gx_onew(&gx_tabledef_class);
        *result = i_ov(t);
        if (i_given(nargs, args, 0))
            i_keep(&t->name, args[0]);
        return 1;
    }
    if (gx_ieq(name, "CreateQueryDef") && nargs <= 2)
    {
        i_Query *q = (i_Query *)gx_onew(&gx_querydef_class);
        int ok = 1;
        *result = i_ov(q);
        q->db = db;
        gx_oref(o);
        if (i_given(nargs, args, 0))
            i_keep(&q->name, args[0]);
        if (i_given(nargs, args, 1))
        {
            i_keep(&q->text, args[1]);
            i_params(q);
            ok = i_hastable(db, q->name != NULL ? q->name : "") ? i_fail(3012, "Object '%s' already exists.", q->name) : i_store(q);
        }
        else
            q->text = i_dup("");
        if (!ok)
        {
            gx_vfree(result);
            i_dbraise();
        }
        return 1;
    }
    if (gx_ieq(name, "BeginTrans") && nargs == 0)
        return i_begintrans(), 1;
    if ((gx_ieq(name, "CommitTrans") && nargs <= 1) || (gx_ieq(name, "Rollback") && nargs == 0))
        return i_endtrans(gx_ieq(name, "CommitTrans")), 1;
    if (!get || nargs != 0)
        return gx_ieq(name, "QueryTimeout");
    if (gx_ieq(name, "Name"))
        return *result = i_str(db->name), 1;
    if (gx_ieq(name, "Connect"))
        return *result = i_str(NULL), 1;
    if (gx_ieq(name, "Updatable"))
        return *result = gx_vfromb(!db->readonly), 1;
    if (gx_ieq(name, "Transactions"))
        return *result = gx_vfromb(1), 1;
    if (gx_ieq(name, "RecordsAffected"))
        return *result = gx_vfromi(db->affected, GXV_LONG), 1;
    if (gx_ieq(name, "QueryTimeout"))
        return *result = gx_vfromi(60, GXV_INTEGER), 1;
    if (gx_ieq(name, "Version"))
        return *result = i_str(sqlite3_libversion()), 1;
    return 0;
}

const GxClass gx_database_class = {"Database", sizeof(i_Db), NULL, NULL, i_db_fields, i_db_invoke, NULL};

/*---------------------------------------------------------------------------*/

/* DBEngine and its one Workspace: the same members, but what their Item is */
/* DBEngine.Errors: the last error of the database's */
static int i_dberror_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    (void)args;
    if ((kind & (GX_GET | GX_METHOD)) == 0 || nargs != 0)
        return 0;
    if (gx_ieq(name, "Number"))
        *result = gx_vfromi(((i_Error *)o)->number, GXV_LONG);
    else if (gx_ieq(name, "Description"))
        *result = i_str(((i_Error *)o)->text);
    else if (gx_ieq(name, "Source"))
        *result = i_str("DAO.DbEngine");
    else
        return 0;
    return 1;
}

static void i_dberror_fields(GxObj *o)
{
    free(((i_Error *)o)->text);
    ((i_Error *)o)->text = NULL;
}

const GxClass gx_dberror_class = {"Error", sizeof(i_Error), NULL, NULL, i_dberror_fields, i_dberror_invoke, NULL};

static int i_dberrors_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int n = i_ERRNUM != 0;
    GxVar v;
    (void)o;
    if (gx_ieq(name, "Refresh") && nargs == 0)
        return 1;
    if ((kind & (GX_GET | GX_METHOD)) == 0)
        return 0;
    if (gx_ieq(name, "Count") && nargs == 0)
        return *result = gx_vfromi(n, GXV_LONG), 1;
    if (!gx_ieq(name, "_NewEnum") && (!gx_ieq(name, "Item") || nargs != 1))
        return 0;
    if (nargs == 1 && (n == 0 || gx_v2ll(args[0]) != 0))
        gx_errtext(3265, "Item not found in this collection.");
    memset(&v, 0, sizeof(v));
    if (n)
    {
        i_Error *e = (i_Error *)gx_onew(&gx_dberror_class);
        e->number = i_ERRNUM;
        e->text = i_dup(i_ERRTEXT);
        v = i_ov(e);
    }
    if (nargs == 1)
        return *result = v, 1;
    result->u.a = gx_varray(n, &v);
    result->vt = GXV_ARRAY | GXV_VARIANT;
    gx_vfree(&v);
    return 1;
}

const GxClass gx_dberrors_class = {"Errors", sizeof(GxObj), NULL, NULL, NULL, i_dberrors_invoke, NULL};

static int i_errors(int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxVar c = i_ov(gx_onew(&gx_dberrors_class));
    i_Hold h;
    int r;
    if (nargs == 0)
        return *result = c, 1;
    i_hold(&h, c);
    r = i_dberrors_invoke((GxObj *)c.u.o, "Item", kind, nargs, args, result);
    i_unhold(&h);
    return r;
}

static int i_engine_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int engine = o->cls == &gx_dbengine_class, get = (kind & (GX_GET | GX_METHOD)) != 0;
    if (gx_ieq(name, "Errors") && get)
        return i_errors(kind, nargs, args, result);
    if (gx_ieq(name, "Workspaces") || (engine && gx_ieq(name, "Item")))
        return i_part(&gx_workspaces_class, K_WORKSPACES, o, kind, nargs, args, result);
    if (gx_ieq(name, "Databases") || gx_ieq(name, "Item"))
        return i_part(&gx_databases_class, K_DATABASES, o, kind, nargs, args, result);
    if ((gx_ieq(name, "OpenDatabase") && nargs >= 1 && nargs <= 4) || (gx_ieq(name, "CreateDatabase") && nargs >= 1 && nargs <= 3))
    {
        i_Args a = {0};
        int create = gx_ieq(name, "CreateDatabase"), readonly = !create && i_given(nargs, args, 2) && gx_v2ll(args[2]) != 0;
        i_Db *db = i_opendb(gx_cstr(i_argstr(&a, args[0])), create, readonly);
        i_argsdone(&a);
        if (db == NULL)
            i_dbraise();
        *result = i_ov(db);
        return 1;
    }
    if (gx_ieq(name, "BeginTrans") && nargs == 0)
        return i_begintrans(), 1;
    if ((gx_ieq(name, "CommitTrans") && nargs <= 1) || (gx_ieq(name, "Rollback") && nargs == 0))
        return i_endtrans(gx_ieq(name, "CommitTrans")), 1;
    if (gx_ieq(name, "CompactDatabase") && nargs >= 2)
    {
        i_Args a = {0};
        const char *from = gx_cstr(i_argstr(&a, args[0])), *to = gx_cstr(i_argstr(&a, args[1]));
        i_Db *db = i_opendb(from, 0, 0);
        int ok = db != NULL;
        if (ok)
        {
            i_Text t = {NULL, 0, 0};
            const char *p;
            int err;
            GxStr path = gx_snew(to, (int32_t)strlen(to));
            FILE *f = i_openfile(path, "rb", &err);
            gx_sfree(&path);
            if (f != NULL)
            {
                fclose(f);
                ok = i_fail(3204, "Database already exists.");
            }
            i_tputs(&t, "VACUUM INTO '");
            for (p = to; *p != '\0'; ++p)
                i_tadd(&t, *p == '\'' ? "''" : p, *p == '\'' ? 2 : 1);
            i_tputs(&t, "'");
            if (ok)
                ok = i_run(db, &t);
            else
                free(t.p);
            gx_ofree((GxObj **)&db);
        }
        i_argsdone(&a);
        if (!ok)
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "Idle") || (gx_ieq(name, "Close") && nargs == 0))
        return 1;
    if (!get || nargs != 0)
        return 0;
    if (gx_ieq(name, "Version"))
        return *result = i_str(sqlite3_libversion()), 1;
    if (!engine && gx_ieq(name, "Name"))
        return *result = i_str("#Default Workspace#"), 1;
    if (!engine && gx_ieq(name, "UserName"))
        return *result = i_str("admin"), 1;
    return 0;
}

const GxClass gx_dbengine_class = {"DBEngine", sizeof(GxObj), NULL, NULL, NULL, i_engine_invoke, NULL};
const GxClass gx_workspace_class = {"Workspace", sizeof(GxObj), NULL, NULL, NULL, i_engine_invoke, NULL};

#else

/* Atari TOS */
static int i_no_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    (void)o, (void)name, (void)kind, (void)nargs, (void)args, (void)result;
    gx_errtext(3000, "There is no database on this system");
    return 0;
}

#define i_NOCLASS(id, name) const GxClass id = {name, sizeof(GxObj), NULL, NULL, NULL, i_no_invoke, NULL}
i_NOCLASS(gx_dbengine_class, "DBEngine");
i_NOCLASS(gx_workspace_class, "Workspace");
i_NOCLASS(gx_workspaces_class, "Workspaces");
i_NOCLASS(gx_dberrors_class, "Errors");
i_NOCLASS(gx_dberror_class, "Error");
i_NOCLASS(gx_databases_class, "Databases");
i_NOCLASS(gx_database_class, "Database");
i_NOCLASS(gx_recordset_class, "Recordset");
i_NOCLASS(gx_dbfield_class, "Field");
i_NOCLASS(gx_dbfields_class, "Fields");
i_NOCLASS(gx_tabledef_class, "TableDef");
i_NOCLASS(gx_tabledefs_class, "TableDefs");
i_NOCLASS(gx_querydef_class, "QueryDef");
i_NOCLASS(gx_querydefs_class, "QueryDefs");
i_NOCLASS(gx_dbindex_class, "Index");
i_NOCLASS(gx_dbindexes_class, "Indexes");
i_NOCLASS(gx_dbparameter_class, "Parameter");
i_NOCLASS(gx_dbparameters_class, "Parameters");

/* (no Recordset is there to be watched) */
void gx_rs_watch(GxObj *rs, const GxRsWatch *w, void *data) { (void)rs, (void)w, (void)data; }
int gx_rs_do(GxObj *rs, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result) { return i_no_invoke(rs, name, kind, nargs, args, result); }
int32_t gx_rs_state(GxObj *rs) { return (void)rs, 0; }
const char *gx_rs_fieldname(GxObj *rs, int32_t i) { return (void)rs, (void)i, NULL; }
int32_t gx_rs_fieldtype(GxObj *rs, const char *name) { return (void)rs, (void)name, -1; }
GxObj *gx_rs_database(GxObj *rs) { return (void)rs, NULL; }

#endif

/* The name DBEngine alone: one object for all */
GxObj *gx_dbengine(void)
{
    static GxObj o = {1, 0, &gx_dbengine_class, NULL};
    o.ref = 1 << 30; /* never the last */
    return &o;
}
