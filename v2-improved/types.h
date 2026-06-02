#ifndef TYPES_H
#define TYPES_H

/* User defined types */
typedef unsigned int uint;

/*
 * Status is the common return type used across the encode and decode
 * modules. The encode path reports e_success / e_failure and the decode
 * path reports d_success / d_failure, which keeps the two workflows
 * readable without having to overload a single pair of values.
 */
typedef enum
{
    e_success,
    e_failure,
    d_success,
    d_failure
} Status;

/* Operation requested on the command line: encode, decode or unknown. */
typedef enum
{
    e_encode,
    e_decode,
    e_unsupported
} OperationType;

#endif
