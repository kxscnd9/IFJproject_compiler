/**
 * @file    scanner.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 22.9.2026
 *          Last modified : 23.11.2026
 * @brief   Implementation of the lexical analyzer
 */

#include "scanner.h"

#include "ctype.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define TOKEN_INITIAL_CAPACITY 2
#define KEY_WORD_COUNT 14

/**
 * @brief Maps source-language keywords to their token types.
 */
static const struct keyword keywords[] = {
    {"def", TOKEN_DEF},   {"String", TOKEN_STRING}, {"do", TOKEN_DO},
    {"then", TOKEN_THEN}, {"Double", TOKEN_DOUBLE}, {"Unit", TOKEN_UNIT},
    {"else", TOKEN_ELSE}, {"val", TOKEN_VAL},       {"if", TOKEN_IF},
    {"var", TOKEN_VAR},   {"import", TOKEN_IMPORT}, {"while", TOKEN_WHILE},
    {"Int", TOKEN_INT},   {"return", TOKEN_RETURN}};

/**
 * @brief Reports a scanner error and terminates the program.
 *
 * @param message Error message to print.
 * @param token Token whose allocated value must be released.
 * @param code Process exit code.
 */
void error(const char* message, struct token* token, int code) {
    fprintf(stderr, "%s\n", message);
    free_token(token);
    exit(code);
}

/**
 * @brief Initializes the scanner state for a new input stream.
 *
 * @param scanner Scanner instance to initialize.
 * @param input Input stream from which characters are read.
 */
void init_scanner(struct scanner* scanner, FILE* input) {
    scanner->current_state = STATE_INITIAL_INDENTATION;
    scanner->input = input;
    scanner->current_char = 0;
    scanner->parenthesis_depth = 0;

    // xkolarp00
    scanner->logical_line_indent = 0;
    scanner->physical_line_indent = 0;
    scanner->line_start_pending = false;
    scanner->indentation_has_tab = false;
}

/**
 * @brief Initializes a token and allocates its initial value buffer.
 *
 * @param token Token to initialize.
 */
void init_token(struct token* token) {
    token->length = 0;
    token->token_capacity = TOKEN_INITIAL_CAPACITY;
    token->has_newline = false;
    char* temp = malloc(token->token_capacity);
    if (temp == NULL) {
        error("Memory allocation failed, CODE: 99", token, 99);
    }
    token->value = temp;
    token->type = TOKEN_ANY;
}

/**
 * @brief Sets a token type for tokens without a textual value.
 *
 * @param token Token to update.
 * @param type Token type to assign.
 */
void set_token_null(struct token* token, enum token_types type) {
    token->type = type;
    token->value = NULL;
}

/**
 * @brief Converts a token type to a printable name.
 *
 * @param type Token type to convert.
 * @return Constant string containing the token name.
 */
