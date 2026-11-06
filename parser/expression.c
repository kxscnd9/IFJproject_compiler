/**
 * @file    expression.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 3.11.2026
 *          Last modified : 3.11.2026
 * @brief   implementation - expression parser
 */

#include "expression.h"

#include <stdint.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    PREC_PLUS,
    PREC_MINUS,
    PREC_MULTIPLY,
    PREC_DIVIDE,

    PREC_LESS,
    PREC_LESS_EQUAL,
    PREC_GREATER,
    PREC_GREATER_EQUAL,
    PREC_EQUAL,
    PREC_NOT_EQUAL,

    PREC_NEGATE,

    PREC_OPEN_PAREN,
    PREC_CLOSE_PAREN,
    PREC_OPERAND,

    PREC_END,

    PREC_TERMINAL_COUNT
} PrecedenceTerminal;

typedef enum {
    PREC_REL_INVALID,
    PREC_REL_LESS,
    PREC_REL_EQUAL,
    PREC_REL_GREATER
} PrecedenceRelation;

static const PrecedenceRelation precedence_table[PREC_TERMINAL_COUNT][PREC_TERMINAL_COUNT] = {
    [PREC_OPERAND] = {
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MINUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_GREATER,
        [PREC_DIVIDE] = PREC_REL_GREATER,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_PLUS] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_LESS,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_MINUS] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MINUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_LESS,
        [PREC_DIVIDE] = PREC_REL_LESS,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_MULTIPLY] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MINUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_GREATER,
        [PREC_DIVIDE] = PREC_REL_GREATER,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_DIVIDE] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MINUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_GREATER,
        [PREC_DIVIDE] = PREC_REL_GREATER,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_END] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_LESS,
        [PREC_MINUS] = PREC_REL_LESS,
        [PREC_MULTIPLY] = PREC_REL_LESS,
        [PREC_DIVIDE] = PREC_REL_LESS
    }
};

typedef enum {
    EXPR_ITEM_TERMINAL,
    EXPR_ITEM_EXPRESSION,
    EXPR_ITEM_MARKER,
} ExpressionItemKind;

typedef struct {
   ExpressionItemKind kind;
   PrecedenceTerminal terminal;
   ASTExpression *expression;
} ExpressionStackItem;

typedef struct {
    ExpressionStackItem *items;
    size_t count;
    size_t capacity;
} ExpressionStack;

