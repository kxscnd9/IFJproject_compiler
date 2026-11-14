// AI-generated test driver for the complete parser.

#include "../parser/parser.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    size_t blocks;
    size_t statements;
    size_t expressions;
    size_t calls;
    size_t builtin_calls;
    size_t definitions;
    size_t assignments;
    size_t returns;
    size_t ifs;
    size_t whiles;
} Stats;

#define CHECK(condition)                                                   \
    do {                                                                   \
        if (!(condition)) {                                                \
            fprintf(stderr, "AST check failed at tester line %d: %s\n",     \
                    __LINE__, #condition);                                 \
            return false;                                                  \
        }                                                                  \
    } while (0)

/*
 * Check that the referenced declaration belongs to the active scope
 * or one of its ancestors.
 *
 * Look up the symbol in its declaring scope, not the current scope:
 * a later declaration in the current scope may shadow an older reference.
 */
static bool valid_ref(ASTSymbolRef ref, SymTable *active)
{
    CHECK(ref.symbol != NULL);
    CHECK(ref.declaring_scope != NULL);

    bool reachable = false;
    for (SymTable *scope = active; scope != NULL; scope = scope->parent) {
        if (scope == ref.declaring_scope) {
            reachable = true;
            break;
        }
    }

    CHECK(reachable);
    CHECK(ref.symbol->key != NULL);
    CHECK(st_search(ref.declaring_scope, ref.symbol->key) == ref.symbol);

    return true;
}

static bool builtin_name(const char *name)
{
    static const char *const names[] = {
        "print", "readLine", "readInt", "readDouble", "toStr",
        "toInt", "strLength", "subStr", "ord", "chr"
    };

    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        if (strcmp(name, names[i]) == 0) {
            return true;
        }
    }

    return false;
}

static bool valid_expression(
    const ASTExpression *expression, SymTable *scope, Stats *stats
)
{
    CHECK(expression != NULL);
    ++stats->expressions;

    switch (expression->type) {
        case AST_EXPR_UNIT:
        case AST_EXPR_INT:
        case AST_EXPR_DOUBLE:
            return true;

        case AST_EXPR_STRING:
            CHECK(expression->data.string_value != NULL);
            return true;

        case AST_EXPR_ID:
            CHECK(valid_ref(expression->data.identifier, scope));
            CHECK(expression->data.identifier.symbol->sym_type == S_VAR ||
                  expression->data.identifier.symbol->sym_type == S_VAL ||
                  expression->data.identifier.symbol->sym_type == S_PARAM);
            return true;

        case AST_EXPR_UNARY:
            CHECK(expression->data.unary.operator == AST_OP_NEGATE);
            return valid_expression(
                expression->data.unary.operand, scope, stats
            );

        case AST_EXPR_BINARY:
            CHECK(expression->data.binary.operator >= AST_OP_ADD &&
                  expression->data.binary.operator <= AST_OP_NOT_EQUAL);
            CHECK(valid_expression(
                expression->data.binary.left, scope, stats
            ));
            return valid_expression(
                expression->data.binary.right, scope, stats
            );
    }

    CHECK(false);
}

static bool valid_value(
    const ASTValue *value, SymTable *scope, Stats *stats
)
{
    CHECK(value != NULL);

    if (value->kind == AST_VALUE_EXPRESSION) {
        return valid_expression(value->data.expression, scope, stats);
    }

    CHECK(value->kind == AST_VALUE_CALL);

    const ASTCall *call = value->data.call;
    CHECK(call != NULL);
    CHECK(valid_ref(call->function, scope));
    CHECK(call->function.symbol->sym_type == S_FUNC);
    CHECK(call->function.declaring_scope->parent == NULL);
    CHECK(call->arg_count <= call->arg_capacity);
    CHECK(call->arg_count == 0 || call->arguments != NULL);

    // The team currently assumes built-in names cannot be redefined.
    CHECK(call->is_builtin == builtin_name(call->function.symbol->key));

    ++stats->calls;
    if (call->is_builtin) {
        ++stats->builtin_calls;
    }

    for (size_t i = 0; i < call->arg_count; ++i) {
        CHECK(valid_expression(call->arguments[i], scope, stats));
    }

    return true;
}

static bool valid_block(
    const ASTBlock *block, SymTable *parent, bool nested, Stats *stats
);

