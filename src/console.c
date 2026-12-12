/* console.c
 * Copyright (C) 2025 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include "console.h"

#include <stdlib.h>

#define FG_MASK (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define BG_MASK (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)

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
 * Sets the foreground and background colors of the console output.
 *
 * @param console
 * Pointer to a Console.
 * 
 * @param bg
 * The desired background color to set.
 *
 * @param fg
 * The desired foreground color to set.
 */
static void console_set_colors(const Console *console, ConsoleColor bg, ConsoleColor fg) {
    if (!console || !console->handle) {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(console->handle, &csbi)) {
        return;
    }

    WORD attrs = csbi.wAttributes;

    if (bg != CONSOLE_COLOR_NONE) {
        attrs = (attrs & ~BG_MASK) | (bg << 4);
    }

    if (fg != CONSOLE_COLOR_NONE) {
        attrs = (attrs & ~FG_MASK) | fg;
    }

    SetConsoleTextAttribute(console->handle, attrs);
}

int console_vfprintf_color(
    const Console *console, ConsoleColor bg, ConsoleColor fg,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args) {

    if (!console || !console->handle) {
        return _vftprintf(stream, fmt, args);
    }

    // If the format string ends with a new line and a background color is used,
    // it's going to leak onto the next line once the console begins scrolling
    // 
    // It's just how the console buffer appears to work and the only fix is to
    // trim the new line, reset the color, then add it back
    size_t len = _tcslen(fmt);
    bool ends_with_newline = (len > 0) && (fmt[len - 1] == '\n');

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(console->handle, &csbi)) {
        // Fallback to the original initialization attributes
        csbi.wAttributes = console->attributes;
    }

    WORD prev_attr = csbi.wAttributes;

    if (bg != CONSOLE_COLOR_NONE || fg != CONSOLE_COLOR_NONE) {
        console_set_colors(console, bg, fg);
    }

    int ret;

    if (!ends_with_newline || bg == CONSOLE_COLOR_NONE) {
        ret = _vftprintf(stream, fmt, args);
        SetConsoleTextAttribute(console->handle, prev_attr);
    } else {
        TCHAR *tmp = _tcsdup(fmt);
        tmp[len - 1] = '\0';

        ret = _vftprintf(stream, tmp, args);

        free(tmp);
        SetConsoleTextAttribute(console->handle, prev_attr);

        if (_puttc('\n', stream) != _TEOF) {
            ret++;
        }
    }

    return ret;
}

int console_fprintf_color(
    const Console *console, ConsoleColor bg, ConsoleColor fg,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, ...) {

    va_list args;
    va_start(args, fmt);

    int ret = console_vfprintf_color(
        console, bg, fg, stream, fmt, args);

    va_end(args);
    return ret;
}

int console_printf_error(
    const Console *console, _Printf_format_string_ const TCHAR *fmt, ...) {

    va_list args;
    va_start(args, fmt);

    int ret = console_vfprintf_color(
        console,
        CONSOLE_COLOR_NONE, CONSOLE_COLOR_RED,
        stderr, fmt, args);

    va_end(args);
    return ret;
}