static void expression_stack_init (ExpressionStack *stack)
{
    stack->items = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

static int expression_stack_push (ExpressionStack *stack, ExpressionStackItem item)
{
    if (stack->count == stack->capacity) {
        size_t max_capacity = SIZE_MAX / sizeof *stack->items;
        size_t new_capacity;

        if (stack->capacity == max_capacity) {
            return 99;
        }

        if (stack->capacity == 0) {
            new_capacity = max_capacity < 8 ? max_capacity : 8;
        } else if (stack->capacity > max_capacity / 2) {
            new_capacity = max_capacity;
        } else {
            new_capacity = stack->capacity * 2;
        }

        ExpressionStackItem *new_items = realloc(stack->items, new_capacity * sizeof *stack->items);
        if (new_items == NULL) {
            return 99;
        }

        stack->items = new_items;
        stack->capacity = new_capacity;
    }

    stack->items[stack->count] = item;
    stack->count++;

    return 0;
}

static int expression_stack_start (ExpressionStack *stack)
{
    expression_stack_init(stack);

    ExpressionStackItem boundary = {.kind = EXPR_ITEM_TERMINAL, .terminal = PREC_END, .expression = NULL};

    return expression_stack_push(stack, boundary);
}

static bool expression_stack_pop (ExpressionStack *stack, ExpressionStackItem *out_item)
{
    if (stack->count == 0) {
        return false;
    }

    stack->count--;
    *out_item = stack->items[stack->count];

    stack->items[stack->count] = (ExpressionStackItem) {.kind = EXPR_ITEM_MARKER, .terminal = PREC_TERMINAL_COUNT, .expression = NULL};

    return true;
}

static void expression_stack_clear (ExpressionStack *stack)
{
    for (size_t i = 0; i < stack->count; i++) {
        ast_expression_destroy(stack->items[i].expression);
    }

    free(stack->items);
    expression_stack_init(stack);
}

static bool expression_stack_top_terminal (const ExpressionStack *stack, size_t *out_index)
{
    size_t i = stack->count;
    while (i > 0) {
        i--;

        if (stack->items[i].kind == EXPR_ITEM_TERMINAL) {
            *out_index = i;
            return true;
        }
    }

    return false;
}

static int expression_stack_insert_marker(ExpressionStack *stack)
{
    size_t terminal_index;

    if (!expression_stack_top_terminal(stack, &terminal_index)) {
        return 99;
    }

    size_t insert_index = terminal_index + 1;

    ExpressionStackItem marker = {.kind = EXPR_ITEM_MARKER, .terminal = PREC_TERMINAL_COUNT, .expression = NULL};

    int result = expression_stack_push(stack, marker);
    if (result != 0) {
        return result;
    }

    for (size_t i = stack->count - 1; i > insert_index; i--) {
        stack->items[i] = stack->items[i - 1];
    }

    stack->items[insert_index] = marker;

    return 0;
}

static bool expression_token_to_terminal (enum token_types token_type, bool expect_operand, PrecedenceTerminal *out)
{
    switch (token_type) {
        case TOKEN_PLUS:
            *out = PREC_PLUS;
            return true;
        
        case TOKEN_MINUS:
            if (expect_operand) {
                *out = PREC_NEGATE;
            } else {
                *out = PREC_MINUS;
            }
            return true;

        case TOKEN_MULTIPLY:
            *out = PREC_MULTIPLY;
            return true;

        case TOKEN_DIVIDE:
            *out = PREC_DIVIDE;
            return true;

        case TOKEN_LESS:
            *out = PREC_LESS;
            return true;

        case TOKEN_LESS_EQUAL:
            *out = PREC_LESS_EQUAL;
            return true;

        case TOKEN_GREATER:
            *out = PREC_GREATER;
            return true;
        
        case TOKEN_GREATER_EQUAL:
            *out = PREC_GREATER_EQUAL;
            return true;

        case TOKEN_EQUAL:
            *out = PREC_EQUAL;
            return true;

        case TOKEN_NOT_EQUAL:
            *out = PREC_NOT_EQUAL;
            return true;

        case TOKEN_OPEN_BRACKET:
            *out = PREC_OPEN_PAREN;
            return true;

        case TOKEN_CLOSE_BRACKET:
            *out = PREC_CLOSE_PAREN;
            return true;

        case TOKEN_INT_LITERAL:
        case TOKEN_DOUBLE_LITERAL:
        case TOKEN_STRING_LITERAL:
        case TOKEN_ID:
            *out = PREC_OPERAND;
            return true;

        default:
            return false;
    }
}

static int expression_reduce_operand(ExpressionStack *stack)
{
    if (stack->count < 2) {
        return 2;
    }

    size_t operand_index = stack->count - 1;
    size_t marker_index = stack->count - 2;

    if (stack->items[marker_index].kind != EXPR_ITEM_MARKER) {
        return 2;
    }

    if (stack->items[operand_index].kind != EXPR_ITEM_TERMINAL || stack->items[operand_index].terminal != PREC_OPERAND) {
        return 2;
    }

    ASTExpression *expression = stack->items[operand_index].expression;
    if (expression == NULL) {
        return 99;
    }

    stack->items[marker_index] = (ExpressionStackItem) {.kind = EXPR_ITEM_EXPRESSION, .terminal = PREC_TERMINAL_COUNT, .expression = expression};
    stack->items[operand_index] = (ExpressionStackItem) {.kind = EXPR_ITEM_MARKER, .terminal = PREC_TERMINAL_COUNT, .expression = NULL};

    stack->count--;
    return 0;
}

static int expression_create_int_operand (const struct token *token, ASTExpression **out_expression)
{
    *out_expression = NULL;

    if (token->type != TOKEN_INT_LITERAL) {
        return 2;
    }
    
    if (token->value == NULL) {
        return 99;
    }

    int value = 0;
    bool had_digit = false;

    for (const char *p = token->value; *p != '\0'; p++) {
        if (*p == '_') {
            continue;
        }

        if (*p < '0' || *p > '9') {
            return 2;
        }

        int digit = *p - '0';
        if (value > (INT_MAX - digit) / 10) {
            return 2;
        }

        value = value * 10 + digit;
        had_digit = true;
    }

    if (!had_digit) {
        return 2;
    }

    ASTExpression *expression = ast_expression_create_int(value);
    if (expression == NULL) {
        return 99;
    }

    *out_expression = expression;
    return 0;
}

static bool expression_is_end (enum token_types token_type)
{
    switch (token_type) {
        case TOKEN_NEWLINE:
        case TOKEN_INDENTATION:
        case TOKEN_SEMICOLON:
        case TOKEN_EOF:
            return true;
        default:
            return false;
    }
}

static int expression_reduce (ExpressionStack *stack)
{
    size_t marker_index = stack->count;
    bool found_marker = false;

    while (marker_index > 0) {
        marker_index--;

        if (stack->items[marker_index].kind == EXPR_ITEM_MARKER) {
            found_marker = true;
            break;
        }
    }

    if (!found_marker) {
        return 2;
    }

    size_t handle_length = stack->count - marker_index - 1;

    if (handle_length == 1) {
        return expression_reduce_operand(stack);
    }

    if (handle_length != 3) {
        return 2;
    }

    ExpressionStackItem *left = &stack->items[marker_index + 1];
    ExpressionStackItem *operator_item = &stack->items[marker_index + 2];
    ExpressionStackItem *right = &stack->items[marker_index + 3];

    if (left->kind != EXPR_ITEM_EXPRESSION || operator_item->kind != EXPR_ITEM_TERMINAL || right->kind != EXPR_ITEM_EXPRESSION) {
        return 2;
    }

    if (left->expression == NULL || right->expression == NULL) {
        return 99;
    }

    ASTOperator op;

    switch (operator_item->terminal) {
        case PREC_PLUS:
            op = AST_OP_ADD;
            break;

        case PREC_MINUS:
            op = AST_OP_SUBTRACT;
            break;

        case PREC_MULTIPLY:
            op = AST_OP_MULTIPLY;
            break;

        case PREC_DIVIDE:
            op = AST_OP_DIVIDE;
            break;

        default:
            return 2;
    }

    ASTExpression *parent = ast_expression_create_binary(op, left->expression, right->expression);
    if (parent == NULL) {
        return 99;
    }

    size_t old_count = stack->count;

    stack->items[marker_index] = (ExpressionStackItem) {.kind = EXPR_ITEM_EXPRESSION, .terminal = PREC_TERMINAL_COUNT, .expression = parent};
    
    for (size_t i = marker_index + 1; i < old_count; i++) {
        stack->items[i] = (ExpressionStackItem) {.kind = EXPR_ITEM_MARKER, .terminal = PREC_TERMINAL_COUNT, .expression = NULL};
    }

    stack->count = marker_index + 1;

    return 0;
}

int expression_parse (Parser *parser, ASTExpression **out_expression)
{
    *out_expression = NULL;

    ExpressionStack stack;
    int result = expression_stack_start(&stack);
    if (result != 0) {
        return result;
    }

    bool expect_operand = true;

    while (true) {
        while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB) {
            parser_advance(parser);
        }

        bool at_end = expression_is_end(parser->current.type);
        PrecedenceTerminal input_terminal;

        if (at_end) {
            if (expect_operand) {
                return 2;
                break;
            }
            
            input_terminal = PREC_END;
        } else {
            if (parser->current.type != TOKEN_INT_LITERAL &&
                parser->current.type != TOKEN_PLUS &&
                parser->current.type != TOKEN_MULTIPLY &&
                parser->current.type != TOKEN_MINUS &&
                parser->current.type != TOKEN_DIVIDE) {
                result = 2;
                break;
            }

            if (!expression_token_to_terminal(parser->current.type, expect_operand, &input_terminal)) {
                result = 2;
                break;
            }

            if (expect_operand && input_terminal != PREC_OPERAND) {
                return 2;
                break;
            }

            if (!expect_operand && input_terminal == PREC_OPERAND) {
                return 2;
                break;
            }
        }

        if (at_end && stack.count == 2 && stack.items[0].kind == EXPR_ITEM_TERMINAL && stack.items[0].terminal == PREC_END &&
            stack.items[1].kind == EXPR_ITEM_EXPRESSION) {
            
            if (stack.items[1].expression == NULL) {
                result = 99;
                break;
            }

            *out_expression = stack.items[1].expression;
            stack.items[1].expression = NULL;

            result = 0;
            break;
        }

        size_t terminal_index;

        if (!expression_stack_top_terminal(&stack, &terminal_index)) {
            result = 99;
            break;
        }

        PrecedenceTerminal stack_terminal = stack.items[terminal_index].terminal;
        PrecedenceRelation relation = precedence_table[stack_terminal][input_terminal];

        if (relation == PREC_REL_GREATER) {
            result = expression_reduce(&stack);

            if (result != 0) {
                break;
            }

            continue;
        }

        if (relation != PREC_REL_LESS) {
            result = 2;
            break;
        }

        ExpressionStackItem item = {.kind = EXPR_ITEM_TERMINAL, .terminal = input_terminal, .expression = NULL};

        if (input_terminal == PREC_OPERAND) {
            result = expression_create_int_operand(&parser->current, &item.expression);
            if (result != 0) {
                break;
            }
        }

        result = expression_stack_insert_marker(&stack);
        if (result != 0) {
            ast_expression_destroy(item.expression);
            break;
        }

        result = expression_stack_push(&stack, item);
        if (result != 0) {
            ast_expression_destroy(item.expression);
            break;
        }

        expect_operand = input_terminal != PREC_OPERAND;
        parser_advance(parser);
    }

    expression_stack_clear(&stack);
    return result;
}