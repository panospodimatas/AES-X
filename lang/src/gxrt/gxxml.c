/*
 * AES-X
 * gxrt: XML (A13 V6), as MSXML's DOMDocument: Load, LoadXML, Save, the nodes and their lists, selectNodes (XPath 1.0,
 * gxxpath.c). Tested against Windows' own (MSXML 6).
 *
 * The nodes live in a heap, which goes when the program has no object of it any more: a node taken out of its
 * document stays good. An object (i_Dom) is made when the program asks for a node, and the node knows it, so that Is
 * works. A node moved to another document brings its whole heap along. White space that the parser leaves out
 * (preserveWhiteSpace False) is remembered in the nodes around it: Xml and Save put a line's end there.
 *
 * Not there: DTDs (a DOCTYPE is kept, not read: its entities are unknown), schemas, XSLT, events.
 */

#include "gxxml.inl"
#include "gxrt.inl"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct i_block_s
{
    struct i_block_s *next;
    size_t used;
    size_t size;
    double data[1];
} i_Block;

typedef struct
{
    i_Block *blocks; /* the newest first */
    i_Doc *docs;     /* the documents whose nodes are here */
    int32_t refs;    /* the program's objects of them */
} i_Heap;

typedef struct
{
    int32_t code;
    int32_t line;
    int32_t linepos;
    int32_t filepos;
    char *reason;
    char *src;
} i_Fault;

struct i_doc_s
{
    i_Node node;
    i_Heap *heap;
    i_Doc *nextdoc;
    int preserve;
    int async;
    int validate;
    int resolve;
    char *namespaces; /* SelectionNamespaces */
    char *url;
    i_Fault fault;
};

typedef struct
{
    GxObj base;
    i_Node *n;
} i_Dom;

enum
{
    L_CHILDREN,
    L_ATTRS,
    L_FIXED
};

typedef struct
{
    GxObj base;
    int kind;
    int32_t pos;
    i_Node *of;
    i_Node **v;
    int32_t n;
} i_List;

typedef struct
{
    GxObj base;
    i_Fault f;
    char *url;
} i_ErrObj;

static const char i_XMLNS[] = "http://www.w3.org/2000/xmlns/";

/* MSXML's numbers of what it raises: COM's E_FAIL, and VB6's own 5 for E_INVALIDARG */
#define i_EFAIL (-2147467259)

/*---------------------------------------------------------------------------*/
/* The heap */

static void *i_hget(i_Heap *h, size_t size)
{
    i_Block *b = h->blocks;
    void *r;
    size = (size + 7) & ~(size_t)7;
    if (b == NULL || b->size - b->used < size)
    {
        size_t room = b == NULL ? 1000 : b->size < 60000 ? b->size * 2 : b->size;
        if (room < size)
            room = size;
        b = i_alloc(offsetof(i_Block, data) + room);
        b->next = h->blocks;
        b->used = 0;
        b->size = room;
        h->blocks = b;
    }
    r = (char *)b->data + b->used;
    b->used += size;
    return memset(r, 0, size);
}

