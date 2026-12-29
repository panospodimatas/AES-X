/*
 * AES-X
 * gxrt: Recordset and Field (A13 V6), DAO's, on SQLite
 *
 * A Recordset reads its rows as it opens and keeps them, so that it goes both ways, counts them and finds in them while
 * nothing is locked. One of a table's rows (a table, or a SELECT from one) knows each row's _rowid_: Edit, AddNew and
 * Delete change the table at Update, one row by its number, which is then read again. Tested against DAO 3.6.
 */

#include "gxdb.inl"

#if !defined(__atarist__) && !defined(__MINT__)

#include <math.h>
#include <stdio.h>

typedef struct
{
    int64_t id;   /* its _rowid_ */
    int32_t mark; /* its bookmark */
    uint8_t *v;   /* its values, one after the other (i_cell) */
} i_Row;

typedef struct
{
    char *name;
    char *decl;
    char *table;  /* NULL: an expression's */
    char *origin;
    int32_t type;
    int32_t size;
    int32_t nocase; /* its texts compare A as a (COLLATE NOCASE) */
} i_Col;

typedef struct
{
    GxObj base;
    i_Db *db;
    char *source; /* what it was opened with: its Name */
    char *sql;
    i_Params pp;
    int32_t type; /* 1 a table's, 2 dynaset, 4 snapshot, 8 forward only */
    int32_t lock; /* opened to be read only */
    char *table;  /* whose rows they are; NULL: not to be changed */
    i_Col *col;
    int32_t ncol;
    i_Row *row;
    int32_t n;
    int32_t cap;
    int32_t at;    /* -1 before the first, n after the last */
    int32_t gone;  /* the current one was deleted: at is the one after it */
    int32_t marks;
    int32_t last;  /* LastModified */
    int32_t mode;  /* 0, 1 Edit, 2 AddNew */
    GxVar *edit;
    uint8_t *set;  /* 1 assigned, 2 a number given in advance that was read */
    int32_t nomatch;
    char *filter;
    char *sort;
    char *index;   /* Index: a table's order, for Seek */
    int32_t *key;  /* its columns, -1 ended */
    int32_t open;
    sqlite3_stmt *find;
    char *found;   /* the criteria find is for */
    const GxRsWatch *watch; /* (A13 V7) who shows its current record; NULL no one */
    void *watchdata;
} i_Rs;

typedef struct
{
    int k; /* SQLITE_NULL, _INTEGER, _FLOAT, _TEXT, _BLOB */
    int64_t i;
    double d;
    const uint8_t *p;
    int32_t n;
} i_Cell;

/*---------------------------------------------------------------------------*/

static void i_putcell(i_Text *t, const i_Cell *c)
{
    char tag = 0;
    switch (c->k)
    {
    case SQLITE_INTEGER:
        if (c->i >= -128 && c->i <= 127)
        {
            int8_t b = (int8_t)c->i;
            tag = 1;
            i_tadd(t, &tag, 1);
            i_tadd(t, (const char *)&b, 1);
        }
        else if (c->i >= INT32_MIN && c->i <= INT32_MAX)
        {
            int32_t b = (int32_t)c->i;
            tag = 2;
            i_tadd(t, &tag, 1);
            i_tadd(t, (const char *)&b, 4);
        }
        else
        {
            tag = 3;
            i_tadd(t, &tag, 1);
            i_tadd(t, (const char *)&c->i, 8);
        }
        break;
    case SQLITE_FLOAT:
        tag = 4;
        i_tadd(t, &tag, 1);
        i_tadd(t, (const char *)&c->d, 8);
        break;
    case SQLITE_TEXT:
    case SQLITE_BLOB:
        tag = c->k == SQLITE_TEXT ? 5 : 6;
        i_tadd(t, &tag, 1);
        i_tadd(t, (const char *)&c->n, 4);
        if (c->n > 0)
            i_tadd(t, (const char *)c->p, (size_t)c->n);
        break;
    default:
        i_tadd(t, &tag, 1);
        break;
    }
}

/* The cell at *p, which goes behind it */
static i_Cell i_getcell(const uint8_t **p)
{
    i_Cell c = {SQLITE_NULL, 0, 0, NULL, 0};
    const uint8_t *s = *p;
    switch (*s++)
    {
    case 1:
        c.k = SQLITE_INTEGER;
        c.i = (int8_t)*s++;
        break;
    case 2:
    {
        int32_t b;
        memcpy(&b, s, 4);
        s += 4;
        c.k = SQLITE_INTEGER;
        c.i = b;
        break;
    }
    case 3:
        c.k = SQLITE_INTEGER;
        memcpy(&c.i, s, 8);
        s += 8;
        break;
    case 4:
        c.k = SQLITE_FLOAT;
        memcpy(&c.d, s, 8);
        s += 8;
        break;
    case 5:
    case 6:
        c.k = s[-1] == 5 ? SQLITE_TEXT : SQLITE_BLOB;
        memcpy(&c.n, s, 4);
        s += 4;
        c.p = s;
        s += c.n;
        break;
    default:
        break;
    }
    *p = s;
    return c;
}

static i_Cell i_cell(const uint8_t *v, int32_t col)
{
    i_Cell c;
    do
        c = i_getcell(&v);
    while (col-- > 0);
    return c;
}

/* A statement's column */
static i_Cell i_stcell(sqlite3_stmt *st, int col)
{
    i_Cell c = {SQLITE_NULL, 0, 0, NULL, 0};
    c.k = sqlite3_column_type(st, col);
    if (c.k == SQLITE_INTEGER)
        c.i = sqlite3_column_int64(st, col);
    else if (c.k == SQLITE_FLOAT)
        c.d = sqlite3_column_double(st, col);
    else if (c.k == SQLITE_TEXT)
    {
        c.p = sqlite3_column_text(st, col);
        c.n = sqlite3_column_bytes(st, col);
    }
    else if (c.k == SQLITE_BLOB)
    {
        c.p = sqlite3_column_blob(st, col);
        c.n = sqlite3_column_bytes(st, col);
    }
    return c;
}

static double i_num(const i_Cell *c)
{
    if (c->k == SQLITE_INTEGER)
        return (double)c->i;
    if (c->k == SQLITE_FLOAT)
        return c->d;
    if (c->k == SQLITE_TEXT)
    {
        GxStr s = gx_snew((const char *)c->p, c->n);
        double d = gx_val(s);
        gx_sfree(&s);
        return d;
    }
    return 0;
}

static GxVar i_whole(int64_t n, int32_t vt)
{
    if (vt == GXV_BYTE && (n < 0 || n > 255))
        vt = GXV_INTEGER;
    if (vt == GXV_INTEGER && (n < -32768 || n > 32767))
        vt = GXV_LONG;
    if (vt == GXV_LONG && (n < INT32_MIN || n > INT32_MAX))
        vt = GXV_LONGLONG;
    return gx_vfromi(n, vt);
}

/* A cell as a column of that type gives it: the caller's own */
static GxVar i_value(const i_Cell *c, int32_t type)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    if (c->k == SQLITE_NULL)
        return gx_vnull();
    if (c->k == SQLITE_BLOB)
    {
        GxArray *a = i_anew(GXT_BYTE, 1, 0, c->n);
        if (c->n > 0)
            memcpy(a->data, c->p, (size_t)c->n);
        v.vt = GXV_ARRAY | GXV_BYTE;
        v.u.a = a;
        return v;
    }
    if (c->k == SQLITE_TEXT)
    {
        double d;
        /* (an expression's column has no type: what looks as a date's text does is one) */
        if ((type == D_DATE || (type == D_ANY && c->n == 19 && c->p[4] == '-' && c->p[7] == '-' && c->p[13] == ':')) &&
            i_datefrom((const char *)c->p, (size_t)c->n, &d))
            return gx_vfromd(d, GXV_DATE);
        if (type == D_BOOLEAN)
            return gx_vfromb(c->n > 0 && strchr("tTyY1-", c->p[0]) != NULL);
        v.vt = GXV_STRING;
        v.u.s = c->n > 0 ? gx_snew((const char *)c->p, c->n) : NULL;
        return v;
    }
    switch (type)
    {
    case D_BOOLEAN:
        return gx_vfromb(i_num(c) != 0);
    case D_CURRENCY:
        return gx_vfromi(c->k == SQLITE_INTEGER ? c->i * 10000 : (int64_t)llround(c->d * 10000.0), GXV_CURRENCY);
    case D_SINGLE:
        return gx_vfromd((float)i_num(c), GXV_SINGLE);
    case D_DOUBLE:
        return gx_vfromd(i_num(c), GXV_DOUBLE);
    case D_DATE:
    {
        /* as SQLite's own functions ('auto'): a Julian day, or the seconds since 1970 */
        double d = i_num(c);
        return gx_vfromd(d >= 0 && d < 5373484.5 ? d - 2415018.5 : d / 86400.0 + 25569.0, GXV_DATE);
    }
    default:
        break;
    }
    if (c->k == SQLITE_FLOAT)
        return gx_vfromd(c->d, GXV_DOUBLE);
    return i_whole(c->i, type == D_BYTE ? GXV_BYTE : type == D_INTEGER ? GXV_INTEGER : type == D_BIGINT ? GXV_LONGLONG : GXV_LONG);
}

