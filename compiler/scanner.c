/**
 * @file    scanner.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Implementation of the lexical analyzer
 */

#include "scanner.h"
#include "stdlib.h"
#include "stdio.h"
#include "ctype.h"


void init_scanner(struct scanner *scanner, FILE *input)
{
    scanner->current_state = STATE_START;
    scanner->input = input;
    scanner->current_char = fgetc(input);
}


void init_token(struct token *token)
{
    token->lenght = 0;
    token->token_capacity = 2;
    char *temp = malloc(token->token_capacity);
    if (temp == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
    token->value = temp;
    token->type = TOKEN_ANY;
}


struct token get_next_token(struct scanner *scanner)
{
    struct token token;
    init_token(&token);

    while (scanner->current_char != EOF)
    {
        switch (scanner->current_state)
        {
            case STATE_START:
                if (isalpha(scanner->current_char))
                {
                    scanner->current_state = STATE_ID;
                    increase_token_capacity(&token);
                    token.value[token.lenght] = scanner->current_char;
                    token.lenght++;
                    break;
                }
                
                else if (isdigit(scanner->current_char))
                {
                        scanner->current_state = STATE_INT;
                        increase_token_capacity(&token);
                        token.value[token.lenght] = scanner->current_char;
                        token.lenght++;
                        break;
                    }

                else
                {
                    switch (scanner->current_char)
                    {
                    case '=':
                        scanner->current_state = STATE_EQUAL;
                        break;
                    

                    case '"':
                        scanner->current_state = STATE_STRING;
                        break;

                    case '+':
                        scanner->current_char = get_next_char(scanner);
                        
                        if (scanner->current_char == '+')
                        {
                            token.type = TOKEN_INCREMENT;
                            scanner->current_state = STATE_START;
                            return token;
                        }

                        else
                        {
                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_PLUS;
                            scanner->current_state = STATE_START;
                            return token;
                        }
                        break;
                    

                    case '-':
                        scanner->current_char = get_next_char(scanner);
                        
                        if (scanner->current_char == '-')
                        {
                            token.type = TOKEN_DECREMENT;
                            scanner->current_state = STATE_START;
                            return token;
                        }

                        else
                        {
                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_MINUS;
                            scanner->current_state = STATE_START;
                            return token;
                        }
                    

                    case '/':
                        scanner->current_char = get_next_char(scanner);
                        
                        if (scanner->current_char == '/')
                        {
                            scanner->current_state = STATE_COMMENT;
                            break;
                        }
                        else
                        {
                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_DIVIDE;
                            scanner->current_state = STATE_START;
                            return token;
                        }

                    case '*':
                        token.type = TOKEN_MULTIPLY;
                        scanner->current_state = STATE_START;
                        return token;

                    case '(':
                        token.type = TOKEN_OPEN_BRACKET;
                        scanner->current_state = STATE_START;
                        return token;

                    case ')':
                        token.type = TOKEN_CLOSE_BRACKET;
                        scanner->current_state = STATE_START;
                        return token;

                    case ' ':
                        scanner->current_char = get_next_char(scanner);
                        break;

                    default:
                        fprintf(stderr, "Unknown character: %c\n", scanner->current_char);
                        exit(1);
                    }
                }
                break;
            case STATE_ID:
                break;
            case STATE_INT:
                
                scanner->current_char = get_next_char(scanner);
                
                if (scanner->current_char == '.')
                {
                    scanner->current_state = STATE_NUMBER_DOT;
                    break;
                }
                else if (isdigit(scanner->current_char))
                {
                    scanner->current_state = STATE_INT;
                    increase_token_capacity(&token);
                    token.value[token.lenght] = scanner->current_char;
                    token.lenght++;
                    break;
                }
                else
                {
                    unget_char(scanner, scanner->current_char);
                    token.type = TOKEN_INT;
                    increase_token_capacity(&token);
                    token.value[token.lenght] = '\0';
                    scanner->current_state = STATE_START;
                    return token;
                }
                break;
            case STATE_EQUAL:
                // equal state
                break;
            case STATE_STRING:
                // string state
                break;
            case STATE_COMMENT:
                // comment state could be division
                break;
            case STATE_DONE:
                // done state
                break;
            case STATE_NUMBER_DOT:
                // number dot state
                break;
            default:
                fprintf(stderr, "Unknown state: %d\n", scanner->current_state);
                exit(1);

        }
    
    }
    scanner->current_state = STATE_DONE;
}

bool scanner_isdone(struct scanner *scanner)
{
    return scanner->current_state == STATE_DONE;
}


int get_next_char(struct scanner *scanner)
{
    return fgetc(scanner->input);
}


void unget_char(struct scanner *scanner, char c)
{
    ungetc(c, scanner->input);
}


void print_token_info(struct token *token)
{
    printf("Token type: %d\n", token->type);
    printf("Token value: %s\n", token->value != NULL ? token->value : "(No value)");
}


void increase_token_capacity(struct token *token)
{
    if (token->lenght >= token->token_capacity)
    {
        token->token_capacity *= 2;
        char * temp = realloc(token->value, token->token_capacity);
        if (temp == NULL)
        {
            fprintf(stderr, "Memory allocation failed\n");
            exit(1);
        }
        token->value = temp;
    }
}


void free_token(struct token *token)
{
    if (token->value != NULL)
    {
        free(token->value);
        token->value = NULL;
    }
}


int main()
{
    struct scanner scanner;
    init_scanner(&scanner, stdin);

    struct token token;

    
    while (!scanner_isdone(&scanner))
    {
        token = get_next_token(&scanner);
        print_token_info(&token);
        free_token(&token);
    }

    return 0;
}



