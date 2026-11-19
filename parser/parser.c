/**
 * @file    parser.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 22.10.2026
 *          Last modified : 3.11.2026
 * @brief   AST construction, syntax analysis implementation
 */

#include "parser.h"
#include "expression.h"
#include "ast/ast.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <stdint.h>

typedef struct {
    const char *name;
    DataType return_type;

    SymbolData** params;
    size_t param_count;
} ParserBuiltin;

// static const ParserBuiltin parser_builtins[] = {
//     {"print",      T_UNIT   },
//     {"readLine",   T_STRING },
//     {"readInt",    T_INT    },
//     {"readDouble", T_DOUBLE },
//     {"toStr",      T_STRING },
//     {"toInt",      T_INT    },
//     {"strLength",  T_INT    },
//     {"subStr",     T_STRING },
//     {"ord",        T_INT    },
//     {"chr",        T_STRING }
// };

// static const ParserBuiltin *parser_find_builtin (const char *name)
// {
//     size_t count = sizeof parser_builtins / sizeof parser_builtins[0];
//
//     for (size_t i = 0; i < count; i++) {
//         if (strcmp(parser_builtins[i].name, name) == 0) {
//             return &parser_builtins[i];
//         }
//     }
//
//     return NULL;
// }

static int parser_register_builtins(SymTable* global_scope)
{
    SymbolData** print_params = malloc(sizeof(SymbolData*));
    SymbolData* print_value = symbol_new("value", S_PARAM, T_ANY);
    print_params[0] = print_value;
    FunctionSymbolData print_data = {
        .function_params = print_params,
        .params_count = 1,
    };
    SymbolData* print_builtin = function_symbol_new("print", T_UNIT, print_data);
    st_insert(global_scope, print_builtin);
    return 0;
}

// static int _parser_register_builtins(SymTable *global_scope)
// {
//     size_t count = sizeof parser_builtins / sizeof parser_builtins[0];
//
//     for (size_t i = 0; i < count; i++) {
//         // NOTE (Filip Nyahay 16-11-2026):
//         // due to changes to symtable API this is necessary
//         // i will quick fix this for issue for the test sumbission
//         // and will mark all places to change with:
//
//         // TODO: use the new symbol creation API
//
//         SymbolData* symbol = symbol_new(
//                 (char*)parser_builtins[i].name,
//                 S_FUNC,
//                 parser_builtins[i].return_type
//         );
//
//         if (!st_insert(global_scope, symbol)) {
//             return 99;
//         }
//     }
//
//     return 0;
// }

void parser_advance(Parser *parser)
{
    bool first_token = parser->current.type == TOKEN_ANY;

    bool previous_was_layout = parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB ||
        parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION;

    if (!previous_was_layout) {
        parser->at_line_start = false;
    }

    free_token(&parser->current);
    parser->current = get_next_token(parser->scanner);

    if (first_token || parser->current.type == TOKEN_NEWLINE ||
        parser->current.type == TOKEN_INDENTATION) {
        parser->at_line_start = true;
    }

    bool current_is_layout = parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB ||
        parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION;

    if (!current_is_layout && parser->current.type != TOKEN_EOF && parser->current.type != TOKEN_ERR) {
        parser->line_indent = parser->scanner->logical_line_indent;
    }

}

static void parser_init(Parser *parser, struct scanner *scanner, ScopeTable *scopes)
{
    parser->scanner = scanner;
    parser->scopes = scopes;
    parser->line_indent = 0;
    parser->at_line_start = true;

    parser->current = (struct token) {
        .value = NULL,
        .length = 0,
        .token_capacity = 0,
        .type = TOKEN_ANY
    };

    parser_advance(parser);
}

