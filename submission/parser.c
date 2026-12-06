/**
 * @file    parser.c
 * @author  Petr Kolar <xkolarp00>, Filip Nyahay <xnyahaf00>
 * @date    Created : 22.10.2026
 *          Last modified : 25.11.2026
 * @brief   Program AST construction, syntax analysis implementation
 *
 * @note    <Petr Kolar> AI usage in parser.*, expression.* and ast.*:
 *          Worked with ChatGPT, have had it explain to me gaps in
 *          understanding of the assignment and language spec, ways I could
 *          proceed in my parser implementation whenever I got stuck,
 *          give ideas on how to divide my work into individual segments,
 *          occasionally generating short snippets of code. Also used it
 *          for debugging and creating test programs / scripts
 *          for individual parts of the parser, as well as for helping
 *          make my doxygen comments for functions declared in .h files.
 */

#include "parser.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "expression.h"
#include "symtable.h"

#define parser_error(msg, code)                     \
    fprintf(stderr, "(%s): %s\n", __func__, (msg)); \
    exit((code));

#define internal_error(msg) parser_error(msg, 99)

typedef struct {
    const char* name;
    DataType return_type;

    SymbolData** params;
    size_t param_count;
} ParserBuiltin;

// registers built-in function symbols for convenience in codegen

static int parser_register_builtins(SymTable* global_scope) {
    // print
    SymbolData** print_params = malloc(sizeof(SymbolData*));
    SymbolData* print_value = symbol_new("value", S_PARAM, T_ANY);
    print_params[0] = print_value;
    FunctionSymbolData print_data = {
        .function_params = print_params,
        .params_count = 1,
    };
    SymbolData* print_builtin =
        function_symbol_new("print", T_UNIT, print_data);
    st_insert(global_scope, print_builtin);

    // readLine
    FunctionSymbolData readline_data = {.params_count = 0};
    SymbolData* readline_bultin =
        function_symbol_new("readLine", T_STRING, readline_data);
    st_insert(global_scope, readline_bultin);

    // readInt
    FunctionSymbolData readint_data = {.params_count = 0};
    SymbolData* readint_bultin =
        function_symbol_new("readInt", T_INT, readint_data);
    st_insert(global_scope, readint_bultin);

    // readDouble
    FunctionSymbolData readdouble_data = {.params_count = 0};
    SymbolData* readdouble_bultin =
        function_symbol_new("readDouble", T_DOUBLE, readdouble_data);
    st_insert(global_scope, readdouble_bultin);

    // toStr
    SymbolData** to_str_params = malloc(sizeof(SymbolData*));
    SymbolData* to_str_value = symbol_new("value", S_PARAM, T_ANY);
    to_str_params[0] = to_str_value;
    FunctionSymbolData to_str_data = {
        .function_params = to_str_params,
        .params_count = 1,
    };
    SymbolData* to_str_builtin =
        function_symbol_new("toStr", T_STRING, to_str_data);
    st_insert(global_scope, to_str_builtin);

    // toInt
    SymbolData** to_int_params = malloc(sizeof(SymbolData*));
    SymbolData* to_int_value = symbol_new("value", S_PARAM, T_DOUBLE);
    to_int_params[0] = to_int_value;
    FunctionSymbolData to_int_data = {
        .function_params = to_int_params,
        .params_count = 1,
    };
    SymbolData* to_int_builtin =
        function_symbol_new("toInt", T_INT, to_int_data);
    st_insert(global_scope, to_int_builtin);

    // strLength
    SymbolData** str_length_params = malloc(sizeof(SymbolData*));
    SymbolData* str_length_value = symbol_new("value", S_PARAM, T_STRING);
    str_length_params[0] = str_length_value;
    FunctionSymbolData str_length_data = {
        .function_params = str_length_params,
        .params_count = 1,
    };
    SymbolData* str_length_builtin =
        function_symbol_new("strLength", T_INT, str_length_data);
    st_insert(global_scope, str_length_builtin);

    // subStr
    SymbolData** sub_str_params = malloc(sizeof(SymbolData*) * 3);
    SymbolData* sub_str_value = symbol_new("value", S_PARAM, T_STRING);
    sub_str_params[0] = sub_str_value;
    SymbolData* sub_str_start = symbol_new("start", S_PARAM, T_INT);
    sub_str_params[1] = sub_str_start;
    SymbolData* sub_str_end = symbol_new("end", S_PARAM, T_INT);
    sub_str_params[2] = sub_str_end;
    FunctionSymbolData sub_str_data = {
        .function_params = sub_str_params,
        .params_count = 3,
    };
    SymbolData* sub_str_builtin =
        function_symbol_new("subStr", T_STRING, sub_str_data);
    st_insert(global_scope, sub_str_builtin);

    // ord
    SymbolData** ord_params = malloc(sizeof(SymbolData*) * 2);
    SymbolData* ord_value = symbol_new("value", S_PARAM, T_STRING);
    ord_params[0] = ord_value;
    SymbolData* ord_index = symbol_new("index", S_PARAM, T_INT);
    ord_params[1] = ord_index;
    FunctionSymbolData ord_data = {
        .function_params = ord_params,
        .params_count = 2,
    };
    SymbolData* ord_builtin = function_symbol_new("ord", T_INT, ord_data);
    st_insert(global_scope, ord_builtin);

    // chr
    SymbolData** chr_params = malloc(sizeof(SymbolData*));
    SymbolData* chr_code = symbol_new("code", S_PARAM, T_INT);
    chr_params[0] = chr_code;
    FunctionSymbolData chr_data = {
        .function_params = chr_params,
        .params_count = 1,
    };
    SymbolData* chr_builtin = function_symbol_new("chr", T_STRING, chr_data);
    st_insert(global_scope, chr_builtin);

    return 0;
}

