// input.c - Input handling source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

#include "velocity.h"

unsigned char g_key_down[K_COUNT];
unsigned char g_key_press[K_COUNT];
int g_last_key = K_NONE;

void input_new_frame(void)
{
    memset(g_key_press, 0, sizeof(g_key_press));
    g_last_key = K_NONE;
}

int act_down(int action)
{
    if (action < 0 || action >= ACT_COUNT)
        return 0;
    return g_key_down[g_cfg.key[action]];
}

int act_press(int action)
{
    if (action < 0 || action >= ACT_COUNT)
        return 0;
    return g_key_press[g_cfg.key[action]];
}

const char *key_name(int k)
{
    static const char *names[K_COUNT] = {
        "-",
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
        "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
        "UP", "DOWN", "LEFT", "RIGHT",
        "SPACE", "ENTER", "ESC", "TAB", "BACKSPACE",
        "SHIFT", "CTRL", "ALT",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
        "F9", "F10", "F11", "F12"
    };
    if (k < 0 || k >= K_COUNT)
        return "?";
    return names[k];
}
