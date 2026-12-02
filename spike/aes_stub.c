/* AESVCL spike: what libaes asks of the server and of the parts the spike leaves out.
 * No server: gemsys_ask/gemsys_wait fail, so every call that needs the server answers 0 (A1 replaces
 * them with the in-process AES shell). The file selector, shell, translation and print dialog are not built. */
#include <stddef.h>

const char *gemsys_own_path(void) { return ""; }

short aes_appl_control(short ap_id, short what, void *out) { (void)ap_id; (void)what; (void)out; return 0; }
short aes_shel_get(char *buf, short len) { (void)buf; (void)len; return 0; }
short aes_shel_envrn(char **value, const char *name) { (void)name; if (value) *value = NULL; return 0; }
short aes_shel_rdef(char *cmd, char *dir) { (void)cmd; (void)dir; return 0; }
short aes_shel_wdef(const char *cmd, const char *dir) { (void)cmd; (void)dir; return 0; }
short aes_scrp_write(const char *dir) { (void)dir; return 0; }
void aes_xlate_out(short *msg) { (void)msg; }
void aes_xlate_in(short *msg) { (void)msg; }

void *aes_fslx_open(void) { return NULL; }
short aes_fslx_close(void *fsd) { (void)fsd; return 0; }
void *aes_fslx_do(void) { return NULL; }
short aes_fslx_set_flags(short flags, short *oldval) { (void)flags; (void)oldval; return 0; }

void *aes_pdlg_create(short f) { (void)f; return NULL; }
short aes_pdlg_delete(void *pd) { (void)pd; return 0; }
short aes_pdlg_open(void *pd) { (void)pd; return 0; }
short aes_pdlg_close(void *pd, short *x, short *y) { (void)pd; (void)x; (void)y; return 0; }
short aes_pdlg_evnt(void *pd) { (void)pd; return 0; }

/* more of the parts left out (the spike never calls them) */
short aes_fslx_evnt(void) { return 0; }
short aes_fslx_getnxtfile(void) { return 0; }
short aes_fsel_exinput(void) { return 0; }
short aes_pdlg_update(void) { return 0; }
short aes_pdlg_do(void) { return 0; }
short aes_scrp_read(void) { return 0; }
short aes_shel_write(void) { return 0; }
short aes_shel_read(void) { return 0; }
short aes_shel_put(void) { return 0; }
short aes_appl_bvset(void) { return 0; }
short aes_shel_find(void) { return 0; }
short aes_fsel_input(void) { return 0; }
short aes_scrp_clear(void) { return 0; }
short aes_pdlg_new_settings(void) { return 0; }
short aes_pdlg_set(void) { return 0; }

/* gettext: no catalogues yet, the message itself (the language comes in A5) */
char *bindtextdomain(const char *d, const char *dir) { (void)d; return (char *)dir; }
char *bind_textdomain_codeset(const char *d, const char *c) { (void)d; return (char *)c; }
char *dgettext(const char *d, const char *msg) { (void)d; return (char *)msg; }
void *gemsys_shm_create(const char *name, unsigned long size) { (void)name; (void)size; return NULL; }

/* The in-process "server" of the spike: one slot, every call answered 0. A1 replaces this with GEM.PRG's own
 * handle() (gem/server/gem.c) running in this process. */
#include <stdlib.h>
#include <string.h>
#include "gemshm.h"
static struct gem_state *G;
struct gem_state *gemsys_gem(int *slot)
{
    if (!G) {
        G = calloc(1, sizeof(*G));
        memcpy(G->magic, GEM_MAGIC, sizeof(G->magic));
        G->size = sizeof(*G);
        G->width = 800; G->height = 600;
    }
    if (slot) *slot = 1;
    return G;
}
int gemsys_ask(void)
{
    struct gem_slot *s = &G->slot[1];
    s->intout[0] = 0;
    s->state = GEM_ANSWERED;
    return 0;
}
int gemsys_wait(void) { return 0; }
