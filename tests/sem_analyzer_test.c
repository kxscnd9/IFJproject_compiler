#include "../sem_analyzer/sem_analyzer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *copy_text(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length + 1);

    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }

    return copy;
}

static SymbolData *make_symbol(
    const char *name,
    SymbolType symbol_type,
    DataType data_type
)
{
    char *name_copy = copy_text(name);
    if (name_copy == NULL) {
        return NULL;
    }

    SymbolData *symbol = symbol_new(name_copy, symbol_type, data_type);
    if (symbol == NULL) {
        free(name_copy);
    }

    return symbol;
}

static SymbolData *make_function(
    const char *name,
    DataType return_type,
    SymbolData **parameters,
    size_t parameter_count
)
{
    char *name_copy = copy_text(name);
    if (name_copy == NULL) {
        return NULL;
    }

    FunctionSymbolData function_data = {
        .function_params = parameters,
        .params_count = parameter_count
    };

    SymbolData *function = function_symbol_new(
        name_copy,
        return_type,
        function_data
    );

    if (function == NULL) {
        free(name_copy);
    }

    return function;
}

static void destroy_symbol(SymbolData *symbol)
{
    if (symbol == NULL) {
        return;
    }

    if (symbol->sym_type == S_FUNC) {
        for (size_t i = 0; i < symbol->function_data.params_count; ++i) {
            destroy_symbol(symbol->function_data.function_params[i]);
        }
        free(symbol->function_data.function_params);
    }

    free(symbol->key);
    free(symbol);
}

static int run_program(
    ASTBody *body,
    SymbolData *function_symbol,
    SymbolData **extra_symbols,
    size_t extra_symbol_count
)
{
    ASTProgram *program = ast_program_create();
    if (program == NULL) {
        destroy_symbol(function_symbol);
        return 99;
    }

    ASTFunction function;
    ast_function_init(&function);
    function.symbol = function_symbol;
    function.body = body;

    int result = ast_program_append_function(program, &function);
    if (result == 0) {
        result = semantic_analyze(program);
    }

    ast_program_destroy(program);
    destroy_symbol(function_symbol);

    for (size_t i = 0; i < extra_symbol_count; ++i) {
        destroy_symbol(extra_symbols[i]);
    }

    return result;
}

static ASTBody *expression_body(ASTExpression *expression)
{
    ASTValue *value = ast_value_create_expression(expression);
    if (value == NULL) {
        ast_expression_destroy(expression);
        return NULL;
    }

    ASTBody *body = ast_body_create_value(value);
    if (body == NULL) {
        ast_value_destroy(value);
    }

    return body;
}

static ASTBody *block_body(ASTBlock *block)
{
    ASTBody *body = ast_body_create_block(block);
    if (body == NULL) {
        ast_block_destroy(block);
    }

    return body;
}

static ASTStatement *value_statement(ASTValue *value)
{
    ASTStatement *statement = ast_stmt_create(AST_STMT_VALUE);
    if (statement == NULL) {
        ast_value_destroy(value);
        return NULL;
    }

    statement->data.value_stmt.value = value;
    return statement;
}

static int test_expression_types(void)
{
    SymbolData *function = make_function("expression_test", T_INT, NULL, 0);
    ASTExpression *expression = ast_expression_create_binary(
        AST_OP_ADD,
        ast_expression_create_int(1),
        ast_expression_create_double(2.5)
    );

    return run_program(
        expression_body(expression),
        function,
        NULL,
        0
    );
}

static int test_string_comparison(void)
{
    SymbolData *function = make_function("string_test", T_UNIT, NULL, 0);
    ASTExpression *expression = ast_expression_create_binary(
        AST_OP_EQUAL,
        ast_expression_create_string("left"),
        ast_expression_create_string("right")
    );

    return run_program(
        expression_body(expression),
        function,
        NULL,
        0
    );
}

static int test_invalid_expression(void)
{
    SymbolData *function = make_function("invalid_expression", T_INT, NULL, 0);
    ASTExpression *expression = ast_expression_create_binary(
        AST_OP_ADD,
        ast_expression_create_int(1),
        ast_expression_create_string("wrong")
    );

    return run_program(
        expression_body(expression),
        function,
        NULL,
        0
    );
}

static int test_inferred_variable_and_assignment(void)
{
    SymbolData *function = make_function("variable_test", T_UNIT, NULL, 0);
    SymbolData *variable = make_symbol("x", S_VAR, T_INFERRED);
    ASTBlock *block = ast_block_create();

    ASTStatement *definition = ast_stmt_create(AST_STMT_VARIABLE_DEF);
    definition->data.variable_def.symbol = variable;
    definition->data.variable_def.initializer = ast_value_create_expression(
        ast_expression_create_int(10)
    );

    ASTStatement *assignment = ast_stmt_create(AST_STMT_ASSIGNMENT);
    assignment->data.assignment.target_symbol = variable;
    assignment->data.assignment.value = ast_value_create_expression(
        ast_expression_create_int(20)
    );

    ast_block_append_stmt(block, definition);
    ast_block_append_stmt(block, assignment);

    SymbolData *extra[] = {variable};
    int result = run_program(
        block_body(block),
        function,
        extra,
        1
    );

    return result;
}

