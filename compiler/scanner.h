/**
 * @file    scanner.h
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Header file for the lexical analyzer
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>
#include <stdio.h>

enum token_types {

    // Keyword tokens
    TOKEN_DEF,
    TOKEN_STRING,
    TOKEN_DO,
    TOKEN_THEN,
    TOKEN_DOUBLE,
    TOKEN_UNIT,
    TOKEN_ELSE,
    TOKEN_VAL,
    TOKEN_IF,
    TOKEN_VAR,
    TOKEN_IMPORT,
    TOKEN_WHILE,
    TOKEN_INT,
    TOKEN_RETURN,

    // Other tokens
    TOKEN_LINE_COMMENT,
    TOKEN_BLOCK_COMMENT,
    TOKEN_BLOCK,
    TOKEN_ID,
    TOKEN_ANY,
    TOKEN_OPEN_BRACKET,   // (
    TOKEN_CLOSE_BRACKET,  // )
    TOKEN_ASSIGN,
    TOKEN_EOF,
    TOKEN_ERR,
    TOKEN_INT_LITERAL,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,

    // Operator tokens
    TOKEN_PLUS,           // +
    TOKEN_MINUS,          // -
    TOKEN_MULTIPLY,       // *
    TOKEN_DIVIDE,         // /
    TOKEN_EQUAL,          // ==
    TOKEN_NOT_EQUAL,      // !=
    TOKEN_NEGATION,       // !
    TOKEN_LESS,           // <
    TOKEN_LESS_EQUAL,     // <=
    TOKEN_GREATER,        // >
    TOKEN_GREATER_EQUAL,  // >=
    TOKEN_DOT,            // .
    TOKEN_COMMA,          // ,
    TOKEN_SEMICOLON,      // ;
    TOKEN_COLON,          // :
    TOKEN_AT,             // @
    TOKEN_WHITESPACE,     // whitespace
    TOKEN_NEWLINE,
    TOKEN_TAB,
    TOKEN_INDENTATION

};

enum fsm_state {
    // SCANNER MACHINE STATES
    STATE_START,
    STATE_ID,          // Identifier or keyword
    STATE_NUMBER,      // int or number_dot
    STATE_NUMBER_DOT,  // float or double
    EXP,
    STATE_STRING,  // Starts with " and ends with "
    STATE_LINE_COMMENT,
    STATE_BLOCK_COMMENT,
    STATE_INITIAL_INDENTATION,  // Is only used in the beginning of a file
                                // (addition by xkolarp00)
    STATE_INDENTATION,
    STATE_EQUAL,  // =
    STATE_DONE,
    STATE_ASSIGN,
    STATE_SINK,  // Sink state for invalid tokens

    // STRING MACHINE STATES
    STR1,
    STR2,
    BODY,
    BACKSLASH,
    MULTI_BODY,
    MULTI_END1,
    MULTI_END2,
    MULTI_END3,
    STR_END,

    // INT MACHINE STATES
    START_INT,
    ZERO_START,
    INT,

    // DOUBLE MACHINE STATES
    START_DOUB,
    DOUBLE,
    DOUB_END,

    // EXPONENT MACHINE STATES
    EXP_START,
    SIGN,    // +, -
    SUFFIX,  // d, D
    EXP_END,

};

struct scanner {
    int current_char;              // Current character being processed
    enum fsm_state current_state;  // Current state of the finite state machine
    size_t parenthesis_depth;      // Nesting depth of '(' and ')'

    size_t logical_line_indent;   // Indentation of the first physical line of
                                  // the current logical line
    size_t physical_line_indent;  // Whitespace count on the current physical
                                  // line before any comments or code
    bool line_start_pending;   // Indent measured but not yet checked against a
                               // token
    bool indentation_has_tab;  // true ONLY if line also contains code

    FILE* input;
};

struct token {
    char* value;
    size_t length;
    size_t token_capacity;
    enum token_types type;
    bool has_newline;
};

struct keyword {
    const char* name;
    enum token_types token;
};

void init_scanner(struct scanner* scanner, FILE* input);
void init_token(struct token* token);
void set_token_null(struct token* token, enum token_types type);
const char* token_type_to_string(enum token_types type);
int get_next_char(struct scanner* scanner);
bool is_keyword(struct token* token);
void unget_char(struct scanner* scanner,
                int c);  // Push a character back to the input stream
void print_token_info(struct token* token);  // Print the token value
struct token get_next_token(
    struct scanner* scanner);  // Get the next token from the input stream
bool scanner_isdone(struct scanner* scanner);  // Check if the scanner has
                                               // reached the end of the input
int append_char(struct token* token,
                char c);               // Append a character to the token value
void free_token(struct token* token);  // Free the memory allocated for a token
void error(const char* message, struct token* token,
           int code);  // Handle internal errors

#endif