static char *i_dup(const char *s, size_t n)
{
    char *r = i_alloc(n + 1);
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

static char *i_hdup(i_Doc *d, const char *s, size_t n)
{
    char *r = i_hget(d->heap, n + 1);
    memcpy(r, s, n);
    return r;
}

static void i_nofault(i_Fault *f)
{
    free(f->reason);
    free(f->src);
    memset(f, 0, sizeof(*f));
}

static void i_unref(i_Doc *d)
{
    i_Heap *h = d->heap;
    i_Block *b, *next;
    if (--h->refs > 0)
        return;
    for (d = h->docs; d != NULL; d = d->nextdoc)
    {
        free(d->namespaces);
        free(d->url);
        i_nofault(&d->fault);
    }
    for (b = h->blocks; b != NULL; b = next)
    {
        next = b->next;
        free(b);
    }
    free(h);
}

/* What was from's heap is to's: a node goes from one document to another */
static void i_merge(i_Doc *to, i_Doc *from)
{
    i_Heap *a = to->heap, *b = from->heap;
    i_Block *l;
    i_Doc *d;
    if (a == b)
        return;
    for (l = b->blocks; l->next != NULL; l = l->next)
        ;
    /* (a's newest block stays the first: it has room) */
    l->next = a->blocks->next;
    a->blocks->next = b->blocks;
    for (d = b->docs;; d = d->nextdoc)
    {
        d->heap = a;
        if (d->nextdoc == NULL)
            break;
    }
    d->nextdoc = a->docs;
    a->docs = b->docs;
    a->refs += b->refs;
    free(b);
}

/*---------------------------------------------------------------------------*/
/* The program's objects */

static const GxClass *i_class(const i_Node *n);

static GxObj *i_wrap(i_Node *n)
{
    i_Dom *o;
    if (n == NULL)
        return NULL;
    if (n->obj != NULL)
        return gx_oref(n->obj);
    if (n->type == i_DOCUMENT)
    {
        /* (its class's init makes a document of its own) */
        o = i_alloc(sizeof(*o));
        o->base.ref = 1;
        o->base.cls = &gx_domdocument_class;
        i_live++;
    }
    else
        o = (i_Dom *)gx_onew(i_class(n));
    o->n = n;
    n->obj = &o->base;
    n->doc->heap->refs++;
    return &o->base;
}

static void i_dom_fields(GxObj *o)
{
    i_Dom *d = (i_Dom *)o;
    if (d->n != NULL)
    {
        d->n->obj = NULL;
        i_unref(d->n->doc);
    }
}

/* New DOMDocument */
static void i_doc_init(GxObj *o)
{
    i_Heap *h = i_alloc(sizeof(*h));
    i_Doc *d;
    d = i_hget(h, sizeof(*d));
    d->node.type = i_DOCUMENT;
    d->node.name = "#document";
    d->node.ns = "";
    d->node.doc = d;
    d->node.obj = o;
    d->heap = h;
    d->async = d->validate = 1;
    h->docs = d;
    h->refs = 1;
    ((i_Dom *)o)->n = &d->node;
}

/*---------------------------------------------------------------------------*/

static GxObj *i_list(int kind, i_Node *of, i_Node **v, int32_t n)
{
    i_List *l = (i_List *)gx_onew(kind == L_ATTRS ? &gx_domnamednodemap_class : kind == L_FIXED ? &gx_domselection_class : &gx_domnodelist_class);
    l->kind = kind;
    l->of = of;
    l->v = v;
    l->n = n;
    of->doc->heap->refs++;
    return &l->base;
}

static void i_list_fields(GxObj *o)
{
    i_List *l = (i_List *)o;
    free(l->v);
    i_unref(l->of->doc);
}

static void i_err_fields(GxObj *o)
{
    i_ErrObj *e = (i_ErrObj *)o;
    i_nofault(&e->f);
    free(e->url);
}

/*---------------------------------------------------------------------------*/
/* Nodes */

const char *i_xml_base(const char *name)
{
    const char *p = strchr(name, ':');
    return p != NULL ? p + 1 : name;
}

int i_xml_isns(const char *name)
{
    return strncmp(name, "xmlns", 5) == 0 && (name[5] == '\0' || name[5] == ':');
}

i_Node *i_xml_walk(const i_Node *top, i_Node *n)
{
    if (n->first != NULL)
        return n->first;
    while (n != top)
    {
        if (n->next != NULL)
            return n->next;
        n = n->up;
    }
    return NULL;
}

static i_Node *i_node(i_Doc *d, int type, const char *name, size_t len)
{
    i_Node *n = i_hget(d->heap, sizeof(*n));
    n->type = (uint8_t)type;
    n->doc = d;
    n->ns = "";
    n->value = "";
    n->name = type == i_TEXT ? "#text" : type == i_CDATA ? "#cdata-section" : type == i_COMMENT ? "#comment" :
              type == i_FRAGMENT ? "#document-fragment" : i_hdup(d, name, len);
    return n;
}

static void i_setvalue(i_Node *n, const char *s, size_t len)
{
    /* (a namespace's: nodes point to it, theirs stays as it was) */
    if (len > (size_t)n->cap || (n->type == i_ATTRIBUTE && i_xml_isns(n->name)))
    {
        /* (what it had stays in the heap: twice the room, so that a loop does not fill it) */
        size_t cap = n->cap > 0 ? len * 2 : len;
        n->value = i_hget(n->doc->heap, cap + 1);
        n->cap = (int32_t)cap;
    }
    if (n->cap > 0)
    {
        memmove((char *)n->value, s, len);
        ((char *)n->value)[len] = '\0';
    }
    n->len = (int32_t)len;
}

/* n between prev (NULL: first) and what follows it, among up's children */
static void i_link(i_Node *up, i_Node *prev, i_Node *n)
{
    n->up = up;
    n->prev = prev;
    n->next = prev != NULL ? prev->next : up->first;
    if (n->next != NULL)
        n->next->prev = n;
    else
        up->last = n;
    if (prev != NULL)
        prev->next = n;
    else
        up->first = n;
}

static void i_unlink(i_Node *n)
{
    i_Node *up = n->up;
    if (up == NULL)
        return;
    if (n->type == i_ATTRIBUTE)
    {
        if (n->prev != NULL)
            n->prev->next = n->next;
        else
            up->attr = n->next;
        if (n->next != NULL)
            n->next->prev = n->prev;
    }
    else
    {
        if (n->prev != NULL)
            n->prev->next = n->next;
        else
            up->first = n->next;
        if (n->next != NULL)
            n->next->prev = n->prev;
        else
            up->last = n->prev;
    }
    n->up = n->prev = n->next = NULL;
}

static i_Node *i_attr(const i_Node *e, const char *name)
{
    i_Node *a;
    for (a = e->attr; a != NULL && strcmp(a->name, name) != 0; a = a->next)
        ;
    return a;
}

static void i_linkattr(i_Node *e, i_Node *a)
{
    i_Node *l = e->attr;
    a->up = e;
    a->next = NULL;
    a->prev = NULL;
    if (l == NULL)
    {
        e->attr = a;
        return;
    }
    while (l->next != NULL)
        l = l->next;
    l->next = a;
    a->prev = l;
}

static int i_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* A namespace's name with its blanks as MSXML has them: none at the ends, one between words */
static const char *i_uri(const i_Node *a)
{
    const char *s = a->value;
    char *t, *p;
    for (; *s != '\0'; ++s)
        if (i_blank(*s) && (s == a->value || i_blank(s[1]) || s[1] == '\0' || *s != ' '))
            break;
    if (*s == '\0')
        return a->value;
    t = p = i_hget(a->doc->heap, (size_t)a->len + 1);
    for (s = a->value; *s != '\0'; ++s)
    {
        if (!i_blank(*s))
            *p++ = *s;
        else if (p > t && p[-1] != ' ')
            *p++ = ' ';
    }
    if (p > t && p[-1] == ' ')
        --p;
    *p = '\0';
    return t;
}

/* The namespace that prefix (n bytes, 0 the default one) stands for at e, by the xmlns attributes; NULL: none */
static const char *i_lookup(const i_Node *e, const char *prefix, size_t n)
{
    if (n == 3 && memcmp(prefix, "xml", 3) == 0)
        return "http://www.w3.org/XML/1998/namespace";
    if (n == 5 && memcmp(prefix, "xmlns", 5) == 0)
        return i_XMLNS;
    for (; e != NULL; e = e->up)
    {
        const i_Node *a;
        for (a = e->attr; a != NULL; a = a->next)
        {
            if (i_xml_isns(a->name) && (n == 0 ? a->name[5] == '\0' : a->name[5] == ':' && strlen(a->name + 6) == n && memcmp(a->name + 6, prefix, n) == 0))
                return i_uri(a);
        }
    }
    return NULL;
}

static i_Node *i_element(const i_Node *doc)
{
    i_Node *n;
    for (n = doc->first; n != NULL && n->type != i_ELEMENT; n = n->next)
        ;
    return n;
}

static size_t i_prefixlen(const char *name)
{
    const char *p = strchr(name, ':');
    return p != NULL ? (size_t)(p - name) : 0;
}

/*---------------------------------------------------------------------------*/

static int i_namestart(uint32_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == ':' || (c >= 0xC0 && c != 0xD7 && c != 0xF7 && c < 0x300) ||
           (c >= 0x370 && c != 0x37E && c < 0x2000) || (c >= 0x200C && c <= 0x200D) || (c >= 0x2070 && c <= 0x218F) || (c >= 0x2C00 && c <= 0x2FEF) ||
           (c >= 0x3001 && c <= 0xD7FF) || (c >= 0xF900 && c <= 0xFDCF) || (c >= 0xFDF0 && c < 0xFFFD) || (c >= 0x10000 && c <= 0xEFFFF);
}

static int i_namechar(uint32_t c)
{
    return i_namestart(c) || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == 0xB7 || (c >= 0x300 && c < 0x370) || (c >= 0x203F && c <= 0x2040);
}

/* A character that XML has at all */
static int i_xmlchar(uint32_t c)
{
    return c >= 0x20 ? c != 0xFFFE && c != 0xFFFF && c <= 0x10FFFF : c == '\t' || c == '\n' || c == '\r';
}

static size_t i_namelen(const char *p, const char *end)
{
    const char *s = p;
    uint32_t c;
    int n;
    if (p >= end)
        return 0;
    n = i_decode(p, &c);
    if (!i_namestart(c))
        return 0;
    for (p += n; p < end; p += n)
    {
        n = i_decode(p, &c);
        if (!i_namechar(c))
            break;
    }
    return (size_t)(p - s);
}

static const char *i_typename(int type)
{
    static const char *const names[] = {"",           "element", "attribute", "text",         "cdatasection",    "entityreference", "entity", "processinginstruction",
                                        "comment",    "document", "documenttype", "documentfragment"};
    return names[type];
}

static GX_NORETURN void i_wrongtype(const i_Node *n)
{
    char t[30];
    const char *s = i_typename(n->type);
    size_t i;
    for (i = 0; s[i] != '\0'; ++i)
        t[i] = (char)(s[i] - 32);
    t[i] = '\0';
    i_errf(5, "This operation can not be performed with a node of type %s.", t);
}

/* What a node's name must be: raises */
static void i_checkname(GxStr s, const char *what)
{
    const char *p = gx_cstr(s), *end = p + (s != NULL ? s->len : 0);
    size_t n = i_namelen(p, end);
    if (p == end)
        i_errf(i_EFAIL, "To create nodes of type '%s', a valid name must be specified.", what);
    if (n != (size_t)(end - p))
    {
        uint32_t c;
        char t[5] = "";
        i_decode(p + n, &c);
        t[i_encode(c, t)] = '\0';
        i_errf(i_EFAIL, "This name may not %s the '%s' character: %.100s", n == 0 ? "begin with" : "contain", t, p);
    }
}

static void i_checktext(GxStr s)
{
    const char *p = gx_cstr(s), *end = p + (s != NULL ? s->len : 0);
    while (p < end)
    {
        uint32_t c;
        p += i_decode(p, &c);
        if (!i_xmlchar(c))
            i_errf(i_EFAIL, "An invalid character was found in text content.");
    }
}

/*---------------------------------------------------------------------------*/
/* The parser */

typedef struct
{
    const char *start;
    const char *p;
    const char *end;
    i_Doc *doc;
    char *b; /* text being put together */
    size_t n;
    size_t cap;
    int32_t code;
    const char *at;
    char reason[200];
} i_In;

static int i_bad(i_In *in, const char *at, int32_t code, const char *fmt, ...)
{
    va_list ap;
    if (in->code == 0)
    {
        in->code = (int32_t)0xC00C0000 | code;
        in->at = at;
        va_start(ap, fmt);
        vsnprintf(in->reason, sizeof(in->reason), fmt, ap);
        va_end(ap);
    }
    return 0;
}

static void i_grow(i_In *in, size_t more)
{
    if (in->n + more > in->cap)
    {
        in->cap = (in->n + more) * 2 + 100;
        in->b = realloc(in->b, in->cap);
        if (in->b == NULL)
            gx_err(7);
    }
}

static void i_addc(i_In *in, uint32_t c)
{
    i_grow(in, 4);
    in->n += (size_t)i_encode(c, in->b + in->n);
}

static void i_skip(i_In *in)
{
    while (in->p < in->end && i_blank(*in->p))
        ++in->p;
}

static int i_starts(const i_In *in, const char *s)
{
    size_t n = strlen(s);
    return (size_t)(in->end - in->p) >= n && memcmp(in->p, s, n) == 0;
}

/* A character at p, as it is, into the text; a line's end is \n */
static int i_char(i_In *in)
{
    uint32_t c;
    int n = i_decode(in->p, &c);
    if (!i_xmlchar(c) || (c == 0xFFFD && n == 1))
        return i_bad(in, in->p, 0xE508, "An invalid character was found in text content.");
    in->p += n;
    if (c == '\r')
    {
        if (in->p < in->end && *in->p == '\n')
            ++in->p;
        c = '\n';
    }
    i_addc(in, c);
    return 1;
}

/* &name; or &#n; at p */
static int i_entity(i_In *in)
{
    static const struct
    {
        const char *name;
        char c;
    } ents[] = {{"lt", '<'}, {"gt", '>'}, {"amp", '&'}, {"quot", '"'}, {"apos", '\''}, {NULL, 0}};
    const char *s = in->p + 1;
    size_t n;
    int i;
    if (s < in->end && *s == '#')
    {
        uint32_t c = 0;
        int hex = s + 1 < in->end && s[1] == 'x', digits = 0;
        for (s += 1 + hex; s < in->end; ++s, ++digits)
        {
            int v = *s >= '0' && *s <= '9' ? *s - '0' : hex && (*s | 32) >= 'a' && (*s | 32) <= 'f' ? (*s | 32) - 'a' + 10 : -1;
            if (v < 0)
                break;
            if (c < 0x200000)
                c = c * (hex ? 16 : 10) + (uint32_t)v;
        }
        if (digits == 0 || !i_xmlchar(c) || (c >= 0xD800 && c <= 0xDFFF))
            return i_bad(in, s, 0xE51F, "Invalid unicode character.");
        if (s >= in->end || *s != ';')
            return i_bad(in, s, 0xE50E, "An invalid character was found inside an entity reference.");
        i_addc(in, c);
        in->p = s + 1;
        return 1;
    }
    n = i_namelen(s, in->end);
    if (n == 0)
        return i_bad(in, s, 0xE504, "A name was started with an invalid character.");
    if (s + n >= in->end || s[n] != ';')
        return i_bad(in, s + n, 0xE50D, "A semi colon character was expected.");
    for (i = 0; ents[i].name != NULL; ++i)
    {
        if (strlen(ents[i].name) == n && memcmp(ents[i].name, s, n) == 0)
        {
            i_addc(in, (uint32_t)ents[i].c);
            in->p = s + n + 1;
            return 1;
        }
    }
    return i_bad(in, s, 0xE002, "Reference to undefined entity '%.*s'.", (int)(n < 100 ? n : 100), s);
}

/*---------------------------------------------------------------------------*/

/* The name at p, passed over; NULL: none (a fault) */
static const char *i_name(i_In *in, size_t *n)
{
    const char *s = in->p, *colon;
    uint32_t c;
    *n = i_namelen(s, in->end);
    if (*n == 0 || *s == ':')
    {
        if (s >= in->end && s[-1] != '/')
            i_bad(in, s, 0xE55E, "Element was not closed.");
        else
            i_bad(in, s, 0xE504, "A name was started with an invalid character.");
        return NULL;
    }
    in->p += *n;
    colon = memchr(s, ':', *n);
    if (colon != NULL)
    {
        /* (what follows the prefix is a name too) */
        c = 0;
        if (colon + 1 < s + *n)
            i_decode(colon + 1, &c);
        if (c == ':' || !i_namestart(c))
        {
            i_bad(in, in->p, 0xE505, "A name contained an invalid character.");
            return NULL;
        }
    }
    return s;
}

/* name = "value" at p; the value in in->b */
static int i_attvalue(i_In *in)
{
    const char *from;
    char q;
    i_skip(in);
    if (in->p >= in->end || *in->p != '=')
        return i_bad(in, in->p, 0xE505, "A name contained an invalid character.");
    ++in->p;
    i_skip(in);
    if (in->p >= in->end || (*in->p != '"' && *in->p != '\''))
        return i_bad(in, in->p, 0xE502, "A string literal was expected, but no opening quote character was found.");
    q = *in->p++;
    from = in->p;
    in->n = 0;
    while (in->p < in->end && *in->p != q)
    {
        if (*in->p == '<')
            return i_bad(in, in->p, 0xE506, "The character '<' cannot be used in an attribute value.");
        if (*in->p == '&' ? !i_entity(in) : !i_char(in))
            return 0;
    }
    if (in->p >= in->end)
        return i_bad(in, from, 0xE560, "A string literal was not closed.");
    ++in->p;
    return 1;
}

/* A start tag, p after its '<': the element, linked into up; *open: its children follow */
/* A tag's or an attribute's name: one colon at most */
static const char *i_qname(i_In *in, size_t *n)
{
    const char *name = i_name(in, n), *c;
    if (name == NULL || (c = memchr(name, ':', *n)) == NULL)
        return name;
    ++c;
    c = memchr(c, ':', (size_t)(name + *n - c));
    if (c == NULL)
        return name;
    i_bad(in, c, 0xE51C, "Multiple colons are not allowed in a name.");
    return NULL;
}

static int i_reserved(i_In *in, const char *at)
{
    return i_bad(in, at, 0xE568, "Prefixes 'xml' and 'xmlns' are reserved for use by XML.");
}

static i_Node *i_starttag(i_In *in, i_Node *up, int *open)
{
    size_t n;
    const char *name = i_qname(in, &n);
    i_Node *e, *a;
    *open = 0;
    if (name == NULL)
        return NULL;
    e = i_node(in->doc, i_ELEMENT, name, n);
    i_link(up, up->last, e);
    for (;;)
    {
        const char *from = in->p;
        i_skip(in);
        if (in->p >= in->end)
        {
            i_bad(in, name, 0xE55E, "Element was not closed.");
            return NULL;
        }
        if (*in->p == '>' || i_starts(in, "/>"))
            break;
        if (*in->p == '/')
        {
            i_bad(in, in->p + 1, 0xE513, "White space is not allowed at this location.");
            return NULL;
        }
        if (from == in->p)
        {
            i_bad(in, in->p, 0xE509, "Required white space was missing.");
            return NULL;
        }
        name = i_qname(in, &n);
        if (name == NULL || !i_attvalue(in))
            return NULL;
        if (n == 11 && memcmp(name, "xmlns:xmlns", 11) == 0)
        {
            i_reserved(in, name);
            return NULL;
        }
        a = i_node(in->doc, i_ATTRIBUTE, name, n);
        a->order = i_attr(e, a->name) != NULL; /* (there twice: told once the whole tag is read) */
        i_linkattr(e, a);
        i_setvalue(a, in->b != NULL ? in->b : "", in->n);
    }
    *open = *in->p == '>';
    in->p += *open ? 1 : 2;
    for (a = e->attr; a != NULL; a = a->next)
    {
        size_t k = i_prefixlen(a->name);
        const char *ns = k > 0 ? i_lookup(e, a->name, k) : i_xml_isns(a->name) ? i_XMLNS : "";
        if (a->order != 0)
        {
            i_bad(in, in->p, 0xE554, "Duplicate attribute.");
            return NULL;
        }
        if (ns == NULL)
        {
            i_bad(in, in->p, 0xE01D, "Reference to undeclared namespace prefix: '%.*s'.", (int)(k < 100 ? k : 100), a->name);
            return NULL;
        }
        if (strncmp(a->name, "xmlns:", 6) == 0 && *i_uri(a) == '\0')
        {
            i_bad(in, in->p, 0xE027, "Only a default namespace can have an empty URI.");
            return NULL;
        }
        a->ns = ns;
    }
    n = i_prefixlen(e->name);
    if ((n == 3 && memcmp(e->name, "xml", 3) == 0) || (n == 5 && memcmp(e->name, "xmlns", 5) == 0))
    {
        i_reserved(in, in->p);
        return NULL;
    }
    e->ns = i_lookup(e, e->name, n);
    if (e->ns == NULL)
    {
        e->ns = "";
        if (n > 0)
        {
            i_bad(in, in->p, 0xE01D, "Reference to undeclared namespace prefix: '%.*s'.", (int)(n < 100 ? n : 100), e->name);
            return NULL;
        }
    }
    return e;
}

/*---------------------------------------------------------------------------*/

/* Up to end (its length passed over too), as text; a line's end is \n */
static int i_upto(i_In *in, const char *end, int32_t code, const char *why)
{
    const char *from = in->p;
    in->n = 0;
    while (in->p < in->end && !i_starts(in, end))
        if (!i_char(in))
            return 0;
    if (in->p >= in->end)
        return i_bad(in, from, code, "%s", why);
    in->p += strlen(end);
    return 1;
}

static i_Node *i_addtext(i_In *in, i_Node *up, int type, const char *name, size_t n)
{
    i_Node *t = i_node(in->doc, type, name, n);
    i_setvalue(t, in->b != NULL ? in->b : "", in->n);
    i_link(up, up->last, t);
    return t;
}

/* <!-- -->, <?pi ?>, <!DOCTYPE>: p at its '<' */
static int i_misc(i_In *in, i_Node *up)
{
    const char *name, *s;
    size_t n;
    if (i_starts(in, "<!--"))
    {
        in->p += 4;
        s = in->p;
        in->n = 0;
        while (in->p < in->end && !i_starts(in, "--"))
            if (!i_char(in))
                return 0;
        if (in->p >= in->end)
            return i_bad(in, s, 0xE561, "A comment was not closed.");
        in->p += 2;
        if (in->p >= in->end || *in->p != '>')
            return i_bad(in, in->p, 0xE503, "Incorrect syntax was used in a comment.");
        ++in->p;
        i_addtext(in, up, i_COMMENT, NULL, 0);
        return 1;
    }
    if (i_starts(in, "<?"))
    {
        in->p += 2;
        name = i_name(in, &n);
        if (name == NULL)
            return 0;
        if (n == 3 && gx_ieq("xml", (char[]){name[0], name[1], name[2], '\0'}))
            return i_bad(in, name, 0xE557, "Invalid xml declaration.");
        s = in->p;
        i_skip(in);
        if (s == in->p && !i_starts(in, "?>"))
            return i_bad(in, in->p, 0xE509, "Required white space was missing.");
        if (!i_upto(in, "?>", 0xE55D, "Processing instruction was not closed."))
            return 0;
        i_addtext(in, up, i_PI, name, n);
        return 1;
    }
    if (i_starts(in, "<!DOCTYPE") && up->type == i_DOCUMENT && i_element(up) == NULL)
    {
        /* Kept as it is written, not read */
        int depth = 0;
        s = in->p;
        in->p += 9;
        i_skip(in);
        name = i_name(in, &n);
        if (name == NULL)
            return 0;
        for (; in->p < in->end && (depth > 0 || *in->p != '>'); ++in->p)
        {
            if (*in->p == '[')
                ++depth;
            else if (*in->p == ']')
                --depth;
            else if (*in->p == '"' || *in->p == '\'')
            {
                const char *q = memchr(in->p + 1, *in->p, (size_t)(in->end - in->p - 1));
                if (q != NULL)
                    in->p = q;
            }
        }
        if (in->p >= in->end)
            return i_bad(in, s, 0xE562, "A declaration was not closed.");
        ++in->p;
        in->n = 0;
        i_grow(in, (size_t)(in->p - s));
        memcpy(in->b, s, (size_t)(in->p - s));
        in->n = (size_t)(in->p - s);
        i_addtext(in, up, i_DOCTYPE, name, n);
        return 1;
    }
    if (i_starts(in, "<!-"))
        return i_bad(in, in->p + 3, 0xE503, "Incorrect syntax was used in a comment.");
    return i_bad(in, in->p + 2, 0xE565, "Declaration has an invalid name.");
}

/*---------------------------------------------------------------------------*/

/* The value of an attribute of the XML declaration (text: its data) */
static const char *i_declared(const char *text, const char *name, size_t *n)
{
    const char *p = strstr(text, name), *e;
    if (p == NULL)
        return NULL;
    p += strlen(name);
    p += strspn(p, " \t\r\n=");
    if (*p != '"' && *p != '\'')
        return NULL;
    e = strchr(p + 1, *p);
    if (e == NULL)
        return NULL;
    *n = (size_t)(e - p - 1);
    return p + 1;
}

/* <?xml version="1.0" ...?>: a processing instruction, its values in "" */
static int i_xmldecl(i_In *in)
{
    static const char *const names[] = {"version", "encoding", "standalone"};
    i_Node *d;
    char t[200];
    size_t n, k = 0;
    int i, last = -1;
    in->p += 5;
    for (;;)
    {
        const char *name, *value;
        i_skip(in);
        if (i_starts(in, "?>"))
            break;
        name = i_name(in, &n);
        if (name == NULL || !i_attvalue(in))
            return 0;
        for (value = in->p - 1; value > name && value[-1] != *(in->p - 1); --value)
            ;
        for (i = last + 1; i < 3 && !(strlen(names[i]) == n && memcmp(names[i], name, n) == 0); ++i)
            ;
        if (last < 0 && i > 0 && i < 3)
            return i_bad(in, name, 0xE569, "The 'version' attribute is required at this location.");
        if (i == 3 || in->n > 60)
            return i_bad(in, name, 0xE56C, "The specified attribute was not expected at this location.\r\nThe attribute may be case sensitive.");
        if (i == 0 && (in->n != 3 || memcmp(in->b, "1.0", 3) != 0))
            return i_bad(in, value, 0xE57F, "Invalid version number.");
        if (i == 2 && !(in->n == 3 && memcmp(in->b, "yes", 3) == 0) && !(in->n == 2 && memcmp(in->b, "no", 2) == 0))
            return i_bad(in, value, 0xE579, "The standalone attribute must have the value 'yes' or 'no'.");
        last = i;
        k += (size_t)snprintf(t + k, sizeof(t) - k, "%s%s=\"%.*s\"", k > 0 ? " " : "", names[i], (int)in->n, in->b != NULL ? in->b : "");
    }
    if (last < 0)
        return i_bad(in, in->p, 0xE507, "Invalid syntax for an xml declaration.");
    in->p += 2;
    d = i_node(in->doc, i_PI, "xml", 3);
    i_setvalue(d, t, k);
    i_link(&in->doc->node, NULL, d);
    return 1;
}

/* xml:space at e or around it */
static int i_keeps(const i_Node *e)
{
    for (; e != NULL; e = e->up)
    {
        const i_Node *a = e->type == i_ELEMENT ? i_attr(e, "xml:space") : NULL;
        if (a != NULL)
            return strcmp(a->value, "preserve") == 0;
    }
    return 0;
}

static int i_parse(i_In *in)
{
    i_Node *top = &in->doc->node, *up = top, *root = NULL;
    int keep = in->doc->preserve;
    if (i_starts(in, "<?xml") && in->end - in->p > 5 && (i_blank(in->p[5]) || in->p[5] == '?') && !i_xmldecl(in))
        return 0;
    while (in->p < in->end)
    {
        if (*in->p != '<' || i_starts(in, "<![CDATA["))
        {
            /* Text: up to a tag */
            const char *s = in->p;
            int blank = 1;
            if (up == top)
            {
                i_skip(in);
                if (in->p < in->end && *in->p != '<')
                    return i_bad(in, in->p, 0xE556, "Invalid at the top level of the document.");
                if (s == in->p)
                    return i_bad(in, in->p, 0xE556, "Invalid at the top level of the document.");
                continue;
            }
            if (*in->p == '<')
            {
                in->p += 9;
                if (!i_upto(in, "]]>", 0xE564, "A CDATA section was not closed."))
                    return 0;
                i_addtext(in, up, i_CDATA, NULL, 0);
                continue;
            }
            in->n = 0;
            while (in->p < in->end && *in->p != '<')
            {
                if (*in->p == '&')
                {
                    blank = 0;
                    if (!i_entity(in))
                        return 0;
                    continue;
                }
                if (*in->p == ']' && i_starts(in, "]]>"))
                    return i_bad(in, in->p, 0xE55C, "The literal string ']]>' is not allowed in element content.");
                blank &= i_blank(*in->p);
                if (!i_char(in))
                    return 0;
            }
            if (blank && !keep && !i_keeps(up))
            {
                if (up->last != NULL)
                    up->last->after = 1;
                else
                    up->lead = 1;
            }
            else
                i_addtext(in, up, i_TEXT, NULL, 0);
            continue;
        }
        if (i_starts(in, "</"))
        {
            size_t n;
            const char *name;
            in->p += 2;
            name = i_name(in, &n);
            if (name == NULL)
                return 0;
            if (up == top)
                return i_bad(in, name, 0xE552, "End tag was not expected at this location.");
            if (strlen(up->name) != n || memcmp(up->name, name, n) != 0)
                return i_bad(in, name, 0xE56D, "End tag '%.*s' does not match the start tag '%.80s'.", (int)(n < 80 ? n : 80), name, up->name);
            i_skip(in);
            if (in->p >= in->end)
                return i_bad(in, name, 0xE55F, "End element was missing the character '>'.");
            if (*in->p != '>')
                return i_bad(in, in->p, 0xE505, "A name contained an invalid character.");
            ++in->p;
            up->full = up->first == NULL && !up->lead;
            up = up->up;
            continue;
        }
        if (in->end - in->p > 1 && (in->p[1] == '!' || in->p[1] == '?'))
        {
            if (!i_misc(in, up))
                return 0;
        }
        else
        {
            int open;
            i_Node *e;
            ++in->p;
            if (up == top && root != NULL)
                return i_bad(in, in->p, 0xE555, "Only one top level element is allowed in an XML document.");
            e = i_starttag(in, up, &open);
            if (e == NULL)
                return 0;
            if (up == top)
                root = e;
            if (open)
                up = e;
        }
    }
    if (up != top)
    {
        char names[120] = "";
        size_t k = 0;
        for (; up != top && k < sizeof(names) - 1; up = up->up)
            k += (size_t)snprintf(names + k, sizeof(names) - k, "%s%s", k > 0 ? ", " : "", up->name);
        return i_bad(in, NULL, 0xE553, "The following tags were not closed: %s.", names);
    }
    if (root == NULL)
        return i_bad(in, NULL, 0xE558, "XML document must have a top level element.");
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_clear(i_Doc *d)
{
    i_Heap *h = d->heap;
    i_Node *n;
    i_nofault(&d->fault);
    free(d->url);
    d->url = NULL;
    if (h->refs == 1 && h->docs == d && d->nextdoc == NULL && d->node.obj != NULL)
    {
        /* Only the document's object looks here: all of the old one's memory goes but the first block's, where d is */
        while (h->blocks->next != NULL)
        {
            i_Block *b = h->blocks;
            h->blocks = b->next;
            free(b);
        }
        h->blocks->used = (sizeof(*d) + 7) & ~(size_t)7;
        d->node.first = d->node.last = NULL;
        return;
    }
    while ((n = d->node.first) != NULL)
        i_unlink(n);
}

/* The document from text (its own encoding is the caller's); 0: parseError says why not */
static int i_read(i_Doc *d, const char *text, size_t len)
{
    i_In in = {0};
    i_Fault *f = &d->fault;
    in.start = in.p = text;
    in.end = text + len;
    in.doc = d;
    i_parse(&in);
    free(in.b);
    if (in.code == 0)
        return 1;
    while (d->node.first != NULL)
        i_unlink(d->node.first);
    f->code = in.code;
    f->reason = i_dup(in.reason, strlen(in.reason) + 2);
    strcat(f->reason, "\r\n");
    if (in.at != NULL)
    {
        const char *p, *line = text;
        size_t n;
        f->line = 1;
        for (p = text; p < in.at; ++p)
        {
            if (*p == '\n')
            {
                f->line++;
                line = p + 1;
            }
        }
        f->linepos = i_nchars(line, (int32_t)(in.at - line)) + 1;
        f->filepos = i_nchars(text, (int32_t)(in.at - text));
        n = strcspn(line, "\r\n");
        f->src = i_dup(line, n < (size_t)(in.end - line) ? n : (size_t)(in.end - line));
    }
    return 0;
}

/* From a file's (or an answer's) bytes: cp is their character set, 0: they say it themselves */
static int i_readbytes(i_Doc *d, const char *b, int32_t len, int32_t cp)
{
    int32_t skip, bom = i_bom(b, len, &skip), n;
    char *text;
    int ok;
    if (bom != 0)
        cp = bom;
    else if (len >= 4 && b[0] == '<' && b[1] == '\0')
        cp = 1200;
    else if (len >= 4 && b[0] == '\0' && b[1] == '<')
        cp = 1201;
    if (cp == 0)
    {
        cp = 65001;
        if (len > 5 && memcmp(b, "<?xml", 5) == 0)
        {
            char t[200];
            const char *e;
            size_t k;
            snprintf(t, sizeof(t), "%.*s", len < 199 ? (int)len : 199, b);
            if ((e = strstr(t, "?>")) != NULL)
                t[e - t] = '\0';
            e = i_declared(t, "encoding", &k);
            if (e != NULL)
                cp = i_charset(e, k);
            if (cp == 1200 || cp == 1201)
                cp = 65001;
        }
    }
    text = cp > 0 ? i_fromset(b + skip, len - skip, cp, &n) : NULL;
    if (text == NULL)
    {
        d->fault.code = (int32_t)0xC00CE56F;
        d->fault.reason = i_dup("System does not support the specified encoding.\r\n", 49);
        return 0;
    }
    ok = i_read(d, text, (size_t)n);
    free(text);
    return ok;
}

/*---------------------------------------------------------------------------*/

static int i_load(i_Doc *d, GxStr path)
{
    char *b = NULL;
    size_t n = 0, cap = 0, k;
    int err = 0, ok;
    FILE *f;
    i_clear(d);
    if (strncmp(gx_cstr(path), "http://", 7) == 0 || strncmp(gx_cstr(path), "https://", 8) == 0)
    {
        char why[200] = "";
        int32_t len = 0;
        d->url = i_dup(gx_cstr(path), (size_t)path->len);
        b = i_http_get(path, &len, why, sizeof(why));
        if (b == NULL)
        {
            d->fault.code = (int32_t)0x800C0005;
            d->fault.reason = i_dup(why, strlen(why));
            return 0;
        }
        ok = i_readbytes(d, b, len, 0);
        free(b);
        return ok;
    }
    f = i_openfile(path, "rb", &err);
    if (f == NULL)
    {
        d->fault.code = (int32_t)(err == 70 ? 0x80070005 : 0x80070002);
        d->fault.reason = i_dup(err == 70 ? "Access is denied.\r\n" : "The system cannot find the file specified.\r\n", err == 70 ? 19 : 44);
        return 0;
    }
    for (;;)
    {
        if (cap - n < 4096)
        {
            char *r = cap < INT32_MAX / 2 ? realloc(b, cap = cap * 2 + 16384) : NULL;
            if (r == NULL)
            {
                free(b);
                fclose(f);
                gx_err(7);
            }
            b = r;
        }
        k = fread(b + n, 1, cap - n, f);
        if (k == 0)
            break;
        n += k;
    }
    fclose(f);
    d->url = i_dup(gx_cstr(path), (size_t)path->len);
    ok = i_readbytes(d, b, (int32_t)n, 0);
    free(b);
    return ok;
}

/*---------------------------------------------------------------------------*/
/* Writing */

typedef struct
{
    char *b;
    size_t n;
    size_t cap;
    int32_t cp;  /* the file's character set: what it has not goes as &#n; */
    int file;    /* the XML declaration with its encoding */
} i_Out;

static void i_put(i_Out *o, const char *s, size_t n)
{
    if (o->n + n + 1 > o->cap)
    {
        size_t cap = (o->n + n + 1) * 2;
        char *b = cap < INT32_MAX ? realloc(o->b, cap) : NULL;
        if (b == NULL)
        {
            free(o->b);
            gx_err(7);
        }
        o->b = b;
        o->cap = cap;
    }
    memcpy(o->b + o->n, s, n);
    o->n += n;
}

static void i_puts(i_Out *o, const char *s)
{
    i_put(o, s, strlen(s));
}

/* Text: attr 1 an attribute's value, 0 an element's, -1 as it is (a comment ...) */
static void i_putext(i_Out *o, const char *s, size_t len, int attr)
{
    const char *from = s, *p, *end = s + len;
    for (p = s; p < end; ++p)
    {
        const char *t = NULL;
        switch (*p)
        {
        case '&':
            t = attr >= 0 ? "&amp;" : NULL;
            break;
        case '<':
            t = attr >= 0 ? "&lt;" : NULL;
            break;
        case '>':
            t = attr >= 0 ? "&gt;" : NULL;
            break;
        case '"':
            t = attr > 0 ? "&quot;" : NULL;
            break;
        case '\n':
            t = attr > 0 ? "&#xA;" : p > s && p[-1] == '\r' ? NULL : "\r\n";
            break;
        case '\r':
            t = attr > 0 || (attr == 0 && !(p + 1 < end && p[1] == '\n')) ? "&#xD;" : NULL;
            break;
        default:
            break;
        }
        if (t == NULL)
            continue;
        i_put(o, from, (size_t)(p - from));
        i_puts(o, t);
        from = p + 1;
    }
    i_put(o, from, (size_t)(p - from));
}

static void i_break(i_Out *o, int depth)
{
    i_puts(o, "\r\n");
    while (depth-- > 0)
        i_puts(o, "\t");
}

/* The namespace a prefix has where e is written, inside top: by the attributes there, and by those the writer puts */
static const char *i_scope(const i_Node *top, const i_Node *e, const char *prefix, size_t n)
{
    for (;;)
    {
        const i_Node *a;
        if (e->type == i_ELEMENT)
        {
            for (a = e->attr; a != NULL; a = a->next)
                if (i_xml_isns(a->name) && (n == 0 ? a->name[5] == '\0' : a->name[5] == ':' && strlen(a->name + 6) == n && memcmp(a->name + 6, prefix, n) == 0))
                    return i_uri(a);
            if (i_prefixlen(e->name) == n && memcmp(e->name, prefix, n) == 0)
                return e->ns;
            for (a = e->attr; n > 0 && a != NULL; a = a->next)
                if (i_prefixlen(a->name) == n && memcmp(a->name, prefix, n) == 0)
                    return a->ns;
        }
        if (e == top || e->up == NULL)
            return "";
        e = e->up;
    }
}

static int i_ownsns(const i_Node *e, const char *prefix, size_t n)
{
    const i_Node *a;
    for (a = e->attr; a != NULL; a = a->next)
        if (i_xml_isns(a->name) && (n == 0 ? a->name[5] == '\0' : a->name[5] == ':' && strlen(a->name + 6) == n && memcmp(a->name + 6, prefix, n) == 0))
            return 1;
    return 0;
}

static void i_declare(i_Out *o, const char *prefix, size_t n, const char *ns)
{
    i_puts(o, n > 0 ? " xmlns:" : " xmlns");
    i_put(o, prefix, n);
    i_puts(o, "=\"");
    i_putext(o, ns, strlen(ns), 1);
    i_puts(o, "\"");
}

static void i_starttext(i_Out *o, const i_Node *top, const i_Node *e)
{
    size_t n = i_prefixlen(e->name);
    const i_Node *a, *b;
    i_puts(o, "<");
    i_puts(o, e->name);
    if (!i_ownsns(e, e->name, n) && !(n > 0 && e->ns[0] == '\0') && !(n == 3 && memcmp(e->name, "xml", 3) == 0))
    {
        const char *has = e != top && e->up != NULL ? i_scope(top, e->up, e->name, n) : "";
        if (strcmp(has, e->ns) != 0)
            i_declare(o, e->name, n, e->ns);
    }
    for (a = e->attr; a != NULL; a = a->next)
    {
        size_t k = i_prefixlen(a->name);
        if (k == 0 || a->ns[0] == '\0' || i_xml_isns(a->name) || (k == 3 && memcmp(a->name, "xml", 3) == 0) || i_ownsns(e, a->name, k) ||
            (k == n && memcmp(a->name, e->name, k) == 0))
            continue;
        for (b = e->attr; b != a && !(i_prefixlen(b->name) == k && memcmp(b->name, a->name, k) == 0); b = b->next)
            ;
        if (b == a && strcmp(e != top && e->up != NULL ? i_scope(top, e->up, a->name, k) : "", a->ns) != 0)
            i_declare(o, a->name, k, a->ns);
    }
    for (a = e->attr; a != NULL; a = a->next)
    {
        i_puts(o, " ");
        i_puts(o, a->name);
        i_puts(o, "=\"");
        i_putext(o, a->value, (size_t)a->len, 1);
        i_puts(o, "\"");
    }
    i_puts(o, e->first != NULL || e->lead || e->full ? ">" : "/>");
}

/* A node that has no children */
static void i_putleaf(i_Out *o, const i_Node *n)
{
    switch (n->type)
    {
    case i_ATTRIBUTE:
        i_puts(o, n->name);
        i_puts(o, "=\"");
        i_putext(o, n->value, (size_t)n->len, 1);
        i_puts(o, "\"");
        break;
    case i_TEXT:
        i_putext(o, n->value, (size_t)n->len, 0);
        break;
    case i_CDATA:
        i_puts(o, "<![CDATA[");
        i_putext(o, n->value, (size_t)n->len, -1);
        i_puts(o, "]]>");
        break;
    case i_COMMENT:
        i_puts(o, "<!--");
        i_putext(o, n->value, (size_t)n->len, -1);
        i_puts(o, "-->");
        break;
    case i_PI:
        i_puts(o, "<?");
        i_puts(o, n->name);
        if (strcmp(n->name, "xml") == 0 && !o->file)
        {
            /* (a String has no encoding) */
            static const char *const names[] = {"version", "standalone"};
            int i;
            for (i = 0; i < 2; ++i)
            {
                size_t k;
                const char *v = i_declared(n->value, names[i], &k);
                if (v != NULL)
                {
                    i_puts(o, " ");
                    i_puts(o, names[i]);
                    i_puts(o, "=\"");
                    i_put(o, v, k);
                    i_puts(o, "\"");
                }
            }
        }
        else if (n->len > 0)
        {
            i_puts(o, " ");
            i_putext(o, n->value, (size_t)n->len, -1);
        }
        i_puts(o, "?>");
        break;
    case i_DOCTYPE:
        i_putext(o, n->value, (size_t)n->len, -1);
        break;
    default:
        break;
    }
}

/* top and all in it (no recursion: a document may be deep) */
static void i_write(i_Out *o, const i_Node *top)
{
    const i_Node *n = top;
    int depth = 0; /* n's, from the document's element */
    const i_Node *k;
    for (k = top; k->up != NULL && k->up->type == i_ELEMENT; k = k->up)
        ;
    if (top->type != i_ELEMENT && top->type != i_DOCUMENT && top->type != i_FRAGMENT)
    {
        i_putleaf(o, top);
        return;
    }
    for (;;)
    {
        int down = 0;
        if (n->type == i_ELEMENT)
        {
            i_starttext(o, top, n);
            if (n->lead)
                i_break(o, n->first != NULL ? depth + 1 : depth);
            down = n->first != NULL;
            if (!down && (n->lead || n->full))
            {
                i_puts(o, "</");
                i_puts(o, n->name);
                i_puts(o, ">");
            }
        }
        else if (n->type == i_DOCUMENT || n->type == i_FRAGMENT)
            down = n->first != NULL;
        else
            i_putleaf(o, n);
        if (down)
        {
            depth += n->type == i_ELEMENT;
            n = n->first;
            continue;
        }
        /* The next one, the ends of those around it before */
        while (n != top)
        {
            if (n->up->type == i_DOCUMENT)
                i_puts(o, n->doc->preserve ? "" : "\r\n");
            else if (n->after)
                i_break(o, n->next != NULL ? depth : depth - 1);
            if (n->next != NULL)
            {
                n = n->next;
                break;
            }
            n = n->up;
            if (n->type == i_ELEMENT)
            {
                --depth;
                i_puts(o, "</");
                i_puts(o, n->name);
                i_puts(o, ">");
            }
        }
        if (n == top)
            return;
    }
}

static GxVar i_xml(const i_Node *n)
{
    i_Out o = {0};
    GxVar v = {0};
    i_write(&o, n);
    v.vt = GXV_STRING;
    v.u.s = o.n > 0 ? gx_snew(o.b, (int32_t)o.n) : NULL;
    free(o.b);
    return v;
}

/*---------------------------------------------------------------------------*/

static void i_save(i_Doc *d, GxStr path)
{
    i_Out o = {0};
    const i_Node *n = d->node.first;
    const char *p, *end;
    int err = 0;
    FILE *f;
    o.file = 1;
    o.cp = 65001;
    if (n != NULL && n->type == i_PI && strcmp(n->name, "xml") == 0)
    {
        size_t k;
        const char *e = i_declared(n->value, "encoding", &k);
        if (e != NULL)
            o.cp = i_charset(e, k);
        if (o.cp < 0)
            i_errf(i_EFAIL, "System does not support the specified encoding.");
    }
    f = i_openfile(path, "wb", &err);
    if (f == NULL)
        gx_err(err);
    i_write(&o, &d->node);
    end = o.b + o.n;
    if (o.cp == 65001)
        err = o.n > 0 && fwrite(o.b, 1, o.n, f) != o.n;
    else
    {
        if (o.cp == 1200 || o.cp == 1201)
            fwrite(o.cp == 1200 ? "\xFF\xFE" : "\xFE\xFF", 1, 2, f);
        for (p = o.b; p < end;)
        {
            char t[16];
            uint32_t c;
            int k;
            p += i_decode(p, &c);
            k = i_toset(c, o.cp, t);
            if (k == 0)
                k = snprintf(t, sizeof(t), "&#%u;", (unsigned)c);
            err |= fwrite(t, 1, (size_t)k, f) != (size_t)k;
        }
    }
    free(o.b);
    if (fclose(f) != 0 || err != 0)
        gx_err(61);
}

/*---------------------------------------------------------------------------*/

/* Text of a node and all in it; white space at both ends goes, but a CDATA section's (preserveWhiteSpace False) */
static GxVar i_text(const i_Node *top)
{
    i_Out o = {0};
    GxVar v = {0};
    size_t from = 0, first = (size_t)-1, last = 0;
    int keep = top->doc->preserve, blank = 0;
    i_Node *n;
    v.vt = GXV_STRING;
    if (top->type != i_ELEMENT && top->type != i_DOCUMENT && top->type != i_FRAGMENT && top->type != i_TEXT)
    {
        v.u.s = top->len > 0 ? gx_snew(top->value, top->len) : NULL;
        return v;
    }
    if (!keep)
        keep = i_keeps(top);
    for (n = (i_Node *)top; n != NULL; n = i_xml_walk(top, n))
    {
        /* White space left out before n is one blank between texts */
        if (n != top && n->prev == NULL)
            blank |= n->up->lead;
        else if (n != top)
        {
            const i_Node *p;
            for (p = n->prev; p != NULL; p = p->last)
                blank |= p->after || (p->first == NULL && p->lead);
        }
        if ((n->type == i_TEXT || n->type == i_CDATA) && n->len > 0)
        {
            if (blank)
                i_puts(&o, " ");
            blank = 0;
        }
        if (n->type == i_CDATA && first == (size_t)-1)
            first = o.n;
        if (n->type == i_TEXT || n->type == i_CDATA)
            i_put(&o, n->value, (size_t)n->len);
        if (n->type == i_CDATA)
            last = o.n;
    }
    if (!keep)
    {
        while (from < o.n && from < first && i_blank(o.b[from]))
            ++from;
        while (o.n > from && o.n > last && i_blank(o.b[o.n - 1]))
            --o.n;
    }
    v.u.s = o.n > from ? gx_snew(o.b + from, (int32_t)(o.n - from)) : NULL;
    free(o.b);
    return v;
}

/*---------------------------------------------------------------------------*/
/* Changing it */

static void i_adopt(i_Node *n, i_Doc *d)
{
    i_Node *k, *a;
    if (n->doc == d)
        return;
    i_merge(d, n->doc);
    for (k = n; k != NULL; k = i_xml_walk(n, k))
    {
        k->doc = d;
        for (a = k->attr; a != NULL; a = a->next)
            a->doc = d;
    }
}

static i_Node *i_copynode(i_Doc *d, const i_Node *n)
{
    i_Node *c = i_node(d, n->type, n->name, strlen(n->name)), *a, *k;
    c->ns = n->ns[0] != '\0' ? i_hdup(d, n->ns, strlen(n->ns)) : "";
    c->full = n->full;
    i_setvalue(c, n->value, (size_t)n->len);
    for (a = n->attr; a != NULL; a = a->next)
    {
        k = i_copynode(d, a);
        i_linkattr(c, k);
    }
    return c;
}

static i_Node *i_clone(const i_Node *top, int deep)
{
    i_Node *copy = i_copynode(top->doc, top), *to = copy;
    const i_Node *n = top;
    if (!deep)
    {
        copy->lead = top->lead;
        return copy;
    }
    for (;;)
    {
        to->lead = n->lead;
        if (n != top)
            to->after = n->after;
        if (n->first != NULL)
        {
            i_Node *c = i_copynode(top->doc, n->first);
            i_link(to, NULL, c);
            to = c;
            n = n->first;
            continue;
        }
        while (n != top && n->next == NULL)
        {
            n = n->up;
            to = to->up;
        }
        if (n == top)
            return copy;
        else
        {
            i_Node *c = i_copynode(top->doc, n->next);
            i_link(to->up, to, c);
            to = c;
            n = n->next;
        }
    }
}

/* What n may go into: raises */
static void i_checkinto(i_Node *up, i_Node *n, const i_Node *out)
{
    const i_Node *k, *has;
    if (n->type == i_ATTRIBUTE || n->type == i_DOCUMENT || (up->type != i_ELEMENT && up->type != i_DOCUMENT && up->type != i_FRAGMENT) ||
        (up->type == i_DOCUMENT && (n->type == i_TEXT || n->type == i_CDATA)) || (up->type != i_DOCUMENT && n->type == i_DOCTYPE))
        i_wrongtype(n->type == i_ATTRIBUTE || n->type == i_DOCUMENT ? n : up);
    for (k = up; k != NULL; k = k->up)
        if (k == n)
            i_errf(i_EFAIL, "Inserting a node or its ancestor under itself is not allowed.");
    if (up->type == i_DOCUMENT)
    {
        int count = n->type == i_ELEMENT;
        has = i_element(up);
        if (n->type == i_FRAGMENT)
        {
            for (k = n->first; k != NULL; k = k->next)
            {
                count += k->type == i_ELEMENT;
                if (k->type == i_TEXT || k->type == i_CDATA)
                    i_wrongtype(up);
            }
        }
        if (count > 1 || (count == 1 && has != NULL && has != out && has != n))
            i_errf(i_EFAIL, "Only one top level element is allowed in an XML document.");
    }
}

/* n (a fragment: what is in it) before ref, NULL the end */
static void i_insert(i_Node *up, i_Node *n, i_Node *ref)
{
    i_Node *prev;
    if (n == ref)
        return;
    if (n->type == i_FRAGMENT)
    {
        i_Node *k;
        while ((k = n->first) != NULL)
        {
            i_unlink(k);
            i_insert(up, k, ref);
        }
        return;
    }
    i_unlink(n);
    i_adopt(n, up->doc);
    prev = ref != NULL ? ref->prev : up->last;
    i_link(up, prev, n);
}

static void i_settext(i_Node *n, GxStr s)
{
    const char *t = gx_cstr(s);
    size_t len = s != NULL ? (size_t)s->len : 0;
    if (n->type == i_DOCUMENT || n->type == i_DOCTYPE)
        i_wrongtype(n);
    i_checktext(s);
    if (n->type == i_ELEMENT || n->type == i_FRAGMENT)
    {
        i_Node *k = n->first;
        /* (the text it has, changed in its place, when that is all) */
        if (k == NULL || k->next != NULL || k->type != i_TEXT || k->obj != NULL)
        {
            while (n->first != NULL)
                i_unlink(n->first);
            k = i_node(n->doc, i_TEXT, NULL, 0);
            i_link(n, NULL, k);
        }
        n->lead = 0;
        k->after = 0;
        n = k;
    }
    else if ((n->type == i_COMMENT && (strstr(t, "--") != NULL || (len > 0 && t[len - 1] == '-'))) || (n->type == i_CDATA && strstr(t, "]]>") != NULL) ||
             (n->type == i_PI && strstr(t, "?>") != NULL))
        i_errf(5, "Invalid data for a node of type '%s'.", n->type == i_COMMENT ? "COMMENT" : n->type == i_CDATA ? "CDATA" : "PROCESSINGINSTRUCTION");
    i_setvalue(n, t, len);
}

/* An attribute given its value, made when it is not there */
static void i_setattr(i_Node *e, GxStr name, GxStr value)
{
    i_Node *a;
    i_checkname(name, "ATTRIBUTE");
    i_checktext(value);
    a = i_attr(e, gx_cstr(name));
    if (a == NULL)
    {
        const char *ns;
        a = i_node(e->doc, i_ATTRIBUTE, gx_cstr(name), (size_t)name->len);
        ns = i_xml_isns(a->name) ? i_XMLNS : i_prefixlen(a->name) > 0 ? i_lookup(e, a->name, i_prefixlen(a->name)) : NULL;
        a->ns = ns != NULL ? ns : "";
        i_linkattr(e, a);
    }
    i_setvalue(a, gx_cstr(value), value != NULL ? (size_t)value->len : 0);
}

/*---------------------------------------------------------------------------*/
/* Members */

static GxVar i_vs(const char *s, size_t n)
{
    GxVar v = {0};
    v.vt = GXV_STRING;
    v.u.s = n > 0 ? gx_snew(s, (int32_t)n) : NULL;
    return v;
}

static GxVar i_vo(GxObj *o)
{
    GxVar v = {0};
    v.vt = GXV_OBJECT;
    v.u.o = o;
    return v;
}

/* An argument that is a node; 13: something else. Nothing: NULL (none: the caller says whether that goes) */
static i_Node *i_argnode(GxVar v)
{
    GxObj *o;
    if (v.vt != GXV_OBJECT)
        gx_err(13);
    o = v.u.o;
    if (o == NULL)
        return NULL;
    if (o->cls->fields != i_dom_fields)
        gx_err(13);
    return ((i_Dom *)o)->n;
}

static i_Node *i_mustnode(GxVar v)
{
    i_Node *n = i_argnode(v);
    if (n == NULL)
        gx_err(91);
    return n;
}

/*---------------------------------------------------------------------------*/

static GxVar i_select(i_Node *n, GxVar expr, int one)
{
    i_Args st = {0};
    GxStr s = i_argstr(&st, expr);
    i_Node **v;
    int32_t count;
    char err[200];
    GxObj *o;
    if (!i_xpath(n, gx_cstr(s), n->doc->namespaces, &v, &count, err, sizeof(err)))
        i_errf(i_EFAIL, "%s", err);
    i_argsdone(&st);
    if (!one)
        return i_vo(i_list(L_FIXED, n, v, count));
    o = i_wrap(count > 0 ? v[0] : NULL);
    free(v);
    return i_vo(o);
}

/* getElementsByTagName: the elements inside of that name, prefix and all; "*" all */
static GxVar i_bytag(i_Node *top, GxVar name)
{
    i_Args st = {0};
    GxStr s = i_argstr(&st, name);
    i_Node **v = NULL, *n;
    int32_t count = 0, cap = 0;
    int all = strcmp(gx_cstr(s), "*") == 0;
    for (n = i_xml_walk(top, top); n != NULL; n = i_xml_walk(top, n))
    {
        if (n->type != i_ELEMENT || (!all && strcmp(n->name, gx_cstr(s)) != 0))
            continue;
        if (count == cap)
        {
            cap = cap * 2 + 8;
            v = realloc(v, sizeof(*v) * (size_t)cap);
            if (v == NULL)
                gx_err(7);
        }
        v[count++] = n;
    }
    i_argsdone(&st);
    return i_vo(i_list(L_FIXED, top, v, count));
}

/*---------------------------------------------------------------------------*/

/* Members of text, CDATA and comments */
static int i_chardata(i_Node *n, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int call = (kind & GX_METHOD) != 0;
    int32_t len;
    GxStr now;
    if (gx_ieq(name, "Length") && (kind & (GX_GET | GX_METHOD)) && nargs == 0)
    {
        *result = gx_vfromi(i_nchars(n->value, n->len), GXV_LONG);
        return 1;
    }
    if (!call || !(gx_ieq(name, "SubstringData") || gx_ieq(name, "AppendData") || gx_ieq(name, "InsertData") || gx_ieq(name, "DeleteData") ||
                   gx_ieq(name, "ReplaceData") || (gx_ieq(name, "SplitText") && n->type != i_COMMENT)))
        return 0;
    len = i_nchars(n->value, n->len);
    {
        i_Args st = {0};
        GxVar nowv = i_vs(n->value, (size_t)n->len), t = {0};
        i_Hold h;
        int64_t at = 0, count = 0;
        int append = gx_ieq(name, "AppendData"), insert = gx_ieq(name, "InsertData"), split = gx_ieq(name, "SplitText"), repl = gx_ieq(name, "ReplaceData");
        if (nargs != (append || split ? 1 : repl ? 3 : 2))
        {
            gx_vfree(&nowv);
            return 0;
        }
        i_hold(&h, nowv);
        now = nowv.u.s;
        if (append)
            at = len;
        else
        {
            at = gx_v2ll(args[0]);
            if (!insert && !split)
                count = gx_v2ll(args[1]);
            if (split)
                count = len;
            if (at < 0 || at > len || count < 0)
                i_errf(5, "The offset must be 0 or a positive number that is not greater than the number of characters in the data.");
            if (count > len - at)
                count = len - at;
        }
        if (gx_ieq(name, "SubstringData"))
        {
            t.vt = GXV_STRING;
            t.u.s = gx_mid(now, (int32_t)at + 1, (int32_t)count);
            *result = t;
        }
        else
        {
            GxStr with = append ? i_argstr(&st, args[0]) : insert ? i_argstr(&st, args[1]) : repl ? i_argstr(&st, args[2]) : NULL;
            GxStr a = gx_left(now, (int32_t)at), b = gx_mid2(now, (int32_t)(at + count) + 1), ab, all;
            GxVar held = {0};
            i_Hold h2;
            ab = gx_cat(a, with);
            all = gx_cat(ab, b);
            gx_sfree(&a);
            gx_sfree(&b);
            gx_sfree(&ab);
            held.vt = GXV_STRING;
            held.u.s = all;
            i_hold(&h2, held);
            i_settext(n, all);
            i_unhold(&h2);
            if (split)
            {
                i_Node *k = i_node(n->doc, n->type, NULL, 0);
                GxStr rest = gx_mid2(now, (int32_t)at + 1);
                i_setvalue(k, gx_cstr(rest), rest != NULL ? (size_t)rest->len : 0);
                gx_sfree(&rest);
                if (n->up != NULL)
                    i_link(n->up, n, k);
                *result = i_vo(i_wrap(k));
            }
        }
        i_argsdone(&st);
        i_unhold(&h);
        return 1;
    }
}

/*---------------------------------------------------------------------------*/

static int i_elementmember(i_Node *n, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int call = (kind & GX_METHOD) != 0;
    i_Args st = {0};
    i_Node *a;
    if (gx_ieq(name, "getAttribute") && (kind & (GX_METHOD | GX_GET)) && nargs == 1)
    {
        GxStr s = i_argstr(&st, args[0]);
        a = i_attr(n, gx_cstr(s));
        *result = a != NULL ? i_vs(a->value, (size_t)a->len) : gx_vnull();
        i_argsdone(&st);
        return 1;
    }
    if (gx_ieq(name, "setAttribute") && call && nargs == 2)
    {
        GxStr s = i_argstr(&st, args[0]), v = i_argstr(&st, args[1]);
        i_setattr(n, s, v);
        i_argsdone(&st);
        return 1;
    }
    if ((gx_ieq(name, "removeAttribute") || gx_ieq(name, "getAttributeNode")) && call && nargs == 1)
    {
        GxStr s = i_argstr(&st, args[0]);
        a = i_attr(n, gx_cstr(s));
        i_argsdone(&st);
        if (gx_ieq(name, "getAttributeNode"))
            *result = i_vo(i_wrap(a));
        else if (a != NULL)
            i_unlink(a);
        return 1;
    }
    if (gx_ieq(name, "removeAttributeNode") && call && nargs == 1)
    {
        a = i_mustnode(args[0]);
        if (a->type != i_ATTRIBUTE || a->up != n)
            i_errf(5, "The parameter node is not a child of this node.");
        i_unlink(a);
        *result = i_vo(i_wrap(a));
        return 1;
    }
    if (gx_ieq(name, "setAttributeNode") && call && nargs == 1)
    {
        i_Node *was;
        a = i_mustnode(args[0]);
        if (a->type != i_ATTRIBUTE)
            i_wrongtype(a);
        if (a->up != NULL && a->up != n)
            i_errf(5, "Attributes must be removed before adding them to a different node.");
        was = i_attr(n, a->name);
        if (was != a)
        {
            if (was != NULL)
                i_unlink(was);
            i_adopt(a, n->doc);
            i_linkattr(n, a);
        }
        *result = i_vo(i_wrap(was != a ? was : NULL));
        return 1;
    }
    if (gx_ieq(name, "normalize") && call && nargs == 0)
    {
        i_Node *k = i_xml_walk(n, n), *next;
        for (; k != NULL; k = next)
        {
            next = i_xml_walk(n, k);
            if (k->type != i_TEXT)
                continue;
            if (k->prev != NULL && k->prev->type == i_TEXT)
            {
                i_Node *p = k->prev;
                size_t was = (size_t)p->len;
                char *t = i_alloc(was + (size_t)k->len + 1);
                memcpy(t, p->value, was);
                memcpy(t + was, k->value, (size_t)k->len);
                i_setvalue(p, t, was + (size_t)k->len);
                free(t);
                p->after = k->after;
                i_unlink(k);
            }
        }
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int32_t i_nodetype(GxVar v)
{
    if (v.vt == GXV_STRING)
    {
        int i;
        for (i = 1; i <= 11; ++i)
            if (gx_ieq(gx_cstr(v.u.s), i_typename(i)))
                return i;
        return 0;
    }
    return (int32_t)gx_v2ll(v);
}

static i_Node *i_create(i_Doc *d, int32_t type, GxStr name, GxStr ns)
{
    static const char *const what[] = {"", "ELEMENT", "ATTRIBUTE", "", "", "", "", "PROCESSINGINSTRUCTION"};
    i_Node *n;
    switch (type)
    {
    case i_ELEMENT:
    case i_ATTRIBUTE:
    case i_PI:
        i_checkname(name, what[type]);
        n = i_node(d, type, gx_cstr(name), (size_t)name->len);
        if (ns != NULL && ns->len > 0)
            n->ns = i_hdup(d, ns->s, (size_t)ns->len);
        else if (type == i_ATTRIBUTE && i_xml_isns(n->name))
            n->ns = i_XMLNS;
        return n;
    case i_TEXT:
    case i_CDATA:
    case i_COMMENT:
    case i_FRAGMENT:
        return i_node(d, type, NULL, 0);
    default:
        i_errf(5, "createNode makes no node of that type");
    }
}

static int i_docmember(i_Doc *d, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct
    {
        const char *name;
        int type;
        int named; /* its first argument is the name; else (or then the second) its value */
        int nargs;
    } makes[] = {{"createElement", i_ELEMENT, 1, 1},   {"createAttribute", i_ATTRIBUTE, 1, 1}, {"createTextNode", i_TEXT, 0, 1},
                 {"createComment", i_COMMENT, 0, 1},   {"createCDATASection", i_CDATA, 0, 1},  {"createProcessingInstruction", i_PI, 1, 2},
                 {"createDocumentFragment", i_FRAGMENT, 0, 0}};
    int call = (kind & GX_METHOD) != 0, get = (kind & (GX_GET | GX_METHOD)) != 0;
    i_Args st = {0};
    size_t i;
    int *flag;

    for (i = 0; call && i < sizeof(makes) / sizeof(*makes); ++i)
    {
        if (gx_ieq(name, makes[i].name) && nargs == makes[i].nargs)
        {
            GxStr a = nargs > 0 ? i_argstr(&st, args[0]) : NULL, b = nargs > 1 ? i_argstr(&st, args[1]) : NULL;
            i_Node *n = i_create(d, makes[i].type, a, NULL);
            if (!makes[i].named)
                b = a;
            if (makes[i].type == i_PI && strcmp(n->name, "xml") == 0 && b != NULL)
            {
                /* (its values in "" as the parser writes them) */
                char *t = i_dup(b->s, (size_t)b->len), *p;
                for (p = t; *p != '\0'; ++p)
                    if (*p == '\'')
                        *p = '"';
                i_setvalue(n, t, (size_t)b->len);
                free(t);
            }
            else if (n->type != i_ELEMENT && n->type != i_ATTRIBUTE && n->type != i_FRAGMENT)
                i_settext(n, b);
            i_argsdone(&st);
            *result = i_vo(i_wrap(n));
            return 1;
        }
    }
    if (gx_ieq(name, "createNode") && call && (nargs == 2 || nargs == 3))
    {
        int32_t type = i_nodetype(args[0]);
        GxStr a = i_argstr(&st, args[1]), b = nargs == 3 ? i_argstr(&st, args[2]) : NULL;
        i_Node *n = i_create(d, type, a, b);
        i_argsdone(&st);
        *result = i_vo(i_wrap(n));
        return 1;
    }
    if (gx_ieq(name, "loadXML") && call && nargs == 1)
    {
        GxStr s = i_argstr(&st, args[0]);
        const char *t = gx_cstr(s);
        size_t len = s != NULL ? (size_t)s->len : 0;
        i_clear(d);
        if (len >= 3 && memcmp(t, "\xEF\xBB\xBF", 3) == 0)
            t += 3, len -= 3;
        *result = gx_vfromb(GX_B(i_read(d, t, len)));
        i_argsdone(&st);
        return 1;
    }
    if (gx_ieq(name, "load") && call && nargs == 1)
    {
        if (args[0].vt == GXV_OBJECT)
        {
            GxVar x = i_xml(i_mustnode(args[0]));
            i_clear(d);
            *result = gx_vfromb(GX_B(i_read(d, gx_cstr(x.u.s), x.u.s != NULL ? (size_t)x.u.s->len : 0)));
            gx_vfree(&x);
            return 1;
        }
        if (args[0].vt == (GXV_ARRAY | GXV_BYTE))
        {
            /* (an HTTP's ResponseBody) */
            GxArray *a = args[0].u.a;
            i_clear(d);
            *result = gx_vfromb(GX_B(i_readbytes(d, a != NULL ? a->data : "", a != NULL ? (int32_t)gx_acount(a) : 0, 0)));
            return 1;
        }
        *result = gx_vfromb(GX_B(i_load(d, i_argstr(&st, args[0]))));
        i_argsdone(&st);
        return 1;
    }
    if (gx_ieq(name, "save") && call && nargs == 1)
    {
        if (args[0].vt == GXV_OBJECT)
        {
            i_Node *to = i_mustnode(args[0]);
            GxVar x = i_xml(&d->node);
            if (to->type != i_DOCUMENT)
            {
                gx_vfree(&x);
                gx_err(13);
            }
            i_clear(to->doc);
            i_read(to->doc, gx_cstr(x.u.s), x.u.s != NULL ? (size_t)x.u.s->len : 0);
            gx_vfree(&x);
            return 1;
        }
        i_save(d, i_argstr(&st, args[0]));
        i_argsdone(&st);
        return 1;
    }
    if (gx_ieq(name, "documentElement"))
    {
        i_Node *was = i_element(&d->node), *n;
        if (get && nargs == 0)
        {
            *result = i_vo(i_wrap(was));
            return 1;
        }
        if ((kind & (GX_SET | GX_LET)) && nargs == 1)
        {
            n = i_mustnode(args[0]);
            if (n->type != i_ELEMENT)
                i_wrongtype(n);
            i_checkinto(&d->node, n, was);
            i_insert(&d->node, n, was);
            if (was != NULL && was != n)
                i_unlink(was);
            return 1;
        }
    }
    if (gx_ieq(name, "doctype") && get && nargs == 0)
    {
        i_Node *n;
        for (n = d->node.first; n != NULL && n->type != i_DOCTYPE; n = n->next)
            ;
        *result = i_vo(i_wrap(n));
        return 1;
    }
    if (gx_ieq(name, "parseError") && get && nargs == 0)
    {
        i_ErrObj *e = (i_ErrObj *)gx_onew(&gx_domparseerror_class);
        e->f = d->fault;
        e->f.reason = d->fault.reason != NULL ? i_dup(d->fault.reason, strlen(d->fault.reason)) : NULL;
        e->f.src = d->fault.src != NULL ? i_dup(d->fault.src, strlen(d->fault.src)) : NULL;
        e->url = d->url != NULL ? i_dup(d->url, strlen(d->url)) : NULL;
        *result = i_vo(&e->base);
        return 1;
    }
    if (gx_ieq(name, "url") && get && nargs == 0)
    {
        *result = i_vs(d->url != NULL ? d->url : "", d->url != NULL ? strlen(d->url) : 0);
        return 1;
    }
    if (gx_ieq(name, "readyState") && get && nargs == 0)
    {
        *result = gx_vfromi(4, GXV_LONG); /* (Load comes back when it is done) */
        return 1;
    }
    if (gx_ieq(name, "abort") && call && nargs == 0)
        return 1;
    flag = gx_ieq(name, "async") ? &d->async : gx_ieq(name, "validateOnParse") ? &d->validate : gx_ieq(name, "resolveExternals") ? &d->resolve :
           gx_ieq(name, "preserveWhiteSpace") ? &d->preserve : NULL;
    if (flag != NULL)
    {
        if (get && nargs == 0)
        {
            *result = gx_vfromb(GX_B(*flag));
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            *flag = gx_v2b(args[0]) != 0;
            return 1;
        }
    }
    if ((gx_ieq(name, "setProperty") && call && nargs == 2) || (gx_ieq(name, "getProperty") && get && nargs == 1))
    {
        GxStr what = i_argstr(&st, args[0]);
        if (gx_ieq(gx_cstr(what), "SelectionNamespaces"))
        {
            if (nargs == 1)
                *result = i_vs(d->namespaces != NULL ? d->namespaces : "", d->namespaces != NULL ? strlen(d->namespaces) : 0);
            else
            {
                GxStr s = i_argstr(&st, args[1]);
                free(d->namespaces);
                d->namespaces = i_dup(gx_cstr(s), s != NULL ? (size_t)s->len : 0);
            }
        }
        else if (gx_ieq(gx_cstr(what), "SelectionLanguage"))
        {
            if (nargs == 1)
                *result = i_vs("XPath", 5);
            else if (!gx_ieq(gx_cstr(i_argstr(&st, args[1])), "XPath"))
                i_errf(5, "SelectionLanguage is XPath");
        }
        else if (nargs == 1) /* (others are of what is not there: ProhibitDTD, MaxXMLSize ...) */
            i_errf(5, "The property name is invalid.");
        i_argsdone(&st);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_dom_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Node *n = ((i_Dom *)o)->n;
    int call = (kind & GX_METHOD) != 0, get = (kind & (GX_GET | GX_METHOD)) != 0, let = (kind & GX_LET) != 0 && nargs == 1;
    int valued = n->type != i_ELEMENT && n->type != i_DOCUMENT && n->type != i_FRAGMENT && n->type != i_DOCTYPE;
    i_Args st = {0};

    if (get && nargs == 0)
    {
        size_t k = i_prefixlen(n->name);
        if (gx_ieq(name, "nodeName") || (gx_ieq(name, "tagName") && n->type == i_ELEMENT) ||
            (gx_ieq(name, "name") && (n->type == i_ATTRIBUTE || n->type == i_DOCTYPE)) || (gx_ieq(name, "target") && n->type == i_PI))
            *result = i_vs(n->name, strlen(n->name));
        else if (gx_ieq(name, "nodeType"))
            *result = gx_vfromi(n->type, GXV_LONG);
        else if (gx_ieq(name, "nodeTypeString"))
            *result = i_vs(i_typename(n->type), strlen(i_typename(n->type)));
        else if (gx_ieq(name, "nodeValue") || (valued && (gx_ieq(name, "data") || gx_ieq(name, "value"))))
            *result = valued ? i_vs(n->value, (size_t)n->len) : gx_vnull();
        else if (gx_ieq(name, "text"))
            *result = i_text(n);
        else if (gx_ieq(name, "nodeTypedValue"))
            *result = n->type == i_DOCUMENT ? gx_vnull() : i_text(n);
        else if (gx_ieq(name, "xml"))
            *result = i_xml(n);
        else if (gx_ieq(name, "parentNode"))
            *result = i_vo(i_wrap(n->type == i_ATTRIBUTE ? NULL : n->up));
        else if (gx_ieq(name, "firstChild"))
            *result = i_vo(i_wrap(n->first));
        else if (gx_ieq(name, "lastChild"))
            *result = i_vo(i_wrap(n->last));
        else if (gx_ieq(name, "previousSibling"))
            *result = i_vo(i_wrap(n->type == i_ATTRIBUTE ? NULL : n->prev));
        else if (gx_ieq(name, "nextSibling"))
            *result = i_vo(i_wrap(n->type == i_ATTRIBUTE ? NULL : n->next));
        else if (gx_ieq(name, "childNodes"))
            *result = i_vo(i_list(L_CHILDREN, n, NULL, 0));
        else if (gx_ieq(name, "attributes"))
            *result = i_vo(n->type == i_ELEMENT ? i_list(L_ATTRS, n, NULL, 0) : NULL);
        else if (gx_ieq(name, "hasChildNodes"))
            *result = gx_vfromb(GX_B(n->first != NULL));
        else if (gx_ieq(name, "ownerDocument"))
            *result = i_vo(i_wrap(n->type == i_DOCUMENT ? NULL : &n->doc->node));
        else if (gx_ieq(name, "baseName"))
            *result = n->type == i_ELEMENT || n->type == i_ATTRIBUTE || n->type == i_PI ? i_vs(n->name + (k > 0 ? k + 1 : 0), strlen(n->name + (k > 0 ? k + 1 : 0))) : i_vs("", 0);
        else if (gx_ieq(name, "prefix"))
            *result = i_vs(n->name, k);
        else if (gx_ieq(name, "namespaceURI"))
            *result = i_vs(n->ns, strlen(n->ns));
        else if (gx_ieq(name, "specified") || gx_ieq(name, "parsed"))
            *result = gx_vfromb(-1);
        else if (gx_ieq(name, "dataType"))
            *result = gx_vnull();
        else if (n->type == i_DOCUMENT)
            return i_docmember(n->doc, name, kind, nargs, args, result);
        else if (n->type == i_ELEMENT)
            return i_elementmember(n, name, kind, nargs, args, result);
        else if (n->type == i_TEXT || n->type == i_CDATA || n->type == i_COMMENT)
            return i_chardata(n, name, kind, nargs, args, result);
        else
            return 0;
        return 1;
    }
    if (let && (gx_ieq(name, "text") || gx_ieq(name, "nodeValue") || gx_ieq(name, "nodeTypedValue") || (valued && (gx_ieq(name, "data") || gx_ieq(name, "value")))))
    {
        GxStr s = i_argstr(&st, args[0]);
        if (!valued && gx_ieq(name, "nodeValue"))
            i_wrongtype(n);
        i_settext(n, s);
        i_argsdone(&st);
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "selectNodes"))
    {
        *result = i_select(n, args[0], 0);
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "selectSingleNode"))
    {
        *result = i_select(n, args[0], 1);
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "getElementsByTagName") && (n->type == i_ELEMENT || n->type == i_DOCUMENT))
    {
        *result = i_bytag(n, args[0]);
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "cloneNode"))
    {
        int deep = gx_v2b(args[0]) != 0;
        if (n->type == i_DOCUMENT)
        {
            /* A document of its own */
            GxObj *c = gx_onew(&gx_domdocument_class);
            i_Doc *d = ((i_Dom *)c)->n->doc;
            d->preserve = n->doc->preserve;
            if (deep && n->first != NULL)
            {
                GxVar x = i_xml(n);
                i_read(d, gx_cstr(x.u.s), x.u.s != NULL ? (size_t)x.u.s->len : 0);
                gx_vfree(&x);
            }
            *result = i_vo(c);
            return 1;
        }
        *result = i_vo(i_wrap(i_clone(n, deep)));
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "appendChild"))
    {
        i_Node *k = i_mustnode(args[0]);
        i_checkinto(n, k, NULL);
        i_insert(n, k, NULL);
        *result = i_vo(i_wrap(k));
        return 1;
    }
    if (call && nargs == 2 && gx_ieq(name, "insertBefore"))
    {
        i_Node *k = i_mustnode(args[0]), *ref = args[1].vt == GXV_NULL || args[1].vt == GXV_EMPTY || gx_ismissing(args[1]) ? NULL : i_argnode(args[1]);
        if (ref != NULL && (ref->up != n || ref->type == i_ATTRIBUTE))
            i_errf(5, "Insert position node must be a Child of the node to insert under.");
        i_checkinto(n, k, NULL);
        i_insert(n, k, ref);
        *result = i_vo(i_wrap(k));
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "insertBefore"))
        return i_dom_invoke(o, "appendChild", kind, nargs, args, result);
    if (call && nargs == 2 && gx_ieq(name, "replaceChild"))
    {
        i_Node *k = i_mustnode(args[0]), *was = i_mustnode(args[1]);
        if (was->up != n || was->type == i_ATTRIBUTE)
            i_errf(5, "The parameter node is not a child of this node.");
        i_checkinto(n, k, was);
        if (k != was)
        {
            i_insert(n, k, was);
            i_unlink(was);
        }
        *result = i_vo(i_wrap(was));
        return 1;
    }
    if (call && nargs == 1 && gx_ieq(name, "removeChild"))
    {
        i_Node *k = i_mustnode(args[0]);
        if (k->up != n || k->type == i_ATTRIBUTE)
            i_errf(5, "The parameter node is not a child of this node.");
        i_unlink(k);
        *result = i_vo(i_wrap(k));
        return 1;
    }
    if (n->type == i_DOCUMENT)
        return i_docmember(n->doc, name, kind, nargs, args, result);
    if (n->type == i_ELEMENT)
        return i_elementmember(n, name, kind, nargs, args, result);
    if (n->type == i_TEXT || n->type == i_CDATA || n->type == i_COMMENT)
        return i_chardata(n, name, kind, nargs, args, result);
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The i-th (from 0) of a list; NULL: there is none */
static i_Node *i_nth(const i_List *l, int64_t i)
{
    i_Node *n;
    if (i < 0)
        return NULL;
    if (l->kind == L_FIXED)
        return i < l->n ? l->v[i] : NULL;
    for (n = l->kind == L_ATTRS ? l->of->attr : l->of->first; n != NULL && i > 0; --i)
        n = n->next;
    return n;
}