void parser_advance(Parser* parser) {
    bool first_token = parser->current.type == TOKEN_ANY;

    bool previous_was_layout = parser->current.type == TOKEN_WHITESPACE ||
                               parser->current.type == TOKEN_TAB ||
                               parser->current.type == TOKEN_NEWLINE ||
                               parser->current.type == TOKEN_INDENTATION;

    if (!previous_was_layout) {
        parser->at_line_start = false;
    }

    free_token(&parser->current);
    parser->current = get_next_token(parser->scanner);

    if (first_token || parser->current.type == TOKEN_NEWLINE ||
        parser->current.type == TOKEN_INDENTATION) {
        parser->at_line_start = true;
    }

    bool current_is_layout = parser->current.type == TOKEN_WHITESPACE ||
                             parser->current.type == TOKEN_TAB ||
                             parser->current.type == TOKEN_NEWLINE ||
                             parser->current.type == TOKEN_INDENTATION;

    if (!current_is_layout && parser->current.type != TOKEN_EOF &&
        parser->current.type != TOKEN_ERR) {
        parser->line_indent = parser->scanner->logical_line_indent;
    }
}

// initializes parser state and reads the first token

static void parser_init(Parser* parser, struct scanner* scanner,
                        ScopeTable* scopes) {
    parser->scanner = scanner;
    parser->scopes = scopes;
    parser->line_indent = 0;
    parser->at_line_start = true;

    parser->current = (struct token){
        .value = NULL, .length = 0, .token_capacity = 0, .type = TOKEN_ANY};

    parser_advance(parser);
}

// finds an already declared function symbol or creates one in the global scope

static int parser_get_function_symbol(Parser* parser, const char* name,
                                      SymbolData** out_symbol) {
    if (parser == NULL || parser->scopes == NULL ||
        parser->scopes->stack == NULL || name == NULL) {
        internal_error("invalid args");
    }

    SymTable* global_scope = parser->scopes->stack;

    while (global_scope->parent != NULL) {
        global_scope = global_scope->parent;
    }
    SymbolData* symbol = scope_table_is_declared(parser->scopes, name);

    if (symbol == NULL || symbol->sym_type != S_FUNC) {
        SymbolData* new_symbol = symbol_new((char*)name, S_FUNC, T_INFERRED);

        if (!st_insert(global_scope, new_symbol)) {
            internal_error("failed to insert symbol");
        }

        *out_symbol = new_symbol;
        return 0;
    }

    if (symbol->sym_type != S_FUNC) {
        parser_error("Redefinition of function", 4);
    }

    *out_symbol = symbol;
    return 0;
}

static int parser_expect(Parser* parser, enum token_types expected) {
    if (parser->current.type != expected) {
        fprintf(stderr, "\n[PARSER]\nExpected token [%d], got [%d].\n",
                (int)expected, (int)parser->current.type);
        exit(2);
    }

    parser_advance(parser);
    return 0;
}

// skips whitespace and tab tokens without consuming line boundaries

static void parser_skip_whitespace(Parser* parser) {
    while (parser->current.type == TOKEN_WHITESPACE ||
           parser->current.type == TOKEN_TAB) {
        parser_advance(parser);
    }
}

// skips all whitespace, tab, newline and indentation tokens

static void parser_skip_layout(Parser* parser) {
    while (parser->current.type == TOKEN_WHITESPACE ||
           parser->current.type == TOKEN_TAB ||
           parser->current.type == TOKEN_NEWLINE ||
           parser->current.type == TOKEN_INDENTATION) {
        parser_advance(parser);
    }
}

// checks whether an identifier's name matches a specific text
// only called in prologue parsing to check for "ifj26"

static int parser_expect_identifier(Parser* parser, const char* expected_text) {
    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        exit(2);
    }

    if (parser->current.value == NULL) {
        fprintf(stderr, "\n[PARSER]\nIdentifier contains no text.\n");
        exit(99);
    }

    if (strcmp(parser->current.value, expected_text) != 0) {
        fprintf(stderr, "\n[PARSER]\nExpected identifier [%s], got [%s].\n",
                expected_text, parser->current.value);
        exit(2);
    }

    parser_advance(parser);
    return 0;
}

// parses ifj26 prologue - mandatory in every program

