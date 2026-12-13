/* AES-X -- what FlyDials took from Pure C's libraries and TOS (GemX's third_party/flydials/gemx.c, on
 * Windows), in its Pure C ints: the 200 Hz count; vqt_devinfo knows the screen; vq_gdos says GDOS is
 * there (the fonts at any size).  vst_arbpt and stricmp are the Pure C profile's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

/* TOS's _hz_200 (0x4BA), which FlyDials' popups and list manager read: the system's clock in
 * 200ths of a second */
long __fd_hz200(void)
{
    return (long)(GetTickCount64() / 5);
}

int vq_gdos(void)
{
    return 1;
}

void vqt_devinfo(int handle, int devnum, int *devexists, char *devstr)
{
    (void)handle;
    *devexists = devnum == 1;
    strcpy(devstr, devnum == 1 ? "SCREEN" : "");
}
