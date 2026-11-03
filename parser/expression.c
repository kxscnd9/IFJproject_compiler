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
        [PREC_MULTIPLY] = PREC_REL_GREATER,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_PLUS] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_LESS,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_MULTIPLY] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_GREATER,
        [PREC_MULTIPLY] = PREC_REL_GREATER,
        [PREC_END] = PREC_REL_GREATER
    },
    [PREC_END] = {
        [PREC_OPERAND] = PREC_REL_LESS,
        [PREC_PLUS] = PREC_REL_LESS,
        [PREC_MULTIPLY] = PREC_REL_LESS,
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

