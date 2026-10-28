
file    grammar.md
author  Petr Kolar <xkolarp00>
date    Created : 22.10.2026
        Last modified : 22.10.2026
brief   grammar rules specification
----------------------------------

PROGRAM ::= PROLOGUE FUNCTION_DEFINITIONS

PROLOGUE ::= TOKEN_IMPORT WHITESPACE_OPT TOKEN_ID("ifj26") WHITESPACE_OPT TOKEN_DOT WHITESPACE_OPT TOKEN_MULTIPLY WHITESPACE_OPT PROLOGUE_END

WHITESPACE_OPT ::= TOKEN_WHITESPACE WHITESPACE_OPT
                | ε

PROLOGUE_END ::= TOKEN_NEWLINE
                | TOKEN_EOF

FUNCTION_DEFINITIONS ::= FUNCTION_DEF FUNCTION_DEFINITIONS
                | ε

FUNCTION_DEF ::= MAIN_ANNOTATION_OPT FUNCTION_HEADER FUNCTION_BODY

MAIN_ANNOTATION_OPT ::= TOKEN_AT TOKEN_ID("main") WHITESPACE_OPT MAIN_ANNOTATION_END
                | ε

MAIN_ANNOTATION_END ::= TOKEN_NEWLINE
                | ε

# pouziva se jenom v kulatych zavorkach, jde o rozliseni fyzickeho a logickeho radku
# DISCLAIMER - pravidla sice prijimaji odradkovani ale nekontrolujou odsazeni
# parser pak bude delat check pro toto - vyzadovat odsazeni vetsi nez je zacatek logickeho radku

PAREN_WHITESPACE_OPT ::= TOKEN_WHITESPACE PAREN_WHITESPACE_OPT
                | TOKEN_NEWLINE PAREN_WHITESPACE_OPT
                | TOKEN_INDENTATION PAREN_WHITESPACE_OPT
                | ε

FUNCTION_HEADER ::= TOKEN_DEF WHITESPACE_OPT TOKEN_ID WHITESPACE_OPT TOKEN_OPEN_BRACKET PAREN_WHITESPACE_OPT PARAMETERS_OPT TOKEN_CLOSE_BRACKET WHITESPACE_OPT RETURN_TYPE_OPT TOKEN_ASSIGN WHITESPACE_OPT

RETURN_TYPE_OPT ::= TOKEN_COLON WHITESPACE_OPT TYPE WHITESPACE_OPT
                | ε

TYPE ::= TOKEN_INT
        | TOKEN_DOUBLE
        | TOKEN_STRING
        | TOKEN_UNIT

PARAMETERS_OPT ::= PARAMETER PAREN_WHITESPACE_OPT MORE_PARAMETERS
                | ε

PARAMETER ::= TOKEN_ID PAREN_WHITESPACE_OPT TOKEN_COLON PAREN_WHITESPACE_OPT TYPE

MORE_PARAMETERS ::= TOKEN_COMMA PAREN_WHITESPACE_OPT AFTER_PARAM_COMMA
                | ε

# DISCLAIMER - after_param_comma muze byt ε pouze v moment, kdyz:
# nasleduje TOKEN_CLOSE_BRACKET && od posledni carky nastalo fyzicke odradkovani

AFTER_PARAM_COMMA ::= PARAMETER PAREN_WHITESPACE_OPT MORE_PARAMETERS
                | ε

FUNCTION_BODY ::= ONELINE_BODY
                | BLOCK_BODY

ONELINE_BODY ::= EXPRESSION_OR_CALL WHITESPACE_OPT ONELINE_BODY_END

EXPRESSION_OR_CALL ::= TOKEN_ID WHITESPACE_OPT AFTER_INITIAL_ID
                | NON_ID_EXPRESSION 
# tady bude dal nasledovat precedencni analyza vyrazu ktery proste nezacina TOKEN_ID

AFTER_INITIAL_ID ::= CALL_SUFFIX
                | EXPRESSION_AFTER_ID
# tady podobne - precedencni analyza vyrazu, uz precteny TOKEN_ID je prvni term
# dalsi token nasleduje teda za ID a mezerou/ami
# tato cesta je validni jenom v moment kdy dalsi token neni TOKEN_OPEN_BRACKET, v takovem pripade se jedna o function call

CALL_SUFFIX ::= TOKEN_OPEN_BRACKET PAREN_WHITESPACE_OPT ARGUMENTS_OPT TOKEN_CLOSE_BRACKET

ONELINE_BODY_END ::= TOKEN_NEWLINE
                | TOKEN_EOF               

