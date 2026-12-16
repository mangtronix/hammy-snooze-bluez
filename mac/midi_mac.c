/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* MIDI keyboards plugged into the Mac (CoreMIDI): every source is listened to, also ones plugged in later.
 * Channel messages are handed on as plain MIDI 1.0 bytes. An FM-1 is left alone: RemoteFM1 owns its port. */
#include "midi_mac.h"

#include <CoreMIDI/CoreMIDI.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct midi_mac {
    MIDIClientRef client;
    MIDIPortRef port;
    midi_mac_cb cb;
    void *ctx;
    MIDIEndpointRef seen[64];
    int nseen;
    char names[256];
};

static void name_of(MIDIEndpointRef src, char *out, size_t n)
{
    CFStringRef s = NULL;
    out[0] = 0;
    if (MIDIObjectGetStringProperty(src, kMIDIPropertyDisplayName, &s) == noErr && s) {
        CFStringGetCString(s, out, (CFIndex)n, kCFStringEncodingUTF8);
        CFRelease(s);
    }
}

static int is_fm1(const char *name)
{
    return strstr(name, "FM-1") || strstr(name, "FM1") || strstr(name, "RemoteFM");
}

/* connect every source not yet connected; rebuilds the list of names */
static void connect_all(midi_mac_t *m)
{
    ItemCount n = MIDIGetNumberOfSources();
    m->names[0] = 0;
    m->nseen = 0;
    for (ItemCount i = 0; i < n; i++) {
        MIDIEndpointRef src = MIDIGetSource(i);
        char name[96];
        name_of(src, name, sizeof name);
        if (!src || is_fm1(name))
            continue;
        MIDIPortConnectSource(m->port, src, NULL);   /* (again for one already connected: harmless) */
        if (m->nseen < 64)
            m->seen[m->nseen++] = src;
        if (strlen(m->names) + strlen(name) + 3 < sizeof m->names) {
            if (m->names[0])
                strcat(m->names, ", ");
            strcat(m->names, name);
        }
    }
}

midi_mac_t *midi_mac_open(midi_mac_cb cb, void *ctx)
{
    midi_mac_t *m = calloc(1, sizeof *m);
    if (!m)
        return NULL;
    m->cb = cb;
    m->ctx = ctx;
    OSStatus st = MIDIClientCreateWithBlock(CFSTR("hammy-mac"), &m->client, ^(const MIDINotification *msg) {
        if (msg->messageID == kMIDIMsgSetupChanged) {   /* something was plugged in or taken out */
            char was[sizeof m->names];
            memcpy(was, m->names, sizeof was);
            connect_all(m);
            if (strcmp(was, m->names))
                fprintf(stderr, "midi: %s\n", m->names[0] ? m->names : "no keyboard now");
        }
    });
    if (st == noErr)
        st = MIDIInputPortCreateWithProtocol(m->client, CFSTR("in"), kMIDIProtocol_1_0, &m->port,
                                             ^(const MIDIEventList *list, void *ref) {
            (void)ref;
            const MIDIEventPacket *p = &list->packet[0];
            for (UInt32 i = 0; i < list->numPackets; i++) {
                for (UInt32 w = 0; w < p->wordCount; w++) {
                    UInt32 x = p->words[w];
                    UInt32 type = x >> 28;
                    if (type == 2) {   /* a MIDI 1.0 channel message in one word */
                        uint8_t b[3] = {(uint8_t)(x >> 16), (uint8_t)((x >> 8) & 0x7F), (uint8_t)(x & 0x7F)};
                        int len = ((b[0] & 0xF0) == 0xC0 || (b[0] & 0xF0) == 0xD0) ? 2 : 3;
                        m->cb(m->ctx, b, len);
                    } else if (type == 3 || type == 4) {
                        w++;           /* two-word messages (sysex, MIDI 2.0): skipped */
                    } else if (type == 5) {
                        w += 3;
                    }
                }
                p = MIDIEventPacketNext(p);
            }
        });
    if (st != noErr) {
        midi_mac_close(m);
        return NULL;
    }
    connect_all(m);
    return m;
}

const char *midi_mac_names(const midi_mac_t *m) { return m ? m->names : ""; }

void midi_mac_close(midi_mac_t *m)
{
    if (!m)
        return;
    if (m->port)
        MIDIPortDispose(m->port);
    if (m->client)
        MIDIClientDispose(m->client);
    free(m);
}
