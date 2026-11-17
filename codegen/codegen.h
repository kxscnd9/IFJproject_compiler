/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 17-11-2026
 */

#ifndef CODEGEN_H__
#define CODEGEN_H__

#include <stdio.h>

#include "ir.h"

void generate_target_code(IR ir, FILE* output_file);

#endif//CODEGEN_H__
