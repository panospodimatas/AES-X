/*
 * AES-X
 * gxrt: the database's parts (A13 V6): gxdb.c (DBEngine, Database, QueryDef and TableDef), gxdbrs.c (Recordset, Field),
 * gxdbsql.c (Jet's SQL as SQLite's)
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

#if !defined(__atarist__) && !defined(__MINT__)
#include "../third/sqlite/sqlite3.h"

/* DAO's field types */
enum
{
    D_ANY = 0, /* (a column of no type: its values' own) */
    D_BOOLEAN = 1,
    D_BYTE = 2,
    D_INTEGER = 3,
    D_LONG = 4,
    D_CURRENCY = 5,
    D_SINGLE = 6,
    D_DOUBLE = 7,
    D_DATE = 8,
    D_BINARY = 9,
    D_TEXT = 10,
    D_LONGBINARY = 11,
    D_MEMO = 12,
    D_GUID = 15,
    D_BIGINT = 16
};

/* A text that grows */
typedef struct
{
    char *p;
    size_t n;
    size_t cap;
} i_Text;

void i_tadd(i_Text *t, const char *s, size_t n);
void i_tputs(i_Text *t, const char *s);
void i_tname(i_Text *t, const char *name); /* [name], its ] and quotes safe */
char *i_dup(const char *s);

typedef struct i_db_s i_Db;
struct i_db_s
{
    GxObj base;
    sqlite3 *h; /* NULL: closed */
    char *name;
    int64_t affected;
    int32_t readonly;
    int32_t depth; /* the savepoints of BeginTrans it is in */
    i_Db *next;    /* the open ones */
};

/* A query's parameters, as Jet names them */
typedef struct
{
    char *name;
    int32_t type; /* D_... */
    int32_t set;
    GxVar v;
} i_Param;

typedef struct
{
    i_Param *p;
    int32_t n;
} i_Params;

void i_pfree(i_Params *p);
void i_pcopy(i_Params *dst, const i_Params *src);
/* One more of that name, unless it is there */
void i_pdeclare(i_Params *pp, const char *name, int32_t type);

/* gxdbsql.c: Jet's text as SQLite's; the PARAMETERS it declares go to pp (NULL: none) */
char *i_sql(const char *text, i_Params *pp);
char *i_yesno(const char *sql, const char *word); /* that word as TRUE or FALSE; NULL: it is neither */
char *i_into(const char *sql, char **rest);        /* SELECT ... INTO t: t, and the SELECT alone; NULL: none */
/* SELECT ... FROM one table: the same with _rowid_ first; NULL when its rows are no table's rows */
char *i_withrowid(const char *sql);
/* Its first word is that one */
int i_firstword(const char *sql, const char *word);
/* ... and its second that one; word2 NULL: it has only one */
int i_twowords(const char *sql, const char *word, const char *word2);
int32_t i_dbtype(const char *decl, int32_t *size);
/* A date as a column keeps it: 2026-12-31 14:30:00 */
void i_dbdate(char *b, size_t size, double d);
int i_datefrom(const char *s, size_t n, double *d);

/* An error: noted, then raised when all is released */
int i_fail(int32_t number, const char *fmt, ...) __attribute__((format(printf, 2, 3))); /* (gives 0) */
int i_dberr(sqlite3 *h, const char *sql);                                              /* SQLite's last one, as DAO's; gives 0 */
GX_NORETURN void i_dbraise(void);
#define i_raise(...) (i_fail(__VA_ARGS__), i_dbraise())

/* gxdb.c */
void i_open(const i_Db *db); /* error 3420 when it is closed */
int i_prep(i_Db *db, const char *sql, sqlite3_stmt **st, const char **tail); /* sqlite3_prepare_v2 that knows Yes and No */
sqlite3_stmt *i_prepare(i_Db *db, const char *sql); /* NULL: i_dberr said why */
int i_bindall(i_Db *db, sqlite3_stmt *st, const i_Params *pp); /* 0: a parameter has no value */
int i_bind(sqlite3_stmt *st, int i, GxVar v);
char *i_source(i_Db *db, const char *text, i_Params *pp, int32_t *table); /* a table's name, or SQL: the SQL; NULL failed */
int i_hastable(i_Db *db, const char *name);

/* gxdbrs.c */
GxObj *i_recordset(i_Db *db, const char *source, int32_t type, int32_t options, const i_Params *pp);

/* A field: a Recordset's column (its value the current row's), or a TableDef's */
typedef struct i_def_s i_Def;
struct i_def_s
{
    GxObj base;
    GxObj *rs; /* a Recordset's: this one's column col */
    int32_t col;
    char *name;
    char *decl;
    int32_t type;
    int32_t size;
    int32_t required;
    int32_t autoinc;
    int32_t pk;
    int32_t pos;
    char *dflt;
    char *table;
    i_Db *db; /* a TableDef's, in the database: held */
};

/* The members of a Recordset's Fields */
int i_rsfields(GxObj *rs, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
/* gxdb.c: a collection of that class; kind 0: a Recordset's Fields */
GxVar i_coll(const GxClass *cls, int32_t kind, GxObj *of);

#endif