// int parser_resolve_variable (ScopeTable *scopes, const char *name, ASTSymbolRef *out_ref)
// {
//     if (out_ref == NULL) {
//         return 99;
//     }
//
//     *out_ref = (ASTSymbolRef) {0};
//
//     if (scopes == NULL || scopes->stack == NULL || name == NULL) {
//         return 99;
//     }
//
//     SymbolData *symbol = scope_table_is_declared(scopes, name);
//     if (symbol == NULL) {
//         return 3;
//     }
//
//     switch (symbol->sym_type) {
//         case S_VAR:
//         case S_VAL:
//         case S_PARAM:
//             break;
//
//         case S_FUNC:
//             return 6;
//
//         default:
//             return 99;
//     }
//
//     SymTable *declaring_scope = scopes->stack;
//
//     while (declaring_scope->parent != NULL) {
//         SymbolData *from_parent = st_search(declaring_scope->parent, name);
//         if (from_parent != symbol) {
//             break;
//         }
//
//         declaring_scope = declaring_scope->parent;
//     }
//
//     out_ref->symbol = symbol;
//     out_ref->declaring_scope = declaring_scope;
//
//     return 0;
// }

// NOTE (Filip Nyahay, 17-11-2026):
// Since we are no using builtins any more in the sense of this function
// we need to match the name for the name of a builtin
// to not redeclare for example print
static int parser_get_function_symbol (Parser *parser, const char *name, SymbolData** out_symbol)
{
    if (parser == NULL || parser->scopes == NULL || parser->scopes->stack == NULL || name == NULL) {
        return 99;
    }

    // NOTE (Filip Nyahay, 17-11-2026):
    // add utility function to scope table
    // to lookup table using a key or a symbol
    SymTable *global_scope = parser->scopes->stack;

    while (global_scope->parent != NULL) {
        global_scope = global_scope->parent;
    }
    SymbolData* symbol = scope_table_is_declared(parser->scopes, name);

    if (symbol == NULL || symbol->sym_type != S_FUNC) {
        SymbolData* new_symbol = symbol_new(
                (char*)name,
                S_FUNC,
                T_INFERRED
        );

        if (!st_insert(global_scope, new_symbol)) {
            return 99;
        }

        *out_symbol = new_symbol;
        return 0;
    }

    if (symbol->sym_type != S_FUNC) {
        return 4;
    }

    *out_symbol = symbol;
    return 0;
}

static int parser_expect (Parser *parser, enum token_types expected)
{
    if (parser->current.type != expected) {
        fprintf(stderr, "\n[PARSER]\nExpected token [%d], got [%d].\n", (int) expected, (int) parser->current.type);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

static void parser_skip_whitespace (Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB) {
        parser_advance(parser);
    }
}

static void parser_skip_layout(Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB ||
        parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION) {
        parser_advance(parser);
    }
}

// check for whether identifier name matches expected text

static int parser_expect_identifier (Parser *parser, const char *expected_text)
{
    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        return 2;
    }

    if (parser->current.value == NULL) {
        fprintf(stderr, "\n[PARSER]\nIdentifier contains no text.\n");
        return 99;
    }

    if(strcmp(parser->current.value, expected_text) != 0) {
        fprintf(stderr, "\n[PARSER]\nExpected identifier [%s], got [%s].\n", expected_text, parser->current.value);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

// prologue parsing

static int parser_parse_prologue_content (Parser *parser)
{
    int result = parser_expect(parser, TOKEN_IMPORT);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect_identifier(parser, "ifj26");
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_DOT);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_MULTIPLY);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION &&
        parser->current.type != TOKEN_EOF) {
            fprintf(stderr, "\n[PARSER]\nExpected end of line / file after prologue.\n");
            return 2;
        }
    
    return 0;
}

// type parsing

static int parser_parse_type (Parser *parser, DataType *out_type)
{
    DataType parsed_type;

    switch (parser->current.type) {
        case TOKEN_INT:
            parsed_type = T_INT;
            break;
        case TOKEN_DOUBLE:
            parsed_type = T_DOUBLE;
            break;
        case TOKEN_STRING:
            parsed_type = T_STRING;
            break;
        case TOKEN_UNIT:
            parsed_type = T_UNIT;
            break;
        default:
            fprintf(stderr, "\n[PARSER]\nExpected a type.\n");
            return 2;
    }

    *out_type = parsed_type;
    parser_advance(parser);
    return 0;
}

// optional return type parsing