static bool valid_statement(
    const ASTStatement *statement, SymTable *scope, Stats *stats
)
{
    CHECK(statement != NULL);
    ++stats->statements;

    switch (statement->kind) {
        case AST_STMT_VARIABLE_DEF:
            ++stats->definitions;
            CHECK(valid_ref(statement->data.variable_def.symbol, scope));
            CHECK(statement->data.variable_def.symbol.declaring_scope == scope);
            CHECK(statement->data.variable_def.symbol.symbol->sym_type == S_VAR ||
                  statement->data.variable_def.symbol.symbol->sym_type == S_VAL);
            return valid_value(
                statement->data.variable_def.initializer, scope, stats
            );

        case AST_STMT_ASSIGNMENT:
            ++stats->assignments;
            CHECK(valid_ref(statement->data.assignment.target, scope));
            CHECK(statement->data.assignment.target.symbol->sym_type == S_VAR);
            return valid_value(
                statement->data.assignment.value, scope, stats
            );

        case AST_STMT_RETURN:
            ++stats->returns;
            return statement->data.return_stmt.value == NULL ||
                   valid_value(statement->data.return_stmt.value, scope, stats);

        case AST_STMT_VALUE:
            return valid_value(
                statement->data.value_stmt.value, scope, stats
            );

        case AST_STMT_IF:
            ++stats->ifs;
            CHECK(valid_expression(
                statement->data.if_stmt.condition, scope, stats
            ));
            CHECK(valid_block(
                statement->data.if_stmt.then_branch, scope, true, stats
            ));
            return valid_block(
                statement->data.if_stmt.else_branch, scope, true, stats
            );

        case AST_STMT_WHILE:
            ++stats->whiles;
            CHECK(valid_expression(
                statement->data.while_stmt.condition, scope, stats
            ));
            return valid_block(
                statement->data.while_stmt.body, scope, true, stats
            );
    }

    CHECK(false);
}

static bool valid_block(
    const ASTBlock *block, SymTable *parent, bool nested, Stats *stats
)
{
    CHECK(block != NULL);
    CHECK(block->scope != NULL);
    CHECK(block->owns_scope == nested);

    if (nested) {
        CHECK(block->scope != parent);
        CHECK(block->scope->parent == parent);
    } else {
        CHECK(block->scope == parent);
    }

    CHECK(block->stmt_count > 0);
    CHECK(block->stmt_count <= block->stmt_capacity);
    CHECK(block->statements != NULL);

    ++stats->blocks;

    for (size_t i = 0; i < block->stmt_count; ++i) {
        CHECK(valid_statement(block->statements[i], block->scope, stats));
    }

    return true;
}

static bool valid_program(const ASTProgram *program, Stats *stats)
{
    CHECK(program != NULL);
    CHECK(program->global_scope != NULL);
    CHECK(program->global_scope->parent == NULL);
    CHECK(program->function_count == 0 || program->functions != NULL);

    for (size_t i = 0; i < program->function_count; ++i) {
        const ASTFunction *function = &program->functions[i];

        CHECK(valid_ref(function->symbol, program->global_scope));
        CHECK(function->symbol.symbol->sym_type == S_FUNC);
        CHECK(function->scope != NULL);
        CHECK(function->scope->parent == program->global_scope);
        CHECK(function->param_count == 0 || function->params != NULL);
        CHECK(function->body != NULL);

        for (size_t j = 0; j < function->param_count; ++j) {
            SymbolData *parameter = function->params[j];
            CHECK(parameter != NULL);
            CHECK(parameter->key != NULL);
            CHECK(parameter->sym_type == S_PARAM);
            CHECK(st_search(function->scope, parameter->key) == parameter);
        }

        switch (function->body->kind) {
            case AST_BODY_VALUE:
                CHECK(valid_value(
                    function->body->data.value, function->scope, stats
                ));
                break;

            case AST_BODY_BLOCK:
                CHECK(valid_block(
                    function->body->data.block, function->scope, false, stats
                ));
                break;

            default:
                CHECK(false);
        }
    }

    return true;
}

int main(void)
{
    struct scanner scanner;
    init_scanner(&scanner, stdin);

    ASTProgram *program = NULL;
    Stats stats = {0};

    int result = parser_function(&scanner, &program);

    if (result == 0) {
        if (!valid_program(program, &stats)) {
            result = 99;
        }
    } else if (program != NULL) {
        fprintf(stderr, "Parser returned an AST after failure.\n");
        result = 99;
    }

    printf("result: %d\n", result);

    if (result == 0) {
        puts("ast: valid");
        printf("functions: %zu\n", program->function_count);

        for (size_t i = 0; i < program->function_count; ++i) {
            const ASTFunction *function = &program->functions[i];

            printf("function: %s main=%d params=%zu body=%s\n",
                   function->symbol.symbol->key,
                   function->is_main ? 1 : 0,
                   function->param_count,
                   function->body->kind == AST_BODY_BLOCK ? "block" : "value");
        }

        printf("blocks: %zu\n", stats.blocks);
        printf("statements: %zu\n", stats.statements);
        printf("expressions: %zu\n", stats.expressions);
        printf("calls: %zu\n", stats.calls);
        printf("builtin-calls: %zu\n", stats.builtin_calls);
        printf("definitions: %zu\n", stats.definitions);
        printf("assignments: %zu\n", stats.assignments);
        printf("returns: %zu\n", stats.returns);
        printf("ifs: %zu\n", stats.ifs);
        printf("whiles: %zu\n", stats.whiles);
    }

    ast_program_destroy(program);
    return result;
}