const char* token_type_to_string(enum token_types type) {
    switch (type) {
        case TOKEN_DEF:
            return "TOKEN_DEF";
        case TOKEN_STRING:
            return "TOKEN_STRING";
        case TOKEN_DO:
            return "TOKEN_DO";
        case TOKEN_THEN:
            return "TOKEN_THEN";
        case TOKEN_DOUBLE:
            return "TOKEN_DOUBLE";
        case TOKEN_UNIT:
            return "TOKEN_UNIT";
        case TOKEN_ELSE:
            return "TOKEN_ELSE";
        case TOKEN_VAL:
            return "TOKEN_VAL";
        case TOKEN_IF:
            return "TOKEN_IF";
        case TOKEN_VAR:
            return "TOKEN_VAR";
        case TOKEN_IMPORT:
            return "TOKEN_IMPORT";
        case TOKEN_WHILE:
            return "TOKEN_WHILE";
        case TOKEN_INT:
            return "TOKEN_INT";
        case TOKEN_RETURN:
            return "TOKEN_RETURN";
        case TOKEN_LINE_COMMENT:
            return "TOKEN_LINE_COMMENT";
        case TOKEN_BLOCK_COMMENT:
            return "TOKEN_BLOCK_COMMENT";
        case TOKEN_BLOCK:
            return "TOKEN_BLOCK";
        case TOKEN_ID:
            return "TOKEN_ID";
        case TOKEN_ANY:
            return "TOKEN_ANY";
        case TOKEN_OPEN_BRACKET:
            return "TOKEN_OPEN_BRACKET";
        case TOKEN_CLOSE_BRACKET:
            return "TOKEN_CLOSE_BRACKET";
        case TOKEN_ASSIGN:
            return "TOKEN_ASSIGN";
        case TOKEN_EOF:
            return "TOKEN_EOF";
        case TOKEN_ERR:
            return "TOKEN_ERR";
        case TOKEN_INT_LITERAL:
            return "TOKEN_INT_LITERAL";
        case TOKEN_DOUBLE_LITERAL:
            return "TOKEN_DOUBLE_LITERAL";
        case TOKEN_STRING_LITERAL:
            return "TOKEN_STRING_LITERAL";
        case TOKEN_PLUS:
            return "TOKEN_PLUS";
        case TOKEN_MINUS:
            return "TOKEN_MINUS";
        case TOKEN_MULTIPLY:
            return "TOKEN_MULTIPLY";
        case TOKEN_DIVIDE:
            return "TOKEN_DIVIDE";
        case TOKEN_EQUAL:
            return "TOKEN_EQUAL";
        case TOKEN_NOT_EQUAL:
            return "TOKEN_NOT_EQUAL";
        case TOKEN_NEGATION:
            return "TOKEN_NEGATION";
        case TOKEN_LESS:
            return "TOKEN_LESS";
        case TOKEN_LESS_EQUAL:
            return "TOKEN_LESS_EQUAL";
        case TOKEN_GREATER:
            return "TOKEN_GREATER";
        case TOKEN_GREATER_EQUAL:
            return "TOKEN_GREATER_EQUAL";
        case TOKEN_DOT:
            return "TOKEN_DOT";
        case TOKEN_COMMA:
            return "TOKEN_COMMA";
        case TOKEN_SEMICOLON:
            return "TOKEN_SEMICOLON";
        case TOKEN_COLON:
            return "TOKEN_COLON";
        case TOKEN_AT:
            return "TOKEN_AT";
        case TOKEN_WHITESPACE:
            return "TOKEN_WHITESPACE";
        case TOKEN_NEWLINE:
            return "TOKEN_NEWLINE";
        case TOKEN_TAB:
            return "TOKEN_TAB";
        case TOKEN_INDENTATION:
            return "TOKEN_INDENTATION";
        default:
            return "TOKEN_UNKNOWN";
    }
}

/**
 * @brief Validates indentation at the beginning of a physical line.
 *
 * Continuation lines inside parentheses must be more indented than the start
 * of the logical line. Outside parentheses, the current indentation becomes
 * the indentation of the new logical line.
 *
 * @param scanner Scanner whose indentation state is checked.
 * @param token Current token used for reporting errors.
 */
static void scanner_check_line_start(struct scanner* scanner,
                                     struct token* token) {
    if (!scanner->line_start_pending) {
        return;
    }

    if (scanner->indentation_has_tab) {
        error("[scanner] lexical error(1): Tab in indentation", token, 1);
    }

    if (scanner->parenthesis_depth > 0) {
        if (scanner->physical_line_indent <= scanner->logical_line_indent) {
            error(
                "[scanner] syntax error (2): Line continuation must be "
                "indented more than the start of the logical line.",
                token, 2);
        }
    } else {
        scanner->logical_line_indent = scanner->physical_line_indent;
    }
    scanner->line_start_pending = false;
}

