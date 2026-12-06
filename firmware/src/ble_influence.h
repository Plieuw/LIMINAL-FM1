/* SPDX-License-Identifier: GPL-3.0-only */
/* BLE influence ingress policy. Channel-voice MIDI is never a control ingress. */
#ifndef LIMINAL_BLE_INFLUENCE_H
#define LIMINAL_BLE_INFLUENCE_H
#include <stdint.h>

/* USB-MIDI packet: CIN in bits 0..3, status in bits 8..15. */
static inline int ble_influence_is_channel_voice(uint32_t pkt)
{
    uint32_t cin = pkt & 15u;
    uint32_t status = (pkt >> 8) & 255u;
    return cin >= 8u && cin <= 14u && (status >> 4) == cin;
}
#endif
