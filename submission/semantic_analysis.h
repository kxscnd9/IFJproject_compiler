/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 25-11-2026
 */

#ifndef SEMANTIC_ANALYSIS_H__
#define SEMANTIC_ANALYSIS_H__

#include "ast.h"
#include "symtable.h"

/**
 * Performs check that only one function annotated with @main
 * exists, has zero parameters and has return type of Unit
 *
 * @return 3 if no function annotated @main exists
 * @return 4 if multiple functions annotated @main exists
 * @return 5 if function annotated @main has parameters
 * @return 6 if function annotated @main doesnt have return type
 * of Unit
 *
 * @return 0 if correct @main function exists
 */
int semantic_main_function_pass(ASTProgram* program);

/**
 * Performs type checking on the source program
 * and infers types when possible in variable definitions
 *
 * @return non-zero return specified by languge spec.
 * @return 0 when program doesnt have type errors
 */
int type_check_program(ASTProgram* ast);

#endif  // SEMANTIC_ANALYSIS_H__
