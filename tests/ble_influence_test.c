/* SPDX-License-Identifier: GPL-3.0-only */
/* Regression tests for the BLE channel-voice ingress boundary. */
#include <stdint.h>
#include <stdio.h>
#include "../firmware/src/ble_influence.h"

static int check(const char *name, int ok)
{
    printf("%-58s %s\n", name, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}

int main(void)
{
    uint32_t bad = 0;
    static const uint8_t statuses[] = {0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0};
    static const uint8_t cins[] = {8, 9, 10, 11, 12, 13, 14};
    uint32_t i;
    for (i = 0; i < sizeof statuses; i++) {
        uint32_t pkt = cins[i] | (uint32_t)statuses[i] << 8 | 60u << 16 | 100u << 24;
        bad += (uint32_t)check("BLE channel voice is identified for dropping", ble_influence_is_channel_voice(pkt));
    }
    bad += (uint32_t)check("malformed CIN/status mismatch is not channel voice",
        !ble_influence_is_channel_voice(9u | 0x80u << 8));
    bad += (uint32_t)check("BLE realtime clock is not classified as channel voice",
        !ble_influence_is_channel_voice(15u | 0xF8u << 8));
    bad += (uint32_t)check("BLE SysEx is not classified as channel voice",
        !ble_influence_is_channel_voice(4u | 0xF0u << 8));
    printf("%s\n", bad ? "BLE ingress policy FAILED" : "BLE ingress policy tests passed");
    return (int)bad;
}