ARGUMENTS_OPT ::= TERM PAREN_WHITESPACE_OPT MORE_ARGUMENTS
                | ε

MORE_ARGUMENTS ::= TOKEN_COMMA PAREN_WHITESPACE_OPT AFTER_ARG_COMMA
                | ε

# refer to AFTER_PARAM_COMMA, muze byt ε pouze za stejnych podminek

AFTER_ARG_COMMA ::= TERM PAREN_WHITESPACE_OPT MORE_ARGUMENTS
                | ε

TERM ::= TOKEN_ID
        | LITERAL

# DISCLAIMER - TOKEN_STRING_LITERAL momentalne jeste neexistuje, ale je dost vhodny ho tam pridat, takze ho zatim predpokladam, stejne tak jako existuje TOKEN_INT_LITERAL a TOKEN_DOUBLE_LITERAL

LITERAL ::= NUMBER_LITERAL
        | TOKEN_MINUS PAREN_WHITESPACE_OPT NUMBER_LITERAL
        | TOKEN_STRING_LITERAL
        | UNIT_LITERAL

NUMBER_LITERAL ::= TOKEN_INT_LITERAL
                | TOKEN_DOUBLE_LITERAL

UNIT_LITERAL ::= TOKEN_OPEN_BRACKET PAREN_WHITESPACE_OPT TOKEN_CLOSE_BRACKET

# 1. - u indentu musi indent_depth byt vetsi nez je hodnota odsazeni hlavicky funkce, idealne pak ulozit hodnotu jako odsazeni aktualniho bloku
# 2. - indent v BLOCK_NEXT znaci dalsi prikaz tohoto bloku jenom tehdy kdyz se opet indent_depth rovna momentalni ulozene hodnote odsazeni bloku
# 3. - BLOCK_NEXT muze byt ε pri EOF nebo prechodu na dalsi skutecny radek s mensim odsazenim

BLOCK_BODY ::= TOKEN_INDENTATION STATEMENT BLOCK_CONT

BLOCK_CONT ::= WHITESPACE_OPT BLOCK_NEXT

BLOCK_NEXT ::= TOKEN_SEMICOLON WHITESPACE_OPT STATEMENT BLOCK_CONT
        | TOKEN_INDENTATION STATEMENT BLOCK_CONT
        | ε

STATEMENT ::= VARIABLE_DEF
        | RETURN_STMT
        | IF_STMT
        | WHILE_STMT
        | TOKEN_ID WHITESPACE_OPT AFTER_STMT_ID
        | NON_ID_EXPRESSION

AFTER_STMT_ID ::= TOKEN_ASSIGN WHITESPACE_OPT EXPRESSION_OR_CALL
        | CALL_SUFFIX
        | EXPRESSION_AFTER_ID

VARIABLE_DEF ::= VARIABLE_KEYWORD WHITESPACE_OPT TOKEN_ID WHITESPACE_OPT VARIABLE_TYPE_OPT TOKEN_ASSIGN WHITESPACE_OPT EXPRESSION_OR_CALL

VARIABLE_KEYWORD ::= TOKEN_VAL
                | TOKEN_VAR

VARIABLE_TYPE_OPT ::= TOKEN_COLON WHITESPACE_OPT TYPE WHITESPACE_OPT
                | ε

RETURN_STMT ::= TOKEN_RETURN WHITESPACE_OPT RETURN_VALUE_OPT

# RETURN_VALUE_OPT muze byt ε jenom na hranici prikazu

RETURN_VALUE_OPT ::= EXPRESSION_OR_CALL
                | ε

WHILE_STMT ::= TOKEN_WHILE WHITESPACE_OPT CONDITION WHITESPACE_OPT TOKEN_DO WHITESPACE_OPT BLOCK_BODY
# CONDITION bude resit zase precedencni analyzator

# BLOCK_BODY 1 a 2 - then a else vetve, musime zas dodrzovat spravnou hodnotu odsazeni
# ELSE_LINE_START musi mit bud stejnou hodnotu odsazeni jako if nebo neodsazene (v pripade ze if taky neni odsazene)

IF_STMT ::= TOKEN_IF WHITESPACE_OPT CONDITION WHITESPACE_OPT TOKEN_THEN WHITESPACE_OPT BLOCK_BODY ELSE_PART

ELSE_PART ::= ELSE_LINE_START TOKEN_ELSE WHITESPACE_OPT BLOCK_BODY

ELSE_LINE_START ::= TOKEN_INDENTATION
                | TOKEN_NEWLINE