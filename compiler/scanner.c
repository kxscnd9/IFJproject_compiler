/**
 * @file    scanner.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified :
 * @brief   Implementation of the lexical analyzer
 */

#include "scanner.h"
#include "stdio.h"


void init_scanner(struct scanner *scanner, FILE *input)
{
    scanner->current_state = STATE_START;
    scanner->input = input;
    scanner->current_char = fgetc(input);
}


void init_token(struct token *token)
{
    token->lenght = 0;
    token->value = NULL;
    token->type = TOKEN_ANY;
}


struct token get_next_token(struct scanner *scanner, struct token *token)
{
    while (scanner->current_char != EOF)
    {
        switch (scanner->current_state)
        {
            case STATE_START:

                if (isalpha(scanner->current_char))
                {
                    scanner->current_state = STATE_ID;
                    token->value = malloc(token->lenght + 1);
                    token->value[token->lenght] = scanner->current_char;
                    break;
                }
                
                else if (isdigit(scanner->current_char))
                {
                    scanner->current_state = STATE_INT;
                    token->value = malloc(token->lenght + 1);
                    token->value[token->lenght] = scanner->current_char;
                    break;
                }

                else if (scanner->current_char == '=')
                {
                    scanner->current_state = STATE_EQUAL;
                    break;
                }

                else if (scanner->current_char == '"')
                {
                    scanner-> current_state = STATE_STRING;
                    break;
                }

                else if (scanner->current_char == '+')
                {
                    scanner->current_char = get_next_char(scanner);
                    
                    if (scanner->current_char == '+')
                    {
                        token->type = TOKEN_INCREMENT;
                        return *token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        token->type = TOKEN_PLUS;
                        return *token;
                    }

                }

                else if (scanner->current_char == '-')
                {
                    scanner->current_char = get_next_char(scanner);
                    
                    if (scanner->current_char == '-')
                    {
                        token->type = TOKEN_DECREMENT;
                        return *token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        token->type = TOKEN_MINUS;
                        return *token;
                    }
                }

                else if (scanner->current_char == '/')
                {
                    scanner->current_char = get_next_char(scanner);
                    if (scanner->current_char == '/')
                    {
                        scanner->current_state = STATE_COMMENT;
                        break;
                    }
                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        token->type = TOKEN_DIVIDE;
                        return *token;
                    }
                }

                else if (scanner->current_char == '*')
                {
                    token->type = TOKEN_MULTIPLY;
                    return *token;
                }

                else if (scanner->current_char == '(')
                {
                    token->type = TOKEN_OPEN_BRACKET;
                    return *token;
                }

                else if (scanner->current_char == ')')
                {
                    token->type = TOKEN_CLOSE_BRACKET;
                    return *token;
                }

                else if (scanner->current_char == ' ')
                {
                    scanner->current_char = get_next_char(scanner);
                    break;
                }

                else
                {
                    fprintf(stderr, "Unknown character: %c\n", scanner->current_char);
                    exit(1);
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
                    token->value = realloc(token->lenght + 1);
                    token->value[token->lenght] = scanner->current_char;
                    break;
                }
                else
                {
                    unget_char(scanner, scanner->current_char);
                    token->type = TOKEN_INT;
                    token->value = realloc(token->lenght + 1);
                    token->value[token->lenght] = '\0';
                    return *token;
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
    printf("Token: %d\n", token->type);
    printf("Token value: %s\n", token->value != NULL ? token->value : "(No value)");
}


void free_token(struct token *token)
{
    if (token->value != NULL)
    {
        free(token->value);
        token->value = NULL;
    }
}


// program bude musiet vediet ignorovat komentare

