%option reentrant
%option noyywrap
%option nodefault
%option prefix="alx"
%option extra-type="EstadoLexer*"

%{
#include "core/estado_lexer.h"
#include "core/tokens.h"
#include "core/resultado_lexico.h"

static void avanzar_por_texto(EstadoLexer* st, const char* txt, int len)
{
    for (int i = 0; i < len; i++) {
        if (txt[i] == '\n') {
            st->linea++;
            st->columna = 1;
        } else {
            st->columna++;
        }
    }
}

static void registrar_token_simple(EstadoLexer* st, TipoToken tipo, const char* lex, int len)
{
    int linea_inicio = st->linea;
    int columna_inicio = st->columna;

    (void)resultado_lexico_agregar_token(st->resultado, tipo, lex, len, linea_inicio, columna_inicio);
    st->columna += len;
}

static void registrar_token_multilinea(EstadoLexer* st, TipoToken tipo, const char* lex, int len)
{
    int linea_inicio = st->linea;
    int columna_inicio = st->columna;

    (void)resultado_lexico_agregar_token(st->resultado, tipo, lex, len, linea_inicio, columna_inicio);
    avanzar_por_texto(st, lex, len);
}

static void registrar_error(EstadoLexer* st, const char* lex, int len)
{
    int linea_inicio = st->linea;
    int columna_inicio = st->columna;

    (void)resultado_lexico_agregar_error(st->resultado, "Símbolo no reconocido", lex, linea_inicio, columna_inicio);
    (void)resultado_lexico_agregar_token(st->resultado, TK_ERROR, lex, len, linea_inicio, columna_inicio);

    st->columna += len;
}
%}

/* ===== MACROS ===== */
NUEVA_LINEA          (\r\n|\r|\n)
ESPACIO              [ \t]+

ID                   [A-Za-z_][A-Za-z0-9_]*
HEX                  0[xX][0-9A-Fa-f]+
DECIMAL              ([0-9]*\.[0-9]+)|([0-9]+\.[0-9]*)
ENTERO               [0-9]+

CADENA               \"([^\\\n]|\\.)*\"
CARACTER             \'([^\\\n]|\\.)\'

COMENTARIO_LINEA     \/\/[^\r\n]*
COMENTARIO_BLOQUE    \/\*([^*]|\*+[^*/])*\*+\/

PALRES               ("if"|"else"|"for"|"while"|"do"|"switch"|"case"|"break"|"continue"|"return"|"int"|"float"|"double"|"char"|"void"|"struct"|"typedef"|"const"|"static"|"enum"|"sizeof")

OP_MULTI             (">>="|"<<="|"+="|"-="|"*="|"/="|"%="|"=="|"!="|"<="|">="|"&&"|"||"|"++"|"--"|"<<"|">>")
OP_SIMPLE            ("+"|"-"|"*"|"/"|"%"|"="|"<"|">"|"!"|"&"|"|"|"^"|"~")

SEP                  (";"|","|"."|":"|"?"|"("|")"|"{"|"}"|"["|"]")

%%

{ESPACIO}            { yyextra->columna += yyleng; }

{NUEVA_LINEA}        {
                        /* Si viene \r\n, yyleng será 2, pero cuenta como 1 salto */
                        yyextra->linea++;
                        yyextra->columna = 1;
                     }

{COMENTARIO_LINEA}   { registrar_token_simple(yyextra, TK_COMENTARIO, yytext, yyleng); return TK_COMENTARIO; }
{COMENTARIO_BLOQUE}  { registrar_token_multilinea(yyextra, TK_COMENTARIO, yytext, yyleng); return TK_COMENTARIO; }

{PALRES}             { registrar_token_simple(yyextra, TK_PALABRA_RESERVADA, yytext, yyleng); return TK_PALABRA_RESERVADA; }

{HEX}                { registrar_token_simple(yyextra, TK_HEX, yytext, yyleng); return TK_HEX; }
{DECIMAL}            { registrar_token_simple(yyextra, TK_DECIMAL, yytext, yyleng); return TK_DECIMAL; }
{ENTERO}             { registrar_token_simple(yyextra, TK_ENTERO, yytext, yyleng); return TK_ENTERO; }

{CADENA}             { registrar_token_simple(yyextra, TK_CADENA, yytext, yyleng); return TK_CADENA; }
{CARACTER}           { registrar_token_simple(yyextra, TK_CARACTER, yytext, yyleng); return TK_CARACTER; }

{ID}                 { registrar_token_simple(yyextra, TK_IDENTIFICADOR, yytext, yyleng); return TK_IDENTIFICADOR; }

{OP_MULTI}           { registrar_token_simple(yyextra, TK_OPERADOR, yytext, yyleng); return TK_OPERADOR; }
{OP_SIMPLE}          { registrar_token_simple(yyextra, TK_OPERADOR, yytext, yyleng); return TK_OPERADOR; }

{SEP}                { registrar_token_simple(yyextra, TK_SEPARADOR, yytext, yyleng); return TK_SEPARADOR; }

.                    { registrar_error(yyextra, yytext, yyleng); return TK_ERROR; }

%%
