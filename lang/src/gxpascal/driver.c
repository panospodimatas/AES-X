/*
 * AES-X
 * gxPascal: the compiler's API
 */

#include "np.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

NPascal *npascal_create(void)
{
    NPascal *np = calloc(1, sizeof(NPascal));
    np->mode = MODE_DELPHI;
    np->load = np_load_default;
    np->loaduser = np;
    return np;
}

/*---------------------------------------------------------------------------*/

void npascal_destroy(NPascal **pnp)
{
    NPascal *np = *pnp;
    int i;
    if (np == NULL)
        return;
    for (i = 0; i < np->outs.n; i++)
        buf_free(&((Out *)np->outs.p[i])->text);
    for (i = 0; i < np->blocks.n; i++)
        free(np->blocks.p[i]);
    free(np->blocks.p);
    free(np->srcpath);
    free(np->srctext);
    free(np);
    *pnp = NULL;
}

/*---------------------------------------------------------------------------*/

void npascal_loader(NPascal *np, NPLoad load, void *user)
{
    np->load = load;
    np->loaduser = user;
}

/*---------------------------------------------------------------------------*/

/* A unit starts with the command line's symbols, and its {$DEFINE} and {$UNDEF} are its own
 * (Free Vision's platform.inc takes WINDOWS away for its units only) */
void np_unit_defines(NPascal *np, Unit *u)
{
    int i;
    memset(&u->defines, 0, sizeof(u->defines));
    for (i = 0; i < np->defines.n; i++)
        vec_push(np, &u->defines, np->defines.p[i]);
    u->owndefs = 1;
}

/*---------------------------------------------------------------------------*/

void npascal_define(NPascal *np, const char *name)
{
    vec_push(np, &np->defines, np_lower(np, name));
}

/*---------------------------------------------------------------------------*/

/* A symbol defined no more (the target's, say: -U MSWINDOWS builds the non-Windows way) */
void npascal_undefine(NPascal *np, const char *name)
{
    int i, j = 0;
    for (i = 0; i < np->defines.n; i++)
        if (!np_eq((const char *)np->defines.p[i], name))
            np->defines.p[j++] = np->defines.p[i];
    np->defines.n = j;
}

/*---------------------------------------------------------------------------*/