/*---------------------------------------------------------------------------*/

static void i_droprows(i_Rs *r)
{
    int32_t i;
    for (i = 0; i < r->n; ++i)
        free(r->row[i].v);
    free(r->row);
    r->row = NULL;
    r->n = r->cap = 0;
}

static void i_dropedit(i_Rs *r)
{
    int32_t i;
    for (i = 0; r->edit != NULL && i < r->ncol; ++i)
        gx_vfree(&r->edit[i]);
    free(r->edit);
    free(r->set);
    r->edit = NULL;
    r->set = NULL;
    r->mode = 0;
}

static void i_dropcols(i_Rs *r)
{
    int32_t i;
    for (i = 0; i < r->ncol; ++i)
    {
        free(r->col[i].name);
        free(r->col[i].decl);
        free(r->col[i].table);
        free(r->col[i].origin);
    }
    free(r->col);
    r->col = NULL;
    r->ncol = 0;
}

static void i_dropfind(i_Rs *r)
{
    sqlite3_finalize(r->find);
    r->find = NULL;
    free(r->found);
    r->found = NULL;
}

static void i_shut(i_Rs *r)
{
    i_dropfind(r);
    i_dropedit(r);
    i_droprows(r);
    i_dropcols(r);
    i_pfree(&r->pp);
    free(r->source);
    free(r->sql);
    free(r->table);
    free(r->filter);
    free(r->sort);
    free(r->index);
    free(r->key);
    r->source = r->sql = r->table = r->filter = r->sort = r->index = NULL;
    r->key = NULL;
    r->open = 0;
    gx_ofree((GxObj **)&r->db);
}

static void i_rs_fields(GxObj *o) { i_shut((i_Rs *)o); }

/* A row more, at the end */
static i_Row *i_addrow(i_Rs *r, int64_t id, i_Text *t)
{
    i_Row *w;
    if (r->n == r->cap)
    {
        int32_t cap = r->cap * 2 + 16;
        i_Row *p = i_alloc(sizeof(i_Row) * (size_t)cap);
        if (r->n > 0)
            memcpy(p, r->row, sizeof(i_Row) * (size_t)r->n);
        free(r->row);
        r->row = p;
        r->cap = cap;
    }
    w = &r->row[r->n++];
    w->id = id;
    w->mark = ++r->marks;
    w->v = i_alloc(t->n + 1);
    memcpy(w->v, t->p, t->n);
    t->n = 0;
    return w;
}

/* Its columns from the statement's, from the first'th on */
static void i_columns(i_Rs *r, sqlite3_stmt *st, int first)
{
    int32_t i, n = sqlite3_column_count(st) - first, exprs = 0;
    r->col = i_alloc(sizeof(i_Col) * (size_t)(n + 1));
    r->ncol = n;
    for (i = 0; i < n; ++i)
    {
        i_Col *c = &r->col[i];
        const char *table = sqlite3_column_table_name(st, i + first), *origin = sqlite3_column_origin_name(st, i + first);
        c->name = i_dup(sqlite3_column_name(st, i + first));
        if (origin == NULL && ((c->name[0] >= '0' && c->name[0] <= '9') || strpbrk(c->name, "(*+/|'") != NULL))
        {
            /* (an expression without AS: Jet's name for it) */
            char b[24];
            snprintf(b, sizeof(b), "Expr%d", (int)(1000 + exprs++));
            free(c->name);
            c->name = i_dup(b);
        }
        c->decl = i_dup(sqlite3_column_decltype(st, i + first));
        c->table = table != NULL ? i_dup(table) : NULL;
        c->origin = origin != NULL ? i_dup(origin) : NULL;
        c->type = i_dbtype(c->decl, &c->size);
        c->nocase = 1;
        if (table != NULL && origin != NULL)
        {
            const char *coll = NULL;
            sqlite3_table_column_metadata(r->db->h, NULL, table, origin, NULL, &coll, NULL, NULL, NULL);
            c->nocase = coll != NULL && gx_ieq(coll, "NOCASE");
        }
    }
}