static int parser_parse_return_type_opt (Parser *parser, ASTFunction *function)
{
    function->has_return_type = false;

    if (parser->current.type != TOKEN_COLON) {
        return 0;
    }

    parser_advance(parser);
    parser_skip_whitespace(parser);

    DataType parsed_type;
    int result = parser_parse_type(parser, &parsed_type);

    if (result != 0) {
        return result;
    }

    function->symbol->data_type = parsed_type;
    function->has_return_type = true;

    parser_skip_whitespace(parser);

    return 0;
}

// identifier work - saving id name

static int parser_take_identifier (Parser *parser, char **out_name)
{
    *out_name = NULL;

    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        return 2;
    }

    if (parser->current.value == NULL) {
        fprintf(stderr,  "\n[PARSER]\nIdentifier contains no text.\n");
        return 99;
    }

    size_t length = (size_t) strlen(parser->current.value);
    char *copy = malloc(length + 1);
    if (copy == NULL) {
        fprintf(stderr, "\n[PARSER]\nUnable to allocate identifier text.\n");
        return 99;
    }

    memcpy(copy, parser->current.value, length + 1);
    *out_name = copy;
    parser_advance(parser);

    return 0;
}

static int parser_skip_paren_space (Parser *parser, bool *out_had_newline)
{
    *out_had_newline = false;

    while (true) {
        switch (parser->current.type) {
            case TOKEN_WHITESPACE:
            case TOKEN_TAB:
            case TOKEN_NEWLINE:
            case TOKEN_INDENTATION:
                if (parser->current.has_newline || parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION) {
                    *out_had_newline = true;
                }
                parser_advance(parser);
                break;

            case TOKEN_ERR:
                return 1;
            default:
                return 0;
        }
    }
}

// single parameter parsing

static int parser_parse_parameter (Parser *parser, const ASTFunction *function, SymbolData **out_param)
{
    *out_param = NULL;
    char *name = NULL;
    DataType type;
    bool had_newline;
    int result;

    result = parser_take_identifier(parser, &name);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_expect(parser, TOKEN_COLON);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_parse_type(parser, &type);
    if (result != 0) {
        free(name);
        return result;
    }

    for (size_t i = 0; i < function->param_count; i++) {
        if (strcmp(function->params[i]->key, name) == 0) {
            result = 4;
            free(name);
            return result;
        }
    }

<<<<<<< HEAD
    // TODO: use the new symbol creation API
    SymbolData* symbol = malloc(sizeof(SymbolData));
    symbol->key = name;
    symbol->sym_type = S_PARAM;
    symbol->data_type = type;
    symbol->block_id = parser->scopes->stack->block_id;
=======
    SymbolData* symbol = symbol_new(name, S_PARAM, type);
>>>>>>> 6cf3f1c (codegen: function calling in a working state, parser: fixed a memory issue with symbol names)

    result = scope_table_declare(parser->scopes, symbol);
    if (result != 0) {
        result = 99;
        free(symbol);
        free(name);
        return result;
    }

    *out_param = symbol;
<<<<<<< HEAD
=======

    //free(name);
>>>>>>> 6cf3f1c (codegen: function calling in a working state, parser: fixed a memory issue with symbol names)
    return 0;
}

// whole param list parsing

