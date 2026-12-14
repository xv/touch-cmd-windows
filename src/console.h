/* console.h
 * Copyright (C) 2025 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#ifndef CONSOLE_H
#define CONSOLE_H

#define WIN32_LEAN_AND_MEAN

#include <stdio.h>
#include <stdbool.h>
#include <windows.h>
#include <tchar.h>

 /*!
  * @brief
  * Represents a console with its handle and attributes.
  */
typedef struct console {
    HANDLE handle;
    WORD attributes;
} Console;

/*!
 * @brief
 * Console colors that can be used as background and foreground
 */
typedef enum console_color {
    // https://ss64.com/nt/color.html
    CONSOLE_COLOR_NONE = -1,
    CONSOLE_COLOR_BLACK = 0x0,
    CONSOLE_COLOR_BLUE = 0x1,
    CONSOLE_COLOR_GREEN = 0x2,
    CONSOLE_COLOR_AQUA = 0x3,
    CONSOLE_COLOR_RED = 0x4,
    CONSOLE_COLOR_PURPLE = 0x5,
    CONSOLE_COLOR_YELLOW = 0x6,
    CONSOLE_COLOR_WHITE = 0x7,
    CONSOLE_COLOR_GRAY = 0x8,
    CONSOLE_COLOR_LIGHT_BLUE = 0x9,
    CONSOLE_COLOR_LIGHT_GREEN = 0xa,
    CONSOLE_COLOR_LIGHT_AQUA = 0xb,
    CONSOLE_COLOR_LIGHT_RED = 0xc,
    CONSOLE_COLOR_LIGHT_PURPLE = 0xd,
    CONSOLE_COLOR_LIGHT_YELLOW = 0xe,
    CONSOLE_COLOR_BRIGHT_WHITE = 0xf
} ConsoleColor;

/*!
 * @brief
 * Initializes a Console by retrieving the its handle and its current attributes.
 *
 * @param console
 * Pointer to a Console.
 *
 * @return
 * true on success; false otherwise.
 */
bool console_init(Console *console);

/*!
 * @brief
 * Prints formatted text to \p stream.
 *
 * @details
 * When writing directly to a console, text is written using the native Windows
 * character representation. When output is redirected, Unicode builds convert
 * the text to UTF-8 before writing.
 *
 * @param stream
 * Pointer to an output stream.
 *
 * @param fmt
 * Format string.
 *
 * @param args
 * A va_list containing the format arguments.
 *
 * @return
 * Number of TCHAR elements in the formatted output on success; 0 if the
 * formatted output is empty; or -1 on error.
 */
int console_vfprintf(FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args);

/*!
 * @brief
 * Prints formatted text with the specified foreground color to \p stream.
 *
 * @param console
 * Pointer to a Console.
 *
 * @param foreground
 * The foreground color of the text.
 *
 * @param stream
 * Pointer to an output stream.
 *
 * @param fmt
 * Format string.
 *
 * @param args
 * A va_list containing the format arguments.
 *
 * @return
 * Number of TCHAR elements in the formatted output on success; 0 if the
 * formatted output is empty; or -1 on error.
 */
int console_vfprintf_color(
    const Console *console, ConsoleColor foreground,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args);

/*!
 * @brief
 * Prints formatted text to to \p stream.
 *
 * @param stream
 * Pointer to an output stream.
 *
 * @param fmt
 * Format string.
 *
 * @param ...
 * Arguments referenced by the format string.
 *
 * @return
 * Number of TCHAR elements in the formatted output on success; 0 if the
 * formatted output is empty; or -1 on error.
 */
int console_fprintf(FILE *stream, _Printf_format_string_ const TCHAR *fmt, ...);

/*!
 * @brief
 * Prints formatted text with the specified foreground color to \p stream.
 *
 * @param console
 * Pointer to a Console.
 *
 * @param foreground
 * The foreground color of the text.
 *
 * @param stream
 * Pointer to an output stream.
 *
 * @param fmt
 * Format string.
 *
 * @param ...
 * Arguments referenced by the format string.
 *
 * @return
 * Number of TCHAR elements in the formatted output on success; 0 if the
 * formatted output is empty; or -1 on error.
 */
int console_fprintf_color(
    const Console *console, ConsoleColor foreground,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, ...);

#endif // CONSOLE_H