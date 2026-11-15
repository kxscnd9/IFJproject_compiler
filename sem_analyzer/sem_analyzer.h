#ifndef SEM_ANALYZER_H
#define SEM_ANALYZER_H

#include "../parser/ast/ast.h"

typedef enum {
    SEM_TYPE_INT,
    SEM_TYPE_DOUBLE,
    SEM_TYPE_STRING,
    SEM_TYPE_UNIT,
    SEM_TYPE_BOOL,
    SEM_TYPE_UNKNOWN
} SemType;


int semantic_analyze(ASTProgram *program);
static int analyze_expression_type(const ASTExpression *expr, SemType *out_type);




#endif