static int parser_parse_param_list (Parser *parser, ASTFunction *function)
{
    bool had_newline;
    int result = parser_skip_paren_space(parser, &had_newline);

    if (result != 0) {
        return result;
    }

    if (parser->current.type == TOKEN_CLOSE_BRACKET) {
        return 0;
    }

    // NOTE (Filip Nyahay, 17-11-2026):
    // Reallocating every call is diabolical
    // please refactor this ;-;

    // should be fixed now

    size_t capacity = 0;

    while (true) {
        SymbolData *param = NULL;

        result = parser_parse_parameter(parser, function, &param);
        if (result != 0) {
            return result;
        }

        if (function->param_count == capacity) {
            size_t max_capacity = SIZE_MAX / sizeof *function->params;

            if (capacity == max_capacity) {
                return 99;
            }

            size_t new_capacity = capacity == 0 ? 8 : capacity > max_capacity / 2 ? max_capacity : capacity * 2;
            if (new_capacity > max_capacity) {
                new_capacity = max_capacity;
            }

            SymbolData **new_params = realloc(function->params, new_capacity * sizeof *function->params);
            if (new_params == NULL) {
                fprintf(stderr, "\n[PARSER]\nUnable to allocate memory for params.\n");
                return 99;
            }

            function->params = new_params;
            capacity = new_capacity;
        }
        function->params[function->param_count] = param;
        function->param_count++;

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            return result;
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            FunctionSymbolData param_data = {
                .function_params = function->params,
                .params_count = function->param_count
            };
            function->symbol->function_data = param_data;
            return 0;
        }

        result = parser_expect(parser, TOKEN_COMMA);
        if (result != 0) {
            return result;
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            return result;
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            if (!had_newline) {
                fprintf(stderr, "\n[PARSER]\nTrailing comma requires a newline.\n");
                return 2;
            }

            return 0;
        }
    }
}

// function header parsing

static int parser_parse_function_header (Parser *parser, ASTFunction *out_function)
{
    ASTFunction function;
    ast_function_init(&function);

    int result = parser_expect(parser, TOKEN_DEF);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    char *name = NULL;

    result = parser_take_identifier(parser, &name);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_get_function_symbol(parser, name, &function.symbol);
    // free(name);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_parse_param_list(parser, &function);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_expect(parser, TOKEN_CLOSE_BRACKET);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_parse_return_type_opt(parser, &function);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_expect(parser, TOKEN_ASSIGN);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    *out_function = function;
    return 0;
}

static int parser_parse_main_annotation_opt (Parser *parser, bool *out_is_main)
{
    *out_is_main = false;

    if (parser->current.type != TOKEN_AT) {
        return 0;
    }

    parser_advance(parser);

    int result = parser_expect_identifier(parser, "main");
    if (result != 0) {
        return result;
    }

    *out_is_main = true;

    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION) {
        parser_skip_layout(parser);

        if (parser->current.type != TOKEN_DEF || !parser->at_line_start || parser->line_indent != 0) {
            fprintf(stderr, "\n[PARSER]\nExpected a top-level function after @main.\n");
            return 2;
        }
    }

    return 0;
}

static int parser_parse_call (Parser *parser, SymbolData* function, ASTCall **out_call)
{
    *out_call = NULL;

    int result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        return result;
    }

    // NOTE (Filip Nyahay, 17-11-2026):
    // There is no need to have builtins bc of calling in target code

    // bool is_builtin = parser_find_builtin(function.symbol->key) != NULL;
    ASTCall *call = ast_call_create(function, false);
    if (call == NULL) {
        return 99;
    }

    bool had_newline = false;

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        goto cleanup;
    }

    if (parser->current.type == TOKEN_CLOSE_BRACKET) {
        parser_advance(parser);
        *out_call = call;
        return 0;
    }

    while (true) {
        ASTExpression *argument = NULL;

        result = expression_parse_term(parser, &argument);
        if (result != 0) {
            goto cleanup;
        }

        result = ast_call_append_arg(call, argument);
        if (result != 0) {
            ast_expression_destroy(argument);
            goto cleanup;
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            goto cleanup;
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            parser_advance(parser);
            *out_call = call;
            return 0;
        }

        result = parser_expect(parser, TOKEN_COMMA);
        if (result != 0) {
            goto cleanup;
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            goto cleanup;
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            if (!had_newline) {
                fprintf(stderr, "\n[PARSER]\nTrailing comma requires a newline.\n");
                result = 2;
                goto cleanup;
            }

            parser_advance(parser);
            *out_call = call;
            return 0;
        }
    }

    cleanup:
        ast_call_destroy(call);
        return result;
}

