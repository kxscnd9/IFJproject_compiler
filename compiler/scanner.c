/**
 * @file    scanner.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Implementation of the lexical analyzer
 */

#include "scanner.h"


void init_scanner(struct scanner *scanner, FILE *input)
{
    scanner->current_state = STATE_START;
    scanner->previous_state = STATE_START;
    scanner->token = NULL;
    scanner->tokens = NULL;
    scanner->input = input;
    scanner->current_char = fgetc(input);
}   


void start_scanner(struct scanner *scanner)
{
    while (scanner->current_char != EOF)
    {
        switch (scanner->current_state)
        {
            case STATE_START:
                // start state
                break;
            case STATE_ID:
                break;
            case STATE_INT:
                // state_number_dot or int
                break;
            case STATE_EQUAL:
                // equal state
                break;
            case STATE_STRING:
                // string state
                break;
            case STATE_COMMENT:
                // comment state
                break;
            case STATE_DONE:
                // done state
                break;
            default:
                fprintf(stderr, "Unknown state: %d\n", scanner->current_state);
                exit(1);

        }
    
    }
}


int *get_next_char(struct scanner *scanner)
{
    return fgetc(scanner->input);
}


void unget_char(struct scanner *scanner, char c)
{
    return ungetc(c, scanner->input);
}


void free_token(char *token)
{
    if (token != NULL)
    {
        free(token);
        token = NULL;
    }
}


void print_token(enum token token)
{
    printf("Token: %s\n", token);
}


void print_token_value(char *token)
{
    printf("Token value: %s\n", token);
}


void store_token(struct scanner *scanner, char *token, size_t length)
{
    if (scanner->tokens == NULL)
    {
        scanner->tokens = malloc(length + 1);
        scanner->tokens_length = length + 1;
        strncpy(scanner->tokens, token, length);
        scanner->tokens[length] = '\0';
    }

    else
    {
        char *temp = scanner->tokens;
        *temp = realloc (scanner->tokens_length + scanner->token_length +1);
        if (temp == NULL)
        {
            fprintf(stderr, "Memory allocation failed\n");
            exit(1);
        }
        scanner->tokens = temp;
        scanner->tokens_length += scanner->token_length + 1;
        strcnpy(scanner->tokens, scanner->token, length);
        scanner->tokens[scanner->tokens_length - 1] = '\0'; // Null-terminate the string 

    }   
}


void free_token(char *token)
{
    if (token != NULL)
    {
        free(token);
        token = NULL;
    }
}


void free_tokens(char *tokens)
{
    if (tokens != NULL)
    {
        free(tokens);
        tokens = NULL;
    }
}


void free_scanner(struct scanner *scanner)
{
    if (scanner->token != NULL)
    {
        free(scanner->token);
        scanner->token = NULL;
    }
    if (scanner->tokens != NULL)
    {
        free(scanner->tokens);
        scanner->tokens = NULL;
    }
}


// program bude musiet vediet ignorovat komentare

