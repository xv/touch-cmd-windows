#ifndef GETOPT_H
#define GETOPT_H

#include <tchar.h>

#define GETOPT_ERR_OPT_UNKNOWN 1
#define GETOPT_ERR_OPT_REQ_ARG 2
#define GETOPT_ERR_OPT_BAD_ARG 3
#define GETOPT_ERR_LONG_OPT_UNSUPPORTED 4

// Stores of the index next option to be processed in argv
extern int opt_index;

// Sets an one of the ERROR_* codes if  an error is encountered
// during option parsing. The caller can use this code to display
// an appropriate message
extern int opt_error;

// Stores a character representing the last parsed option
extern TCHAR opt;

// If an option requires an argument, the parsed argument value
// will be stored here
extern TCHAR *opt_arg;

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
int get_opt(int argc, TCHAR *const argv[], const TCHAR *opts);

#endif // GETOPT_H