static int parser_parse_value_after_id (Parser *parser, const char *name, ASTValue **out_value)
{
    *out_value = NULL;

    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_OPEN_BRACKET) {
        // ASTSymbolRef function = {0};
        SymbolData* function_symbol = NULL;

        int result = parser_get_function_symbol(parser, name, &function_symbol);
        if (result != 0) {
            return result;
        }

        ASTCall *call = NULL;

        result = parser_parse_call(parser, function_symbol, &call);
        if (result != 0) {
            return result;
        }

        ASTValue *value = ast_value_create_call(call);
        if (value == NULL) {
            ast_call_destroy(call);
            return 99;
        }

        *out_value = value;
        return 0;
    }

    // ASTSymbolRef reference = {0};
    //
    // int result = parser_resolve_variable(parser->scopes, name, &reference);
    // if (result != 0) {
    //     return result;
    // }

    SymbolData* symbol = scope_table_is_declared(parser->scopes, name);
    if (symbol == NULL) {
        fprintf(stderr, "Undeclared variable\n");
        return 3;
    }

    ASTExpression *first = ast_expression_create_id(symbol);
    if (first == NULL) {
        return 99;
    }

    ASTExpression *expression = NULL;
    int result = expression_parse_from_first(parser, first, &expression);
    if (result != 0) {
        return result;
    }

    ASTValue *value = ast_value_create_expression(expression);
    if (value == NULL) {
        ast_expression_destroy(expression);
        return 99;
    }

    *out_value = value;
    return 0;
}

static int parser_parse_value (Parser *parser, ASTValue **out_value)
{
    *out_value = NULL;
    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_ID) {
        char *name = NULL;

        int result = parser_take_identifier(parser, &name);
        if (result != 0) {
            return result;
        }

        result = parser_parse_value_after_id(parser, name, out_value);
        // free(name);
        return result;
    }

    ASTExpression *expression = NULL;

    int result = expression_parse(parser, &expression);
    if (result != 0) {
        return result;
    }

    ASTValue *value = ast_value_create_expression(expression);
    if (value == NULL) {
        ast_expression_destroy(expression);
        return 99;
    }

    *out_value = value;
    return 0;
}

static int parser_parse_variable_def (Parser *parser, ASTStatement **out_statement)
{
    *out_statement = NULL;

    SymbolType kind = parser->current.type == TOKEN_VAR ? S_VAR : S_VAL;
    parser_advance(parser);
    parser_skip_whitespace(parser);

    char *name = NULL;

    int result = parser_take_identifier(parser, &name);
    if (result != 0) {
        return result;
    }

    // SymTable *scope = parser->scopes->stack;
    //
    // SymbolData *visible = st_search(scope, name);
    // SymbolData *from_parent = st_search(scope->parent, name);
    //
    // if (visible != NULL && visible != from_parent) {
    //     free(name);
    //     return 4;
    // }

    SymbolData* redeclaration = scope_table_is_declared_in_current_scope(parser->scopes, name);
    if (redeclaration != NULL) {
        fprintf(stderr, "(%s): Redeclaration of symbol %s\n", __func__, name);
        return 3;
    }

    parser_skip_whitespace(parser);
    DataType type = T_INFERRED;

    if (parser->current.type == TOKEN_COLON) {
        parser_advance(parser);
        parser_skip_whitespace(parser);

        result = parser_parse_type(parser, &type);
        if (result != 0) {
            free(name);
            return result;
        }

        parser_skip_whitespace(parser);
    }

    result = parser_expect(parser, TOKEN_ASSIGN);
    if (result != 0) {
        free(name);
        return result;
    }

    ASTValue *initializer = NULL;

    result = parser_parse_value(parser, &initializer);
    if (result != 0) {
        free(name);
        return result;
    }

    ASTStatement *statement = ast_stmt_create(AST_STMT_VARIABLE_DEF);
    if (statement == NULL) {
        ast_value_destroy(initializer);
        free(name);
        return 99;
    }

    SymbolData* symbol = symbol_new(name, kind, type);
    if (symbol == NULL) {
        ast_stmt_destroy(statement);
        ast_value_destroy(initializer);
        return 99;
    }

    result = scope_table_declare(parser->scopes, symbol);
    if (result != 0) {
        fprintf(stderr, "Redefintion of symbol when it shouldnt be even possible\n");
        ast_stmt_destroy(statement);
        ast_value_destroy(initializer);
        free(name);
        return 99;
    }

    statement->data.variable_def.symbol = symbol,

    statement->data.variable_def.initializer = initializer;

    *out_statement = statement;
    return 0;
}

