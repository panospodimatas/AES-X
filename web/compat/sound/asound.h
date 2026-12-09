/* AESXCL for the web (A10): the names GemX's menu bar (gem/server/menu.c) takes from Linux's ALSA control header,
 * so that it builds.  A page has no sound card: /dev/snd/controlC* never opens, its volume control finds none.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AXWEB_SOUND_ASOUND_H
#define AXWEB_SOUND_ASOUND_H

#define SNDRV_CTL_ELEM_IFACE_MIXER      2
#define SNDRV_CTL_ELEM_ACCESS_WRITE     (1 << 1)
#define SNDRV_CTL_ELEM_TYPE_BOOLEAN     1
#define SNDRV_CTL_ELEM_TYPE_INTEGER     2
#define SNDRV_CTL_IOCTL_ELEM_LIST       0x7510
#define SNDRV_CTL_IOCTL_ELEM_INFO       0x7511
#define SNDRV_CTL_IOCTL_ELEM_READ       0x7512
#define SNDRV_CTL_IOCTL_ELEM_WRITE      0x7513

struct snd_ctl_elem_id {
    unsigned int numid;
    int iface;
    unsigned int device, subdevice;
    unsigned char name[44];
    unsigned int index;
};

struct snd_ctl_elem_list {
    unsigned int offset, space, used, count;
    struct snd_ctl_elem_id *pids;
};

struct snd_ctl_elem_info {
    struct snd_ctl_elem_id id;
    int type;
    unsigned int access, count;
    union {
        struct { long min, max, step; } integer;
    } value;
};

struct snd_ctl_elem_value {
    struct snd_ctl_elem_id id;
    union {
        struct { long value[128]; } integer;
    } value;
};

#endif