static int parser_parse_prologue_content(Parser* parser) {
    int result = parser_expect(parser, TOKEN_IMPORT);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_expect_identifier(parser, "ifj26");
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_DOT);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_MULTIPLY);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION &&
        parser->current.type != TOKEN_EOF) {
        fprintf(stderr,
                "\n[PARSER]\nExpected end of line / file after prologue.\n");
        exit(2);
    }

    return 0;
}

static int parser_parse_type(Parser* parser, DataType* out_type) {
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
            exit(2);
    }

    *out_type = parsed_type;
    parser_advance(parser);
    return 0;
}

// parses an optional colon symbol followed by a function return type

static int parser_parse_return_type_opt(Parser* parser, ASTFunction* function) {
    function->has_return_type = false;

    if (parser->current.type != TOKEN_COLON) {
        return 0;
    }

    parser_advance(parser);
    parser_skip_whitespace(parser);

    DataType parsed_type;
    int result = parser_parse_type(parser, &parsed_type);

    if (result != 0) {
        exit(result);
    }

    function->symbol->data_type = parsed_type;
    function->has_return_type = true;

    parser_skip_whitespace(parser);

    return 0;
}

// copies the current ID text and consumes the token

static int parser_take_identifier(Parser* parser, char** out_name) {
    *out_name = NULL;

    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        exit(2);
    }

    if (parser->current.value == NULL) {
        fprintf(stderr, "\n[PARSER]\nIdentifier contains no text.\n");
        exit(99);
    }

    size_t length = (size_t)strlen(parser->current.value);
    char* copy = malloc(length + 1);
    if (copy == NULL) {
        fprintf(stderr, "\n[PARSER]\nUnable to allocate identifier text.\n");
        exit(99);
    }

    memcpy(copy, parser->current.value, length + 1);
    *out_name = copy;
    parser_advance(parser);

    return 0;
}

// skips layout symbols inside a parenthesized space (param / arg list)

static int parser_skip_paren_space(Parser* parser, bool* out_had_newline) {
    *out_had_newline = false;

    while (true) {
        switch (parser->current.type) {
            case TOKEN_WHITESPACE:
            case TOKEN_TAB:
            case TOKEN_NEWLINE:
            case TOKEN_INDENTATION:
                if (parser->current.has_newline ||
                    parser->current.type == TOKEN_NEWLINE ||
                    parser->current.type == TOKEN_INDENTATION) {
                    *out_had_newline = true;
                }
                parser_advance(parser);
                break;

            case TOKEN_ERR:
                parser_error("Got token error exiting with lexical error: 1",
                             1);
            default:
                return 0;
        }
    }
}

// parses one typed parameter and declares in the current scope

static int parser_parse_parameter(Parser* parser, const ASTFunction* function,
                                  SymbolData** out_param) {
    *out_param = NULL;
    char* name = NULL;
    DataType type;
    bool had_newline;
    int result;

    result = parser_take_identifier(parser, &name);
    if (result != 0) {
        return result;
    }

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        return result;
    }

    result = parser_expect(parser, TOKEN_COLON);
    if (result != 0) {
        return result;
    }

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        return result;
    }

    result = parser_parse_type(parser, &type);
    if (result != 0) {
        return result;
    }

    for (size_t i = 0; i < function->param_count; i++) {
        if (strcmp(function->params[i]->key, name) == 0) {
            parser_error("Function redefinition", 4);
        }
    }

    SymbolData* symbol = symbol_new(name, S_PARAM, type);

    result = scope_table_declare(parser->scopes, symbol);
    if (result != 0) {
        internal_error("Failed to declare a local variable inside a scope");
    }

    *out_param = symbol;
    return 0;
}

static int parser_parse_param_list(Parser* parser, ASTFunction* function) {
    bool had_newline;
    int result = parser_skip_paren_space(parser, &had_newline);

    if (result != 0) {
        exit(result);
    }

    if (parser->current.type == TOKEN_CLOSE_BRACKET) {
        return 0;
    }

    size_t capacity = 0;

    while (true) {
        SymbolData* param = NULL;

        result = parser_parse_parameter(parser, function, &param);
        if (result != 0) {
            exit(result);
        }

        if (function->param_count == capacity) {
            size_t max_capacity = SIZE_MAX / sizeof *function->params;

            if (capacity == max_capacity) {
                internal_error("Some memory limit reached");
            }

            size_t new_capacity = capacity == 0                 ? 8
                                  : capacity > max_capacity / 2 ? max_capacity
                                                                : capacity * 2;

            if (new_capacity > max_capacity) {
                new_capacity = max_capacity;
            }

            SymbolData** new_params = realloc(
                function->params, new_capacity * sizeof *function->params);
            if (new_params == NULL) {
                fprintf(stderr,
                        "\n[PARSER]\nUnable to allocate memory for params.\n");
                exit(99);
            }

            function->params = new_params;
            capacity = new_capacity;
        }
        function->params[function->param_count] = param;
        function->param_count++;

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            exit(result);
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            FunctionSymbolData param_data = {
                .function_params = function->params,
                .params_count = function->param_count};
            function->symbol->function_data = param_data;
            return 0;
        }

        result = parser_expect(parser, TOKEN_COMMA);
        if (result != 0) {
            exit(result);
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            exit(result);
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            if (!had_newline) {
                fprintf(stderr,
                        "\n[PARSER]\nTrailing comma requires a newline.\n");
                exit(2);
            }

            return 0;
        }
    }
}

