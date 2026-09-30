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

#define TOKEN_INITIAL_CAPACITY 2

// ERROR HANDLING

void internal_error(const char *message)
{
    fprintf(stderr, "[scanner] internal error: %s\n", message);
    
}


// SCANNER

void init_scanner(struct scanner *scanner, FILE *input)
{
    scanner->current_state = STATE_START;
    scanner->input = input;
    scanner->current_char = 0;
}


void init_token(struct token *token)
{
    token->lenght = 0;
    token->token_capacity = TOKEN_INITIAL_CAPACITY;
    char *temp = malloc(token->token_capacity);
    if (temp == NULL)
    {
        internal_error("Memory allocation failed, CODE: 99");
    }
    token->value = temp;
    token->type = TOKEN_ANY;
}


void set_token_null(struct token *token, enum token_types type)
{
    token->type = type;
    token->value = NULL;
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

                scanner->current_char = get_next_char(scanner);

                if (isalpha(scanner->current_char))
                {
                    scanner->current_state = STATE_ID;
                    append_char(&token, scanner->current_char);
                    break;
                }
                
                else if (isdigit(scanner->current_char))
                {
                    scanner->current_state = STATE_INT;
                    append_char(&token, scanner->current_char);
                    break;
                }

                switch (scanner->current_char)
                {
                case '=':
                    scanner->current_state = STATE_EQUAL;
                    break;
                

                case '"':
                    scanner->current_state = STATE_STRING;
                    scanner->current_char = get_next_char(scanner);
                    break;

                case '+':
                    scanner->current_char = get_next_char(scanner);
                    
                    if (scanner->current_char == '+')
                    {
                        set_token_null(&token, TOKEN_INCREMENT);
                        scanner->current_state = STATE_START;
                        return token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_PLUS);
                        scanner->current_state = STATE_START;
                        return token;
                    }
                    break;
                

                case '-':
                    scanner->current_char = get_next_char(scanner);
                    
                    if (scanner->current_char == '-')
                    {
                        set_token_null(&token, TOKEN_DECREMENT);
                        scanner->current_state = STATE_START;
                        return token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_MINUS);
                        scanner->current_state = STATE_START;
                        return token;
                    }
                

                case '/':
                    scanner->current_char = get_next_char(scanner);
                    
                    if (scanner->current_char == '/')
                    {
                        scanner->current_state = STATE_LINE_COMMENT;
                        break;
                    }
                    
                    else if (scanner->current_char == '*')
                    {
                        scanner->current_state = STATE_BLOCK_COMMENT;
                        break;
                    }
                    
                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_DIVIDE);
                        scanner->current_state = STATE_START;
                        return token;
                    }
                
                case '<':
                    scanner->current_char = get_next_char(scanner);
                
                    if (scanner->current_char == '=')
                    {
                        set_token_null(&token, TOKEN_LESS_EQUAL);
                        scanner->current_state = STATE_START;
                        return token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_LESS);
                        scanner->current_state = STATE_START;
                        return token;
                    }
                
                case '>':
                    scanner->current_char = get_next_char(scanner); 
                    
                    if(scanner->current_char == '=')
                    {
                        set_token_null(&token, TOKEN_GREATER_EQUAL);
                        scanner->current_state = STATE_START;
                        return token;
                    }

                    else
                    {
                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_GREATER);
                        scanner->current_state = STATE_START;
                        return token;
                    }

                case '*':
                    set_token_null(&token, TOKEN_MULTIPLY)  ;
                    scanner->current_state = STATE_START;
                    return token;

                case '(':
                    set_token_null(&token, TOKEN_OPEN_BRACKET);
                    scanner->current_state = STATE_START;
                    return token;

                case ')':
                    set_token_null(&token, TOKEN_CLOSE_BRACKET);
                    scanner->current_state = STATE_START;
                    return token;

                case ' ':
                    scanner->current_state = STATE_START;
                    break;
                
                case '\n':
                    scanner->current_state = STATE_START;
                    break;

                case EOF:
                    set_token_null(&token, TOKEN_EOF);
                    scanner->current_state = STATE_DONE;
                    return token;

                default:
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
                append_char(&token, scanner->current_char);
                break;
            }
            else if (isdigit(scanner->current_char))
                {
                    scanner->current_state = STATE_INT;
                    append_char(&token, scanner->current_char);
                    break;
                }
                else
                {
                    unget_char(scanner, scanner->current_char);
                    token.type = TOKEN_INT;
                    append_char(&token, '\0');
                    scanner->current_state = STATE_START;
                    return token;
                }
            
            case STATE_EQUAL:
                
                scanner->current_char = get_next_char(scanner);
                
                if (scanner->current_char == '=')
                {
                    set_token_null(&token, TOKEN_EQUAL);
                    scanner->current_state = STATE_START;
                    return token;
                }

                else
                {
                    unget_char(scanner, scanner->current_char);
                    set_token_null(&token, TOKEN_ASSIGN);
                    scanner->current_state = STATE_START;
                    return token;
                }
            
            case STATE_STRING: // TODO pripady ako ""AHOJ"", """"""
                while (scanner->current_char != '"')
                {
                    append_char(&token, scanner->current_char);
                    scanner->current_char = get_next_char(scanner);
                }
                token.type = TOKEN_STRING;
                scanner->current_state = STATE_START;
                append_char(&token, '\0');
                return token;
                
            case STATE_LINE_COMMENT:
                // comment state could be division
                break;
            case STATE_DONE:
                // done state
                break;
            case STATE_NUMBER_DOT:
                scanner->current_char = get_next_char(scanner);
                
                if (isdigit(scanner->current_char))
                {
                    append_char(&token, scanner->current_char);
                    break;

                }

                else
                {
                    unget_char(scanner, scanner->current_char);
                    token.type = TOKEN_DOUBLE;
                    append_char(&token, '\0');
                    scanner->current_state = STATE_START;
                    return token;
                    
                }   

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


void unget_char(struct scanner *scanner, int c)
{
    ungetc(c, scanner->input);
}


void print_token_info(struct token *token)
{
    printf("Token type: %d\n", token->type);
    printf("Token value: %s\n", token->value != NULL ? token->value : "NULL");
}


int append_char(struct token *token, char c)
{
    if (token->lenght >= token->token_capacity)
    {
        token->token_capacity *= 2;
        char * temp = realloc(token->value, token->token_capacity);
        if (temp == NULL)
        {
            internal_error("Memory allocation failed, CODE: 99");
        }
        else
        {
            token->value = temp;
        }
    }
    token->value[token->lenght] = c;
    if (c != '\0')
    {
        token->lenght++;
    }
    token->value[token->lenght] = '\0';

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