/**
 * @brief Reads and returns the next token from the input stream.
 *
 * Tokenization is implemented as a finite-state machine and handles
 * identifiers, keywords, literals, operators, comments, whitespace and
 * indentation.
 *
 * @param scanner Scanner instance containing the current lexer state.
 * @return Next token from the input stream.
 */
struct token get_next_token(struct scanner* scanner) {
    struct token token;
    init_token(&token);

    if (scanner->current_char == EOF) {
        scanner->current_state = STATE_DONE;
        set_token_null(&token, TOKEN_EOF);
        return token;
    }

    // Added STATE_INDENT - upon reaching EOF, will still process a pending
    // error or indent state

    while (scanner->current_char != EOF ||
           scanner->current_state == STATE_SINK ||
           scanner->current_state == STATE_INDENTATION) {
        switch (scanner->current_state) {
            case STATE_SINK:

                error("[scanner] lexical error(1): Invalid token", &token, 1);

            case STATE_START:

                scanner->current_char = get_next_char(scanner);

                // Check before processing code or changing paren_depth

                if (scanner->current_char != ' ' &&
                    scanner->current_char != '\t' &&
                    scanner->current_char != '\n' &&
                    scanner->current_char != EOF &&
                    scanner->current_char != '/') {
                    scanner_check_line_start(scanner, &token);
                }

                if (isalpha(scanner->current_char)) {
                    scanner->current_state = STATE_ID;
                    break;
                }

                else if (isdigit(scanner->current_char)) {
                    scanner->current_state = STATE_NUMBER;
                    break;
                }

                switch (scanner->current_char) {
                    case '=':
                        scanner->current_state = STATE_EQUAL;
                        break;

                    case '"':
                        scanner->current_state = STATE_STRING;
                        break;

                    case '.':
                        append_char(&token, scanner->current_char);
                        scanner->current_char = get_next_char(scanner);

                        if (isdigit(scanner->current_char)) {
                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = STATE_NUMBER_DOT;
                            break;
                        }

                        unget_char(scanner, scanner->current_char);
                        set_token_null(&token, TOKEN_DOT);
                        scanner->current_state = STATE_START;
                        return token;

                    case '@':
                        set_token_null(&token, TOKEN_AT);
                        scanner->current_state = STATE_START;
                        return token;

                    case ',':
                        set_token_null(&token, TOKEN_COMMA);
                        scanner->current_state = STATE_START;
                        return token;

                    case ':':
                        set_token_null(&token, TOKEN_COLON);
                        scanner->current_state = STATE_START;
                        return token;

                    case ';':
                        set_token_null(&token, TOKEN_SEMICOLON);
                        scanner->current_state = STATE_START;
                        return token;

                    case '+':
                        set_token_null(&token, TOKEN_PLUS);
                        scanner->current_state = STATE_START;
                        return token;

                    case '-':
                        set_token_null(&token, TOKEN_MINUS);
                        scanner->current_state = STATE_START;
                        return token;

                    case '_':
                        scanner->current_char = get_next_char(scanner);
                        if (isalnum(scanner->current_char) ||
                            scanner->current_char == '_') {
                            append_char(&token, '_');
                            scanner->current_state = STATE_ID;
                            break;
                        }

                        scanner->current_state = STATE_SINK;
                        break;

                    case '/':
                        scanner->current_char = get_next_char(scanner);

                        if (scanner->current_char == '/') {
                            scanner->current_state = STATE_LINE_COMMENT;
                            break;
                        }

                        else if (scanner->current_char == '*') {
                            scanner->current_state = STATE_BLOCK_COMMENT;
                            break;
                        }

                        else {
                            // This '/' is an operator, it counts as code for
                            // indent checking

                            scanner_check_line_start(scanner, &token);

                            unget_char(scanner, scanner->current_char);
                            set_token_null(&token, TOKEN_DIVIDE);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                    case '<':
                        scanner->current_char = get_next_char(scanner);

                        if (scanner->current_char == '=') {
                            set_token_null(&token, TOKEN_LESS_EQUAL);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                        else {
                            unget_char(scanner, scanner->current_char);
                            set_token_null(&token, TOKEN_LESS);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                    case '>':
                        scanner->current_char = get_next_char(scanner);

                        if (scanner->current_char == '=') {
                            set_token_null(&token, TOKEN_GREATER_EQUAL);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                        else {
                            unget_char(scanner, scanner->current_char);
                            set_token_null(&token, TOKEN_GREATER);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                    case '!':
                        scanner->current_char = get_next_char(scanner);

                        if (scanner->current_char == '=') {
                            set_token_null(&token, TOKEN_NOT_EQUAL);
                            scanner->current_state = STATE_START;
                            return token;
                        }

                        else {
                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = STATE_SINK;
                            break;
                        }

                    case '*':
                        set_token_null(&token, TOKEN_MULTIPLY);
                        scanner->current_state = STATE_START;
                        return token;

                    case '(':
                        scanner->parenthesis_depth++;
                        set_token_null(&token, TOKEN_OPEN_BRACKET);
                        scanner->current_state = STATE_START;
                        return token;

                    case ')':
                        if (scanner->parenthesis_depth > 0) {
                            scanner->parenthesis_depth--;
                        }
                        set_token_null(&token, TOKEN_CLOSE_BRACKET);
                        scanner->current_state = STATE_START;
                        return token;

                    case '\n':

                        // Measure next line's indent also inside parentheses
                        // and even when indent depth is 0 Unified logic to
                        // STATE_INDENTATION

                        scanner->current_char = get_next_char(scanner);
                        scanner->current_state = STATE_INDENTATION;
                        break;

                    case '\t':
                        set_token_null(&token, TOKEN_TAB);
                        scanner->current_state = STATE_START;
                        return token;

                    case ' ':
                        set_token_null(&token, TOKEN_WHITESPACE);
                        scanner->current_state = STATE_START;
                        return token;

                    case EOF:
                        set_token_null(&token, TOKEN_EOF);
                        scanner->current_state = STATE_DONE;
                        return token;

                    default:
                        scanner->current_state = STATE_SINK;
                        break;
                }

                break;

            case STATE_ID:

                while (isalnum(scanner->current_char) ||
                       scanner->current_char == '_') {
                    append_char(&token, scanner->current_char);
                    scanner->current_char = get_next_char(scanner);
                }

                // The character that ended the identifier belongs to the next
                // token.
                if (scanner->current_char != EOF) {
                    unget_char(scanner, scanner->current_char);
                }

                if (!is_keyword(&token)) {
                    token.type = TOKEN_ID;
                    scanner->current_state = STATE_START;
                    return token;
                }

                scanner->current_state = STATE_START;
                return token;

            case STATE_NUMBER:

                scanner->current_state = START_INT;

                while (scanner->current_state != STATE_SINK &&
                       scanner->current_state != STATE_NUMBER_DOT &&
                       scanner->current_state != EXP_START) {
                    switch (scanner->current_state) {
                        case START_INT:

                            if (scanner->current_char == '0') {
                                scanner->current_state = ZERO_START;
                                break;
                            }

                            scanner->current_state = INT;
                            break;

                        case ZERO_START:

                            scanner->current_char = get_next_char(scanner);

                            if (scanner->current_char == '.') {
                                scanner->current_state = STATE_NUMBER_DOT;
                                append_char(&token, '0');
                                append_char(&token, '.');
                                break;
                            }

                            if (scanner->current_char == 'e' ||
                                scanner->current_char == 'E') {
                                append_char(&token, '0');
                                append_char(&token, scanner->current_char);
                                scanner->current_state = EXP_START;
                                break;
                            }

                            if (isdigit(scanner->current_char)) {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            if (isalpha(scanner->current_char) &&
                                scanner->current_char != 'd' &&
                                scanner->current_char != 'D') {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            append_char(&token, '0');
                            if (scanner->current_char != EOF)

                                unget_char(scanner, scanner->current_char);

                            token.type = TOKEN_INT_LITERAL;
                            scanner->current_state = STATE_START;
                            return token;

                        case INT:

                            if (isdigit(scanner->current_char)) {
                                append_char(&token, scanner->current_char);
                                scanner->current_char = get_next_char(scanner);
                                break;
                            }

                            else if (scanner->current_char == '_') {
                                scanner->current_char = get_next_char(scanner);
                                if (!isdigit(scanner->current_char)) {
                                    scanner->current_state = STATE_SINK;
                                }
                                break;
                            }

                            else if (scanner->current_char == 'e' ||
                                     scanner->current_char == 'E') {
                                append_char(&token, scanner->current_char);
                                scanner->current_state = EXP_START;
                                break;
                            }

                            else if (scanner->current_char == '.') {
                                append_char(&token, scanner->current_char);
                                scanner->current_state = STATE_NUMBER_DOT;
                                break;
                            }

                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_INT_LITERAL;
                            append_char(&token, '\0');
                            scanner->current_state = STATE_START;
                            return token;

                        default:
                            scanner->current_state = STATE_SINK;
                            break;
                    }
                }
                break;

            case STATE_EQUAL:

                scanner->current_char = get_next_char(scanner);

                if (scanner->current_char == '=') {
                    set_token_null(&token, TOKEN_EQUAL);
                    scanner->current_state = STATE_START;
                    return token;
                }

                else {
                    unget_char(scanner, scanner->current_char);
                    set_token_null(&token, TOKEN_ASSIGN);
                    scanner->current_state = STATE_START;
                    return token;
                }

            case STATE_STRING:

                scanner->current_state = STR1;
                while (scanner->current_char != EOF) {
                    switch (scanner->current_state) {
                        case STR1:

                            scanner->current_char = get_next_char(scanner);

                            if (scanner->current_char == '"') {
                                scanner->current_state = STR2;
                                break;
                            } else {
                                scanner->current_state = BODY;
                                break;
                            }

                        case STR2:

                            scanner->current_char = get_next_char(scanner);

                            if (scanner->current_char == '"') {
                                scanner->current_state = MULTI_BODY;
                                break;
                            }

                            if (scanner->current_char == EOF) {
                                token.type = TOKEN_STRING_LITERAL;
                                scanner->current_state = STATE_START;
                                return token;
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = STR_END;
                            break;

                        case BODY:

                            while (scanner->current_char != '"' &&
                                   scanner->current_state != STATE_SINK) {
                                if (scanner->current_char == '\n' ||
                                    scanner->current_char == EOF) {
                                    scanner->current_state = STATE_SINK;
                                    break;
                                }

                                else if (scanner->current_char == '\\') {
                                    scanner->current_state = BACKSLASH;
                                    break;
                                }

                                append_char(&token, scanner->current_char);
                                scanner->current_char = get_next_char(scanner);
                            }
                            if (scanner->current_state != BACKSLASH &&
                                scanner->current_state != STATE_SINK) {
                                scanner->current_state = STR_END;
                            }
                            break;

                        case BACKSLASH:

                            scanner->current_char = get_next_char(scanner);

                            switch (scanner->current_char) {
                                case 'n':
                                    append_char(&token, '\n');
                                    break;
                                case 'r':
                                    append_char(&token, '\r');
                                    break;
                                case 't':
                                    append_char(&token, '\t');
                                    break;
                                case '\\':
                                    append_char(&token, '\\');
                                    break;
                                case '"':
                                    append_char(&token, '"');
                                    break;
                                default:
                                    scanner->current_state = STATE_SINK;
                                    break;
                            }

                            if (scanner->current_state == STATE_SINK) {
                                break;
                            }

                            scanner->current_state = BODY;
                            scanner->current_char = get_next_char(scanner);
                            break;

                        case MULTI_BODY:

                            scanner->current_char = get_next_char(scanner);

                            while (scanner->current_char != '"' &&
                                   scanner->current_state != STATE_SINK) {
                                if (scanner->current_char == EOF) {
                                    scanner->current_state = STATE_SINK;
                                }
                                append_char(&token, scanner->current_char);
                                scanner->current_char = get_next_char(scanner);
                            }

                            if (scanner->current_state != STATE_SINK) {
                                scanner->current_state = MULTI_END1;
                            }
                            break;

                        case MULTI_END1:
                            scanner->current_char = get_next_char(scanner);

                            if (scanner->current_char == '"') {
                                scanner->current_state = MULTI_END2;
                                break;
                            }

                            append_char(&token, '"');
                            append_char(&token, scanner->current_char);
                            scanner->current_state = MULTI_BODY;
                            break;

                        case MULTI_END2:

                            scanner->current_char = get_next_char(scanner);

                            if (scanner->current_char == '"') {
                                scanner->current_state = MULTI_END3;
                                break;
                            }

                            append_char(&token, '"');
                            append_char(&token, '"');
                            append_char(&token, scanner->current_char);
                            scanner->current_state = MULTI_BODY;
                            break;

                        case MULTI_END3:

                            scanner->current_char = get_next_char(scanner);

                            while (scanner->current_char == '"') {
                                append_char(&token, '"');
                                scanner->current_char = get_next_char(scanner);
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = STR_END;
                            break;

                        case STR_END:

                            token.type = TOKEN_STRING_LITERAL;
                            scanner->current_state = STATE_START;
                            append_char(&token, '\0');
                            return token;

                        default:
                            scanner->current_state = STATE_SINK;
                    }

                    if (scanner->current_state == STATE_SINK) {
                        break;
                    }
                }

                if (scanner->current_state == STATE_SINK) {
                    break;
                }
                scanner->current_state = STATE_SINK;
                break;

            case STATE_LINE_COMMENT:
                while (scanner->current_char != '\n' &&
                       scanner->current_char != EOF) {
                    scanner->current_char = get_next_char(scanner);
                }

                unget_char(scanner, scanner->current_char);
                scanner->current_state = STATE_START;

                break;

            case STATE_BLOCK_COMMENT:
                int depth = 1;
                bool newline = false;
                while (scanner->current_char != EOF) {
                    scanner->current_char = get_next_char(scanner);

                    if (scanner->current_char == '\n') {
                        newline = true;
                    }

                    else if (scanner->current_char == '/') {
                        scanner->current_char = get_next_char(scanner);
                        if (scanner->current_char == '*') {
                            depth++;
                            scanner->current_char = get_next_char(scanner);
                        } else {
                            unget_char(scanner, scanner->current_char);
                        }
                    }

                    else if (scanner->current_char == '*') {
                        scanner->current_char = get_next_char(scanner);
                        if (scanner->current_char == '/') {
                            depth--;

                        } else {
                            unget_char(scanner, scanner->current_char);
                        }
                    }
                    if (depth == 0) {
                        if (newline) {
                            set_token_null(&token,
                                           scanner->parenthesis_depth > 0
                                               ? TOKEN_WHITESPACE
                                               : TOKEN_NEWLINE);
                            token.has_newline = true;
                            scanner->current_state = STATE_START;
                            return token;
                        }
                        set_token_null(&token, TOKEN_WHITESPACE);
                        scanner->current_state = STATE_START;
                        return token;
                    }
                }
                if (depth != 0) {
                    scanner->current_state = STATE_SINK;
                    break;
                }

                break;

            case STATE_INITIAL_INDENTATION:
            case STATE_INDENTATION: {
                // First char after \n already loaded, read it here

                bool initial =
                    scanner->current_state == STATE_INITIAL_INDENTATION;
                if (initial) {
                    scanner->current_char = get_next_char(scanner);
                }

                scanner->physical_line_indent = 0;
                scanner->indentation_has_tab = false;

                // Measure leading whitespaces

                while (scanner->current_char == ' ' ||
                       scanner->current_char == '\t') {
                    if (scanner->current_char == ' ') {
                        scanner->physical_line_indent++;
                    } else {
                        scanner->indentation_has_tab = true;
                    }

                    scanner->current_char = get_next_char(scanner);
                }

                scanner->line_start_pending = true;
                scanner->current_state = STATE_START;

                // Leave first non-indent char for STATE_START

                if (scanner->current_char != EOF) {
                    unget_char(scanner, scanner->current_char);
                }

                if (initial) {
                    break;
                }

                enum token_types type;

                // Inside parentheses, line break == whitespace, outside just
                // leave NEWLINE/INDENT interface

                if (scanner->parenthesis_depth > 0) {
                    type = TOKEN_WHITESPACE;
                } else if (scanner->current_char == '\n' ||
                           scanner->current_char == EOF ||
                           scanner->physical_line_indent == 0) {
                    type = TOKEN_NEWLINE;
                } else {
                    type = TOKEN_INDENTATION;
                }

                free_token(&token);
                set_token_null(&token, type);
                token.has_newline = true;
                return token;
            }

            case EXP_START:
                while (scanner->current_state != STATE_SINK) {
                    scanner->current_char = get_next_char(scanner);
                    switch (scanner->current_state) {
                        case EXP_START:
                            if (scanner->current_char != '+' &&
                                scanner->current_char != '-' &&
                                !isdigit(scanner->current_char)) {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            else if (scanner->current_char == '+' ||
                                     scanner->current_char == '-') {
                                scanner->current_state = SIGN;
                                append_char(&token, scanner->current_char);
                                break;
                            }

                            scanner->current_state = EXP;
                            append_char(&token, scanner->current_char);
                            break;

                        case SIGN:
                            if (!isdigit(scanner->current_char)) {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            scanner->current_state = EXP;
                            append_char(&token, scanner->current_char);
                            break;

                        case SUFFIX:
                            if (isdigit(scanner->current_char)) {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = EXP_END;
                            break;

                        case EXP:
                            if (isdigit(scanner->current_char)) {
                                append_char(&token, scanner->current_char);
                                break;
                            }

                            else if (scanner->current_char == '_') {
                                scanner->current_char = get_next_char(scanner);
                                if (!isdigit(scanner->current_char)) {
                                    scanner->current_state = STATE_SINK;
                                }
                                unget_char(scanner, scanner->current_char);
                                break;
                            }

                            else if (scanner->current_char == 'd' ||
                                     scanner->current_char == 'D') {
                                scanner->current_state = SUFFIX;
                                break;
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = EXP_END;
                            break;

                        case EXP_END:
                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_DOUBLE_LITERAL;
                            append_char(&token, '\0');
                            scanner->current_state = STATE_START;
                            return token;

                        default:
                            scanner->current_state = STATE_SINK;
                            break;
                    }
                }
                break;

            case STATE_NUMBER_DOT:

                scanner->current_state = START_DOUB;

                while (scanner->current_state != STATE_SINK &&
                       scanner->current_state != EXP_START) {
                    scanner->current_char = get_next_char(scanner);

                    switch (scanner->current_state) {
                        case START_DOUB:

                            if (isdigit(scanner->current_char)) {
                                append_char(&token, scanner->current_char);
                                scanner->current_state = DOUBLE;
                                break;
                            }

                            scanner->current_state = STATE_SINK;
                            break;

                        case DOUBLE:

                            if (isdigit(scanner->current_char)) {
                                append_char(&token, scanner->current_char);
                                break;
                            }

                            else if (scanner->current_char == '_') {
                                scanner->current_char = get_next_char(scanner);
                                if (!isdigit(scanner->current_char)) {
                                    scanner->current_state = STATE_SINK;
                                }
                                unget_char(scanner, scanner->current_char);
                                break;
                            }

                            else if (scanner->current_char == 'd' ||
                                     scanner->current_char == 'D') {
                                scanner->current_state = SUFFIX;
                                break;
                            }

                            else if (scanner->current_char == 'e' ||
                                     scanner->current_char == 'E') {
                                scanner->current_state = EXP_START;
                                append_char(&token, scanner->current_char);
                                break;
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = DOUB_END;
                            break;

                        case SUFFIX:
                            if (isdigit(scanner->current_char)) {
                                scanner->current_state = STATE_SINK;
                                break;
                            }

                            unget_char(scanner, scanner->current_char);
                            scanner->current_state = DOUB_END;
                            break;

                        case DOUB_END:

                            unget_char(scanner, scanner->current_char);
                            token.type = TOKEN_DOUBLE_LITERAL;
                            append_char(&token, '\0');
                            scanner->current_state = STATE_START;
                            return token;

                        default:
                            scanner->current_state = STATE_SINK;
                            break;
                    }
                }
                break;

            default:
                scanner->current_state = STATE_SINK;
                break;
        }
    }
    set_token_null(&token, TOKEN_EOF);
    scanner->current_state = STATE_DONE;
    return token;
}

/**
 * @brief Checks whether a token contains a reserved keyword.
 *
 * If the token value matches a keyword, its allocated text is released and
 * the token is changed to the corresponding keyword type.
 *
 * @param token Token containing an identifier candidate.
 * @return true if the token is a keyword, otherwise false.
 */
bool is_keyword(struct token* token) {
    for (int i = 0; i < KEY_WORD_COUNT; i++) {
        if (strcmp(token->value, keywords[i].name) == 0) {
            free(token->value);
            set_token_null(token, keywords[i].token);
            return true;
        }
    }
    return false;
}

/**
 * @brief Tests whether the scanner reached its terminal state.
 *
 * @param scanner Scanner instance to inspect.
 * @return true if no more tokens can be read, otherwise false.
 */
bool scanner_isdone(struct scanner* scanner) {
    return scanner->current_state == STATE_DONE;
}

/**
 * @brief Reads one character from the scanner input stream.
 *
 * @param scanner Scanner whose input stream is read.
 * @return Read character or EOF.
 */
int get_next_char(struct scanner* scanner) { return fgetc(scanner->input); }

/**
 * @brief Pushes one character back to the scanner input stream.
 *
 * @param scanner Scanner whose input stream is used.
 * @param c Character to push back.
 */
void unget_char(struct scanner* scanner, int c) { ungetc(c, scanner->input); }

/**
 * @brief Prints a token type and its textual value for debugging.
 *
 * @param token Token to print.
 */
void print_token_info(struct token* token) {
    printf("Token type: %s\n", token_type_to_string(token->type));
    printf("Token value: %s\n", token->value != NULL ? token->value : "NULL");
}

/**
 * @brief Appends one character to a token value.
 *
 * The value buffer is enlarged when necessary. The token value remains
 * NUL-terminated after every append.
 *
 * @param token Token whose value is extended.
 * @param c Character to append.
 * @return 0 on success; allocation failures terminate through error().
 */
int append_char(struct token* token, char c) {
    if (token->length + 1 >= token->token_capacity) {
        token->token_capacity *= 2;
        char* temp = realloc(token->value, token->token_capacity);
        if (temp == NULL) {
            error("Memory allocation failed, CODE: 99", token, 99);
        } else {
            token->value = temp;
        }
    }
    token->value[token->length] = c;
    if (c != '\0') {
        token->length++;
    }
    token->value[token->length] = '\0';

    return 0;
}

/**
 * @brief Releases memory owned by a token value.
 *
 * @param token Token whose allocated value is released.
 */
void free_token(struct token* token) {
    if (token->value != NULL) {
        free(token->value);
        token->value = NULL;
    }
}
