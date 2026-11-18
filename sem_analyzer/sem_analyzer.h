#ifndef SEM_ANALYZER_H
#define SEM_ANALYZER_H

#include "../parser/ast/ast.h"

int semantic_analyze(ASTProgram *program);
int analyze_statement(const ASTStatement *stmt);
int analyze_value(const ASTValue *value, DataType *out_type);
int analyze_body(const ASTBody *body);
int analyze_block(const ASTBlock *block);
#endif