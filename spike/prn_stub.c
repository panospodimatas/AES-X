/* printing (vdiprint.c, devices 21-30) is not in the spike: the Windows printer comes later.
 * Apart from gemsys_win.c: windows.h and vdi.h clash on MEDIA_TYPE. */
#include "vdi_int.h"
short vdi_prn_open(short device, const short *in, short *io, const PRN_SETTINGS *s) { (void)device; (void)in; (void)io; (void)s; return 0; }
int vdi_prn_call(struct ws *w, short op, short *c, short *in, short *pt, short *io, short *po) { (void)w; (void)op; (void)c; (void)in; (void)pt; (void)io; (void)po; return 0; }
int vdi_prn_cpyfm_draw(struct ws *w, cairo_surface_t *img, int op, int dx, int dy) { (void)w; (void)img; (void)op; (void)dx; (void)dy; return 0; }
DRV_INFO *v_create_driver_info(short handle, short driver_id) { (void)handle; (void)driver_id; return 0; }
short v_delete_driver_info(short handle, DRV_INFO *drv_info) { (void)handle; (void)drv_info; return 0; }
short v_read_default_settings(short handle, PRN_SETTINGS *settings) { (void)handle; (void)settings; return 0; }
short v_write_default_settings(short handle, PRN_SETTINGS *settings) { (void)handle; (void)settings; return 0; }
