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

/**
 * Generates builtin functions from IFJ26
 */
void generate_builtins();

/**
 * Takes IR (Intermediete Representation) as a parameter
 * and generates target code from it to stdout
 */
int generate_target_code(IR ir);

#endif  // CODEGEN_H__
