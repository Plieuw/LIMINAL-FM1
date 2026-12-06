/* SPDX-License-Identifier: GPL-3.0-only */
/* influence.h: the TIMER5 side of Bluetooth's influence layer (influence.c, included by synth.c later in the one
 * translation unit). ble_app.c hands it what is not a note; a disconnect resets it. */
#ifndef LIMINAL_INFLUENCE_H
#define LIMINAL_INFLUENCE_H
#include <stdint.h>
static void inf_rx(uint32_t pkt);                /* a non-note USB-MIDI packet from BLE (CC, realtime) */
static void inf_reset(void);                     /* the BLE link went: the peer's states go */
#endif
