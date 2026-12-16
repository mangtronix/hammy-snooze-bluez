/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
#ifndef FM1TRAINER_MIDI_MAC_H
#define FM1TRAINER_MIDI_MAC_H

#include <stdint.h>

typedef struct midi_mac midi_mac_t;
/* one channel message (2 or 3 bytes), called on CoreMIDI's thread */
typedef void (*midi_mac_cb)(void *ctx, const uint8_t *msg, int len);

midi_mac_t *midi_mac_open(midi_mac_cb cb, void *ctx);   /* NULL: CoreMIDI would not start */
const char *midi_mac_names(const midi_mac_t *m);        /* the keyboards being listened to, "" for none */
void midi_mac_close(midi_mac_t *m);

#endif
