/* getopt.h
 * Copyright (C) 2026 Jad Altahan (https://github.com/xv)
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#ifndef GETOPT_H
#define GETOPT_H

#include <tchar.h>

#define GETOPT_ERR_OK 0
#define GETOPT_ERR_OPT_UNKNOWN 1
#define GETOPT_ERR_OPT_REQ_ARG 2
#define GETOPT_ERR_LONG_OPT_UNSUPPORTED 3

/*!
 * @brief
 * Holds the state of the option parser.
 */
typedef struct option_parser {
    // Index of the next argv element to process
    // 
    // When option parsing ends, this points to the first positional argument,
    // or argc if there are no positional arguments
    int index;
    // Indicates a GETOPT_ERR_* error code if an error occurs during parsing
    int error;
    // The currently parsed option character
    TCHAR option;
    // An argument belonging to the current option, if any
    TCHAR *option_argument;
    // Remaining characters in the current option group
    TCHAR *remaining;
} OptionParser;

/*!
 * @brief
 * Parses the command-line arguments.
 *
 * @param argc
 * Number of command-line arguments passed to the program.
 * 
 * @param argv
 * Array of command-line arguments passed to the program.
 *
 * @param opts
 * String containing the options. Options that take an arguments should
 * be succeeded by a colon (:).
 * 
 * @returns
 * The option character on successful parsing.
 * 
 * -1 if there are no more options to process.
 * 
 * '?' if an error occurs, such as an unknown or invalid option.
 */
int get_opt(OptionParser *parser, int argc, TCHAR *const argv[], const TCHAR *opts);

#endif // GETOPT_H