static bool parser_at_stmt_end (const Parser *parser)
{
    return parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION ||
        parser->current.type == TOKEN_SEMICOLON || parser->current.type == TOKEN_EOF;
}

static int parser_parse_block (Parser *parser, size_t header_indent, bool create_scope, ASTBlock **out_block);

static int parser_parse_while (Parser *parser, ASTStatement **out_statement)
{
    *out_statement = NULL;
    size_t header_indent = parser->line_indent;

    int result = parser_expect(parser, TOKEN_WHILE);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    ASTStatement *statement = ast_stmt_create(AST_STMT_WHILE);
    if (statement == NULL) {
        return 99;
    }

    result = expression_parse(parser, &statement->data.while_stmt.condition);
    if (result != 0) {
        goto cleanup;
    }

    result = parser_expect(parser, TOKEN_DO);
    if (result != 0) {
        goto cleanup;
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true, &statement->data.while_stmt.body);
    if (result != 0) {
        goto cleanup;
    }

    *out_statement = statement;
    return 0;

    cleanup :
        ast_stmt_destroy(statement);
        return result;
}

static int parser_parse_if (Parser *parser, ASTStatement **out_statement)
{
    *out_statement = NULL;
    size_t header_indent = parser->line_indent;

    int result = parser_expect(parser, TOKEN_IF);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    ASTStatement *statement = ast_stmt_create(AST_STMT_IF);
    if (statement == NULL) {
        return 99;
    }

    result = expression_parse(parser, &statement->data.if_stmt.condition);
    if (result != 0) {
        goto cleanup;
    }

    result = parser_expect(parser, TOKEN_THEN);
    if (result != 0) {
        goto cleanup;
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true, &statement->data.if_stmt.then_branch);
    if (result != 0) {
        goto cleanup;
    }

    if (parser->current.type != TOKEN_ELSE || !parser->at_line_start || parser->line_indent != header_indent) {
        fprintf(stderr, "\n[PARSER]\nExpected else indent to be aligned with matching if.\n");
        result = 2;
        goto cleanup;
    }

    result = parser_expect(parser, TOKEN_ELSE);
    if (result != 0) {
        goto cleanup;
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true, &statement->data.if_stmt.else_branch);
    if (result != 0) {
        goto cleanup;
    }

    *out_statement = statement;
    return 0;

    cleanup:
        ast_stmt_destroy(statement);
        return result;
}


static int parser_parse_stmt (Parser *parser, ASTStatement **out_statement)
{
    *out_statement = NULL;
    parser_skip_whitespace(parser);

    if (parser->at_line_start && parser->current.type == TOKEN_MINUS) {
        return 2;
    }

    if (parser->current.type == TOKEN_IF) {
        return parser_parse_if(parser, out_statement);
    }

    if (parser->current.type == TOKEN_WHILE) {
        return parser_parse_while(parser, out_statement);
    }

    if (parser->current.type == TOKEN_VAL || parser->current.type == TOKEN_VAR) {
        return parser_parse_variable_def(parser, out_statement);
    }

    if (parser->current.type == TOKEN_RETURN) {
        parser_advance(parser);
        parser_skip_whitespace(parser);

        ASTStatement *statement = ast_stmt_create(AST_STMT_RETURN);
        if (statement == NULL) {
            return 99;
        }

        if (!parser_at_stmt_end(parser)) {
            int result = parser_parse_value(parser, &statement->data.return_stmt.value);
            if (result != 0) {
                ast_stmt_destroy(statement);
                return result;
            }
        }

        *out_statement = statement;
        return 0;
    }

    ASTValue *value = NULL;
    int result;

    if (parser->current.type == TOKEN_ID) {
        char *name = NULL;

        result = parser_take_identifier(parser, &name);
        if (result != 0) {
            return result;
        }

        parser_skip_whitespace(parser);

        if (parser->current.type == TOKEN_ASSIGN) {
            SymbolData *symbol = scope_table_is_declared(parser->scopes, name);
            if (symbol == NULL) {
                fprintf(stderr, "Use of undeclared identifier: %s\n", __func__);
                free(name);
                return 3;
            }

            if (symbol->sym_type != S_VAR) {
                fprintf(stderr, "Use of non variable identifier: %s\n", __func__);
                free(name);
                return 7;
            }

            // ASTSymbolRef target = {0};
            //
            // result = parser_resolve_variable(parser->scopes, name, &target);
            // free(name);
            // if (result != 0) {
            //     return result;
            // }

            parser_advance(parser);

            result = parser_parse_value(parser, &value);
            if (result != 0) {
                return result;
            }

            ASTStatement *statement = ast_stmt_create(AST_STMT_ASSIGNMENT);
            if (statement == NULL) {
                ast_value_destroy(value);
                return 99;
            }

            statement->data.assignment.target_symbol = symbol;
            statement->data.assignment.value = value;
            *out_statement = statement;
            return 0;
        }

        result = parser_parse_value_after_id(parser, name, &value);
        //free(name);
    } else {
        result = parser_parse_value(parser, &value);
    }

    if (result != 0) {
        return result;
    }

    ASTStatement *statement = ast_stmt_create(AST_STMT_VALUE);
    if (statement == NULL) {
        ast_value_destroy(value);
        return 99;
    }

    statement->data.value_stmt.value = value;
    *out_statement = statement;
    return 0;
}

