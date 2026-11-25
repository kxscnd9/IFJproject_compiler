/**
 * @file    expression.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 3.11.2026
 *          Last modified : 24.11.2026
 * @brief   implementation - expression parser
 */

#include "expression.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// all precedence terminal types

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

/*
 *  precedence table visualization
 *  rows: topmost stack terminal, columns: current input terminal
 *
 *  ┍━━━━━┳━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┒
 *  ┃     ┃ +   -   *   /   <   <=  >   >=  ==  !=  NEG (   )  OPE END ┃
 *  ┣━━━━━╋━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┫
 *  ┃   + ┃ >   >   <   <   >   >   >   >   >   >   <   <   >   <   >  ┃
 *  ┃   - ┃ >   >   <   <   >   >   >   >   >   >   <   <   >   <   >  ┃
 *  ┃   * ┃ >   >   >   >   >   >   >   >   >   >   <   <   >   <   >  ┃
 *  ┃   / ┃ >   >   >   >   >   >   >   >   >   >   <   <   >   <   >  ┃
 *  ┃   < ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃  <= ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃   > ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃  >= ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃  == ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃  != ┃ <   <   <   <   -   -   -   -   -   -   <   <   >   <   >  ┃
 *  ┃ NEG ┃ >   >   >   >   >   >   >   >   >   >   <   <   >   <   >  ┃
 *  ┃   ( ┃ <   <   <   <   <   <   <   <   <   <   <   <   =   <   -  ┃
 *  ┃   ) ┃ >   >   >   >   >   >   >   >   >   >   -   -   >   -   >  ┃
 *  ┃ OPE ┃ >   >   >   >   >   >   >   >   >   >   -   -   >   -   >  ┃
 *  ┃ END ┃ <   <   <   <   <   <   <   <   <   <   <   <   -   <   -  ┃
 *  ┕━━━━━┷━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┙
 *  <   insert a handle marker, shift the input terminal
 *  =   shift the input terminal without inserting a marker
 *  >   reduce the current handle without consuming input
 *  -   represents an invalid relation
 *
 *  NEG = unary minus
 *  OPE = operand
 *  END = expression boundary
 */

