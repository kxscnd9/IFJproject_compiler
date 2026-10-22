
file    grammar.md
author  Petr Kolar <xkolarp00>
date    Created : 22.10.2026
        Last modified : 22.10.2026
brief   grammar rules specification
----------------------------------

PROGRAM ::= PROLOGUE FUNCTION_DEFINITIONS

# dodelat - ukonceni logickeho radku za prologem - lexer to zatim nedela, nevim pojmenovani tokenu nebo tak, --nejaky_konec-- zatim znaci bud newline znak nebo potencialni eof

PROLOGUE ::= TOKEN_IMPORT TOKEN_ID("ifj26") TOKEN_DOT TOKEN_MULTIPLY --nejaky_konec--

FUNCTION_DEFINITIONS ::= FUNCTION_DEF FUNCTION_DEFINITIONS
            | ε

FUNCTION_DEF ::= MAIN_ANNOTATION_OPT FUNCTION_HEADER FUNCTION_BODY

# taky dodelat, @main muze byt na stejnem radku jako def nebo na samostatnym predchazejicim radku

MAIN_ANNOTATION_OPT ::= TOKEN_AT TOKEN_ID("main") --newline_optional--
            | ε

FUNCTION_HEADER ::= TOKEN_DEF TOKEN_ID TOKEN_OPEN_BRACKET PARAMETERS_OPT TOKEN_CLOSE_BRACKET RETURN_TYPE_OPT TOKEN_ASSIGN

RETURN_TYPE_OPT ::= TOKEN_COLON TYPE
            | ε

TYPE ::= TOKEN_INT
        | TOKEN_DOUBLE
        | TOKEN_STRING
        | TOKEN_UNIT

# uvnitr zavorek - fyzicke odradkovani neukoncuje logicky radek, dodelat kontrolu odsazeni pokracujicich radku

PARAMETERS_OPT ::= PARAMETER MORE_PARAMETERS
            | ε

PARAMETER ::= TOKEN_ID TOKEN_COLON TYPE

# dodelat - doplnit koncovou carku, povoleny pouze pri fyzickym odradkovani mezi carkou a koncem zavorky

MORE_PARAMETERS ::= TOKEN_COMMA PARAMETER MORE_PARAMETERS
            | ε

FUNCTION_BODY ::= EXPRESSION --konec_oneline_tela--
            | FUNCTION_CALL --konec_oneline_tela--
            | --konec_radku-- BLOCK

FUNCTION_CALL ::= TOKEN_ID TOKEN_OPEN_BRACKET ARGUMENTS_OPT TOKEN_CLOSE_BRACKET

ARGUMENTS_OPT ::= TERM MORE_ARGUMENTS
            | ε

# dodelat - uplne 1:1 stejnej pripad co MORE_PARAMETERS

MORE_ARGUMENTS ::= TOKEN_COMMA TERM MORE_ARGUMENTS
            | ε

TERM :== TOKEN_ID
        | LITERAL

# dodelam potom


