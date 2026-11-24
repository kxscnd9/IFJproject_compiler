/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 17-11-2026
 */

#ifndef CODEGEN_H__
#define CODEGEN_H__

#include <stdio.h>

#include "ir.h"

/**
 * Assert macro for ifj compiler project
 * used to assert the state of the program
 * like validity of passed arguments.
 *
 * when assertion failes, the macro calls
 * exit with code 99, meaning internal compiler error
 */
#define ifj_assert(_e, ...)                                           \
    if (!(_e)) {                                                      \
        fprintf(stderr, "assertion failed (%s.c): " __VA_ARGS__ "\n", \
                __func__);                                            \
        exit(99);                                                     \
    }

typedef enum StorageSpecifier {
    NONE = 0,
    TF,
    LF,
    GF,
} StorageSpecifier;

void generate_builtins(FILE* output_file);
int generate_target_code(IR ir, FILE* output_file);

#endif  // CODEGEN_H__
