/* console.c
 * Copyright (C) 2025 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include "console.h"

#include <stdlib.h>

#define FG_MASK (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)

bool console_init(Console *console) {
    if (!console) {
        return false;
    }

    console->handle = NULL;
    console->attributes = 0;

    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        return false;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(handle, &csbi)) {
        return false;
    }

    console->handle = handle;
    console->attributes = csbi.wAttributes;

    return true;
}

/*!
 * @brief
 * Sets the foreground color of the console output.
 *
 * @param console
 * Pointer to a Console.
 * 
 * @param fg
 * The desired foreground color to set.
 */
static void console_set_foreground_color(const Console *console, ConsoleColor fg) {
    if (!console || !console->handle) {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(console->handle, &csbi)) {
        return;
    }

    WORD attrs = csbi.wAttributes;

    if (fg != CONSOLE_COLOR_NONE) {
        attrs = (attrs & ~FG_MASK) | fg;
    }

    SetConsoleTextAttribute(console->handle, attrs);
}

int console_vfprintf_color(
    const Console *console, ConsoleColor foreground,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args) {

    if (!console || !console->handle) {
        return _vftprintf(stream, fmt, args);
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(console->handle, &csbi)) {
        // Fallback to the original initialization attributes
        csbi.wAttributes = console->attributes;
    }

    WORD prev_attr = csbi.wAttributes;

    if (foreground != CONSOLE_COLOR_NONE) {
        console_set_foreground_color(console, foreground);
    }

    int ret = _vftprintf(stream, fmt, args);
    SetConsoleTextAttribute(console->handle, prev_attr);

    return ret;
}

int console_fprintf_color(
    const Console *console, ConsoleColor foreground,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, ...) {

    va_list args;

    va_start(args, fmt);
    int ret = console_vfprintf_color(console, foreground, stream, fmt, args);
    va_end(args);

    return ret;
}

int console_printf_error(
    const Console *console, _Printf_format_string_ const TCHAR *fmt, ...) {

    va_list args;

    va_start(args, fmt);
    int ret = console_vfprintf_color(
        console, CONSOLE_COLOR_RED, stderr, fmt, args);
    va_end(args);

    return ret;
}