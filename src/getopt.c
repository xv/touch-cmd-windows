/* getopt.c
 * Copyright (C) 2023 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include "getopt.h"

#include <stdbool.h>

 /*!
  * @brief
  * Checks if the given argument is the end-of-options marker.
  *
  * @param arg
  * The argument string to check.
  *
  * @return
  * true if the argument is the end-of-options marker; false otherwise.
  */
static inline bool end_of_options(const TCHAR *arg) {
    return arg[0] == '-' && arg[1] == '-' && arg[2] == '\0';
}

int get_opt(OptionParser *parser, int argc, TCHAR *const argv[], const TCHAR *opts) {
    parser->error = GETOPT_ERR_OK;
    parser->option = '\0';
    parser->option_argument = NULL;

    if (!parser->remaining) {
        if (parser->index >= argc) {
            return -1;
        }

        TCHAR *current = argv[parser->index];

        // Not an option so nothing left to do
        if (current[0] != '-') {
            return -1;
        }

        if (end_of_options(current)) {
            parser->index++;
            return -1;
        }

        // Got something like --x where x is some character attached to --
        if (current[1] == '-') {
            parser->error = GETOPT_ERR_LONG_OPT_UNSUPPORTED;
            return '?';
        }

        parser->remaining = current + 1;
    }

    parser->option = *parser->remaining++;
    TCHAR *lookup = _tcschr(opts, parser->option);

    if (!lookup) {
        if (!*parser->remaining) {
            parser->index++;
            parser->remaining = NULL;
        }

        parser->error = GETOPT_ERR_OPT_UNKNOWN;
        return '?';
    }

    // Option does not require an arg
    if (lookup[1] != ':') {
        if (!*parser->remaining) {
            parser->index++;
            parser->remaining = NULL;
        }

        return parser->option;
    }

    if (*parser->remaining) {
        // Attached option arg like -xY
        parser->option_argument = parser->remaining;
    } else {
        // Detached option arg like -x Y
        parser->index++;

        if (parser->index >= argc || end_of_options(argv[parser->index])) {
            parser->remaining = NULL;
            parser->error = GETOPT_ERR_OPT_REQ_ARG;
            return '?';
        }

        parser->option_argument = argv[parser->index];
    }

    parser->index++;
    parser->remaining = NULL;

    return parser->option;
}