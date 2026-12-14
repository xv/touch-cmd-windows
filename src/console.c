/* console.c
 * Copyright (C) 2025 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include "console.h"

#include <stdlib.h>
#include <io.h>
#include <windows.h>

#define MESSAGE_STACK_BUF_CAPACITY 1024

#define FG_MASK (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)

 /*!
  * @brief
  * Represents a message buffer that may be stack- or heap-allocated.
  */
typedef struct message_buffer {
    void *data;
    bool heap_owned;
} MessageBuffer;

/*!
 * @brief
 * Acquires a message buffer, either using the provided stack buffer or
 * allocating heap memory if necessary.
 *
 * @param buf
 * Pointer to a MessageBuffer to be initialized.
 *
 * @param stack_buf
 * Pointer to a stack-allocated buffer. If NULL or or too small, heap allocation
 * is used.
 *
 * @param stack_buf_size
 * Size of the stack buffer in bytes.
 *
 * @param required_size
 * Required buffer size in bytes.
 *
 * @return
 * true on success; false otherwise.
 */
static bool acquire_message_buffer(
    MessageBuffer *buf,
    void *stack_buf, size_t stack_buf_size,
    size_t required_size) {

    if (!buf) {
        return false;
    }

    buf->data = NULL;
    buf->heap_owned = false;

    if (required_size == 0) {
        return false;
    }

    if (stack_buf && (required_size <= stack_buf_size)) {
        buf->data = stack_buf;
        return true;
    }

    buf->data = malloc(required_size);

    if (!buf->data) {
        return false;
    }

    buf->heap_owned = true;
    return true;
}

/*!
 * @brief
 * Releases a message buffer, freeing its heap-allocated memory if applicable.
 *
 * @param buf
 * Pointer to a MessageBuffer.
 */
static void release_message_buffer(MessageBuffer *buf) {
    if (!buf) {
        return;
    }

    if (buf->data && buf->heap_owned) {
        free(buf->data);
    }

    buf->data = NULL;
    buf->heap_owned = false;
}

/*!
 * @brief
 * Retrieves the underlying HANDLE for the given FILE stream.
 *
 * @param stream
 * Pointer to a FILE stream.
 *
 * @return
 * The HANDLE associated with the stream, or INVALID_HANDLE_VALUE on error.
 */
static HANDLE get_stream_handle(FILE *stream) {
    if (!stream) {
        return INVALID_HANDLE_VALUE;
    }

    int fd = _fileno(stream);

    if (fd == -1) {
        return INVALID_HANDLE_VALUE;
    }

    intptr_t handle = _get_osfhandle(fd);

    if (handle == -1) {
        return INVALID_HANDLE_VALUE;
    }

    return (HANDLE)handle;
}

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

int console_vfprintf(FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args) {
    if (!stream) {
        return -1;
    }

    va_list args1, args2;

    va_copy(args1, args);
    int fmt_len = _vsctprintf(fmt, args1);
    va_end(args1);

    if (fmt_len < 0) {
        return -1;
    }

    if (fmt_len == 0) {
        return 0;
    }

    if ((size_t)fmt_len >= SIZE_MAX / sizeof(TCHAR)) {
        return -1;
    }

    size_t fmt_buf_len = (size_t)fmt_len + 1;

    TCHAR msg_stack_buf[MESSAGE_STACK_BUF_CAPACITY];
    MessageBuffer msg_buf;

    if (!acquire_message_buffer(
        &msg_buf, msg_stack_buf, sizeof(msg_stack_buf),
        fmt_buf_len * sizeof(TCHAR))) {

        return -1;
    }

    va_copy(args2, args);
    int output_len = _vsntprintf_s(msg_buf.data, fmt_buf_len, _TRUNCATE, fmt, args2);
    va_end(args2);

    if (output_len != fmt_len) {
        release_message_buffer(&msg_buf);
        return -1;
    }

    HANDLE handle = get_stream_handle(stream);

    if (handle == INVALID_HANDLE_VALUE) {
        release_message_buffer(&msg_buf);
        return -1;
    }

    DWORD written = 0;
    BOOL success = FALSE;

    DWORD mode;

    if (GetConsoleMode(handle, &mode)) {
        // Output is directly to console
        success = WriteConsole(handle, msg_buf.data, (DWORD)output_len, &written, NULL);
        success &= (written == (DWORD)output_len);
    } else {
        #ifdef UNICODE

        // Redirected/piped output
        int utf8_len = WideCharToMultiByte(
            CP_UTF8, WC_ERR_INVALID_CHARS, msg_buf.data, output_len,
            NULL, 0, NULL, NULL);

        if (utf8_len > 0) {
            char utf8_stack_buf[MESSAGE_STACK_BUF_CAPACITY];
            MessageBuffer utf8_buf;

            if (acquire_message_buffer(
                &utf8_buf, utf8_stack_buf, sizeof(utf8_stack_buf), (size_t)utf8_len)) {

                int converted_len = WideCharToMultiByte(
                    CP_UTF8, WC_ERR_INVALID_CHARS, msg_buf.data, output_len,
                    utf8_buf.data, utf8_len, NULL, NULL);

                if (converted_len == utf8_len) {
                    success = WriteFile(handle, utf8_buf.data, (DWORD)utf8_len, &written, NULL);
                    success &= (written == (DWORD)utf8_len);
                }

                release_message_buffer(&utf8_buf);
            }
        }

        #else

        success = WriteFile(handle, msg_buf.data, (DWORD)output_len, &written, NULL);
        success &= (written == (DWORD)output_len);

        #endif
    }

    release_message_buffer(&msg_buf);

    // The number of bytes written to the stream may differ due to encoding
    // conversion, so returning the formatted string length here is intentional
    return success ? output_len : -1;
}

int console_vfprintf_color(
    const Console *console, ConsoleColor foreground,
    FILE *stream, _Printf_format_string_ const TCHAR *fmt, va_list args) {

    if (!console || !console->handle) {
        return console_vfprintf(stream, fmt, args);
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

    int ret = console_vfprintf(stream, fmt, args);
    SetConsoleTextAttribute(console->handle, prev_attr);

    return ret;
}

int console_fprintf(FILE *stream, _Printf_format_string_ const TCHAR *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int ret = console_vfprintf(stream, fmt, args);
    va_end(args);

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