int npascal_mode(NPascal *np, const char *mode)
{
    if (np_eq(mode, "delphi"))
        np->mode = MODE_DELPHI;
    else if (np_eq(mode, "tp"))
        np->mode = MODE_TP;
    else if (np_eq(mode, "purepascal"))
        np->mode = MODE_PUREPASCAL;
    else if (np_eq(mode, "stpascal"))
        np->mode = MODE_STPASCAL;
    else if (np_eq(mode, "personal"))
        np->mode = MODE_PERSONAL;
    else if (np_eq(mode, "fpc"))
        np->mode = MODE_FPC;
    else
        return 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

void npascal_source(NPascal *np, const char *pathname, const char *text, uint32_t size)
{
    free(np->srcpath);
    free(np->srctext);
    np->srcpath = malloc(strlen(pathname) + 1);
    strcpy(np->srcpath, pathname);
    np->srctext = malloc((size_t)size + 1);
    memcpy(np->srctext, text, size);
    np->srctext[size] = '\0';
    np->srcsize = size;
}

/*---------------------------------------------------------------------------*/

/* The units in the order their initializations run: what a unit uses first */
static void i_order(NPascal *np, Unit *u, Vec *out, Vec *seen)
{
    int i;
    for (i = 0; i < seen->n; i++)
    {
        if (seen->p[i] == u)
            return;
    }
    vec_push(np, seen, u);
    for (i = 0; i < u->uses.n; i++)
        i_order(np, u->uses.p[i], out, seen);
    vec_push(np, out, u);
}

/*---------------------------------------------------------------------------*/

uint32_t npascal_compile(NPascal *np)
{
    Unit *prog;
    Vec order = {0}, seen = {0};
    int i, done;
    if (np->srcpath == NULL)
        return 0;
    {
        /* the predefined symbols of the mode */
        static const char *const modes[] = {"GXPASCAL", "FPC_DELPHI", "VER_TP", "PUREPASCAL", "STPASCAL", "PERSONALPASCAL", "FPC"};
        npascal_define(np, modes[0]);
        npascal_define(np, modes[np->mode + 1]);
        /* every target's bytes are little-endian (a target, -T, says the rest), but a big-endian one's: (A12)
           tos-m68k, its -T ENDIAN_BIG */
        for (i = 0; i < np->defines.n && !np_eq((const char *)np->defines.p[i], "ENDIAN_BIG"); i++)
            ;
        if (i == np->defines.n)
        {
            npascal_define(np, "ENDIAN_LITTLE");
            npascal_define(np, "FPC_LITTLE_ENDIAN");
        }
    }
    np_system(np);
    {
        /* System's Pascal part: TObject, Exception */
        Pos nopos = {0};
        Unit *su = np_unit(np, "System", nopos, NULL);
        if (su != NULL)
        {
            Sym *e = scope_find(su->iface, "exception");
            np->t_exception = e != NULL ? e->ty : NULL;
        }
    }
    prog = ar_alloc(np, sizeof(Unit));
    prog->path = ar_strdup(np, np->srcpath);
    prog->text = np->srctext;
    prog->size = np->srcsize;
    prog->isprogram = 1;
    prog->mode = np->mode;
    prog->shortstrings = MODE_OLD(np->mode);
    prog->fpcdialect = np->mode == MODE_FPC;
    prog->iocheck = 1;
    prog->enumsize = np->mode == MODE_FPC ? 4 : 0;
    prog->setalloc = np->mode == MODE_FPC ? 0 : 1;
    np_unit_defines(np, prog);
    prog->name = "Program";
    prog->key = "program";
    prog->cname = "Program";
    np->program = prog;
    if (np->sysunit != NULL)
    {
        vec_push(np, &prog->uses, np->sysunit);
        prog->nifaceuses = prog->uses.n;
    }
    np_parse_program(np, prog);
    /* the units' implementations: each may use more units */
    do
    {
        done = 1;
        for (i = 0; i < np->units.n; i++)
        {
            Unit *u = np->units.p[i];
            if (u->state == U_READY)
            {
                np_parse_implementation(np, u);
                done = 0;
            }
        }
        /* a unit's form: its binder unit, one more to read */
        if (done && np->nerrors == 0 && np_forms(np))
            done = 0;
        /* the generics' instances: their methods' bodies (which may make more) */
        if (done && np_generic_bodies(np))
            done = 0;
    } while (!done);
    /* the program uses Rtti: its types' extended information (more routines, maybe more instances) */
    if (np->nerrors == 0)
    {
        for (i = 0; i < np->units.n && !np->rttiext; i++)
        {
            if (np_eq(((Unit *)np->units.p[i])->name, "Rtti"))
                np->rttiext = 1;
        }
        if (np->rttiext)
        {
            np_rtti_ext(np);
            while (np->nerrors == 0 && np_generic_bodies(np))
                ;
        }
    }
    np_generic_merge(np);
    if (np->nerrors > 0)
        return (uint32_t)np->nerrors;
    i_order(np, prog, &order, &seen);
    np->units = order;
    if (!np->noemit)
        np_emit(np);
    return (uint32_t)np->nerrors;
}

/*---------------------------------------------------------------------------*/

uint32_t npascal_nmessages(const NPascal *np)
{
    return (uint32_t)np->messages.n;
}

/*---------------------------------------------------------------------------*/

const char *npascal_message(const NPascal *np, uint32_t index)
{
    return index < (uint32_t)np->messages.n ? np->messages.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

uint32_t npascal_noutputs(const NPascal *np)
{
    return (uint32_t)np->outs.n;
}

/*---------------------------------------------------------------------------*/

const char *npascal_output_name(const NPascal *np, uint32_t index)
{
    return index < (uint32_t)np->outs.n ? ((Out *)np->outs.p[index])->name : NULL;
}

/*---------------------------------------------------------------------------*/

const char *npascal_output(const NPascal *np, uint32_t index, uint32_t *size)
{
    Out *o;
    if (index >= (uint32_t)np->outs.n)
        return NULL;
    o = np->outs.p[index];
    if (size != NULL)
        *size = (uint32_t)o->text.len;
    return o->text.p != NULL ? o->text.p : "";
}
