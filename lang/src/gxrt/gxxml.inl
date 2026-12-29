/*
 * AES-X
 * gxrt: XML's nodes, for gxxml.c (DOMDocument) and gxxpath.c (its selectNodes)
 */

#include "gxrt.h"

/* A node's type: MSXML's numbers */
enum
{
    i_ELEMENT = 1,
    i_ATTRIBUTE = 2,
    i_TEXT = 3,
    i_CDATA = 4,
    i_PI = 7,
    i_COMMENT = 8,
    i_DOCUMENT = 9,
    i_DOCTYPE = 10,
    i_FRAGMENT = 11
};

typedef struct i_node_s i_Node;
typedef struct i_doc_s i_Doc;

struct i_node_s
{
    uint8_t type;
    uint8_t lead;   /* white space before its first child that the parser left out */
    uint8_t after;  /* and after the node itself */
    uint8_t full;   /* an element without children written <a></a> */
    uint32_t order; /* its place in the document (gxxpath.c numbers them) */
    i_Node *up;     /* an attribute's: its element */
    i_Node *prev;
    i_Node *next;
    i_Node *first;
    i_Node *last;
    i_Node *attr;     /* the first of its attributes: they are linked by prev and next */
    const char *name; /* as written, prefix and all */
    const char *ns;   /* its namespace, "" none */
    const char *value;
    int32_t len;
    int32_t cap;
    i_Doc *doc;
    GxObj *obj; /* the program's object for it, while there is one */
};

/* After the ':' of a name */
const char *i_xml_base(const char *name);

/* xmlns, or xmlns:p */
int i_xml_isns(const char *name);

/* The next node in the document's order, attributes left out, inside top; NULL the last */
i_Node *i_xml_walk(const i_Node *top, i_Node *n);

/* The nodes that an XPath expression gives in ctx's place: malloc'd, in the document's order; 0: err says why not */
int i_xpath(i_Node *ctx, const char *expr, const char *namespaces, i_Node ***out, int32_t *count, char *err, size_t errsize);
