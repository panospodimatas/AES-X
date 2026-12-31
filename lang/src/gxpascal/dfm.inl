/*
 * AES-X
 * gxPascal: Delphi's form files (.dfm), as read for the importer
 */

#ifndef DFM_INL
#define DFM_INL

#include <stddef.h>
#include <stdint.h>

/* Text being made */
typedef struct _dbuf_t DBuf;
struct _dbuf_t
{
    char *p;
    size_t len;
    size_t cap;
};

void dbuf_addn(DBuf *b, const char *s, size_t n);

void dbuf_add(DBuf *b, const char *s);

void dbuf_printf(DBuf *b, const char *fmt, ...);

void dbuf_free(DBuf *b);

/* A '\0'-ended copy of what it has (an empty text for none) */
char *dbuf_take(DBuf *b);

/* ANSI bytes into UTF-8 (malloc'd), as the importer's caller gives */
typedef char *(*FPtr_dfm_decode)(const char *bytes, uint32_t size);

/* A property's value */
typedef enum _dvk_t
{
    DV_INT,
    DV_FLOAT,
    DV_STR,   /* s: UTF-8 */
    DV_IDENT, /* s: True, alClient, clRed ... */
    DV_SET,   /* items: DV_IDENTs */
    DV_LIST,  /* items: values */
    DV_BIN,   /* n bytes in s */
    DV_COLL,  /* coll: the items, each an object with no name of its own */
    DV_NIL
} dvk_t;

typedef struct _dval_t DVal;
typedef struct _dobj_t DObj;

struct _dval_t
{
    dvk_t k;
    int64_t i;
    double f;
    char *s;
    int n;
    DVal **items;
    int nitems;
    DObj **coll;
    int ncoll;
};

typedef struct _dprop_t DProp;
struct _dprop_t
{
    char *name; /* Font.Style */
    DVal *v;
};

/* object Name: TClass ... end (inherited, inline: the same with the flag) */
struct _dobj_t
{
    char *name;
    char *cls;
    int inherited;
    int isinline;
    int place;              /* its place among its parent's + 1 ("[2]", an inherited form's), 0 none */
    int isframe;            /* (dfmimport) its class is a frame's of the project's */
    DProp *props;
    int nprops;
    int cprops;
    DObj **kids;
    int nkids;
    int ckids;
};

/* The form in a .dfm (text or binary), NULL and *error when it cannot be read */
DObj *dfm_read(const char *data, uint32_t size, FPtr_dfm_decode decode, char **error);

void dfm_free(DObj *o);

/* A property by name (case aside), NULL for none */
const DVal *dfm_prop(const DObj *o, const char *name);

/* As text: a string's or an identifier's (NULL for others) */
const char *dfm_str(const DObj *o, const char *name);

/* As a number: an integer's (a float's rounded), else def */
int64_t dfm_int(const DObj *o, const char *name, int64_t def);

/* True for the identifier True, false for False, else def */
int dfm_bool(const DObj *o, const char *name, int def);

/* Whether the set has the identifier */
int dfm_inset(const DObj *o, const char *name, const char *ident);

int dfm_eq(const char *a, const char *b);

char *dfm_strdup(const char *s);

/* Windows-1252 into UTF-8 (malloc'd): the decoder when none is given */
char *dfm_cp1252(const char *bytes, uint32_t size);

#endif
