
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
file    grammar.md
author  Petr Kolar <xkolarp00>
date    Created : 22.10.2026
        Last modified : 13.11.2026
brief   grammar rules specification
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

PROGRAM ::= PROLOGUE_CONTENT PROLOGUE_END FUNCTION_DEFINITIONS

<small><WS*> notation for a sequence of 0-n whitespaces (TOKEN_WHITESPACE)</small>

PROLOGUE_CONTENT ::= import <WS*> id("ifj26") <WS*> . <WS*> * <WS*>

<small>TOKEN_INDENTATION only indicates a transition to the next physical line, doesn't mean that it allows indented function definitions</small>

PROLOGUE_END ::= TOKEN_NEWLINE
                | TOKEN_INDENTATION
                | TOKEN_EOF

FUNCTION_DEFINITIONS ::= FUNCTION_DEF FUNCTION_DEFINITIONS
                | ε

FUNCTION_DEF ::= MAIN_ANNOTATION_OPT FUNCTION_HEADER FUNCTION_BODY

MAIN_ANNOTATION_OPT ::= @ id("main") <WS*> MAIN_ANNOTATION_END
                | ε

MAIN_ANNOTATION_END ::= TOKEN_NEWLINE
                | ε

<small>used only inside parentheses to discern physical line endings from logical line ones</small>
<small>each continuation line must be indented more than the first physical line in the context of a logical line</small>

PAREN_WHITESPACE_OPT ::= TOKEN_WHITESPACE PAREN_WHITESPACE_OPT
                | TOKEN_NEWLINE PAREN_WHITESPACE_OPT
                | TOKEN_INDENTATION PAREN_WHITESPACE_OPT
                | ε

FUNCTION_HEADER ::= def <WS*> id <WS*> ( PAREN_WHITESPACE_OPT PARAMETERS_OPT ) <WS*> RETURN_TYPE_OPT <WS*> = <WS*>
RETURN_TYPE_OPT ::= : <WS*> TYPE <WS*>
                | ε

TYPE ::= Int | Double | String | Unit

PARAMETERS_OPT ::= PARAMETER PAREN_WHITESPACE_OPT MORE_PARAMETERS
                | ε

PARAMETER ::= id PAREN_WHITESPACE_OPT : PAREN_WHITESPACE_OPT TYPE

MORE_PARAMETERS ::= , PAREN_WHITESPACE_OPT AFTER_PARAM_COMMA
                | ε

<small>after_param_comma allowed to be represented by ε only if:</small>
<small>the next token is ) && at least one physical line break has occured since the last comma</small>

AFTER_PARAM_COMMA ::= PARAMETER PAREN_WHITESPACE_OPT MORE_PARAMETERS
                | ε

FUNCTION_BODY ::= ONELINE_BODY
                | BLOCK_BODY

ONELINE_BODY ::= EXPRESSION_OR_CALL <WS*> ONELINE_BODY_END

EXPRESSION_OR_CALL ::= id <WS*> AFTER_INITIAL_ID
                | NON_ID_EXPRESSION

<small>NON_ID_EXPRESSION is handled by the precedential expression parser, simply represents an expression that doesn't start with an identifier</small>

AFTER_INITIAL_ID ::= CALL_SUFFIX
                | EXPRESSION_AFTER_ID

<small>EXPRESSION_AFTER_ID is again, handled by the expression parser, using the already consumed ID as the first term<small>
<small>this route is valid only if the next token != (, in which case, the identifier starts a function call</small>

CALL_SUFFIX ::= ( PAREN_WHITESPACE_OPT ARGUMENTS_OPT )

ONELINE_BODY_END ::= TOKEN_NEWLINE
                | TOKEN_EOF

ARGUMENTS_OPT ::= TERM PAREN_WHITESPACE_OPT MORE_ARGUMENTS
                | ε

MORE_ARGUMENTS ::= , PAREN_WHITESPACE_OPT AFTER_ARG_COMMA
                | ε

<small>refer to AFTER_PARAM_COMMA, only allowed to be represented by ε under the same conditions</small>

AFTER_ARG_COMMA ::= TERM PAREN_WHITESPACE_OPT MORE_ARGUMENTS
                | ε

TERM ::= id
        | LITERAL

LITERAL ::= NUMBER_LITERAL
        | - PAREN_WHITESPACE_OPT NUMBER_LITERAL
        | TOKEN_STRING_LITERAL
        | UNIT_LITERAL

NUMBER_LITERAL ::= TOKEN_INT_LITERAL
                | TOKEN_DOUBLE_LITERAL

UNIT_LITERAL ::= ( PAREN_WHITESPACE_OPT )

<small>1. - in BLOCK_BODY, indent depth must be greater than indent depth of the header that opens the block.</small>
<small>2. - indent in BLOCK_NEXT introduces another statement in the same block only if indent depth equals that of the block</small>
<small>3. - BLOCK_NEXT may be represented by ε at EOF, or when the next non-blank logical line has a lower indent depth than the current block</small>

BLOCK_BODY ::= TOKEN_INDENTATION STATEMENT BLOCK_CONT

BLOCK_CONT ::= <WS*> BLOCK_NEXT

BLOCK_NEXT ::= ; <WS*> STATEMENT BLOCK_CONT
        | TOKEN_INDENTATION STATEMENT BLOCK_CONT
        | ε

STATEMENT ::= VARIABLE_DEF
        | RETURN_STMT
        | IF_STMT
        | WHILE_STMT
        | id <WS*> AFTER_STMT_ID
        | NON_ID_EXPRESSION

AFTER_STMT_ID ::= = <WS*> EXPRESSION_OR_CALL
        | CALL_SUFFIX
        | EXPRESSION_AFTER_ID

VARIABLE_DEF ::= VARIABLE_KEYWORD <WS*> id <WS*> VARIABLE_TYPE_OPT <WS*> = <WS*> EXPRESSION_OR_CALL

VARIABLE_KEYWORD ::= val | var

VARIABLE_TYPE_OPT ::= : <WS*> TYPE | ε

RETURN_STMT ::= return <WS*> RETURN_VALUE_OPT

<small>RETURN_VALUE_OPT may only be represented by ε at a statement boundary</small>

RETURN_VALUE_OPT ::= EXPRESSION_OR_CALL | ε

WHILE_STMT ::= while <WS*> CONDITION <WS*> do <WS*> BLOCK_BODY

<small>CONDITION is handled by the expression parser</small>

<small>BLOCK_BODY 1 a 2 - then and else branches, need to follow block indentation rules</small>
<small>ELSE_LINE_START must hold the same indent depth value as the matching if, or be un-indented in the case that the if line is also un-indented</small>

IF_STMT ::= if <WS*> CONDITION <WS*> then <WS*> BLOCK_BODY ELSE_PART

ELSE_PART ::= ELSE_LINE_START else <WS*> BLOCK_BODY

ELSE_LINE_START ::= TOKEN_INDENTATION
                | TOKEN_NEWLINE