static const PrecedenceRelation
    precedence_table[PREC_TERMINAL_COUNT][PREC_TERMINAL_COUNT] = {
        [PREC_OPERAND] = {[PREC_PLUS] = PREC_REL_GREATER,
                          [PREC_MINUS] = PREC_REL_GREATER,
                          [PREC_MULTIPLY] = PREC_REL_GREATER,
                          [PREC_DIVIDE] = PREC_REL_GREATER,

                          [PREC_LESS] = PREC_REL_GREATER,
                          [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                          [PREC_GREATER] = PREC_REL_GREATER,
                          [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                          [PREC_EQUAL] = PREC_REL_GREATER,
                          [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                          [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                          [PREC_END] = PREC_REL_GREATER},
        [PREC_PLUS] = {[PREC_OPERAND] = PREC_REL_LESS,
                       [PREC_OPEN_PAREN] = PREC_REL_LESS,
                       [PREC_NEGATE] = PREC_REL_LESS,
                       [PREC_PLUS] = PREC_REL_GREATER,
                       [PREC_MINUS] = PREC_REL_GREATER,
                       [PREC_MULTIPLY] = PREC_REL_LESS,
                       [PREC_DIVIDE] = PREC_REL_LESS,

                       [PREC_LESS] = PREC_REL_GREATER,
                       [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                       [PREC_GREATER] = PREC_REL_GREATER,
                       [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                       [PREC_EQUAL] = PREC_REL_GREATER,
                       [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                       [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                       [PREC_END] = PREC_REL_GREATER},
        [PREC_MINUS] = {[PREC_OPERAND] = PREC_REL_LESS,
                        [PREC_OPEN_PAREN] = PREC_REL_LESS,
                        [PREC_NEGATE] = PREC_REL_LESS,
                        [PREC_PLUS] = PREC_REL_GREATER,
                        [PREC_MINUS] = PREC_REL_GREATER,
                        [PREC_MULTIPLY] = PREC_REL_LESS,
                        [PREC_DIVIDE] = PREC_REL_LESS,

                        [PREC_LESS] = PREC_REL_GREATER,
                        [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                        [PREC_GREATER] = PREC_REL_GREATER,
                        [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                        [PREC_EQUAL] = PREC_REL_GREATER,
                        [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                        [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                        [PREC_END] = PREC_REL_GREATER},
        [PREC_MULTIPLY] = {[PREC_OPERAND] = PREC_REL_LESS,
                           [PREC_OPEN_PAREN] = PREC_REL_LESS,
                           [PREC_NEGATE] = PREC_REL_LESS,
                           [PREC_PLUS] = PREC_REL_GREATER,
                           [PREC_MINUS] = PREC_REL_GREATER,
                           [PREC_MULTIPLY] = PREC_REL_GREATER,
                           [PREC_DIVIDE] = PREC_REL_GREATER,

                           [PREC_LESS] = PREC_REL_GREATER,
                           [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                           [PREC_GREATER] = PREC_REL_GREATER,
                           [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                           [PREC_EQUAL] = PREC_REL_GREATER,
                           [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                           [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                           [PREC_END] = PREC_REL_GREATER},
        [PREC_DIVIDE] = {[PREC_OPERAND] = PREC_REL_LESS,
                         [PREC_OPEN_PAREN] = PREC_REL_LESS,
                         [PREC_NEGATE] = PREC_REL_LESS,
                         [PREC_PLUS] = PREC_REL_GREATER,
                         [PREC_MINUS] = PREC_REL_GREATER,
                         [PREC_MULTIPLY] = PREC_REL_GREATER,
                         [PREC_DIVIDE] = PREC_REL_GREATER,

                         [PREC_LESS] = PREC_REL_GREATER,
                         [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                         [PREC_GREATER] = PREC_REL_GREATER,
                         [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                         [PREC_EQUAL] = PREC_REL_GREATER,
                         [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                         [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                         [PREC_END] = PREC_REL_GREATER},
        [PREC_OPEN_PAREN] = {[PREC_OPERAND] = PREC_REL_LESS,
                             [PREC_OPEN_PAREN] = PREC_REL_LESS,
                             [PREC_NEGATE] = PREC_REL_LESS,
                             [PREC_PLUS] = PREC_REL_LESS,
                             [PREC_MINUS] = PREC_REL_LESS,
                             [PREC_MULTIPLY] = PREC_REL_LESS,
                             [PREC_DIVIDE] = PREC_REL_LESS,

                             [PREC_LESS] = PREC_REL_LESS,
                             [PREC_LESS_EQUAL] = PREC_REL_LESS,
                             [PREC_GREATER] = PREC_REL_LESS,
                             [PREC_GREATER_EQUAL] = PREC_REL_LESS,
                             [PREC_EQUAL] = PREC_REL_LESS,
                             [PREC_NOT_EQUAL] = PREC_REL_LESS,

                             [PREC_CLOSE_PAREN] = PREC_REL_EQUAL},
        [PREC_CLOSE_PAREN] = {[PREC_PLUS] = PREC_REL_GREATER,
                              [PREC_MINUS] = PREC_REL_GREATER,
                              [PREC_MULTIPLY] = PREC_REL_GREATER,
                              [PREC_DIVIDE] = PREC_REL_GREATER,

                              [PREC_LESS] = PREC_REL_GREATER,
                              [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                              [PREC_GREATER] = PREC_REL_GREATER,
                              [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                              [PREC_EQUAL] = PREC_REL_GREATER,
                              [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                              [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                              [PREC_END] = PREC_REL_GREATER},
        [PREC_NEGATE] = {[PREC_OPERAND] = PREC_REL_LESS,
                         [PREC_OPEN_PAREN] = PREC_REL_LESS,
                         [PREC_NEGATE] = PREC_REL_LESS,
                         [PREC_PLUS] = PREC_REL_GREATER,
                         [PREC_MINUS] = PREC_REL_GREATER,
                         [PREC_MULTIPLY] = PREC_REL_GREATER,
                         [PREC_DIVIDE] = PREC_REL_GREATER,

                         [PREC_LESS] = PREC_REL_GREATER,
                         [PREC_LESS_EQUAL] = PREC_REL_GREATER,
                         [PREC_GREATER] = PREC_REL_GREATER,
                         [PREC_GREATER_EQUAL] = PREC_REL_GREATER,
                         [PREC_EQUAL] = PREC_REL_GREATER,
                         [PREC_NOT_EQUAL] = PREC_REL_GREATER,

                         [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                         [PREC_END] = PREC_REL_GREATER},
        [PREC_LESS] = {[PREC_OPERAND] = PREC_REL_LESS,
                       [PREC_OPEN_PAREN] = PREC_REL_LESS,
                       [PREC_NEGATE] = PREC_REL_LESS,
                       [PREC_PLUS] = PREC_REL_LESS,
                       [PREC_MINUS] = PREC_REL_LESS,
                       [PREC_MULTIPLY] = PREC_REL_LESS,
                       [PREC_DIVIDE] = PREC_REL_LESS,

                       [PREC_LESS] = PREC_REL_INVALID,
                       [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                       [PREC_GREATER] = PREC_REL_INVALID,
                       [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                       [PREC_EQUAL] = PREC_REL_INVALID,
                       [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                       [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                       [PREC_END] = PREC_REL_GREATER},
        [PREC_LESS_EQUAL] = {[PREC_OPERAND] = PREC_REL_LESS,
                             [PREC_OPEN_PAREN] = PREC_REL_LESS,
                             [PREC_NEGATE] = PREC_REL_LESS,
                             [PREC_PLUS] = PREC_REL_LESS,
                             [PREC_MINUS] = PREC_REL_LESS,
                             [PREC_MULTIPLY] = PREC_REL_LESS,
                             [PREC_DIVIDE] = PREC_REL_LESS,

                             [PREC_LESS] = PREC_REL_INVALID,
                             [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                             [PREC_GREATER] = PREC_REL_INVALID,
                             [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                             [PREC_EQUAL] = PREC_REL_INVALID,
                             [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                             [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                             [PREC_END] = PREC_REL_GREATER},
        [PREC_GREATER] = {[PREC_OPERAND] = PREC_REL_LESS,
                          [PREC_OPEN_PAREN] = PREC_REL_LESS,
                          [PREC_NEGATE] = PREC_REL_LESS,
                          [PREC_PLUS] = PREC_REL_LESS,
                          [PREC_MINUS] = PREC_REL_LESS,
                          [PREC_MULTIPLY] = PREC_REL_LESS,
                          [PREC_DIVIDE] = PREC_REL_LESS,

                          [PREC_LESS] = PREC_REL_INVALID,
                          [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                          [PREC_GREATER] = PREC_REL_INVALID,
                          [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                          [PREC_EQUAL] = PREC_REL_INVALID,
                          [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                          [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                          [PREC_END] = PREC_REL_GREATER},
        [PREC_GREATER_EQUAL] = {[PREC_OPERAND] = PREC_REL_LESS,
                                [PREC_OPEN_PAREN] = PREC_REL_LESS,
                                [PREC_NEGATE] = PREC_REL_LESS,
                                [PREC_PLUS] = PREC_REL_LESS,
                                [PREC_MINUS] = PREC_REL_LESS,
                                [PREC_MULTIPLY] = PREC_REL_LESS,
                                [PREC_DIVIDE] = PREC_REL_LESS,

                                [PREC_LESS] = PREC_REL_INVALID,
                                [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                                [PREC_GREATER] = PREC_REL_INVALID,
                                [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                                [PREC_EQUAL] = PREC_REL_INVALID,
                                [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                                [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                                [PREC_END] = PREC_REL_GREATER},
        [PREC_EQUAL] = {[PREC_OPERAND] = PREC_REL_LESS,
                        [PREC_OPEN_PAREN] = PREC_REL_LESS,
                        [PREC_NEGATE] = PREC_REL_LESS,
                        [PREC_PLUS] = PREC_REL_LESS,
                        [PREC_MINUS] = PREC_REL_LESS,
                        [PREC_MULTIPLY] = PREC_REL_LESS,
                        [PREC_DIVIDE] = PREC_REL_LESS,

                        [PREC_LESS] = PREC_REL_INVALID,
                        [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                        [PREC_GREATER] = PREC_REL_INVALID,
                        [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                        [PREC_EQUAL] = PREC_REL_INVALID,
                        [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                        [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                        [PREC_END] = PREC_REL_GREATER},
        [PREC_NOT_EQUAL] = {[PREC_OPERAND] = PREC_REL_LESS,
                            [PREC_OPEN_PAREN] = PREC_REL_LESS,
                            [PREC_NEGATE] = PREC_REL_LESS,
                            [PREC_PLUS] = PREC_REL_LESS,
                            [PREC_MINUS] = PREC_REL_LESS,
                            [PREC_MULTIPLY] = PREC_REL_LESS,
                            [PREC_DIVIDE] = PREC_REL_LESS,

                            [PREC_LESS] = PREC_REL_INVALID,
                            [PREC_LESS_EQUAL] = PREC_REL_INVALID,
                            [PREC_GREATER] = PREC_REL_INVALID,
                            [PREC_GREATER_EQUAL] = PREC_REL_INVALID,
                            [PREC_EQUAL] = PREC_REL_INVALID,
                            [PREC_NOT_EQUAL] = PREC_REL_INVALID,

                            [PREC_CLOSE_PAREN] = PREC_REL_GREATER,
                            [PREC_END] = PREC_REL_GREATER},
        [PREC_END] = {[PREC_OPERAND] = PREC_REL_LESS,
                      [PREC_OPEN_PAREN] = PREC_REL_LESS,
                      [PREC_NEGATE] = PREC_REL_LESS,
                      [PREC_PLUS] = PREC_REL_LESS,
                      [PREC_MINUS] = PREC_REL_LESS,
                      [PREC_MULTIPLY] = PREC_REL_LESS,
                      [PREC_DIVIDE] = PREC_REL_LESS,

                      [PREC_LESS] = PREC_REL_LESS,
                      [PREC_LESS_EQUAL] = PREC_REL_LESS,
                      [PREC_GREATER] = PREC_REL_LESS,
                      [PREC_GREATER_EQUAL] = PREC_REL_LESS,
                      [PREC_EQUAL] = PREC_REL_LESS,
                      [PREC_NOT_EQUAL] = PREC_REL_LESS}};

typedef enum {
    EXPR_ITEM_TERMINAL,
    EXPR_ITEM_EXPRESSION,
    EXPR_ITEM_MARKER,
} ExpressionItemKind;

typedef struct {
    ExpressionItemKind kind;
    PrecedenceTerminal terminal;
    ASTExpression* expression;
} ExpressionStackItem;

typedef struct {
    ExpressionStackItem* items;
    size_t count;
    size_t capacity;
} ExpressionStack;

static void expression_stack_init(ExpressionStack* stack) {
    stack->items = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

// pushes an item onto the expression stack
// no pop function - item from the top is removed simply with
// stack->count--;

static int expression_stack_push(ExpressionStack* stack,
                                 ExpressionStackItem item) {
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

        ExpressionStackItem* new_items =
            realloc(stack->items, new_capacity * sizeof *stack->items);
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

// initializes stack with the end marker terminal pushed

static int expression_stack_start(ExpressionStack* stack) {
    expression_stack_init(stack);

    ExpressionStackItem boundary = {
        .kind = EXPR_ITEM_TERMINAL, .terminal = PREC_END, .expression = NULL};

    return expression_stack_push(stack, boundary);
}

static void expression_stack_clear(ExpressionStack* stack) {
    for (size_t i = 0; i < stack->count; i++) {
        ast_expression_destroy(stack->items[i].expression);
    }

    expression_stack_init(stack);
}

// finds the topmost terminal in the stack, skips markers && reduced expressions
// returns terminal's index if found

static bool expression_stack_top_terminal(const ExpressionStack* stack,
                                          size_t* out_index) {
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

// inserts a reduction marker right after the topmost terminal
// shifts following items for order preservation

static int expression_stack_insert_marker(ExpressionStack* stack) {
    size_t terminal_idx;

    if (!expression_stack_top_terminal(stack, &terminal_idx)) {
        return 99;
    }

    size_t insert_index = terminal_idx + 1;

    ExpressionStackItem marker = {.kind = EXPR_ITEM_MARKER,
                                  .terminal = PREC_TERMINAL_COUNT,
                                  .expression = NULL};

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

static bool expression_token_to_terminal(enum token_types token_type,
                                         bool expect_operand,
                                         PrecedenceTerminal* out) {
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

// reduces a marked operand terminal to an expression stack item

static int expression_reduce_operand(ExpressionStack* stack) {
    if (stack->count < 2) {
        return 2;
    }

    size_t operand_idx = stack->count - 1;
    size_t marker_idx = stack->count - 2;

    if (stack->items[marker_idx].kind != EXPR_ITEM_MARKER) {
        return 2;
    }

    if (stack->items[operand_idx].kind != EXPR_ITEM_TERMINAL ||
        stack->items[operand_idx].terminal != PREC_OPERAND) {
        return 2;
    }

    ASTExpression* expression = stack->items[operand_idx].expression;
    if (expression == NULL) {
        return 99;
    }

    stack->items[marker_idx] =
        (ExpressionStackItem){.kind = EXPR_ITEM_EXPRESSION,
                              .terminal = PREC_TERMINAL_COUNT,
                              .expression = expression};

    stack->items[operand_idx] =
        (ExpressionStackItem){.kind = EXPR_ITEM_MARKER,
                              .terminal = PREC_TERMINAL_COUNT,
                              .expression = NULL};

    stack->count--;
    return 0;
}

// converts an integer literal token into an expression

static int expression_create_int_operand(const struct token* token,
                                         ASTExpression** out_expression) {
    *out_expression = NULL;

    if (token->type != TOKEN_INT_LITERAL) {
        return 2;
    }

    if (token->value == NULL) {
        return 99;
    }

    int value = 0;
    bool had_digit = false;

    for (const char* p = token->value; *p != '\0'; p++) {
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

    ASTExpression* expression = ast_expression_create_int(value);
    if (expression == NULL) {
        return 99;
    }

    *out_expression = expression;
    return 0;
}

// tests whether a token terminates expression parsing

static bool expression_is_end(enum token_types token_type) {
    switch (token_type) {
        case TOKEN_NEWLINE:
        case TOKEN_INDENTATION:
        case TOKEN_SEMICOLON:
        case TOKEN_EOF:
        case TOKEN_THEN:
        case TOKEN_DO:
            return true;
        default:
            return false;
    }
}

// copies a double literal into a form suitable for strtod
// removes potential underscores and suffixes

static char* expression_normalize_double(const char* text) {
    size_t len = strlen(text);
    char* copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }

    size_t written = 0;

    for (size_t i = 0; i < len; i++) {
        if (text[i] != '_') {
            copy[written] = text[i];
            written++;
        }
    }

    if (written > 0 && (copy[written - 1] == 'd' || copy[written - 1] == 'D')) {
        written--;
    }

    copy[written] = '\0';
    return copy;
}

// creates an operand AST from a literal / identifier token

static int expression_create_operand(Parser* parser, const struct token* token,
                                     ASTExpression** out_expression) {
    *out_expression = NULL;

    if (token->type == TOKEN_INT_LITERAL) {
        return expression_create_int_operand(token, out_expression);
    }

    if (token->value == NULL) {
        return 99;
    }

    ASTExpression* expression = NULL;

    switch (token->type) {
        case TOKEN_DOUBLE_LITERAL: {
            char* text = expression_normalize_double(token->value);
            if (text == NULL) {
                return 99;
            }

            char* end = NULL;
            double value = strtod(text, &end);

            if (end == text || *end != '\0' || !isfinite(value)) {
                return 1;
            }

            expression = ast_expression_create_double(value);
        } break;

        case TOKEN_STRING_LITERAL:
            expression = ast_expression_create_string(token->value);
            break;

        case TOKEN_ID: {
            SymbolData* symbol =
                scope_table_is_declared(parser->scopes, token->value);
            expression = ast_expression_create_id(symbol);
            break;
        }

        default:
            return 2;
    }

    if (expression == NULL) {
        return 99;
    }

    *out_expression = expression;
    return 0;
}

// reduces an expression inside parentheses or an empty pair

static int expression_reduce_paren(ExpressionStack* stack, size_t marker_idx,
                                   size_t handle_len) {
    // marker_idx points to the marker preceding the reduction handle
    // handle_len counts stack items after it, so valid is either ( *nothing* )
    // or ( E )

    if (handle_len != 2 && handle_len != 3) {
        return 2;
    }

    ExpressionStackItem* open = &stack->items[marker_idx + 1];
    ExpressionStackItem* close = &stack->items[stack->count - 1];

    if (open->kind != EXPR_ITEM_TERMINAL || open->terminal != PREC_OPEN_PAREN ||
        close->kind != EXPR_ITEM_TERMINAL ||
        close->terminal != PREC_CLOSE_PAREN) {
        return 2;
    }

    ASTExpression* expression;

    if (handle_len == 2) {
        expression = ast_expression_create_unit();
        if (expression == NULL) {
            return 99;
        }
    } else {
        ExpressionStackItem* inner = &stack->items[marker_idx + 2];

        if (inner->kind != EXPR_ITEM_EXPRESSION) {
            return 2;
        }

        if (inner->expression == NULL) {
            return 99;
        }

        expression = inner->expression;
    }

    size_t old_count = stack->count;

    // replaces marker with the reduced expression and nulls the following items

    stack->items[marker_idx] =
        (ExpressionStackItem){.kind = EXPR_ITEM_EXPRESSION,
                              .terminal = PREC_TERMINAL_COUNT,
                              .expression = expression};

    for (size_t i = marker_idx + 1; i < old_count; i++) {
        stack->items[i] = (ExpressionStackItem){.kind = EXPR_ITEM_MARKER,
                                                .terminal = PREC_TERMINAL_COUNT,
                                                .expression = NULL};
    }

    stack->count = marker_idx + 1;
    return 0;
}

// reduces an unary minus and its operand to a unary AST expression

static int expression_reduce_unary(ExpressionStack* stack, size_t marker_idx,
                                   size_t handle_len) {
    // handled section must contain 2 items - unary minus followed by an
    // expression

    if (handle_len != 2) {
        return 2;
    }

    ExpressionStackItem* operator_item = &stack->items[marker_idx + 1];
    ExpressionStackItem* operand = &stack->items[marker_idx + 2];

    if (operator_item->kind != EXPR_ITEM_TERMINAL ||
        operator_item->terminal != PREC_NEGATE ||
        operand->kind != EXPR_ITEM_EXPRESSION) {
        return 2;
    }

    if (operand->expression == NULL) {
        return 99;
    }

    // new unary node will take ownership of the existing operand AST

    ASTExpression* parent =
        ast_expression_create_unary(AST_OP_NEGATE, operand->expression);
    if (parent == NULL) {
        return 99;
    }

    size_t old_count = stack->count;

    // again replaces marker with the reduced expression and again
    // nulls following items

    stack->items[marker_idx] =
        (ExpressionStackItem){.kind = EXPR_ITEM_EXPRESSION,
                              .terminal = PREC_TERMINAL_COUNT,
                              .expression = parent};

    for (size_t i = marker_idx + 1; i < old_count; i++) {
        stack->items[i] = (ExpressionStackItem){.kind = EXPR_ITEM_MARKER,
                                                .terminal = PREC_TERMINAL_COUNT,
                                                .expression = NULL};
    }

    stack->count = marker_idx + 1;
    return 0;
}

// reduces the section following the most recent stack marker

static int expression_reduce(ExpressionStack* stack) {
    size_t marker_idx = stack->count;
    bool found_marker = false;

    // find the nearest marker from the top of the stack

    while (marker_idx > 0) {
        marker_idx--;

        if (stack->items[marker_idx].kind == EXPR_ITEM_MARKER) {
            found_marker = true;
            break;
        }
    }

    if (!found_marker) {
        return 2;
    }

    // handled section will span from the marker index all the way to the
    // topmost item

    size_t handle_len = stack->count - marker_idx - 1;

    if (handle_len == 1) {
        return expression_reduce_operand(stack);
    }

    if (handle_len >= 2 &&
        stack->items[marker_idx + 1].kind == EXPR_ITEM_TERMINAL &&
        stack->items[marker_idx + 1].terminal == PREC_OPEN_PAREN) {
        return expression_reduce_paren(stack, marker_idx, handle_len);
    }

    if (handle_len >= 2 &&
        stack->items[marker_idx + 1].kind == EXPR_ITEM_TERMINAL &&
        stack->items[marker_idx + 1].terminal == PREC_NEGATE) {
        return expression_reduce_unary(stack, marker_idx, handle_len);
    }

    // the remaining supported format is E *operator* E - 3 items forming a
    // binary operation

    if (handle_len != 3) {
        return 2;
    }

    ExpressionStackItem* left = &stack->items[marker_idx + 1];
    ExpressionStackItem* operator_item = &stack->items[marker_idx + 2];
    ExpressionStackItem* right = &stack->items[marker_idx + 3];

    if (left->kind != EXPR_ITEM_EXPRESSION ||
        operator_item->kind != EXPR_ITEM_TERMINAL ||
        right->kind != EXPR_ITEM_EXPRESSION) {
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

        case PREC_LESS:
            op = AST_OP_LESS;
            break;

        case PREC_LESS_EQUAL:
            op = AST_OP_LESS_EQUAL;
            break;

        case PREC_GREATER:
            op = AST_OP_GREATER;
            break;

        case PREC_GREATER_EQUAL:
            op = AST_OP_GREATER_EQUAL;
            break;

        case PREC_EQUAL:
            op = AST_OP_EQUAL;
            break;

        case PREC_NOT_EQUAL:
            op = AST_OP_NOT_EQUAL;
            break;

        default:
            return 2;
    }

    // parent takes ownership of both operand subtrees

    ASTExpression* parent =
        ast_expression_create_binary(op, left->expression, right->expression);
    if (parent == NULL) {
        return 99;
    }

    size_t old_count = stack->count;

    stack->items[marker_idx] =
        (ExpressionStackItem){.kind = EXPR_ITEM_EXPRESSION,
                              .terminal = PREC_TERMINAL_COUNT,
                              .expression = parent};

    for (size_t i = marker_idx + 1; i < old_count; i++) {
        stack->items[i] = (ExpressionStackItem){.kind = EXPR_ITEM_MARKER,
                                                .terminal = PREC_TERMINAL_COUNT,
                                                .expression = NULL};
    }

    stack->count = marker_idx + 1;

    return 0;
}

int expression_parse_from_first(Parser* parser, ASTExpression* first,
                                ASTExpression** out_expression) {
    *out_expression = NULL;

    ExpressionStack stack;
    int result = expression_stack_start(&stack);
    if (result != 0) {
        ast_expression_destroy(first);
        return result;
    }

    // distinguishes operator from operand positions

    bool expect_operand = true;

    // counts unmatched opening parentheses consumed by this function instance

    size_t paren_depth = 0;

    if (first != NULL) {
        ExpressionStackItem item = {.kind = EXPR_ITEM_EXPRESSION,
                                    .terminal = PREC_TERMINAL_COUNT,
                                    .expression = first};

        result = expression_stack_push(&stack, item);
        if (result != 0) {
            ast_expression_destroy(first);
            expression_stack_clear(&stack);
            return result;
        }

        expect_operand = false;
    }

    while (true) {
        while (parser->current.type == TOKEN_WHITESPACE ||
               parser->current.type == TOKEN_TAB) {
            parser_advance(parser);
        }

        bool at_end = expression_is_end(parser->current.type);
        PrecedenceTerminal input_terminal;

        if (at_end) {
            // marks an incomplete expression or unmatched parentheses

            if (expect_operand || paren_depth != 0) {
                result = 2;
                break;
            }

            // uses an end terminal, will not consume the current token, leaves
            // it to the main parser

            input_terminal = PREC_END;
        } else {
            if (!expression_token_to_terminal(
                    parser->current.type, expect_operand, &input_terminal)) {
                result = 2;
                break;
            }

            // will reject a closing parenthesis with no opening one to match

            if (input_terminal == PREC_CLOSE_PAREN && paren_depth == 0) {
                result = 2;
                break;
            }

            if (expect_operand) {
                // allows a closing parenthesis where an operand is expected
                // only in case of the Unit literal ()

                bool empty_pair =
                    input_terminal == PREC_CLOSE_PAREN && stack.count > 0 &&
                    stack.items[stack.count - 1].kind == EXPR_ITEM_TERMINAL &&
                    stack.items[stack.count - 1].terminal == PREC_OPEN_PAREN;

                if (input_terminal != PREC_OPERAND &&
                    input_terminal != PREC_OPEN_PAREN &&
                    input_terminal != PREC_NEGATE && !empty_pair) {
                    result = 2;
                    break;
                }
            } else {
                // an operand following directly by another operand or opening
                // parenthesis is not allowed

                if (input_terminal == PREC_OPERAND ||
                    input_terminal == PREC_OPEN_PAREN) {
                    result = 2;
                    break;
                }
            }
        }

        // finished expression analysis accepted only when there is no remaining
        // input and stack contains exactly $ E

        if (at_end && stack.count == 2 &&
            stack.items[0].kind == EXPR_ITEM_TERMINAL &&
            stack.items[0].terminal == PREC_END &&
            stack.items[1].kind == EXPR_ITEM_EXPRESSION) {
            if (stack.items[1].expression == NULL) {
                result = 99;
                break;
            }

            // pass resulting AST to caller

            *out_expression = stack.items[1].expression;
            stack.items[1].expression = NULL;

            result = 0;
            break;
        }

        size_t terminal_idx;

        // precedence is compared against the topmost terminal, skipping reduced
        // expressions

        if (!expression_stack_top_terminal(&stack, &terminal_idx)) {
            result = 99;
            break;
        }

        PrecedenceTerminal stack_terminal = stack.items[terminal_idx].terminal;
        PrecedenceRelation relation =
            precedence_table[stack_terminal][input_terminal];

        // if current input token has higher precedence, reduce; same token
        // might trigger several reductions

        if (relation == PREC_REL_GREATER) {
            result = expression_reduce(&stack);

            if (result != 0) {
                break;
            }

            // will not immediately advance input, checks current token against
            // updated stack

            continue;
        }

        if (relation != PREC_REL_LESS && relation != PREC_REL_EQUAL) {
            result = 2;
            break;
        }

        if (input_terminal == PREC_OPEN_PAREN && paren_depth == SIZE_MAX) {
            result = 99;
            break;
        }

        ExpressionStackItem item = {.kind = EXPR_ITEM_TERMINAL,
                                    .terminal = input_terminal,
                                    .expression = NULL};

        if (input_terminal == PREC_OPERAND) {
            result = expression_create_operand(parser, &parser->current,
                                               &item.expression);
            if (result != 0) {
                break;
            }
        }

        if (relation == PREC_REL_LESS) {
            result = expression_stack_insert_marker(&stack);
            if (result != 0) {
                ast_expression_destroy(item.expression);
                break;
            }
        }

        result = expression_stack_push(&stack, item);
        if (result != 0) {
            ast_expression_destroy(item.expression);
            break;
        }

        // update the expected token category and nesting depth

        if (input_terminal == PREC_OPEN_PAREN) {
            paren_depth++;
            expect_operand = true;
        } else if (input_terminal == PREC_CLOSE_PAREN) {
            paren_depth--;
            expect_operand = false;
        } else {
            expect_operand = input_terminal != PREC_OPERAND;
        }

        parser_advance(parser);
    }

    expression_stack_clear(&stack);
    return result;
}

int expression_parse(Parser* parser, ASTExpression** out_expression) {
    // starts an ordinary expression parsing without a pre-parsed first operand

    return expression_parse_from_first(parser, NULL, out_expression);
}

int expression_parse_term(Parser* parser, ASTExpression** out_expression) {
    *out_expression = NULL;
    bool negative = false;
    ASTExpression* operand = NULL;

    // unary minus is allowed only before a numeric literal

    if (parser->current.type == TOKEN_MINUS) {
        negative = true;
        parser_advance(parser);

        while (parser->current.type == TOKEN_WHITESPACE ||
               parser->current.type == TOKEN_TAB) {
            parser_advance(parser);
        }

        if (parser->current.type != TOKEN_INT_LITERAL &&
            parser->current.type != TOKEN_DOUBLE_LITERAL) {
            return 2;
        }
    }

    // parentheses only allowed as the unit literal ()

    if (!negative && parser->current.type == TOKEN_OPEN_BRACKET) {
        parser_advance(parser);

        while (parser->current.type == TOKEN_WHITESPACE ||
               parser->current.type == TOKEN_TAB) {
            parser_advance(parser);
        }

        if (parser->current.type != TOKEN_CLOSE_BRACKET) {
            return 2;
        }

        operand = ast_expression_create_unit();
        if (operand == NULL) {
            return 99;
        }

        parser_advance(parser);
        *out_expression = operand;
        return 0;
    }

    // parse a single identifier or literal, binary operators are not a part of
    // a term

    switch (parser->current.type) {
        case TOKEN_ID:
        case TOKEN_INT_LITERAL:
        case TOKEN_DOUBLE_LITERAL:
        case TOKEN_STRING_LITERAL:
            break;
        default:
            return 2;
    }

    int result = expression_create_operand(parser, &parser->current, &operand);
    if (result != 0) {
        return result;
    }

    parser_advance(parser);

    if (negative) {
        ASTExpression* unary =
            ast_expression_create_unary(AST_OP_NEGATE, operand);
        if (unary == NULL) {
            ast_expression_destroy(operand);
            return 99;
        }

        operand = unary;
    }

    *out_expression = operand;
    return 0;
}