static int32_t i_count(const i_List *l)
{
    const i_Node *n;
    int32_t k = 0;
    if (l->kind == L_FIXED)
        return l->n;
    for (n = l->kind == L_ATTRS ? l->of->attr : l->of->first; n != NULL; n = n->next)
        ++k;
    return k;
}

static int i_list_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_List *l = (i_List *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0;
    if (gx_ieq(name, "Item") && get && nargs == 1)
    {
        *result = i_vo(i_wrap(i_nth(l, gx_v2ll(args[0]))));
        return 1;
    }
    if (gx_ieq(name, "Length") && get && nargs == 0)
    {
        *result = gx_vfromi(i_count(l), GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "nextNode") && (kind & GX_METHOD) && nargs == 0)
    {
        i_Node *n = i_nth(l, l->pos);
        if (n != NULL)
            l->pos++;
        *result = i_vo(i_wrap(n));
        return 1;
    }
    if (gx_ieq(name, "reset") && (kind & GX_METHOD) && nargs == 0)
    {
        l->pos = 0;
        return 1;
    }
    if (gx_ieq(name, "_NewEnum") && get && nargs == 0)
    {
        int32_t n = i_count(l), i;
        GxVar *v = i_alloc(sizeof(*v) * (size_t)(n + 1));
        i_Node *k = l->kind == L_FIXED ? NULL : l->kind == L_ATTRS ? l->of->attr : l->of->first;
        for (i = 0; i < n; ++i)
        {
            v[i] = i_vo(i_wrap(l->kind == L_FIXED ? l->v[i] : k));
            if (k != NULL)
                k = k->next;
        }
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(n, v);
        for (i = 0; i < n; ++i)
            gx_vfree(&v[i]);
        free(v);
        return 1;
    }
    if (l->kind == L_ATTRS && (kind & GX_METHOD) && nargs == 1)
    {
        GxObj *e;
        int done = 0;
        if (gx_ieq(name, "getNamedItem") || gx_ieq(name, "removeNamedItem"))
        {
            i_Args st = {0};
            GxStr s = i_argstr(&st, args[0]);
            i_Node *a = i_attr(l->of, gx_cstr(s));
            i_argsdone(&st);
            if (a != NULL && gx_ieq(name, "removeNamedItem"))
                i_unlink(a);
            *result = i_vo(i_wrap(a));
            return 1;
        }
        if (gx_ieq(name, "setNamedItem"))
        {
            GxVar was = {0};
            e = i_wrap(l->of);
            done = i_elementmember(l->of, "setAttributeNode", GX_METHOD, 1, args, &was);
            gx_vfree(&was);
            gx_ofree(&e);
            gx_vset(result, args[0]);
        }
        return done;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_err_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    const i_ErrObj *e = (const i_ErrObj *)o;
    const char *s;
    (void)args;
    if (!(kind & (GX_GET | GX_METHOD)) || nargs != 0)
        return 0;
    if (gx_ieq(name, "errorCode"))
        *result = gx_vfromi(e->f.code, GXV_LONG);
    else if (gx_ieq(name, "line"))
        *result = gx_vfromi(e->f.line, GXV_LONG);
    else if (gx_ieq(name, "linepos"))
        *result = gx_vfromi(e->f.linepos, GXV_LONG);
    else if (gx_ieq(name, "filepos"))
        *result = gx_vfromi(e->f.filepos, GXV_LONG);
    else if (gx_ieq(name, "reason") || gx_ieq(name, "srcText") || gx_ieq(name, "url"))
    {
        s = gx_ieq(name, "reason") ? e->f.reason : gx_ieq(name, "url") ? e->url : e->f.src;
        *result = i_vs(s != NULL ? s : "", s != NULL ? strlen(s) : 0);
    }
    else
        return 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Every node is an IXMLDOMNode too */
static const GxClass *const i_ISNODE[] = {&gx_domnode_class, NULL};
static const GxClass *const i_ISTEXT[] = {&gx_domnode_class, &gx_domtext_class, NULL};
static const GxClass *const i_ISLIST[] = {&gx_domnodelist_class, NULL};

#define i_NODECLASS(id, name, impl) const GxClass id = {name, sizeof(i_Dom), NULL, NULL, i_dom_fields, i_dom_invoke, impl}

const GxClass gx_domdocument_class = {"DOMDocument", sizeof(i_Dom), i_doc_init, NULL, i_dom_fields, i_dom_invoke, i_ISNODE};
i_NODECLASS(gx_domnode_class, "IXMLDOMNode", NULL);
i_NODECLASS(gx_domelement_class, "IXMLDOMElement", i_ISNODE);
i_NODECLASS(gx_domattribute_class, "IXMLDOMAttribute", i_ISNODE);
i_NODECLASS(gx_domtext_class, "IXMLDOMText", i_ISNODE);
i_NODECLASS(gx_domcdata_class, "IXMLDOMCDATASection", i_ISTEXT);
i_NODECLASS(gx_domcomment_class, "IXMLDOMComment", i_ISNODE);
i_NODECLASS(gx_dompi_class, "IXMLDOMProcessingInstruction", i_ISNODE);
i_NODECLASS(gx_domdoctype_class, "IXMLDOMDocumentType", i_ISNODE);
i_NODECLASS(gx_domfragment_class, "IXMLDOMDocumentFragment", i_ISNODE);
const GxClass gx_domnodelist_class = {"IXMLDOMNodeList", sizeof(i_List), NULL, NULL, i_list_fields, i_list_invoke, NULL};
const GxClass gx_domselection_class = {"IXMLDOMSelection", sizeof(i_List), NULL, NULL, i_list_fields, i_list_invoke, i_ISLIST};
const GxClass gx_domnamednodemap_class = {"IXMLDOMNamedNodeMap", sizeof(i_List), NULL, NULL, i_list_fields, i_list_invoke, NULL};
const GxClass gx_domparseerror_class = {"IXMLDOMParseError", sizeof(i_ErrObj), NULL, NULL, i_err_fields, i_err_invoke, NULL};

/* A document of bytes that came from somewhere (an HTTP's ResponseXML): empty when they are no XML */
GxObj *i_dom_new(const char *b, int32_t len, int32_t cp)
{
    GxObj *o = gx_onew(&gx_domdocument_class);
    i_readbytes(((i_Dom *)o)->n->doc, b, len, cp);
    return o;
}

/* A document's XML; 0: o is none */
int i_dom_text(GxObj *o, GxVar *xml)
{
    if (o == NULL || o->cls != &gx_domdocument_class)
        return 0;
    *xml = i_xml(((i_Dom *)o)->n);
    return 1;
}

static const GxClass *i_class(const i_Node *n)
{
    switch (n->type)
    {
    case i_ELEMENT:
        return &gx_domelement_class;
    case i_ATTRIBUTE:
        return &gx_domattribute_class;
    case i_TEXT:
        return &gx_domtext_class;
    case i_CDATA:
        return &gx_domcdata_class;
    case i_COMMENT:
        return &gx_domcomment_class;
    case i_PI:
        return &gx_dompi_class;
    case i_DOCTYPE:
        return &gx_domdoctype_class;
    case i_FRAGMENT:
        return &gx_domfragment_class;
    default:
        return &gx_domdocument_class;
    }
}
