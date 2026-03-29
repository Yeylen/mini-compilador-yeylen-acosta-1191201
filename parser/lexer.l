%option reentrant
%option bison-bridge
%option bison-locations
%option noyywrap
%option noinput
%option nounput


%option extra-type="ContextoLexico*"

%{
#include <stdlib.h>
#include <string.h>

#include "sintactico/contexto_lexico.h"
#include "sintactico/ast.h"
#include "parser.tab.h"

/* Marca ubicación (YYLTYPE) y avanza línea/columna */
static void marcar_y_avanzar(YYLTYPE* loc, ContextoLexico* st, const char* txt, int len)
{
    if (!loc || !st || !txt || len <= 0) return;

    loc->first_line = st->linea;
    loc->first_column = st->columna;

    int linea = st->linea;
    int col = st->columna;

    for (int i = 0; i < len; i++) {
        char c = txt[i];
        if (c == '\n') {
            linea++;
            col = 1;
        } else {
            col++;
        }
    }

    loc->last_line = linea;
    loc->last_column = col - 1;

    st->linea = linea;
    st->columna = col;
}

#define YY_USER_ACTION marcar_y_avanzar(yylloc, yyextra, yytext, yyleng);
%}

DIG        [0-9]
ID         [a-zA-Z_][a-zA-Z0-9_]*
INT        {DIG}+
EXP        ([eE][+-]?{DIG}+)
FLOAT      ({DIG}+\.{DIG}*|\.{DIG}+){EXP}?

CARACTER   \'([^\\\'\n]|\\.)\'
CADENA     \"([^\\\"\n]|\\.)*\"

%x COMENTARIO_BLOQUE

%%

[ \t\r\n]+                  { /* ignorar */ }
#[^\n]*                      { /* ignorar */ }

"//"[^\n]*                   { /* ignorar */ }

"/*"                         { BEGIN(COMENTARIO_BLOQUE); }
<COMENTARIO_BLOQUE>"*/"      { BEGIN(INITIAL); }
<COMENTARIO_BLOQUE>[^*\n]+   { /* ignorar */ }
<COMENTARIO_BLOQUE>"*"+[^*/] { /* ignorar */ }
<COMENTARIO_BLOQUE>\n+       { /* ignorar */ }

"if"                         { return TOK_IF; }
"else"                       { return TOK_ELSE; }
"while"                      { return TOK_WHILE; }
"for"                        { return TOK_FOR; }
"return"                     { return TOK_RETURN; }
"break"                      { return TOK_BREAK; }
"continue"                   { return TOK_CONTINUE; }

"int"                        { return TOK_INT; }
"float"                      { return TOK_FLOAT; }
"double"                     { return TOK_DOUBLE; }
"char"                       { return TOK_CHAR; }
"void"                       { return TOK_VOID; }

"=="                         { return TOK_IGUAL; }
"!="                         { return TOK_DIF; }
"<="                         { return TOK_MENORIG; }
">="                         { return TOK_MAYORIG; }
"&&"                         { return TOK_Y; }
"||"                         { return TOK_O; }
"++"                         { return TOK_INC; }
"--"                         { return TOK_DEC; }

"="                          { return TOK_ASIG; }
"<"                          { return TOK_MENOR; }
">"                          { return TOK_MAYOR; }
"!"                          { return TOK_NOT; }
"+"                          { return TOK_MAS; }
"-"                          { return TOK_MENOS; }
"*"                          { return TOK_POR; }
"/"                          { return TOK_DIV; }
"%"                          { return TOK_MOD; }

";"                          { return TOK_PYC; }
","                          { return TOK_COMA; }
"("                          { return TOK_PAR_IZQ; }
")"                          { return TOK_PAR_DER; }
"{"                          { return TOK_LLA_IZQ; }
"}"                          { return TOK_LLA_DER; }
"["                          { return TOK_COR_IZQ; }
"]"                          { return TOK_COR_DER; }

{FLOAT}                      { yylval->texto = cadena_dup(yytext); return TOK_LIT_FLOAT; }
{INT}                        { yylval->texto = cadena_dup(yytext); return TOK_LIT_INT; }
{CARACTER}                   { yylval->texto = cadena_dup(yytext); return TOK_LIT_CHAR; }
{CADENA}                     { yylval->texto = cadena_dup(yytext); return TOK_LIT_STRING; }

{ID}                         { yylval->texto = cadena_dup(yytext); return TOK_ID; }

.                            { yylval->texto = cadena_dup(yytext); return TOK_TOKEN_INVALIDO; }

%%