static int parser_parse_function_header(Parser* parser,
                                        ASTFunction* out_function) {
    ASTFunction function;
    ast_function_init(&function);

    int result = parser_expect(parser, TOKEN_DEF);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    char* name = NULL;

    result = parser_take_identifier(parser, &name);
    if (result != 0) {
        exit(result);
    }

    result = parser_get_function_symbol(parser, name, &function.symbol);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        exit(result);
    }

    result = parser_parse_param_list(parser, &function);
    if (result != 0) {
        exit(result);
    }

    result = parser_expect(parser, TOKEN_CLOSE_BRACKET);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_parse_return_type_opt(parser, &function);
    if (result != 0) {
        exit(result);
    }

    result = parser_expect(parser, TOKEN_ASSIGN);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    *out_function = function;
    return 0;
}

// parses an optional main annotation preceding a function
// must appear only once within a set program

static int parser_parse_main_annotation_opt(Parser* parser, bool* out_is_main) {
    *out_is_main = false;

    if (parser->current.type != TOKEN_AT) {
        return 0;
    }

    parser_advance(parser);

    int result = parser_expect_identifier(parser, "main");
    if (result != 0) {
        exit(result);
    }

    *out_is_main = true;

    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_NEWLINE ||
        parser->current.type == TOKEN_INDENTATION) {
        parser_skip_layout(parser);

        if (parser->current.type != TOKEN_DEF || !parser->at_line_start ||
            parser->line_indent != 0) {
            fprintf(stderr,
                    "\n[PARSER]\nExpected a top-level function after @main.\n");
            exit(2);
        }
    }

    return 0;
}

// parses a function call and its argument list

static int parser_parse_call(Parser* parser, SymbolData* function,
                             ASTCall** out_call) {
    *out_call = NULL;

    int result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        exit(result);
    }

    ASTCall* call = ast_call_create(function, false);
    if (call == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    bool had_newline = false;

    result = parser_skip_paren_space(parser, &had_newline);
    if (result != 0) {
        exit(result);
    }

    if (parser->current.type == TOKEN_CLOSE_BRACKET) {
        parser_advance(parser);
        *out_call = call;
        return 0;
    }

    while (true) {
        ASTExpression* argument = NULL;

        result = expression_parse_term(parser, &argument);
        if (result != 0) {
            parser_error("Failed to parse term", result);
        }

        result = ast_call_append_arg(call, argument);
        if (result != 0) {
            internal_error("Failed to allocate memory");
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            exit(result);
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            parser_advance(parser);
            *out_call = call;
            return 0;
        }

        result = parser_expect(parser, TOKEN_COMMA);
        if (result != 0) {
            exit(result);
        }

        result = parser_skip_paren_space(parser, &had_newline);
        if (result != 0) {
            exit(result);
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            if (!had_newline) {
                fprintf(stderr,
                        "\n[PARSER]\nTrailing comma requires a newline.\n");
                exit(2);
            }

            parser_advance(parser);
            *out_call = call;
            return 0;
        }
    }
}

// parses a value (func call / expression) which is preceded by an identifier