/* Runs its query: its rows (and, the first time, its columns). 0: an error is noted */
static int i_fill(i_Rs *r)
{
    char *with = r->type == 4 || r->type == 8 || r->lock ? NULL : i_withrowid(r->sql);
    sqlite3_stmt *st = NULL;
    i_Text t = {NULL, 0, 0};
    int first = 0, rc;
    if (r->index != NULL && with != NULL)
    {
        i_Text o = {NULL, 0, 0};
        int32_t i;
        i_tputs(&o, with);
        for (i = 0; r->key[i] >= 0; ++i)
        {
            i_tputs(&o, i == 0 ? " ORDER BY " : ", ");
            i_tname(&o, r->col[r->key[i]].name);
        }
        free(with);
        with = o.p;
    }
    if (with != NULL)
    {
        if (i_prep(r->db, with, &st, NULL) != SQLITE_OK || sqlite3_column_table_name(st, 0) == NULL)
        {
            /* (a view's, a table's WITHOUT ROWID) */
            sqlite3_finalize(st);
            st = NULL;
        }
        else
            first = 1;
        free(with);
    }
    if (st == NULL)
        st = i_prepare(r->db, r->sql);
    if (st == NULL)
        return 0;
    if (sqlite3_column_count(st) == 0)
    {
        sqlite3_finalize(st);
        return i_fail(3219, "Invalid operation.");
    }
    if (!i_bindall(r->db, st, &r->pp))
    {
        sqlite3_finalize(st);
        return 0;
    }
    free(r->table);
    r->table = first ? i_dup(sqlite3_column_table_name(st, 0)) : NULL;
    i_dropfind(r);
    i_dropedit(r);
    i_droprows(r);
    i_dropcols(r);
    i_columns(r, st, first);
    while ((rc = sqlite3_step(st)) == SQLITE_ROW)
    {
        int i, n = sqlite3_column_count(st);
        for (i = first; i < n; ++i)
        {
            i_Cell c = i_stcell(st, i);
            i_putcell(&t, &c);
        }
        i_addrow(r, first ? sqlite3_column_int64(st, 0) : 0, &t);
    }
    free(t.p);
    if (rc != SQLITE_DONE)
    {
        i_dberr(r->db->h, r->sql);
        sqlite3_finalize(st);
        return 0;
    }
    sqlite3_finalize(st);
    r->at = r->n > 0 ? 0 : r->n;
    r->gone = 0;
    r->nomatch = 0;
    r->last = 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_letter(char c) { return c >= 'a' && c <= 'z' ? c - 32 : (unsigned char)c; }

/* Cells in SQLite's order: Null, numbers, texts, bytes */
static int i_compare(const i_Cell *a, const i_Cell *b, int nocase)
{
    int ka = a->k == SQLITE_NULL ? 0 : a->k == SQLITE_TEXT ? 2 : a->k == SQLITE_BLOB ? 3 : 1;
    int kb = b->k == SQLITE_NULL ? 0 : b->k == SQLITE_TEXT ? 2 : b->k == SQLITE_BLOB ? 3 : 1;
    int r;
    if (ka != kb)
        return ka < kb ? -1 : 1;
    if (ka == 0)
        return 0;
    if (ka == 1)
    {
        double x, y;
        if (a->k == SQLITE_INTEGER && b->k == SQLITE_INTEGER)
            return a->i < b->i ? -1 : a->i > b->i;
        x = i_num(a);
        y = i_num(b);
        return x < y ? -1 : x > y;
    }
    if (ka == 2 && nocase)
    {
        int32_t i, n = a->n < b->n ? a->n : b->n;
        for (i = 0; i < n; ++i)
        {
            r = i_letter((char)a->p[i]) - i_letter((char)b->p[i]);
            if (r != 0)
                return r;
        }
        return a->n < b->n ? -1 : a->n > b->n;
    }
    r = memcmp(a->n > 0 ? a->p : (const uint8_t *)"", b->n > 0 ? b->p : (const uint8_t *)"", (size_t)(a->n < b->n ? a->n : b->n));
    return r != 0 ? r : a->n < b->n ? -1 : a->n > b->n;
}

/* The column of that name: name, or table.name; -1 none */
static int32_t i_colof(const i_Rs *r, const char *name)
{
    int32_t i;
    const char *dot;
    for (i = 0; i < r->ncol; ++i)
        if (gx_ieq(r->col[i].name, name))
            return i;
    dot = strrchr(name, '.');
    for (i = 0; dot != NULL && i < r->ncol; ++i)
    {
        const i_Col *c = &r->col[i];
        size_t n = (size_t)(dot - name);
        if (c->table != NULL && strlen(c->table) == n && gx_ieq(c->name, dot + 1))
        {
            size_t k = 0;
            while (k < n && i_letter(c->table[k]) == i_letter(name[k]))
                ++k;
            if (k == n)
                return i;
        }
    }
    return -1;
}

static int32_t i_colarg(const i_Rs *r, GxVar v)
{
    int32_t i = -1;
    if (v.vt == GXV_STRING)
    {
        const char *s = gx_cstr(v.u.s);
        size_t n = strlen(s);
        if (n > 2 && s[0] == '[' && s[n - 1] == ']')
        {
            char *t = i_dup(s + 1);
            t[n - 2] = '\0';
            i = i_colof(r, t);
            free(t);
        }
        else
            i = i_colof(r, s);
    }
    else
    {
        int64_t k = gx_v2ll(v);
        if (k >= 0 && k < r->ncol)
            i = (int32_t)k;
    }
    if (i < 0)
        i_raise(3265, "Item not found in this collection.");
    return i;
}

/*---------------------------------------------------------------------------*/

static void i_norow(void) { i_raise(3021, "No current record."); }

static void i_isopen(const i_Rs *r)
{
    if (!r->open)
        i_raise(3420, "Object invalid or no longer set.");
    i_open(r->db);
}

static int i_has(const i_Rs *r) { return !r->gone && r->at >= 0 && r->at < r->n; }

static i_Row *i_row(i_Rs *r)
{
    if (!i_has(r))
        i_norow();
    return &r->row[r->at];
}

/* A column's value: the one being edited, else the current row's */
static GxVar i_get(i_Rs *r, int32_t col)
{
    i_Cell c;
    if (r->mode != 0)
    {
        GxVar v;
        memset(&v, 0, sizeof(v));
        gx_vset(&v, r->edit[col]);
        if (r->mode == 2 && r->set[col] == 0 && v.vt != GXV_NULL && r->col[col].type == D_LONG)
            r->set[col] = 2;        /* (the number the program saw is the one the row gets) */
        return v;
    }
    c = i_cell(i_row(r)->v, col);
    return i_value(&c, r->col[col].type);
}

static void i_bad(void) { i_raise(3421, "Data type conversion error."); }

/* v as a column of that type keeps it, into *to (Empty before): 0 it is none of that type */
static int i_convert(GxVar v, int32_t type, GxVar *to)
{
    double d;
    GxStr s;
    if (v.vt == GXV_NULL || v.vt == GXV_EMPTY)
    {
        *to = v.vt == GXV_NULL ? gx_vnull() : type == D_TEXT || type == D_MEMO ? gx_vfroms(NULL) : gx_vnull();
        return 1;
    }
    if (v.vt == GXV_OBJECT || v.vt == GXV_ERROR || ((v.vt & GXV_ARRAY) != 0 && v.vt != (GXV_ARRAY | GXV_BYTE)))
        return 0;
    if (v.vt == (GXV_ARRAY | GXV_BYTE) || type == D_ANY || type == D_LONGBINARY || type == D_BINARY)
    {
        gx_vset(to, v);
        return 1;
    }
    if (type == D_TEXT || type == D_MEMO || type == D_GUID)
    {
        s = gx_v2s(v);
        *to = gx_vfroms(s);
        gx_sfree(&s);
        return 1;
    }
    if (type == D_DATE)
    {
        if (v.vt == GXV_STRING && !gx_isdate(v.u.s))
            return 0;
        *to = gx_vfromd(gx_v2date(v), GXV_DATE);
        return 1;
    }
    if (v.vt == GXV_STRING && !gx_isnumeric(v.u.s))
    {
        const char *t = gx_cstr(v.u.s);
        if (type != D_BOOLEAN || (!gx_ieq(t, "True") && !gx_ieq(t, "False")))
            return 0;
        *to = gx_vfromb(gx_ieq(t, "True"));
        return 1;
    }
    switch (type)
    {
    case D_BOOLEAN:
        *to = gx_vfromb(gx_v2d(v) != 0);
        return 1;
    case D_CURRENCY:
        *to = gx_vfromi(gx_v2cur(v), GXV_CURRENCY);
        return 1;
    case D_SINGLE:
    case D_DOUBLE:
        *to = gx_vfromd(gx_v2d(v), GXV_DOUBLE);
        return 1;
    default:
        d = gx_v2d(v);
        if (type == D_BYTE ? d < -0.5 || d > 255.5 : type == D_INTEGER ? d < -32768.5 || d > 32767.5 : type == D_LONG ? d < -2147483648.5 || d > 2147483647.5 : 0)
            return 0;
        *to = i_whole(gx_v2ll(v), type == D_BIGINT ? GXV_LONGLONG : GXV_LONG);
        return 1;
    }
}

/* A COUNTER's column: the row's own number */
static int i_iscounter(const i_Rs *r, const i_Col *c)
{
    const char *decl = NULL;
    int notnull = 0, pk = 0, autoinc = 0;
    return c->type == D_LONG && c->table != NULL && c->origin != NULL &&
           sqlite3_table_column_metadata(r->db->h, NULL, c->table, c->origin, &decl, NULL, &notnull, &pk, &autoinc) == SQLITE_OK && pk && decl != NULL &&
           gx_ieq(decl, "INTEGER");
}

static void i_put(i_Rs *r, int32_t col, GxVar v)
{
    i_Col *c = &r->col[col];
    GxVar to;
    memset(&to, 0, sizeof(to));
    if (r->mode == 0)
        i_raise(3020, "Update or CancelUpdate without AddNew or Edit.");
    if (c->origin == NULL || (r->mode == 1 && i_iscounter(r, c)))
        i_raise(3164, "The field cannot be updated.");
    if (!i_convert(v, c->type, &to))
        i_bad();
    if (c->type == D_TEXT && c->size > 0 && to.vt == GXV_STRING && to.u.s != NULL && i_nchars(gx_cstr(to.u.s), to.u.s->len) > c->size)
    {
        gx_vfree(&to);
        i_raise(3163, "The field is too small to accept the amount of data you attempted to add.  Try inserting or pasting less data.");
    }
    gx_vfree(&r->edit[col]);
    r->edit[col] = to;
    r->set[col] = 1;
}

/*---------------------------------------------------------------------------*/

static void i_mayedit(const i_Rs *r)
{
    if (r->type == 4 || r->type == 8)
        i_raise(3251, "Operation is not supported for this type of object.");
    if (r->table == NULL || r->db->readonly)
        i_raise(3027, "Cannot update.  Database or object is read-only.");
}

static void i_begin(i_Rs *r, int mode)
{
    r->edit = i_alloc(sizeof(GxVar) * (size_t)(r->ncol + 1));
    r->set = i_alloc((size_t)r->ncol + 1);
    r->mode = mode;
}

/* AddNew: what the table gives a column that isn't assigned is there to be read */
static void i_addnew(i_Rs *r)
{
    int32_t i;
    i_begin(r, 2);
    for (i = 0; i < r->ncol; ++i)
        r->edit[i] = gx_vnull();
    for (i = 0; i < r->ncol; ++i)
    {
        i_Col *c = &r->col[i];
        i_Text t = {NULL, 0, 0};
        sqlite3_stmt *st = NULL;
        const char *decl = NULL;
        int notnull = 0, pk = 0, autoinc = 0;
        if (c->origin == NULL)
            continue;
        if (sqlite3_table_column_metadata(r->db->h, NULL, r->table, c->origin, &decl, NULL, &notnull, &pk, &autoinc) == SQLITE_OK && pk && decl != NULL &&
            gx_ieq(decl, "INTEGER"))
        {
            i_tputs(&t, "SELECT coalesce(max(_rowid_), 0) + 1 FROM ");
            i_tname(&t, r->table);
            if (autoinc && sqlite3_prepare_v2(r->db->h, "SELECT seq + 1 FROM sqlite_sequence WHERE name = ?1", -1, &st, NULL) == SQLITE_OK)
            {
                sqlite3_bind_text(st, 1, r->table, -1, SQLITE_TRANSIENT);
                if (sqlite3_step(st) != SQLITE_ROW)
                {
                    sqlite3_finalize(st);
                    st = NULL;
                }
            }
        }
        else
        {
            /* (its DEFAULT) */
            if (sqlite3_prepare_v2(r->db->h, "SELECT dflt_value FROM pragma_table_xinfo(?1) WHERE name = ?2 AND dflt_value IS NOT NULL", -1, &st, NULL) == SQLITE_OK)
            {
                sqlite3_bind_text(st, 1, r->table, -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(st, 2, c->origin, -1, SQLITE_TRANSIENT);
                if (sqlite3_step(st) == SQLITE_ROW)
                {
                    i_tputs(&t, "SELECT ");
                    i_tputs(&t, (const char *)sqlite3_column_text(st, 0));
                }
            }
            sqlite3_finalize(st);
            st = NULL;
        }
        if (st == NULL && t.p != NULL && (sqlite3_prepare_v2(r->db->h, t.p, -1, &st, NULL) != SQLITE_OK || sqlite3_step(st) != SQLITE_ROW))
        {
            sqlite3_finalize(st);
            st = NULL;
        }
        if (st != NULL)
        {
            i_Cell v = i_stcell(st, 0);
            r->edit[i] = i_value(&v, c->type);
        }
        else if (c->type == D_BOOLEAN)
        {
            /* (DAO has no Null in one: it is written) */
            r->edit[i] = gx_vfromb(0);
            r->set[i] = 1;
        }
        sqlite3_finalize(st);
        free(t.p);
    }
}

/* A row's values as the table has them now; the columns that are none of its keep what they had. 0 failed */
static int i_reread(i_Rs *r, i_Row *w)
{
    i_Text q = {NULL, 0, 0}, t = {NULL, 0, 0};
    sqlite3_stmt *st;
    int32_t i;
    i_tputs(&q, "SELECT ");
    for (i = 0; i < r->ncol; ++i)
    {
        if (i > 0)
            i_tputs(&q, ", ");
        if (r->col[i].origin != NULL)
            i_tname(&q, r->col[i].origin);
        else
            i_tputs(&q, "NULL");
    }
    i_tputs(&q, " FROM ");
    i_tname(&q, r->table);
    i_tputs(&q, " WHERE _rowid_ = ?1");
    st = i_prepare(r->db, q.p);
    free(q.p);
    if (st == NULL)
        return 0;
    sqlite3_bind_int64(st, 1, w->id);
    if (sqlite3_step(st) == SQLITE_ROW)
    {
        for (i = 0; i < r->ncol; ++i)
        {
            i_Cell c = r->col[i].origin == NULL && w->v != NULL ? i_cell(w->v, i) : i_stcell(st, i);
            i_putcell(&t, &c);
        }
        free(w->v);
        w->v = i_alloc(t.n + 1);
        memcpy(w->v, t.p, t.n);
        free(t.p);
    }
    sqlite3_finalize(st);
    return 1;
}

static int i_update(i_Rs *r)
{
    i_Text q = {NULL, 0, 0};
    sqlite3_stmt *st;
    int32_t i, k = 0;
    int64_t id = 0;
    int rc;
    if (r->mode == 2)
    {
        i_tputs(&q, "INSERT INTO ");
        i_tname(&q, r->table);
        for (i = 0; i < r->ncol; ++i)
            if (r->set[i])
            {
                i_tputs(&q, k++ == 0 ? " (" : ", ");
                i_tname(&q, r->col[i].origin);
            }
        if (k == 0)
            i_tputs(&q, " DEFAULT VALUES");
        for (i = 0; i < k; ++i)
            i_tputs(&q, i == 0 ? ") VALUES (?" : ", ?");
        if (k > 0)
            i_tputs(&q, ")");
    }
    else
    {
        id = i_row(r)->id;
        i_tputs(&q, "UPDATE ");
        i_tname(&q, r->table);
        for (i = 0; i < r->ncol; ++i)
            if (r->set[i])
            {
                i_tputs(&q, k++ == 0 ? " SET " : ", ");
                i_tname(&q, r->col[i].origin);
                i_tputs(&q, " = ?");
            }
        i_tputs(&q, " WHERE _rowid_ = ?");
        if (k == 0)
        {
            free(q.p);
            r->last = r->row[r->at].mark;
            i_dropedit(r);
            return 1;
        }
    }
    st = i_prepare(r->db, q.p);
    if (st == NULL)
    {
        free(q.p);
        return 0;
    }
    for (i = k = 0; i < r->ncol; ++i)
        if (r->set[i])
        {
            rc = i_bind(st, ++k, r->edit[i]);
            if (rc != SQLITE_OK)
                break;
        }
    if (r->mode == 1)
        sqlite3_bind_int64(st, ++k, id);
    rc = sqlite3_step(st);
    if (rc != SQLITE_DONE && rc != SQLITE_ROW)
    {
        i_dberr(r->db->h, q.p);
        sqlite3_finalize(st);
        free(q.p);
        return 0;
    }
    sqlite3_finalize(st);
    free(q.p);
    if (r->mode == 2)
    {
        i_Text t = {NULL, 0, 0};
        i_Cell none = {SQLITE_NULL, 0, 0, NULL, 0};
        i_Row *w;
        int end = r->at >= r->n;
        for (i = 0; i < r->ncol; ++i)
            i_putcell(&t, &none);
        w = i_addrow(r, sqlite3_last_insert_rowid(r->db->h), &t);
        free(t.p);
        r->last = w->mark;
        if (end)
            r->at = r->n; /* (still at the end) */
        i_dropedit(r);
        return i_reread(r, w);
    }
    if (sqlite3_changes(r->db->h) == 0)
        return i_fail(3167, "Record is deleted.");
    for (i = 0; i < r->ncol; ++i)
    {
        /* (the row's own number was changed) */
        const char *decl = NULL;
        int pk = 0;
        if (r->set[i] && sqlite3_table_column_metadata(r->db->h, NULL, r->table, r->col[i].origin, &decl, NULL, NULL, &pk, NULL) == SQLITE_OK && pk && decl != NULL &&
            gx_ieq(decl, "INTEGER") && r->edit[i].vt != GXV_NULL)
            r->row[r->at].id = gx_v2ll(r->edit[i]);
    }
    r->last = r->row[r->at].mark;
    i_dropedit(r);
    return i_reread(r, &r->row[r->at]);
}

static int i_delete(i_Rs *r)
{
    i_Text q = {NULL, 0, 0};
    sqlite3_stmt *st;
    i_Row *w = i_row(r);
    int rc;
    i_tputs(&q, "DELETE FROM ");
    i_tname(&q, r->table);
    i_tputs(&q, " WHERE _rowid_ = ?1");
    st = i_prepare(r->db, q.p);
    if (st == NULL)
    {
        free(q.p);
        return 0;
    }
    sqlite3_bind_int64(st, 1, w->id);
    rc = sqlite3_step(st);
    if (rc != SQLITE_DONE)
        i_dberr(r->db->h, q.p);
    sqlite3_finalize(st);
    free(q.p);
    if (rc != SQLITE_DONE)
        return 0;
    free(w->v);
    memmove(w, w + 1, sizeof(i_Row) * (size_t)(r->n - r->at - 1));
    r->n--;
    r->gone = 1;
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_leave(i_Rs *r) { i_dropedit(r); } /* (moving on drops what was being edited, as DAO's does) */

static void i_move(i_Rs *r, int64_t by)
{
    int64_t to;
    if (by == 0 && !r->gone)
        return;
    if (!r->gone && ((r->at < 0 && by < 0) || (r->at >= r->n && by > 0) || r->n == 0))
        i_norow();
    to = r->at + by;
    if (r->gone && by > 0)
        to--;
    r->gone = 0;
    r->at = to < 0 ? -1 : to > r->n ? r->n : (int32_t)to;
    if (r->n == 0)
        r->at = 0;
}

static void i_forward(const i_Rs *r)
{
    if (r->type == 8)
        i_raise(3219, "Invalid operation.");
}

static GxVar i_mark(int32_t mark)
{
    char b[24];
    GxVar v;
    memset(&v, 0, sizeof(v));
    snprintf(b, sizeof(b), "gx%08x", (unsigned)mark);
    v.vt = GXV_STRING;
    v.u.s = gx_snew(b, (int32_t)strlen(b));
    return v;
}

static int32_t i_marked(const i_Rs *r, GxVar v)
{
    unsigned m;
    int32_t i;
    if (v.vt == GXV_STRING && sscanf(gx_cstr(v.u.s), "gx%8x", &m) == 1)
        for (i = 0; i < r->n; ++i)
            if (r->row[i].mark == (int32_t)m)
                return i;
    i_raise(3159, "Not a valid bookmark.");
}

/*---------------------------------------------------------------------------*/

/* Does the row have what the criteria ask: 1 yes, 0 no, -1 failed */
static int i_matches(i_Rs *r, const char *crit, const i_Row *w)
{
    const uint8_t *p = w->v;
    int32_t i;
    int rc, yes;
    if (r->find == NULL || strcmp(r->found, crit) != 0)
    {
        i_Text q = {NULL, 0, 0};
        char *sql = i_sql(crit, NULL);
        i_dropfind(r);
        i_tputs(&q, "SELECT (");
        i_tputs(&q, sql);
        i_tputs(&q, "\n) FROM (SELECT ");
        free(sql);
        for (i = 0; i < r->ncol; ++i)
        {
            char b[40];
            snprintf(b, sizeof(b), "%s?%d%s AS ", i > 0 ? ", " : "", (int)i + 1, r->col[i].nocase ? " COLLATE NOCASE" : "");
            i_tputs(&q, b);
            i_tname(&q, r->col[i].name);
        }
        i_tputs(&q, ")");
        if (r->table != NULL)
        {
            i_tputs(&q, " AS ");
            i_tname(&q, r->table);
        }
        rc = i_prep(r->db, q.p, &r->find, NULL);
        free(q.p);
        if (rc != SQLITE_OK || r->find == NULL)
        {
            const char *m = sqlite3_errmsg(r->db->h), *name = strstr(m, "no such column: ");
            r->find = NULL;
            if (name != NULL)
                i_fail(3070, "The database engine does not recognize '%s' as a valid field name or expression.", name + 16);
            else
                i_fail(3077, "Syntax error in expression: %s", m);
            return -1;
        }
        r->found = i_dup(crit);
    }
    sqlite3_reset(r->find);
    for (i = 0; i < r->ncol; ++i)
    {
        i_Cell c = i_getcell(&p);
        if (c.k == SQLITE_INTEGER)
            sqlite3_bind_int64(r->find, i + 1, c.i);
        else if (c.k == SQLITE_FLOAT)
            sqlite3_bind_double(r->find, i + 1, c.d);
        else if (c.k == SQLITE_TEXT)
            sqlite3_bind_text(r->find, i + 1, (const char *)c.p, c.n, SQLITE_STATIC);
        else if (c.k == SQLITE_BLOB)
            sqlite3_bind_blob(r->find, i + 1, c.p, c.n, SQLITE_STATIC);
        else
            sqlite3_bind_null(r->find, i + 1);
    }
    rc = sqlite3_step(r->find);
    if (rc != SQLITE_ROW)
    {
        i_dberr(r->db->h, crit);
        return -1;
    }
    yes = sqlite3_column_double(r->find, 0) != 0;
    sqlite3_reset(r->find);
    return yes;
}

/* From from on, by by: the row found is the current one */
static int i_findrow(i_Rs *r, const char *crit, int32_t from, int by)
{
    int32_t i;
    int m = 0;
    if (r->n == 0)
    {
        i_Text t = {NULL, 0, 0};
        i_Cell none = {SQLITE_NULL, 0, 0, NULL, 0};
        i_Row w = {0, 0, NULL};
        /* (its criteria are looked at all the same) */
        for (i = 0; i < r->ncol; ++i)
            i_putcell(&t, &none);
        w.v = (uint8_t *)t.p;
        m = i_matches(r, crit, &w);
        free(t.p);
        i_dropfind(r);
        r->nomatch = 1;
        return m >= 0;
    }
    for (i = from; i >= 0 && i < r->n; i += by)
    {
        m = i_matches(r, crit, &r->row[i]);
        if (m != 0)
            break;
    }
    i_dropfind(r);
    if (m < 0)
        return 0;
    r->nomatch = m == 0;
    if (m > 0)
    {
        r->at = i;
        r->gone = 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Index = name: the columns of one of the table's indexes */
static int i_setindex(i_Rs *r, const char *name)
{
    sqlite3_stmt *st;
    int32_t *key = i_alloc(sizeof(int32_t) * (size_t)(r->ncol + 2)), n = 0;
    st = i_prepare(r->db, "SELECT x.name FROM pragma_index_list(?1) l, pragma_index_info(l.name) x WHERE l.name = ?2 COLLATE NOCASE ORDER BY x.seqno");
    if (st == NULL)
    {
        free(key);
        return 0;
    }
    sqlite3_bind_text(st, 1, r->table, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, name, -1, SQLITE_TRANSIENT);
    while (sqlite3_step(st) == SQLITE_ROW && n <= r->ncol)
        key[n++] = i_colof(r, (const char *)sqlite3_column_text(st, 0));
    sqlite3_finalize(st);
    if (n == 0 && gx_ieq(name, "PrimaryKey"))
    {
        st = i_prepare(r->db, "SELECT name FROM pragma_table_info(?1) WHERE pk > 0 ORDER BY pk");
        if (st == NULL)
        {
            free(key);
            return 0;
        }
        sqlite3_bind_text(st, 1, r->table, -1, SQLITE_TRANSIENT);
        while (sqlite3_step(st) == SQLITE_ROW && n <= r->ncol)
            key[n++] = i_colof(r, (const char *)sqlite3_column_text(st, 0));
        sqlite3_finalize(st);
    }
    key[n] = -1;
    if (n == 0 || key[0] < 0)
    {
        free(key);
        return i_fail(3800, "'%s' is not an index in this table.", name);
    }
    free(r->index);
    free(r->key);
    r->index = i_dup(name);
    r->key = key;
    return i_fill(r);
}

static void i_seek(i_Rs *r, const char *op, int32_t nkeys, const GxVar *keys)
{
    int32_t i, k, by = 1;
    int less = strchr(op, '<') != NULL, more = strchr(op, '>') != NULL, equal = strchr(op, '=') != NULL;
    if (r->index == NULL)
        i_raise(3019, "Operation invalid without a current index.");
    r->nomatch = 1;
    i = 0;
    if (less)
    {
        i = r->n - 1;
        by = -1;
    }
    for (; i >= 0 && i < r->n; i += by)
    {
        int c = 0;
        for (k = 0; k < nkeys && r->key[k] >= 0 && c == 0; ++k)
        {
            i_Cell a = i_cell(r->row[i].v, r->key[k]), b = {SQLITE_NULL, 0, 0, NULL, 0};
            GxVar v;
            char t[40];
            memset(&v, 0, sizeof(v));
            if (!i_convert(keys[k], r->col[r->key[k]].type, &v))
                i_bad();
            if (v.vt == GXV_STRING)
            {
                b.k = SQLITE_TEXT;
                b.p = (const uint8_t *)gx_cstr(v.u.s);
                b.n = v.u.s != NULL ? v.u.s->len : 0;
            }
            else if (v.vt == GXV_DATE)
            {
                i_dbdate(t, sizeof(t), v.u.d);
                b.k = SQLITE_TEXT;
                b.p = (const uint8_t *)t;
                b.n = (int32_t)strlen(t);
            }
            else if (v.vt == GXV_BOOLEAN)
            {
                b.k = SQLITE_INTEGER;
                b.i = v.u.i != 0;
            }
            else if (v.vt != GXV_NULL)
            {
                b.k = SQLITE_FLOAT;
                b.d = gx_v2d(v);
            }
            c = i_compare(&a, &b, r->col[r->key[k]].nocase);
            gx_vfree(&v);
        }
        if ((c == 0 && equal) || (c > 0 && more) || (c < 0 && less))
        {
            r->at = i;
            r->gone = 0;
            r->nomatch = 0;
            return;
        }
    }
}

/*---------------------------------------------------------------------------*/

/* Sort: a column more, [a] DESC, b */
static int i_sortcol(const i_Rs *r, const char **s, int *desc, int32_t *col)
{
    char b[256];
    size_t n = 0;
    const char *p = *s;
    while (*p == ' ' || *p == ',')
        ++p;
    if (*p == '\0')
        return 0;
    if (*p == '[')
    {
        for (++p; *p != '\0' && *p != ']' && n < 255; ++p)
            b[n++] = *p;
        if (*p == ']')
            ++p;
    }
    else
        for (; *p != '\0' && *p != ' ' && *p != ',' && n < 255; ++p)
            b[n++] = *p;
    b[n] = '\0';
    while (*p == ' ')
        ++p;
    *desc = i_letter(p[0]) == 'D';
    while (*p != '\0' && *p != ',')
        ++p;
    *s = p;
    *col = i_colof(r, b);
    return 1;
}

static int i_rowcompare(const i_Rs *r, const i_Row *a, const i_Row *b)
{
    const char *s = r->sort;
    int desc, c;
    int32_t col;
    while (i_sortcol(r, &s, &desc, &col))
    {
        i_Cell x, y;
        if (col < 0)
            continue;
        x = i_cell(a->v, col);
        y = i_cell(b->v, col);
        c = i_compare(&x, &y, r->col[col].nocase);
        if (c != 0)
            return desc ? -c : c;
    }
    return 0;
}

static void i_sortrows(i_Rs *r, i_Row *a, i_Row *t, int32_t n)
{
    int32_t h = n / 2, i = 0, j = h, k = 0;
    if (n < 2)
        return;
    i_sortrows(r, a, t, h);
    i_sortrows(r, a + h, t, n - h);
    while (i < h || j < n)
        t[k++] = j >= n || (i < h && i_rowcompare(r, &a[i], &a[j]) <= 0) ? a[i++] : a[j++];
    memcpy(a, t, sizeof(i_Row) * (size_t)n);
}

/* Another Recordset with its rows: Clone (all), or OpenRecordset (by its Filter and Sort). NULL failed */
static GxObj *i_copy(i_Rs *r, int by)
{
    i_Rs *c = (i_Rs *)gx_onew(&gx_recordset_class);
    int32_t i, n = 0;
    c->db = r->db;
    gx_oref((GxObj *)r->db);
    c->open = 1;
    c->source = i_dup(r->source);
    c->sql = i_dup(r->sql);
    i_pcopy(&c->pp, &r->pp);
    c->type = r->type == 1 && by ? 2 : r->type;
    c->lock = r->lock;
    c->table = r->table != NULL ? i_dup(r->table) : NULL;
    c->col = i_alloc(sizeof(i_Col) * (size_t)(r->ncol + 1));
    c->ncol = r->ncol;
    for (i = 0; i < r->ncol; ++i)
    {
        c->col[i] = r->col[i];
        c->col[i].name = i_dup(r->col[i].name);
        c->col[i].decl = i_dup(r->col[i].decl);
        c->col[i].table = r->col[i].table != NULL ? i_dup(r->col[i].table) : NULL;
        c->col[i].origin = r->col[i].origin != NULL ? i_dup(r->col[i].origin) : NULL;
    }
    c->row = i_alloc(sizeof(i_Row) * (size_t)(r->n + 1));
    c->cap = r->n + 1;
    c->marks = r->marks;
    for (i = 0; i < r->n; ++i)
    {
        const uint8_t *e = r->row[i].v;
        int32_t k;
        size_t size;
        if (by && r->filter != NULL && r->filter[0] != '\0')
        {
            int m = i_matches(r, r->filter, &r->row[i]);
            if (m < 0)
            {
                i_dropfind(r);
                gx_ofree((GxObj **)&c);
                return NULL;
            }
            if (m == 0)
                continue;
        }
        for (k = 0; k < r->ncol; ++k)
            i_getcell(&e);
        size = (size_t)(e - r->row[i].v);
        c->row[n] = r->row[i];
        c->row[n].v = i_alloc(size + 1);
        memcpy(c->row[n].v, r->row[i].v, size);
        c->n = ++n;
    }
    i_dropfind(r);
    if (by && r->sort != NULL && n > 1)
    {
        i_Row *t = i_alloc(sizeof(i_Row) * (size_t)n);
        i_sortrows(r, c->row, t, n);
        free(t);
    }
    c->at = 0;
    return (GxObj *)c;
}

/*---------------------------------------------------------------------------*/

static GxVar i_fieldof(i_Rs *r, int32_t col)
{
    i_Def *f = (i_Def *)gx_onew(&gx_dbfield_class);
    GxVar v;
    memset(&v, 0, sizeof(v));
    gx_oref((GxObj *)r);
    f->rs = (GxObj *)r;
    f->col = col;
    v.vt = GXV_OBJECT;
    v.u.o = f;
    return v;
}

/* GetRows: (column, row) */
static GxVar i_getrows(i_Rs *r, int64_t want)
{
    GxVar v;
    GxArray *a = NULL;
    int32_t bounds[4], i, k, n;
    if (!i_has(r))
        i_norow();
    n = r->n - r->at;
    if (want >= 0 && want < n)
        n = (int32_t)want;
    memset(&v, 0, sizeof(v));
    v.vt = GXV_ARRAY | GXV_VARIANT;
    if (n == 0)
        return v;
    bounds[0] = 0;
    bounds[1] = r->ncol - 1;
    bounds[2] = 0;
    bounds[3] = n - 1;
    gx_adim(&a, GXT_VARIANT, sizeof(GxVar), NULL, 2, bounds);
    a->fixed = 0;
    for (i = 0; i < n; ++i)
    {
        const uint8_t *p = r->row[r->at + i].v;
        for (k = 0; k < r->ncol; ++k)
        {
            i_Cell c = i_getcell(&p);
            int32_t at[2] = {k, i};
            *(GxVar *)gx_ain(a, 2, at) = i_value(&c, r->col[k].type);
        }
    }
    r->at += n;
    v.u.a = a;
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

static void i_keep(char **to, GxVar v)
{
    GxStr s = gx_v2s(v);
    free(*to);
    *to = i_dup(gx_cstr(s));
    gx_sfree(&s);
}

static int i_rs_do(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Rs *r = (i_Rs *)o;
    int call = (kind & GX_METHOD) != 0, get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & (GX_LET | GX_SET)) != 0;
    int wanto = i_wantobj;
    int32_t by = 0, from = 0;
    if (gx_ieq(name, "Close") && call && nargs == 0)
    {
        i_isopen(r);
        i_shut(r);
        return 1;
    }
    if (!r->open || r->db == NULL)
        i_raise(3420, "Object invalid or no longer set.");
    i_open(r->db);
    if (gx_ieq(name, "Item") || (gx_ieq(name, "Fields") && nargs > 0))
    {
        if (get && nargs == 1)
        {
            int32_t c = i_colarg(r, args[0]);
            *result = wanto ? i_fieldof(r, c) : i_get(r, c);
            return 1;
        }
        if (let && nargs == 2)
        {
            i_put(r, i_colarg(r, args[0]), args[1]);
            return 1;
        }
        return 0;
    }
    if (gx_ieq(name, "Fields") && get)
    {
        *result = i_coll(&gx_dbfields_class, 0, o);
        return 1;
    }
    if (nargs == 0 && get)
    {
        if (gx_ieq(name, "EOF"))
            return *result = gx_vfromb(!r->gone && (r->at >= r->n)), 1;
        if (gx_ieq(name, "BOF"))
            return *result = gx_vfromb(!r->gone && (r->at < 0 || (r->n == 0 && r->last == 0))), 1;
        if (gx_ieq(name, "RecordCount"))
            return *result = gx_vfromi(r->n, GXV_LONG), 1;
        if (gx_ieq(name, "NoMatch"))
            return *result = gx_vfromb(r->nomatch != 0), 1;
        if (gx_ieq(name, "EditMode"))
            return *result = gx_vfromi(r->mode, GXV_INTEGER), 1;
        if (gx_ieq(name, "Type"))
            return *result = gx_vfromi(r->type, GXV_INTEGER), 1;
        if (gx_ieq(name, "Updatable"))
            return *result = gx_vfromb(r->table != NULL && !r->db->readonly), 1;
        if (gx_ieq(name, "Bookmarkable") || gx_ieq(name, "Restartable") || gx_ieq(name, "Transactions"))
            return *result = gx_vfromb(1), 1;
        if (gx_ieq(name, "Name"))
            return *result = i_str(r->source), 1;
        if (gx_ieq(name, "AbsolutePosition"))
            return *result = gx_vfromi(i_has(r) ? r->at : -1, GXV_LONG), 1;
        if (gx_ieq(name, "PercentPosition"))
            return *result = gx_vfromd(r->n > 0 ? (float)(100.0 * (r->at < 0 ? 0 : r->at) / r->n) : 0, GXV_SINGLE), 1;
        if (gx_ieq(name, "Bookmark"))
            return *result = i_mark(i_row(r)->mark), 1;
        if (gx_ieq(name, "LastModified"))
        {
            if (r->last == 0)
                i_norow();
            return *result = i_mark(r->last), 1;
        }
        if (gx_ieq(name, "Filter"))
            return *result = i_str(r->filter), 1;
        if (gx_ieq(name, "Sort"))
            return *result = i_str(r->sort), 1;
        if (gx_ieq(name, "Index"))
            return *result = i_str(r->index), 1;
        if (gx_ieq(name, "LockEdits"))
            return *result = gx_vfromb(1), 1;
    }
    if (let && nargs == 1)
    {
        if (gx_ieq(name, "Bookmark"))
        {
            i_forward(r);
            i_leave(r);
            r->at = i_marked(r, args[0]);
            r->gone = 0;
            return 1;
        }
        if (gx_ieq(name, "AbsolutePosition"))
        {
            int64_t k = gx_v2ll(args[0]);
            i_forward(r);
            if (k < 0 || k >= r->n)
                i_raise(3001, "Invalid argument.");
            i_leave(r);
            r->at = (int32_t)k;
            r->gone = 0;
            return 1;
        }
        if (gx_ieq(name, "PercentPosition"))
        {
            double p = gx_v2d(args[0]);
            i_forward(r);
            if (r->n == 0)
                i_norow();
            i_leave(r);
            r->at = p <= 0 ? 0 : p >= 100 ? r->n - 1 : (int32_t)(p * r->n / 100);
            r->gone = 0;
            return 1;
        }
        if (gx_ieq(name, "Filter"))
            return i_keep(&r->filter, args[0]), 1;
        if (gx_ieq(name, "Sort"))
        {
            const char *s;
            int desc;
            int32_t col;
            i_keep(&r->sort, args[0]);
            for (s = r->sort; i_sortcol(r, &s, &desc, &col);)
                if (col < 0)
                    i_raise(3070, "Sort names a field that is not in the Recordset.");
            return 1;
        }
        if (gx_ieq(name, "Index"))
        {
            i_Args a = {0};
            int ok;
            if (r->type != 1 || r->table == NULL)
                i_raise(3251, "Operation is not supported for this type of object.");
            ok = i_setindex(r, gx_cstr(i_argstr(&a, args[0])));
            i_argsdone(&a);
            if (!ok)
                i_dbraise();
            return 1;
        }
        if (gx_ieq(name, "LockEdits"))
            return 1;
    }
    if (!call)
        return 0;
    if (gx_ieq(name, "MoveNext") && nargs == 0)
    {
        i_leave(r);
        i_move(r, 1);
        return 1;
    }
    if (gx_ieq(name, "MovePrevious") && nargs == 0)
    {
        i_forward(r);
        i_leave(r);
        i_move(r, -1);
        return 1;
    }
    if (gx_ieq(name, "MoveFirst") || gx_ieq(name, "MoveLast"))
    {
        int first = gx_ieq(name, "MoveFirst");
        if (r->type == 8 && (!first || r->at > 0))
            i_forward(r);
        if (r->n == 0)
            i_norow();
        i_leave(r);
        r->at = first ? 0 : r->n - 1;
        r->gone = 0;
        return 1;
    }
    if (gx_ieq(name, "Move") && (nargs == 1 || nargs == 2))
    {
        int64_t n = gx_v2ll(args[0]);
        if (n < 0 || nargs == 2)
            i_forward(r);
        i_leave(r);
        if (nargs == 2 && args[1].vt != GXV_ERROR)
        {
            r->at = i_marked(r, args[1]);
            r->gone = 0;
        }
        i_move(r, n);
        return 1;
    }
    if (gx_ieq(name, "FindFirst"))
        by = 1, from = 0;
    else if (gx_ieq(name, "FindLast"))
        by = -1, from = r->n - 1;
    else if (gx_ieq(name, "FindNext"))
        by = 1, from = r->gone ? r->at : r->at + 1;
    else if (gx_ieq(name, "FindPrevious"))
        by = -1, from = r->at - 1;
    if (by != 0 && nargs == 1)
    {
        i_Args a = {0};
        int ok;
        if (r->type == 1 || r->type == 8)
            i_raise(3251, "Operation is not supported for this type of object.");
        i_leave(r);
        ok = i_findrow(r, gx_cstr(i_argstr(&a, args[0])), from, by);
        i_argsdone(&a);
        if (!ok)
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "Seek") && nargs >= 2)
    {
        i_Args a = {0};
        if (r->type != 1)
            i_raise(3251, "Operation is not supported for this type of object.");
        i_leave(r);
        i_seek(r, gx_cstr(i_argstr(&a, args[0])), nargs - 1, args + 1);
        i_argsdone(&a);
        return 1;
    }
    if (gx_ieq(name, "AddNew") && nargs == 0)
    {
        i_mayedit(r);
        i_dropedit(r);
        i_addnew(r);
        return 1;
    }
    if (gx_ieq(name, "Edit") && nargs == 0)
    {
        int32_t i;
        const uint8_t *p;
        i_mayedit(r);
        p = i_row(r)->v;
        i_dropedit(r);
        i_begin(r, 1);
        for (i = 0; i < r->ncol; ++i)
        {
            i_Cell c = i_getcell(&p);
            r->edit[i] = i_value(&c, r->col[i].type);
        }
        return 1;
    }
    if (gx_ieq(name, "Update"))
    {
        if (r->mode == 0)
            i_raise(3020, "Update or CancelUpdate without AddNew or Edit.");
        if (!i_update(r))
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "CancelUpdate"))
    {
        if (r->mode == 0)
            i_raise(3020, "Update or CancelUpdate without AddNew or Edit.");
        i_dropedit(r);
        return 1;
    }
    if (gx_ieq(name, "Delete") && nargs == 0)
    {
        i_mayedit(r);
        i_row(r);
        i_dropedit(r);
        if (!i_delete(r))
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "Requery") && nargs <= 1)
    {
        if (!i_fill(r))
            i_dbraise();
        return 1;
    }
    if (gx_ieq(name, "GetRows") && nargs <= 1)
    {
        *result = i_getrows(r, nargs == 0 || args[0].vt == GXV_ERROR ? 1 : gx_v2ll(args[0]));
        return 1;
    }
    if ((gx_ieq(name, "Clone") && nargs == 0) || (gx_ieq(name, "OpenRecordset") && nargs <= 3))
    {
        GxObj *c = i_copy(r, gx_ieq(name, "OpenRecordset"));
        if (c == NULL)
            i_dbraise();
        if (nargs > 0 && args[0].vt != GXV_ERROR)
            ((i_Rs *)c)->type = (int32_t)gx_v2ll(args[0]);
        result->vt = GXV_OBJECT;
        result->u.o = c;
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) What a call does to the current record, as the Data control's Validate has it (gxrt.h: GxRsWatch); 0 nothing */
static int32_t i_action(const char *name, int32_t kind, int32_t nargs, const GxVar *args)
{
    static const struct
    {
        const char *name;
        int32_t action;
    } t[] = {{"MoveFirst", 1}, {"MovePrevious", 2}, {"MoveNext", 3}, {"MoveLast", 4}, {"AddNew", 5}, {"Update", 6}, {"Delete", 7}, {"FindFirst", 8},
             {"FindLast", 8}, {"FindNext", 8}, {"FindPrevious", 8}, {"Seek", 8}, {"Close", 10}, {"Requery", -1}, {"CancelUpdate", -1}};
    size_t i;
    if ((kind & (GX_LET | GX_SET)) != 0)
        return nargs == 1 && (gx_ieq(name, "Bookmark") || gx_ieq(name, "AbsolutePosition") || gx_ieq(name, "PercentPosition")) ? 9 : 0;
    if ((kind & GX_METHOD) == 0)
        return 0;
    if (gx_ieq(name, "Move") && nargs > 0)
        return nargs > 1 ? 9 : gx_v2ll(args[0]) < 0 ? 2 : 3;
    for (i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
        if (gx_ieq(name, t[i].name))
            return t[i].action;
    return 0;
}

static int i_rs_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const moves[] = {NULL, "MoveFirst", "MovePrevious", "MoveNext", "MoveLast", "AddNew"};
    i_Rs *r = (i_Rs *)o;
    int32_t action, to;
    i_Hold h;
    int done;
    if (r->watch == NULL || !r->open || (action = i_action(name, kind, nargs, args)) == 0)
        return i_rs_do(o, name, kind, nargs, args, result);
    /* (what is called may let it go) */
    i_hold(&h, gx_vfromo(o));
    to = action;
    if (action > 0 && !r->watch->before(r->watchdata, o, &to))
    {
        i_unhold(&h);
        return 1;
    }
    if (to != action && action <= 5 && to >= 1 && to <= 5)
    {
        action = to;
        done = i_rs_do(o, moves[to], GX_METHOD, 0, NULL, result);
    }
    else
        done = i_rs_do(o, name, kind, nargs, args, result);
    if (r->watch != NULL)
        r->watch->after(r->watchdata, o, action);
    i_unhold(&h);
    return done;
}

int gx_rs_do(GxObj *rs, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_wantobj = 0;
    return i_rs_do(rs, name, kind, nargs, args, result);
}

void gx_rs_watch(GxObj *rs, const GxRsWatch *w, void *data)
{
    ((i_Rs *)rs)->watch = w;
    ((i_Rs *)rs)->watchdata = data;
}

int32_t gx_rs_state(GxObj *rs)
{
    const i_Rs *r = (const i_Rs *)rs;
    if (!r->open || r->db == NULL || r->db->h == NULL)
        return 0;
    return GX_RSOPEN | (i_has(r) ? GX_RSROW : 0) | (r->mode == 1 ? GX_RSEDIT : 0) | (r->mode == 2 ? GX_RSADD : 0) |
           (r->table != NULL && !r->db->readonly && r->type != 4 && r->type != 8 ? GX_RSUPDATABLE : 0) | (!r->gone && r->at < 0 ? GX_RSBOF : 0) |
           (!r->gone && r->at >= r->n ? GX_RSEOF : 0) | (r->n > 0 ? GX_RSROWS : 0);
}

int32_t gx_rs_fieldtype(GxObj *rs, const char *name)
{
    int32_t c = i_colof((const i_Rs *)rs, name);
    return c < 0 ? -1 : ((const i_Rs *)rs)->col[c].type;
}

const char *gx_rs_fieldname(GxObj *rs, int32_t i)
{
    const i_Rs *r = (const i_Rs *)rs;
    return i >= 0 && i < r->ncol ? r->col[i].name : NULL;
}

GxObj *gx_rs_database(GxObj *rs)
{
    return gx_oref((GxObj *)((i_Rs *)rs)->db);
}

const GxClass gx_recordset_class = {"Recordset", sizeof(i_Rs), NULL, NULL, i_rs_fields, i_rs_invoke, NULL};

/*---------------------------------------------------------------------------*/

GxObj *i_recordset(i_Db *db, const char *source, int32_t type, int32_t options, const i_Params *pp)
{
    i_Rs *r = (i_Rs *)gx_onew(&gx_recordset_class);
    int32_t table = 0;
    r->db = db;
    gx_oref((GxObj *)db);
    r->open = 1;
    r->source = i_dup(source);
    if (pp != NULL)
        i_pcopy(&r->pp, pp);
    r->sql = i_source(db, source, &r->pp, &table);
    r->type = type == 1 || type == 2 || type == 4 || type == 8 ? type : type == 16 ? 2 : table ? 1 : 2;
    if (type == 1 && !table)
        i_fail(3219, "Invalid operation.");
    r->lock = (options & 4) != 0;       /* (dbReadOnly) */
    if ((type == 1 && !table) || r->sql == NULL || !i_fill(r))
    {
        gx_ofree((GxObj **)&r);
        return NULL;
    }
    return (GxObj *)r;
}

/*---------------------------------------------------------------------------*/

int i_rsfields(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Rs *r = (i_Rs *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0;
    if (!r->open)
        i_raise(3420, "Object invalid or no longer set.");
    if (gx_ieq(name, "Item"))
        return i_rs_invoke((GxObj *)r, name, kind, nargs, args, result);
    if (gx_ieq(name, "Count") && get && nargs == 0)
    {
        *result = gx_vfromi(r->ncol, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "_NewEnum") && get && nargs == 0)
    {
        GxVar *v = i_alloc(sizeof(GxVar) * ((size_t)r->ncol + 1));
        int32_t i;
        for (i = 0; i < r->ncol; ++i)
            v[i] = i_fieldof(r, i);
        result->u.a = gx_varray(r->ncol, v);
        result->vt = GXV_ARRAY | GXV_VARIANT;
        for (i = 0; i < r->ncol; ++i)
            gx_vfree(&v[i]);
        free(v);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static void i_def_fields(GxObj *o)
{
    i_Def *f = (i_Def *)o;
    gx_ofree(&f->rs);
    gx_ofree((GxObj **)&f->db);
    free(f->name);
    free(f->decl);
    free(f->dflt);
    free(f->table);
    f->name = f->decl = f->dflt = f->table = NULL;
}

/* A Recordset's field */
static int i_rsfield(i_Def *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Rs *r = (i_Rs *)f->rs;
    int get = (kind & (GX_GET | GX_METHOD)) != 0;
    i_Col *c;
    i_isopen(r);
    if (f->col >= r->ncol)
        i_raise(3420, "Object invalid or no longer set.");
    c = &r->col[f->col];
    if (gx_ieq(name, "Value"))
    {
        if (get && nargs == 0)
            return *result = i_get(r, f->col), 1;
        if ((kind & (GX_LET | GX_SET)) != 0 && nargs == 1)
            return i_put(r, f->col, args[0]), 1;
        return 0;
    }
    if (gx_ieq(name, "AppendChunk") && nargs == 1)
    {
        GxVar was = i_get(r, f->col), all;
        i_Hold h;
        memset(&all, 0, sizeof(all));
        i_hold(&h, was);
        if (was.vt == GXV_NULL || r->set == NULL || r->set[f->col] != 1)
            i_put(r, f->col, args[0]);
        else if (was.vt == GXV_STRING && args[0].vt == GXV_STRING)
        {
            GxStr s = gx_cat(was.u.s, args[0].u.s);
            all.vt = GXV_STRING;
            all.u.s = s;
            i_put(r, f->col, all);
            gx_vfree(&all);
        }
        else if (was.vt == (GXV_ARRAY | GXV_BYTE) && args[0].vt == was.vt)
        {
            int32_t n = (int32_t)gx_acount(was.u.a), m = (int32_t)gx_acount(args[0].u.a);
            all.vt = was.vt;
            all.u.a = i_anew(GXT_BYTE, 1, 0, n + m);
            if (n > 0)
                memcpy(all.u.a->data, was.u.a->data, (size_t)n);
            if (m > 0)
                memcpy(all.u.a->data + n, args[0].u.a->data, (size_t)m);
            i_put(r, f->col, all);
            gx_vfree(&all);
        }
        else
            i_bad();
        i_unhold(&h);
        return 1;
    }
    if (gx_ieq(name, "GetChunk") && nargs == 2)
    {
        GxVar was = i_get(r, f->col);
        i_Hold h;
        int64_t at, n;
        i_hold(&h, was);
        at = gx_v2ll(args[0]);
        n = gx_v2ll(args[1]);
        if (at < 0 || n < 0)
            i_raise(3001, "Invalid argument.");
        if (was.vt == GXV_STRING)
        {
            result->vt = GXV_STRING;
            result->u.s = gx_mid(was.u.s, (int32_t)at + 1, (int32_t)(n > INT32_MAX ? INT32_MAX : n));
        }
        else if (was.vt == (GXV_ARRAY | GXV_BYTE))
        {
            int64_t all = gx_acount(was.u.a);
            if (at > all)
                at = all;
            if (n > all - at)
                n = all - at;
            result->vt = was.vt;
            result->u.a = i_anew(GXT_BYTE, 1, 0, (int32_t)n);
            if (n > 0)
                memcpy(result->u.a->data, was.u.a->data + at, (size_t)n);
        }
        else
            *result = gx_vnull();
        i_unhold(&h);
        return 1;
    }
    if (!get || nargs != 0)
        return 0;
    if (gx_ieq(name, "Name"))
        return *result = i_str(c->name), 1;
    if (gx_ieq(name, "Type"))
    {
        int32_t t = c->type;
        if (t == D_ANY && r->n > 0)
        {
            /* (an expression's: what it gives) */
            i_Cell v = i_cell(r->row[i_has(r) ? r->at : 0].v, f->col);
            t = v.k == SQLITE_INTEGER ? D_LONG : v.k == SQLITE_FLOAT ? D_DOUBLE : v.k == SQLITE_BLOB ? D_LONGBINARY : D_TEXT;
        }
        return *result = gx_vfromi(t == D_ANY ? D_TEXT : t, GXV_INTEGER), 1;
    }
    if (gx_ieq(name, "Size"))
        return *result = gx_vfromi(c->size, GXV_LONG), 1;
    if (gx_ieq(name, "FieldSize"))
    {
        i_Cell v = i_cell(i_row(r)->v, f->col);
        return *result = gx_vfromi(v.k == SQLITE_TEXT || v.k == SQLITE_BLOB ? v.n : 0, GXV_LONG), 1;
    }
    if (gx_ieq(name, "SourceField"))
        return *result = i_str(c->origin), 1;
    if (gx_ieq(name, "SourceTable"))
        return *result = i_str(c->table), 1;
    if (gx_ieq(name, "OrdinalPosition"))
        return *result = gx_vfromi(f->col, GXV_INTEGER), 1;
    if (gx_ieq(name, "DataUpdatable"))
        return *result = gx_vfromb(r->table != NULL && c->origin != NULL), 1;
    if (gx_ieq(name, "Required") || gx_ieq(name, "Attributes"))
    {
        const char *decl = NULL;
        int notnull = 0, pk = 0, autoinc = 0;
        if (c->table != NULL && c->origin != NULL)
            sqlite3_table_column_metadata(r->db->h, NULL, c->table, c->origin, &decl, NULL, &notnull, &pk, &autoinc);
        if (gx_ieq(name, "Required"))
            return *result = gx_vfromb(notnull != 0), 1;
        return *result = gx_vfromi((c->type == D_TEXT || c->type == D_MEMO || c->type == D_LONGBINARY ? 2 : 1) | (pk && decl != NULL && gx_ieq(decl, "INTEGER") ? 16 : 0) |
                                       (r->table != NULL && c->origin != NULL ? 32 : 0),
                                   GXV_LONG),
               1;
    }
    return 0;
}

static int i_def_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Def *f = (i_Def *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, let = (kind & (GX_LET | GX_SET)) != 0 && nargs == 1;
    if (f->rs != NULL)
        return i_rsfield(f, name, kind, nargs, args, result);
    if (gx_ieq(name, "Name"))
    {
        if (get)
            return *result = i_str(f->name), 1;
        if (let && f->db != NULL)
        {
            i_Text q = {NULL, 0, 0};
            i_Args a = {0};
            const char *to = gx_cstr(i_argstr(&a, args[0]));
            int rc;
            i_open(f->db);
            i_tputs(&q, "ALTER TABLE ");
            i_tname(&q, f->table);
            i_tputs(&q, " RENAME COLUMN ");
            i_tname(&q, f->name);
            i_tputs(&q, " TO ");
            i_tname(&q, to);
            rc = sqlite3_exec(f->db->h, q.p, NULL, NULL, NULL);
            if (rc != SQLITE_OK)
                i_dberr(f->db->h, q.p);
            free(q.p);
            if (rc == SQLITE_OK)
                i_keep(&f->name, args[0]);
            i_argsdone(&a);
            if (rc != SQLITE_OK)
                i_dbraise();
            return 1;
        }
        if (let)
            return i_keep(&f->name, args[0]), 1;
    }
    if (let && f->db != NULL)
        i_raise(3219, "Invalid operation.");     /* (a column of a table that is there stays what it is) */
    if (gx_ieq(name, "Type"))
    {
        if (get)
            return *result = gx_vfromi(f->type == D_ANY ? D_TEXT : f->type, GXV_INTEGER), 1;
        if (let)
            return f->type = (int32_t)gx_v2ll(args[0]), 1;
    }
    if (gx_ieq(name, "Size"))
    {
        if (get)
            return *result = gx_vfromi(f->size, GXV_LONG), 1;
        if (let)
            return f->size = (int32_t)gx_v2ll(args[0]), 1;
    }
    if (gx_ieq(name, "Required"))
    {
        if (get)
            return *result = gx_vfromb(f->required != 0), 1;
        if (let)
            return f->required = gx_v2ll(args[0]) != 0, 1;
    }
    if (gx_ieq(name, "Attributes"))
    {
        if (get)
            return *result = gx_vfromi((f->type == D_TEXT || f->type == D_MEMO || f->type == D_LONGBINARY ? 2 : 1) | (f->autoinc ? 16 : 0), GXV_LONG), 1;
        if (let)
            return f->autoinc = (gx_v2ll(args[0]) & 16) != 0, 1;
    }
    if (gx_ieq(name, "DefaultValue"))
    {
        if (get)
            return *result = i_str(f->dflt), 1;
        if (let)
            return i_keep(&f->dflt, args[0]), 1;
    }
    if (gx_ieq(name, "OrdinalPosition"))
    {
        if (get)
            return *result = gx_vfromi(f->pos, GXV_INTEGER), 1;
        if (let)
            return f->pos = (int32_t)gx_v2ll(args[0]), 1;
    }
    if (gx_ieq(name, "AllowZeroLength"))
    {
        if (get)
            return *result = gx_vfromb(f->type == D_TEXT || f->type == D_MEMO), 1;
        if (let)
            return 1;
    }
    if ((gx_ieq(name, "SourceField") || gx_ieq(name, "SourceTable")) && get)
        return *result = i_str(gx_ieq(name, "SourceField") ? f->name : f->table), 1;
    return 0;
}

const GxClass gx_dbfield_class = {"Field", sizeof(i_Def), NULL, NULL, i_def_fields, i_def_invoke, NULL};

#endif
