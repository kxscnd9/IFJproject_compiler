/**
 * @file    scanner.h
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Header file for the lexical analyzer
 */


#ifndef SCANNER_H
#define SCANNER_H
#include <stdio.h>

enum token{
    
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
    TOKEN_BLOCK,
    TOKEN_ID,
    TOKEN_ANY,
    TOKEN_OPEN_BRACKET,     // (
    TOKEN_CLOSE_BRACKET,    // )

    // Operator tokens
    TOKEN_PLUS,             // +
    TOKEN_MINUS,            // -
    TOKEN_INCREMENT,          // ++
    TOKEN_DECREMENT,          // --
    TOKEN_MULTIPLY,         // *
    TOKEN_DIVIDE,           // /
    TOKEN_EQUAL,            // ==
    TOKEN_NOT_EQUAL,        // !=
    TOKEN_LESS,             // <
    TOKEN_LESS_EQUAL,       // <=
    TOKEN_GREATER,          // >
    TOKEN_GREATER_EQUAL,    // >=
    
};


enum fsm_state{
    STATE_START,
    STATE_ID,   // Identifier or keyword
    STATE_INT, // int or number_dot 
    STATE_NUMBER_DOT, // float or double
    STATE_STRING, // Starts with " and ends with "
    STATE_COMMENT,
    STATE_EQUAL, // =
    STATE_DONE,
    //STATE_ASSIGN,
};


struct scanner{
    char *token; // Buffer for the current token
    size_t token_length; // Length of the current token
    char *tokens; // Buffer for all tokens
    size_t tokens_length; // Length of the tokens buffer
    char current_char; // Current character being processed
    enum fsm_state current_state; // Current state of the finite state machine
    enum fsm_state previous_state; // Previous state of the finite state machine
    FILE *input;
};


void init_scanner(struct scanner *scanner, FILE *input);
void start_scanner(struct scanner *scanner);
int *get_next_char(struct scanner *scanner);
void unget_char(struct scanner *scanner, char c); // Push a character back to the input stream
void print_token(enum token token); // Print the token type
void print_token_value(char *token); // Print the token value
void store_token(struct scanner *scanner, char *token, size_t length); // Store the token in the scanner's buffer
void free_token(char *token); // Free the memory allocated for a token
void free_tokens(char *tokens); // Free the memory allocated for all tokens
void free_scanner(struct scanner *scanner);



#endif