static int parser_parse_value_after_id(Parser* parser, const char* name,
                                       ASTValue** out_value) {
    *out_value = NULL;

    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_OPEN_BRACKET) {
        SymbolData* function_symbol = NULL;

        int result = parser_get_function_symbol(parser, name, &function_symbol);
        if (result != 0) {
            exit(result);
        }

        ASTCall* call = NULL;

        result = parser_parse_call(parser, function_symbol, &call);
        if (result != 0) {
            exit(result);
        }

        ASTValue* value = ast_value_create_call(call);
        if (value == NULL) {
            internal_error("Failed to allocate memory for AST node");
        }

        *out_value = value;
        return 0;
    }

    SymbolData* symbol = scope_table_is_declared(parser->scopes, name);
    if (symbol == NULL) {
        fprintf(stderr, "Undeclared variable\n");
        exit(3);
    }

    ASTExpression* first = ast_expression_create_id(symbol);
    if (first == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    ASTExpression* expression = NULL;
    int result = expression_parse_from_first(parser, first, &expression);
    if (result != 0) {
        parser_error("Failed to parse expression", result);
    }

    ASTValue* value = ast_value_create_expression(expression);
    if (value == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    *out_value = value;
    return 0;
}

// parses a value not preceded by an identifier

static int parser_parse_value(Parser* parser, ASTValue** out_value) {
    *out_value = NULL;
    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_ID) {
        char* name = NULL;

        int result = parser_take_identifier(parser, &name);
        if (result != 0) {
            exit(result);
        }

        result = parser_parse_value_after_id(parser, name, out_value);
        return result;
    }

    ASTExpression* expression = NULL;

    int result = expression_parse(parser, &expression);
    if (result != 0) {
        parser_error("Failed to parse expression", result);
    }

    ASTValue* value = ast_value_create_expression(expression);
    if (value == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    *out_value = value;
    return 0;
}

// parses a var / val declaration, requires an initializer

static int parser_parse_variable_def(Parser* parser,
                                     ASTStatement** out_statement) {
    *out_statement = NULL;

    SymbolType kind = parser->current.type == TOKEN_VAR ? S_VAR : S_VAL;
    parser_advance(parser);
    parser_skip_whitespace(parser);

    char* name = NULL;

    int result = parser_take_identifier(parser, &name);
    if (result != 0) {
        exit(result);
    }

    SymbolData* redeclaration =
        scope_table_is_declared_in_current_scope(parser->scopes, name);
    if (redeclaration != NULL) {
        fprintf(stderr, "Redeclaration of symbol %s\n", name);
        exit(4);
    }

    parser_skip_whitespace(parser);
    DataType type = T_INFERRED;

    if (parser->current.type == TOKEN_COLON) {
        parser_advance(parser);
        parser_skip_whitespace(parser);

        result = parser_parse_type(parser, &type);
        if (result != 0) {
            exit(result);
        }

        parser_skip_whitespace(parser);
    }

    result = parser_expect(parser, TOKEN_ASSIGN);
    if (result != 0) {
        exit(result);
    }

    ASTValue* initializer = NULL;

    result = parser_parse_value(parser, &initializer);
    if (result != 0) {
        exit(result);
    }

    ASTStatement* statement = ast_stmt_create(AST_STMT_VARIABLE_DEF);
    if (statement == NULL) {
        internal_error("Failed to allocate AST node");
    }

    SymbolData* symbol = symbol_new(name, kind, type);
    if (symbol == NULL) {
        internal_error("Failed to allocate memory for symbol");
    }

    result = scope_table_declare(parser->scopes, symbol);
    if (result != 0) {
        fprintf(stderr,
                "Redefintion of symbol when it shouldnt be even possible\n");
        return 99;
    }

    statement->data.variable_def.symbol = symbol;

    statement->data.variable_def.initializer = initializer;

    *out_statement = statement;
    return 0;
}

// checks whetehr the current token represents a stmt boundary

static bool parser_at_stmt_end(const Parser* parser) {
    return parser->current.type == TOKEN_NEWLINE ||
           parser->current.type == TOKEN_INDENTATION ||
           parser->current.type == TOKEN_SEMICOLON ||
           parser->current.type == TOKEN_EOF;
}

// pre-declaration - needed for if and while parsing

static int parser_parse_block(Parser* parser, size_t header_indent,
                              bool create_scope, ASTBlock** out_block);

// parses a while condition followed by a mandatory do with an indented body

static int parser_parse_while(Parser* parser, ASTStatement** out_statement) {
    *out_statement = NULL;
    size_t header_indent = parser->line_indent;

    int result = parser_expect(parser, TOKEN_WHILE);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    ASTStatement* statement = ast_stmt_create(AST_STMT_WHILE);
    if (statement == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    result = expression_parse(parser, &statement->data.while_stmt.condition);
    if (result != 0) {
        parser_error("Failed to parse expression", result);
    }

    result = parser_expect(parser, TOKEN_DO);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true,
                                &statement->data.while_stmt.body);
    if (result != 0) {
        parser_error("Failed to parse block", result);
    }

    *out_statement = statement;
    return 0;
}

// parses an if stmt with mandatory then / else blocks, again with accurately
// indented bodies

static int parser_parse_if(Parser* parser, ASTStatement** out_statement) {
    *out_statement = NULL;
    size_t header_indent = parser->line_indent;

    int result = parser_expect(parser, TOKEN_IF);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    ASTStatement* statement = ast_stmt_create(AST_STMT_IF);
    if (statement == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    result = expression_parse(parser, &statement->data.if_stmt.condition);
    if (result != 0) {
        parser_error("Failed to parse expression", result);
    }

    result = parser_expect(parser, TOKEN_THEN);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true,
                                &statement->data.if_stmt.then_branch);
    if (result != 0) {
        parser_error("Failed to parse block", result);
    }

    if (parser->current.type != TOKEN_ELSE || !parser->at_line_start ||
        parser->line_indent != header_indent) {
        fprintf(stderr,
                "\n[PARSER]\nExpected else indent to be aligned with matching "
                "if.\n");
        exit(2);
    }

    result = parser_expect(parser, TOKEN_ELSE);
    if (result != 0) {
        exit(result);
    }

    parser_skip_whitespace(parser);

    result = parser_parse_block(parser, header_indent, true,
                                &statement->data.if_stmt.else_branch);
    if (result != 0) {
        parser_error("Failed to parse block", result);
    }

    *out_statement = statement;
    return 0;
}

// parses a declaration / assignment / return / value / if / while stmts

static int parser_parse_stmt(Parser* parser, ASTStatement** out_statement) {
    *out_statement = NULL;
    parser_skip_whitespace(parser);

    if (parser->at_line_start && parser->current.type == TOKEN_MINUS) {
        exit(2);
    }

    if (parser->current.type == TOKEN_IF) {
        return parser_parse_if(parser, out_statement);
    }

    if (parser->current.type == TOKEN_WHILE) {
        return parser_parse_while(parser, out_statement);
    }

    if (parser->current.type == TOKEN_VAL ||
        parser->current.type == TOKEN_VAR) {
        return parser_parse_variable_def(parser, out_statement);
    }

    if (parser->current.type == TOKEN_RETURN) {
        parser_advance(parser);
        parser_skip_whitespace(parser);

        ASTStatement* statement = ast_stmt_create(AST_STMT_RETURN);
        if (statement == NULL) {
            internal_error("Failed to allocate memory for AST node");
        }

        if (!parser_at_stmt_end(parser)) {
            int result =
                parser_parse_value(parser, &statement->data.return_stmt.value);
            if (result != 0) {
                exit(result);
            }
        }

        *out_statement = statement;
        return 0;
    }

    ASTValue* value = NULL;
    int result;

    if (parser->current.type == TOKEN_ID) {
        char* name = NULL;

        result = parser_take_identifier(parser, &name);
        if (result != 0) {
            exit(result);
        }

        parser_skip_whitespace(parser);

        if (parser->current.type == TOKEN_ASSIGN) {
            SymbolData* symbol = scope_table_is_declared(parser->scopes, name);
            if (symbol == NULL) {
                fprintf(stderr, "Use of undeclared identifier: %s\n", name);
                exit(3);
            }

            if (symbol->sym_type != S_VAR) {
                fprintf(stderr, "Attempt to reassign a constant: %s\n", name);
                exit(7);
            }

            parser_advance(parser);

            result = parser_parse_value(parser, &value);
            if (result != 0) {
                exit(result);
            }

            ASTStatement* statement = ast_stmt_create(AST_STMT_ASSIGNMENT);
            if (statement == NULL) {
                internal_error("Failed to allocate AST noded");
            }

            statement->data.assignment.target_symbol = symbol;
            statement->data.assignment.value = value;
            *out_statement = statement;
            return 0;
        }

        result = parser_parse_value_after_id(parser, name, &value);
    } else {
        result = parser_parse_value(parser, &value);
    }

    if (result != 0) {
        exit(result);
    }

    ASTStatement* statement = ast_stmt_create(AST_STMT_VALUE);
    if (statement == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    statement->data.value_stmt.value = value;
    *out_statement = statement;
    return 0;
}

// parses a non-empty indented statement block

static int parser_parse_block(Parser* parser, size_t header_indent,
                              bool create_scope, ASTBlock** out_block) {
    *out_block = NULL;

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION) {
        parser_error("Expected block to be correctly indented", 2);
    }

    parser_skip_layout(parser);

    if (parser->current.type == TOKEN_EOF || !parser->at_line_start ||
        parser->line_indent <= header_indent) {
        exit(2);
    }

    size_t block_indent = parser->line_indent;
    ASTBlock* block = ast_block_create();
    if (block == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    if (create_scope) {
        block->scope = scope_table_enter_scope(parser->scopes);
        if (block->scope == NULL) {
            internal_error("Failed to allocate memory for symbol table");
        }

        block->owns_scope = true;
    } else {
        block->scope = parser->scopes->stack;
    }

    int result = 0;

    while (true) {
        ASTStatement* statement = NULL;

        result = parser_parse_stmt(parser, &statement);
        if (result != 0) {
            parser_error("Failed to parse statement", result);
        }

        result = ast_block_append_stmt(block, statement);
        if (result != 0) {
            internal_error("Failed to allocate memory for AST node");
        }

        parser_skip_whitespace(parser);

        if (parser->current.type == TOKEN_SEMICOLON) {
            if (parser->at_line_start) {
                parser_error(
                    "Expression ending with ';' must continue on the same line",
                    2);
            }
            parser_advance(parser);
            parser_skip_whitespace(parser);

            if (parser_at_stmt_end(parser) || parser->at_line_start) {
                parser_error(
                    "Expression ending with ';' must continue on the same line",
                    2);
            }

            continue;
        }

        if (parser->current.type == TOKEN_EOF) {
            break;
        }

        bool has_line_boundary = parser->current.type == TOKEN_NEWLINE ||
                                 parser->current.type == TOKEN_INDENTATION ||
                                 parser->at_line_start;

        if (!has_line_boundary) {
            parser_error(
                "Expression ending with ';' must continue on the same line", 2);
        }

        parser_skip_layout(parser);

        if (parser->current.type == TOKEN_EOF) {
            break;
        }

        if (parser->line_indent < block_indent) {
            break;
        }
        if (parser->line_indent > block_indent) {
            parser_error("Wrongly indented statement", 2);
        }
    }

    if (create_scope) {
        scope_table_exit_scope(parser->scopes);
    }

    *out_block = block;
    return 0;
}

// parses a single-line function body

static int parser_parse_oneline_body(Parser* parser, ASTValue** out_value) {
    *out_value = NULL;
    ASTValue* value = NULL;

    int result = parser_parse_value(parser, &value);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION &&
        parser->current.type != TOKEN_EOF) {
        fprintf(stderr,
                "\n[PARSER]\nExpected end of line after function body.\n");
        exit(2);
    }

    *out_value = value;
    return 0;
}

// parses a function body as either a one-line value or indented block

static int parser_parse_body(Parser* parser, size_t header_indent,
                             ASTBody** out_body) {
    *out_body = NULL;

    if (parser->current.type == TOKEN_NEWLINE ||
        parser->current.type == TOKEN_INDENTATION) {
        ASTBlock* block = NULL;

        int result = parser_parse_block(parser, header_indent, false, &block);
        if (result != 0) {
            exit(result);
        }

        ASTBody* body = ast_body_create_block(block);
        if (body == NULL) {
            internal_error("Failed to allocate memory for AST node");
        }
        *out_body = body;
        return 0;
    }

    ASTValue* value = NULL;

    int result = parser_parse_oneline_body(parser, &value);
    if (result != 0) {
        exit(result);
    }

    ASTStatement* return_value = ast_stmt_create(AST_STMT_RETURN);
    if (return_value == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }
    return_value->data.return_stmt.value = value;

    ASTBlock* one_line_block = ast_block_create();
    if (one_line_block == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }
    ast_block_append_stmt(one_line_block, return_value);

    ASTBody* body = ast_body_create_block(one_line_block);
    if (body == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    *out_body = body;
    return 0;
}

static ASTStatement* unit_return_statement_create() {
    ASTStatement* unit_statement = ast_stmt_create(AST_STMT_RETURN);
    if (unit_statement == NULL) {
        return NULL;
    }
    unit_statement->data.return_stmt.value = NULL;
    return unit_statement;
}

static ASTStatement* get_block_last_statement(ASTBlock* block) {
    return block->statements[block->stmt_count - 1];
}

static void append_unit_return(ASTBlock* block) {
    ASTStatement* unit_statement = unit_return_statement_create();
    if (unit_statement == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }
    if (ast_block_append_stmt(block, unit_statement) != 0) {
        internal_error("Failed to allocate compiler memory");
    }
}

/**
 * NOTE (Filip Nyahay, 22-11-2026):
 * Solution to language spec. 2.3 return type and return value point 2.
 *
 * When block ends with variable definition, assignment or a loop
 * the function then returns Unit.
 *
 * In these cases I artificially add a `return ()` into the body
 * thus making it return Unit.
 *
 * This benefits semantic analysis and code generation
 * since they dont have to think about this rule at all.
 */
static void insert_unit_return_after_non_returning_statements(ASTBlock* block) {
    ASTStatement* last = get_block_last_statement(block);
    switch (last->kind) {
        case AST_STMT_VARIABLE_DEF:
        case AST_STMT_ASSIGNMENT:
        case AST_STMT_WHILE:
            append_unit_return(block);
            break;
        default:
            break;
    }
}

static int insert_into_statements(ASTBlock* block, ASTStatement* stmt,
                                  size_t i) {
    assert(i <= block->stmt_count);

    if (block->stmt_count >= block->stmt_capacity) {
        size_t new_cap = block->stmt_capacity + 1;
        ASTStatement** tmp =
            realloc(block->statements, new_cap * sizeof(ASTStatement*));
        if (tmp == NULL) {
            return 1;
        }
        block->stmt_capacity = new_cap;
        block->statements = tmp;
    }

    memmove(&block->statements[i + 1], &block->statements[i],
            (block->stmt_count - i) * sizeof(ASTStatement*));

    block->statements[i] = stmt;
    block->stmt_count++;

    return 0;
}

static void make_return_into_expression_and_add_unit_return(ASTBlock* block,
                                                            size_t ret_idx) {
    ASTValue* return_value = block->statements[ret_idx]->data.return_stmt.value;
    block->statements[ret_idx]->kind = AST_STMT_VALUE;
    block->statements[ret_idx]->data.value_stmt.value = return_value;

    ASTStatement* unit_return = unit_return_statement_create();
    if (unit_return == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    if (insert_into_statements(block, unit_return, ret_idx + 1) == 1) {
        internal_error("Failed to allocate memory for AST node");
    }
}

/**
 * NOTE (Filip Nyahay, 23-11-2026):
 * Solution to language spec. 2.3 return type and return value point 4.
 *
 * If function has explicit return type Unit, results of all return
 * statements are computed but thrown away, and unit is returned.
 *
 * In these cases, the return statement is changed into an expression statement
 * and `return ()` is inserted after it. All code after a return statement
 * should be dead, but the spec. says that these rules must be upheld
 * even for dead code. That's why the return is inserted,
 * instead of simply appending or changing the statement after previous return.
 */
static void change_return_statements(ASTBlock* function_body) {
    size_t i = 0;
    while (i < function_body->stmt_count) {
        switch (function_body->statements[i]->kind) {
            case AST_STMT_VARIABLE_DEF:
            case AST_STMT_ASSIGNMENT:
            case AST_STMT_VALUE:
                i++;
                break;

            case AST_STMT_RETURN:
                if (function_body->statements[i]->data.return_stmt.value !=
                    NULL) {
                    make_return_into_expression_and_add_unit_return(
                        function_body, i);
                    i += 2;
                }
                break;

            case AST_STMT_IF:
                change_return_statements(
                    function_body->statements[i]->data.if_stmt.then_branch);
                change_return_statements(
                    function_body->statements[i]->data.if_stmt.else_branch);
                i++;
                break;

            case AST_STMT_WHILE:
                change_return_statements(
                    function_body->statements[i]->data.while_stmt.body);
                i++;
                break;
        }
    }
}

static void make_implicit_return_explicit(ASTFunction* function) {
    assert(function->body->kind == AST_BODY_BLOCK && "Necessary for this");

    ASTBlock* function_block = function->body->data.block;
    ASTStatement* last_statement = get_block_last_statement(function_block);
    switch (last_statement->kind) {
        // Expression or call
        case AST_STMT_VALUE: {
            ASTValue* value = last_statement->data.value_stmt.value;
            last_statement->kind = AST_STMT_RETURN;
            last_statement->data.return_stmt.value = value;
        } break;

        case AST_STMT_IF:
            internal_error("Working on it");
            break;

        default:
            break;
    }
}

int parser_parse_function(Parser* parser, ASTFunction* out_function) {
    if (parser == NULL || out_function == NULL || parser->scopes == NULL ||
        parser->scopes->stack == NULL) {
        internal_error("Invalid params");
    }

    if (!parser->at_line_start || parser->line_indent != 0) {
        parser_error("Function header cant be indented", 2);
    }

    bool is_main = false;

    int result = parser_parse_main_annotation_opt(parser, &is_main);
    if (result != 0) {
        exit(result);
    }

    size_t header_indent = parser->line_indent;

    SymTable* function_scope = scope_table_enter_scope(parser->scopes);
    if (function_scope == NULL) {
        internal_error("Failed to allocate memory for symtable");
    }

    ASTFunction function;
    ast_function_init(&function);

    result = parser_parse_function_header(parser, &function);
    if (result != 0) {
        parser_error("Failed to parser function header", result);
    }

    function.scope = function_scope;
    function.is_main = is_main;

    result = parser_parse_body(parser, header_indent, &function.body);
    if (result != 0) {
        parser_error("Failed to parser function body", result);
    }

    if (!function.is_main) {
        make_implicit_return_explicit(&function);
    }

    // Solution to language spec. 2.3 return type and return value point 2.
    if (!function.is_main && function.body->kind == AST_BODY_BLOCK) {
        insert_unit_return_after_non_returning_statements(
            function.body->data.block);
    }

    // Solution to language spec. 2.3 return type and return value point 4.
    if (function.symbol->data_type == T_UNIT &&
        function.body->kind == AST_BODY_BLOCK) {
        change_return_statements(function.body->data.block);
    }

    *out_function = function;
    return 0;
}

int parser_function(struct scanner* scanner, struct ast_program** ast_out) {
    if (ast_out == NULL || scanner == NULL) {
        internal_error("Invalid arguments");
    }

    *ast_out = NULL;

    ScopeTable scopes = scope_table_create();
    if (scopes.stack == NULL) {
        internal_error("Failed to allocate memory for symtable");
    }

    ASTProgram* program = ast_program_create();
    if (program == NULL) {
        internal_error("Failed to allocate memory for AST node");
    }

    program->global_scope = scopes.stack;
    int result = parser_register_builtins(program->global_scope);
    if (result != 0) {
        exit(result);
    }

    Parser parser;
    parser_init(&parser, scanner, &scopes);

    parser_skip_layout(&parser);

    if (parser.current.type == TOKEN_ERR) {
        parser_error("Scanner error", 1);
    }

    result = parser_parse_prologue_content(&parser);
    if (result != 0) {
        parser_error("Failed to parse prologue", result);
    }

    while (true) {
        parser_skip_layout(&parser);

        if (parser.current.type == TOKEN_EOF) {
            break;
        }

        if (parser.current.type == TOKEN_ERR) {
            parser_error("Scanner error", 1);
        }

        if (parser.current.type != TOKEN_DEF &&
            parser.current.type != TOKEN_AT) {
            fprintf(stderr, "\n[PARSER]\nExpected a function definition.\n");
            exit(2);
        }

        ASTFunction function;
        ast_function_init(&function);

        result = parser_parse_function(&parser, &function);
        if (result != 0) {
            parser_error("Failed to parser function", result);
        }

        result = ast_program_append_function(program, &function);
        switch (result) {
            case 0:
                break;
            case 4:
                parser_error("Overloading is not supported", 4);
            case 99:
                internal_error(
                    "Internal compiler error while appending a function");
            default:
                internal_error("Huh? How did you get here");
        }
    }

    *ast_out = program;
    return 0;
}
