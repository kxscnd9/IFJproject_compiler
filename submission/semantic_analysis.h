/**
 *
 *
 *
 */

#ifndef SEMANTIC_ANALYSIS_H__
#define SEMANTIC_ANALYSIS_H__

#include "ast.h"
#include "symtable.h"

int type_check_program(ASTProgram* ast);

#endif  // SEMANTIC_ANALYSIS_H__
