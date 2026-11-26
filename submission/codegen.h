/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 17-11-2026
 */

#ifndef CODEGEN_H__
#define CODEGEN_H__

#include <stdio.h>

#include "ir.h"

typedef enum StorageSpecifier {
    NONE = 0,
    TF,
    LF,
    GF,
} StorageSpecifier;

void generate_builtins(FILE* output_file);
int generate_target_code(IR ir, FILE* output_file);

#endif  // CODEGEN_H__
