/*
 * AES-X
 * gxBasic: what one expression does, from left to right on every C compiler (ncomp/corder.inl)
 */

#include "gxbasic.inl"
#include <ctype.h>
#include <string.h>

/* The run time's functions that only give a value, or change what they are given and nothing reads
 * meanwhile.  One that is not here is taken to do something, which costs a name and no more. */
static const char *const i_QUIET[] = {
    "GX_B", "INT64_C", "gx_absll", "gx_acount", "gx_addb", "gx_addi", "gx_addl", "gx_addll", "gx_aelem", "gx_ai1", "gx_ai2", "gx_ain", "gx_asc", "gx_ascb",
    "gx_ascw", "gx_cat", "gx_chr", "gx_chrb", "gx_chrw", "gx_cstr", "gx_cur2ll", "gx_curmul", "gx_curstr", "gx_d2b", "gx_d2cur", "gx_d2date",
    "gx_d2f", "gx_d2i", "gx_d2l", "gx_d2ll", "gx_dateadd", "gx_datediff", "gx_datepart", "gx_dateserial", "gx_datestr", "gx_datevalue", "gx_day",
    "gx_divd", "gx_divf", "gx_dstr", "gx_exp", "gx_fd", "gx_ff", "gx_fix", "gx_format_b", "gx_format_date", "gx_format_n", "gx_format_s",
    "gx_format_v", "gx_formatdt", "gx_formatnum", "gx_fstr", "gx_fv", "gx_hex", "gx_hour", "gx_idiv", "gx_instr", "gx_instrb", "gx_instrrev",
    "gx_int", "gx_isarray", "gx_isdate", "gx_isempty", "gx_iserror", "gx_ismissing", "gx_isnull", "gx_isnumeric", "gx_istr", "gx_join", "gx_lbound",
    "gx_lcase", "gx_left", "gx_leftb", "gx_len", "gx_like", "gx_ll2b", "gx_ll2cur", "gx_ll2i", "gx_ll2l", "gx_log", "gx_ltrim", "gx_mid", "gx_mid2",
    "gx_midb", "gx_minute", "gx_mod", "gx_month", "gx_monthname", "gx_mulb", "gx_muli", "gx_mull", "gx_mulll", "gx_oct", "gx_oref", "gx_pow",
    "gx_replace", "gx_rgb", "gx_right", "gx_rightb", "gx_round", "gx_rtrim", "gx_s2bool", "gx_s2d", "gx_s2date", "gx_scmp", "gx_second", "gx_sgn",
    "gx_space", "gx_split", "gx_sqr", "gx_sref", "gx_str_d", "gx_str_f", "gx_str_i", "gx_strcomp", "gx_strconv", "gx_string", "gx_strings",
    "gx_strrev", "gx_subb", "gx_subi", "gx_subl", "gx_subll", "gx_timeserial", "gx_timevalue", "gx_trim", "gx_typename", "gx_typeof", "gx_ubound",
    "gx_ucase", "gx_v2a", "gx_v2b", "gx_v2cur", "gx_v2d", "gx_v2date", "gx_v2ll", "gx_v2o", "gx_v2s", "gx_val", "gx_varray", "gx_vartype", "gx_vcmp",
    "gx_vdec", "gx_velem", "gx_vfroma", "gx_vfromb", "gx_vfromd", "gx_vfromi", "gx_vfromo", "gx_vfroms", "gx_vmissing", "gx_vneg", "gx_vnot",
    "gx_vnull", "gx_vobj", "gx_vop", "gx_vtrue", "gx_weekday", "gx_weekdayname", "gx_year"};

/* GXV_LONG, GXT_LONG, a literal's _L12 */
static int i_constant(const char *p, size_t len)
{
    return len > 2 && ((len > 4 && memcmp(p, "GX", 2) == 0 && (p[2] == 'V' || p[2] == 'T') && p[3] == '_') ||
                       (p[0] == '_' && p[1] == 'L' && isdigit((unsigned char)p[2])));
}

#include <ncomp/corder.inl>

/*---------------------------------------------------------------------------*/

void gx_order(Buf *b, const char *text, int *names)
{
    i_statement(b, text, names);
}