static int test_invalid_assignment(void)
{
    SymbolData *function = make_function("assignment_test", T_UNIT, NULL, 0);
    SymbolData *variable = make_symbol("x", S_VAR, T_INT);
    ASTBlock *block = ast_block_create();
    ASTStatement *assignment = ast_stmt_create(AST_STMT_ASSIGNMENT);

    assignment->data.assignment.target_symbol = variable;
    assignment->data.assignment.value = ast_value_create_expression(
        ast_expression_create_string("wrong")
    );
    ast_block_append_stmt(block, assignment);

    SymbolData *extra[] = {variable};
    return run_program(block_body(block), function, extra, 1);
}

static int test_inferred_boolean_variable(void)
{
    SymbolData *function = make_function("boolean_variable", T_UNIT, NULL, 0);
    SymbolData *variable = make_symbol("flag", S_VAR, T_INFERRED);
    ASTBlock *block = ast_block_create();

    ASTExpression *comparison = ast_expression_create_binary(
        AST_OP_LESS,
        ast_expression_create_int(1),
        ast_expression_create_int(2)
    );

    ASTStatement *definition = ast_stmt_create(AST_STMT_VARIABLE_DEF);
    definition->data.variable_def.symbol = variable;
    definition->data.variable_def.initializer =
        ast_value_create_expression(comparison);

    ast_block_append_stmt(block, definition);

    SymbolData *extra[] = {variable};
    int result = run_program(block_body(block), function, extra, 1);

    return result;
}

static int test_nested_condition_blocks(void)
{
    SymbolData *function = make_function("condition_test", T_UNIT, NULL, 0);
    ASTBlock *then_block = ast_block_create();
    ASTBlock *else_block = ast_block_create();
    ASTBlock *outer_block = ast_block_create();

    ast_block_append_stmt(
        then_block,
        value_statement(ast_value_create_expression(ast_expression_create_unit()))
    );
    ast_block_append_stmt(
        else_block,
        value_statement(ast_value_create_expression(ast_expression_create_unit()))
    );

    ASTStatement *if_statement = ast_stmt_create(AST_STMT_IF);
    if_statement->data.if_stmt.condition = ast_expression_create_binary(
        AST_OP_LESS,
        ast_expression_create_int(1),
        ast_expression_create_int(2)
    );
    if_statement->data.if_stmt.then_branch = then_block;
    if_statement->data.if_stmt.else_branch = else_block;
    ast_block_append_stmt(outer_block, if_statement);

    return run_program(block_body(outer_block), function, NULL, 0);
}

static int test_invalid_condition(void)
{
    SymbolData *function = make_function("condition_error", T_UNIT, NULL, 0);
    ASTBlock *block = ast_block_create();
    ASTStatement *if_statement = ast_stmt_create(AST_STMT_IF);

    if_statement->data.if_stmt.condition = ast_expression_create_int(1);
    if_statement->data.if_stmt.then_branch = ast_block_create();
    if_statement->data.if_stmt.else_branch = ast_block_create();
    ast_block_append_stmt(block, if_statement);

    return run_program(block_body(block), function, NULL, 0);
}

static int test_function_call(void)
{
    SymbolData **parameters = malloc(sizeof *parameters);
    if (parameters == NULL) {
        return 99;
    }

    parameters[0] = make_symbol("value", S_PARAM, T_INT);
    SymbolData *callee = make_function("identity", T_INT, parameters, 1);
    SymbolData *caller = make_function("caller", T_INT, NULL, 0);
    ASTCall *call = ast_call_create(callee, false);
    ast_call_append_arg(call, ast_expression_create_int(42));

    ASTValue *value = ast_value_create_call(call);
    ASTBody *body = ast_body_create_value(value);
    SymbolData *extra[] = {callee};
    int result = run_program(
        body,
        caller,
        extra,
        1
    );

    return result;
}

static int expect_result(
    const char *name,
    int actual,
    int expected
)
{
    if (actual == expected) {
        printf("PASS: %s\n", name);
        return 0;
    }

    printf("FAIL: %s (got %d, expected %d)\n", name, actual, expected);
    return 1;
}

int main(void)
{
    int failures = 0;

    failures += expect_result("numeric expression", test_expression_types(), 0);
    failures += expect_result("string comparison", test_string_comparison(), 0);
    failures += expect_result("invalid expression", test_invalid_expression(), 6);
    failures += expect_result("inferred variable", test_inferred_variable_and_assignment(), 0);
    failures += expect_result("inferred boolean variable", test_inferred_boolean_variable(), 0);
    failures += expect_result("invalid assignment", test_invalid_assignment(), 6);
    failures += expect_result("nested condition blocks", test_nested_condition_blocks(), 0);
    failures += expect_result("invalid condition", test_invalid_condition(), 6);
    failures += expect_result("function call", test_function_call(), 0);

    return failures == 0 ? 0 : 1;
}
