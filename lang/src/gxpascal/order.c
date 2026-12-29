/*
 * AES-X
 * gxPascal: what one expression does, from left to right on every C compiler (ncomp/corder.inl)
 */

#include "np.inl"
#include <ctype.h>
#include <string.h>

/* The run time's functions that only give a value, or change what they are given and nothing reads
 * meanwhile.  One that is not here is taken to do something, which costs a name and no more. */
static const char *const i_QUIET[] = {
    "INT64_C", "UINT64_C", "gx_cat", "gx_cstr", "gx_scmp", "gx_sref", "np_char2s", "np_comparetext", "np_dlen", "np_dref", "np_fdiv", "np_floattostr",
    "np_frac", "np_iladd", "np_iocheck", "np_locchar", "np_nz32", "np_nz64", "np_pchar2s", "np_pwchar2s", "np_round", "np_s2pchar", "np_s2ss",
    "np_schar", "np_scmp", "np_scopy", "np_set_in", "np_slen", "np_slower", "np_spos", "np_ss2s", "np_ss_set", "np_stringofchar", "np_supper",
    "np_tmp", "np_trim", "np_trunc", "np_upcase", "np_vr_bool", "np_vr_char", "np_vr_i64", "np_vr_int", "np_vr_ptr", "np_vr_str"};

static int i_constant(const char *p, size_t len)
{
    return len == 8 && memcmp(p, "NPVarRec", 8) == 0;
}

#include <ncomp/corder.inl>

/*---------------------------------------------------------------------------*/

/* text's lines that are inside a function (those that start with a space), in order, after what b has */
void np_order(Buf *b, const char *text)
{
    int names = 0;
    char *line = NULL;
    size_t cap = 0;
    while (*text != '\0')
    {
        const char *end = strchr(text, '\n');
        size_t len = end != NULL ? (size_t)(end - text) : strlen(text);
        if (*text == ' ' && memchr(text, '(', len) != NULL)
        {
            if (len + 1 > cap)
            {
                free(line);
                cap = (len + 1) * 2;
                line = malloc(cap);
            }
            memcpy(line, text, len);
            line[len] = '\0';
            i_statement(b, line, &names);
        }
        else
            buf_addn(b, text, len);
        text += len;
        if (*text == '\n')
        {
            buf_addn(b, "\n", 1);
            ++text;
        }
    }
    free(line);
}
