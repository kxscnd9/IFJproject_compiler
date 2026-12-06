/**
 * @file    ast.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 24.11.2026
 * @brief   Header file - AST data structures
 */

#ifndef AST_H
#define AST_H

#include <stddef.h>
#include <stdlib.h>

#include "symtable.h"

/**
 * Assert macro for ifj compiler project
 * used to assert the state of the program
 * like validity of passed arguments.
 *
 * when assertion failes, the macro calls
 * exit with code 99, meaning internal compiler error
 *
 * Defined here so it can be used in other parts of complier now
 */
#define ifj_assert(_e, ...)                                           \
    if (!(_e)) {                                                      \
        fprintf(stderr, "assertion failed (%s.c): " __VA_ARGS__ "\n", \
                __func__);                                            \
        exit(99);                                                     \
    }

// all supported expression node types

typedef enum {
    AST_EXPR_UNIT,
    AST_EXPR_INT,
    AST_EXPR_DOUBLE,
    AST_EXPR_STRING,
    AST_EXPR_ID,
    AST_EXPR_UNARY,
    AST_EXPR_BINARY,
} ASTExpressionType;

// all supported numeric operators

typedef enum {
    AST_OP_ADD,
    AST_OP_SUBTRACT,
    AST_OP_MULTIPLY,
    AST_OP_DIVIDE,

    AST_OP_LESS,
    AST_OP_LESS_EQUAL,
    AST_OP_GREATER,
    AST_OP_GREATER_EQUAL,
    AST_OP_EQUAL,
    AST_OP_NOT_EQUAL,

    AST_OP_NEGATE,
} ASTOperator;

// structure for all types of expressions

typedef struct ast_expression {
    ASTExpressionType type;

    union {
        int int_value;
        double double_value;

        char* string_value;
        SymbolData* identifier;

        struct {
            ASTOperator operator;
            struct ast_expression* operand;
        } unary;

        struct {
            ASTOperator operator;
            struct ast_expression* left;
            struct ast_expression* right;
        } binary;
    } data;
} ASTExpression;

// function call structure

typedef struct {
    SymbolData* function_symbol;
    bool is_builtin;  // check for functions already built in, eg. print(), etc.

    ASTExpression** arguments;
    size_t arg_count;
    size_t arg_capacity;
} ASTCall;

// value can be either an expression or function call

typedef enum { AST_VALUE_EXPRESSION, AST_VALUE_CALL } ASTValueKind;

// body value call structure

typedef struct {
    ASTValueKind kind;

    union {
        ASTExpression* expression;
        ASTCall* call;
    } data;
} ASTValue;

typedef struct ast_statement ASTStatement;
typedef struct ast_block ASTBlock;

// all supported kinds of stmts

typedef enum {
    AST_STMT_VARIABLE_DEF,
    AST_STMT_ASSIGNMENT,
    AST_STMT_RETURN,
    AST_STMT_VALUE,
    AST_STMT_IF,
    AST_STMT_WHILE
} ASTStatementKind;

// previously pre-declared statement structure

struct ast_statement {
    ASTStatementKind kind;

    union {
        struct {
            SymbolData* symbol;
            ASTValue* initializer;
        } variable_def;

        struct {
            SymbolData* target_symbol;
            ASTValue* value;
        } assignment;

        struct {
            // null == only 'return'
            ASTValue* value;
        } return_stmt;

        struct {
            ASTValue* value;
        } value_stmt;

        struct {
            ASTExpression* condition;

            ASTBlock* then_branch;
            ASTBlock* else_branch;
        } if_stmt;

        struct {
            ASTExpression* condition;
            ASTBlock* body;
        } while_stmt;
    } data;
};

// previously pre-declared block structure

struct ast_block {
    SymTable* scope;
    bool owns_scope;

    ASTStatement** statements;
    size_t stmt_count;
    size_t stmt_capacity;
};

// body can either be multi-line - block, or one-line - value

typedef enum { AST_BODY_VALUE, AST_BODY_BLOCK } ASTBodyKind;

// function body structure

typedef struct {
    ASTBodyKind kind;

    union {
        ASTValue* value;
        ASTBlock* block;
    } data;
} ASTBody;

// function structure

typedef struct {
    SymbolData* symbol;

    bool is_main;

    SymbolData** params;
    size_t param_count;

    bool has_return_type;

    SymTable* scope;
    ASTBody* body;
} ASTFunction;

// program root AST

typedef struct ast_program {
    SymTable* global_scope;

    ASTFunction* functions;
    size_t function_count;
    size_t function_capacity;
} ASTProgram;

/**
 * @brief creates an empty program AST
 * @return newly allocated program or NULL
 */
ASTProgram* ast_program_create(void);

/**
 * @brief moves a function into the program's function array
 *
 * @note on success, the source structure is reset and the program takes
 * ownership of its resources, on failure, ownership is unchanged
 *
 * @param[in,out] program destination program
 * @param[in,out] function function to append
 *
 * @retval 0 - success
 * @retval 4 - function with the same symbol already exists
 * @retval 99 - missing function symbol, size overflow or allocation failure
 */
int ast_program_append_function(ASTProgram* program, ASTFunction* function);

/**
 * @brief destroys a program, its functions, and its global symbol table
 * @param[in] program program to destroy
 */