static int parser_parse_block (Parser *parser, size_t header_indent, bool create_scope, ASTBlock **out_block)
{
    *out_block = NULL;

    if (parser->current.type != TOKEN_NEWLINE && parser->current.type != TOKEN_INDENTATION) {
        return 2;
    }

    parser_skip_layout(parser);

    if (parser->current.type == TOKEN_EOF || !parser->at_line_start || parser->line_indent <= header_indent) {
        return 2;
    }

    size_t block_indent = parser->line_indent;
    ASTBlock *block = ast_block_create();
    if (block == NULL) {
        return 99;
    }

    if (create_scope) {
        block->scope = scope_table_enter_scope(parser->scopes);
        if (block->scope == NULL) {
            ast_block_destroy(block);
            return 99;
        }

        block->owns_scope = true;
    } else {
        block->scope = parser->scopes->stack;
    }

    int result = 0;

    while (true) {
        ASTStatement *statement = NULL;

        result = parser_parse_stmt(parser, &statement);
        if (result != 0) {
            goto cleanup;
        }

        result = ast_block_append_stmt(block, statement);
        if (result != 0) {
            ast_stmt_destroy(statement);
            goto cleanup;
        }

        parser_skip_whitespace(parser);

        if (parser->current.type == TOKEN_SEMICOLON) {
            if (parser->at_line_start) {
                result = 2;
                goto cleanup;
            }
            parser_advance(parser);
            parser_skip_whitespace(parser);

            if (parser_at_stmt_end(parser) || parser->at_line_start) {
                result = 2;
                goto cleanup;
            }

            continue;
        }

        if (parser->current.type == TOKEN_EOF) {
            break;
        }

        bool has_line_boundary = parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION ||
            parser->at_line_start;
        if (!has_line_boundary) {
            result = 2;
            goto cleanup;
        }

        parser_skip_layout(parser);

        if (parser->current.type == TOKEN_EOF) {
            break;
        }

        if (parser->line_indent < block_indent) {
            break;
        }

        if (parser->line_indent > block_indent) {
            result = 2;
            goto cleanup;
        }
    }

    if (create_scope) {
        scope_table_exit_scope(parser->scopes);
    }

    *out_block = block;
    return 0;

    cleanup:
        if (create_scope) {
            scope_table_exit_scope(parser->scopes);
        }
        ast_block_destroy(block);
        return result;
}

static int parser_parse_oneline_body(Parser *parser, ASTValue **out_value)
{
    *out_value = NULL;
    ASTValue *value = NULL;

    int result = parser_parse_value(parser, &value);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE && parser->current.type != TOKEN_INDENTATION && parser->current.type != TOKEN_EOF) {
        fprintf(stderr, "\n[PARSER]\nExpected end of line after function body.\n");
        ast_value_destroy(value);
        return 2;
    }

    *out_value = value;
    return 0;
}