void ast_program_destroy(ASTProgram* program);

/**
 * @brief creates an expression representing the Unit literal
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_unit(void);

/**
 * @brief creates an integer literal expression
 * @param[in] value literal value
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_int(int value);

/**
 * @brief creates a float literal expression
 * @param[in] value literal value
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_double(double value);

/**
 * @brief creates a string literal expression with its own copy of the text
 * @param[in] value non-NULL string
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_string(const char* value);

/**
 * @brief creates an identifier expression referring to an existing symbol
 *
 * @note the symbol is borrowed and is not destroyed with the expression
 *
 * @param[in] id_symbol referenced symbol
 * @return newly allocated expression or NULL if the symbol is NULL
 *         or allocation fails
 */
ASTExpression* ast_expression_create_id(SymbolData* id_symbol);

/**
 * @brief creates a unary expression
 * @param[in] op unary operator
 * @param[in] operand operand, ownership is transferred on success
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_unary(ASTOperator op,
                                           ASTExpression* operand);

/**
 * @brief creates a binary expression
 * @param[in] op binary operator
 * @param[in] left left operand, ownership is transferred on success
 * @param[in] right right operand, ownership is transferred on success
 * @return newly allocated expression or NULL
 */
ASTExpression* ast_expression_create_binary(ASTOperator op, ASTExpression* left,
                                            ASTExpression* right);

/**
 * @brief recursively destroys an expression and its owned data
 *
 * @note referenced symbols are not destroyed
 *
 * @param[in] expression expression to destroy
 */
void ast_expression_destroy(ASTExpression* expression);

/**
 * @brief initializes a function structure to an empty state
 * @param[out] function non-NULL structure to initialize
 */
void ast_function_init(ASTFunction* function);

/**
 * @brief clears a function's body, parameter array, and local scope
 *
 * @note resets the structure without freeing the structure itself,
 * the function symbol is not destroyed here
 *
 * @param[in,out] function function to clear
 */
void ast_function_clear(ASTFunction* function);

/**
 * @brief creates a function call with an empty argument list
 *
 * @note the function symbol is borrowed
 *
 * @param[in] function_symbol symbol of kind S_FUNC
 * @param[in] is_builtin whether the call is marked as built-in
 * @return newly allocated call, or NULL if the symbol is invalid
 *         or allocation fails
 */
ASTCall* ast_call_create(SymbolData* function_symbol, bool is_builtin);

/**
 * @brief appends an argument to a function call
 * @param[in,out] call destination call
 * @param[in] argument argument; ownership is transferred on success
 * @retval 0 - success
 * @retval 99 - capacity overflow or allocation failure
 */
int ast_call_append_arg(ASTCall* call, ASTExpression* argument);

/**
 * @brief destroys a call and all its argument expressions
 *
 * @note the referenced function symbol is not destroyed
 *
 * @param[in] call call to destroy
 */
void ast_call_destroy(ASTCall* call);

/**
 * @brief wraps an expression in an AST value
 * @param[in] expression expression, its ownership is transferred on success
 * @return newly allocated value or NULL
 */
ASTValue* ast_value_create_expression(ASTExpression* expression);

/**
 * @brief wraps a function call in an AST value
 * @param[in] call call, its ownership is transferred on success
 * @return newly allocated value or NULL
 */
ASTValue* ast_value_create_call(ASTCall* call);

/**
 * @brief Destroys a value and its contained expression or call
 * @param[in] value value to destroy
 */
void ast_value_destroy(ASTValue* value);

/**
 * @brief creates a statement with its associated pointers initialized to NULL
 * @param[in] kind statement kind
 * @return newly allocated statement or NULL if the kind is unsupported
 *         or allocation fails
 */
ASTStatement* ast_stmt_create(ASTStatementKind kind);

/**
 * @brief recursively destroys a statement and its owned AST nodes
 *
 * @note symbol references are not freed directly, nested blocks release
 * their symbol tables only when they own them
 *
 * @param[in] statement statement to destroy
 */
void ast_stmt_destroy(ASTStatement* statement);

/**
 * @brief creates an empty block without an associated scope
 * @return newly allocated block, or NULL on allocation failure
 */
ASTBlock* ast_block_create(void);

/**
 * @brief appends a statement to a block
 * @param[in,out] block destination block
 * @param[in] statement statement, its ownership is transferred on success
 * @retval 0 - success
 * @retval 99 - capacity overflow or allocation failure
 */
int ast_block_append_stmt(ASTBlock* block, ASTStatement* statement);

/**
 * @brief destroys a block and all its statements
 *
 * @note the associated symbol table is destroyed only if owns_scope is true
 *
 * @param[in] block block to destroy
 */
void ast_block_destroy(ASTBlock* block);

/**
 * @brief creates a function body containing a single value
 * @param[in] value body value, its ownership is transferred on success
 * @return newly allocated body or NULL
 */
ASTBody* ast_body_create_value(ASTValue* value);

/**
 * @brief creates a function body containing a statement block
 * @param[in] block body block, its ownership is transferred on success
 * @return newly allocated body or NULL
 */
ASTBody* ast_body_create_block(ASTBlock* block);

/**
 * @brief destroys a function body and its contained value or block
 * @param[in] body body to destroy
 */
void ast_body_destroy(ASTBody* body);

#endif