static int parser_parse_body (Parser *parser, size_t header_indent, ASTBody **out_body)
{
    *out_body = NULL;

    if (parser->current.type == TOKEN_NEWLINE || parser->current.type == TOKEN_INDENTATION) {
        ASTBlock *block = NULL;
        
        int result = parser_parse_block(parser, header_indent, false, &block);
        if (result != 0) {
            return result;
        }

        ASTBody *body = ast_body_create_block(block);
        if (body == NULL) {
            ast_block_destroy(block);
            return 99;
        }
        *out_body = body;
        return 0;
    }

    ASTValue *value = NULL;

    int result = parser_parse_oneline_body(parser, &value);
    if (result != 0) {
        return result;
    }

    ASTBody *body = ast_body_create_value(value);
    if (body == NULL) {
        ast_value_destroy(value);
        return 99;
    }

    *out_body = body;
    return 0;
}

int parser_parse_function (Parser *parser, ASTFunction *out_function)
{
    if (parser == NULL || out_function == NULL || parser->scopes == NULL ||
        parser->scopes->stack == NULL) {
        return 99;
    }

    if (!parser->at_line_start || parser->line_indent != 0) {
        return 2;
    }

    bool is_main = false;

    int result = parser_parse_main_annotation_opt(parser, &is_main);
    if (result != 0) {
        return result;
    }

    size_t header_indent = parser->line_indent;

    SymTable *function_scope = scope_table_enter_scope(parser->scopes);
    if (function_scope == NULL) {
        return 99;
    }

    ASTFunction function;
    ast_function_init(&function);

    result = parser_parse_function_header(parser, &function);

    function.scope = function_scope;
    if (result != 0) {
        goto cleanup;
    }

    function.is_main = is_main;

    result = parser_parse_body(parser, header_indent, &function.body);
    if (result != 0) {
        goto cleanup;
    }

    *out_function = function;
    ast_function_init(&function);
    result = 0;
    cleanup:
        scope_table_exit_scope(parser->scopes);
        ast_function_clear(&function);
        return result;
}

int parser_function(struct scanner *scanner, struct ast_program **ast_out)
{
    if (ast_out == NULL) {
        return 99;
    }

    *ast_out = NULL;

    if (scanner == NULL) {
        return 99;
    }

    ScopeTable scopes = scope_table_create();
    if (scopes.stack == NULL) {
        return 99;
    }

    ASTProgram *program = ast_program_create();
    if (program == NULL) {
        st_destroy(scopes.stack);
        return 99;
    }

    program->global_scope = scopes.stack;
    int result = parser_register_builtins(program->global_scope);
    if (result != 0) {
        ast_program_destroy(program);
        return result;
    }

    Parser parser;
    parser_init(&parser, scanner, &scopes);

    parser_skip_layout(&parser);

    if (parser.current.type == TOKEN_ERR) {
        result = 1;
        goto cleanup;
    }

    result = parser_parse_prologue_content(&parser);
    if (result != 0) {
        goto cleanup;
    }

    while (true) {
        parser_skip_layout(&parser);

        if (parser.current.type == TOKEN_EOF) {
            break;
        }

        if (parser.current.type == TOKEN_ERR) {
            result = 1;
            goto cleanup;
        }

        if (parser.current.type != TOKEN_DEF && parser.current.type != TOKEN_AT) {
            fprintf(stderr, "\n[PARSER]\nExpected a function definition.\n");
            result = 2;
            goto cleanup;
        }

        ASTFunction function;
        ast_function_init(&function);

        result = parser_parse_function(&parser, &function);
        if (result != 0) {
            ast_function_clear(&function);
            goto cleanup;
        }

        result = ast_program_append_function(program, &function);
        if (result != 0) {
            ast_function_clear(&function);
            goto cleanup;
        }
    }

    *ast_out = program;
    program = NULL;
    result = 0;

    cleanup:
        free_token (&parser.current);
        ast_program_destroy(program);
        return result;
}



