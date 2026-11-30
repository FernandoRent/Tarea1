/* ============================================================
   babyduck.l  -  Scanner
   Lee el archivo letra por letra y lo parte en tokens.
   Cada "return" le entrega un token al parser (babyduck.y).
   ============================================================ */

%option noyywrap
%option nounput
%option noinput
%option yylineno

%{
#include <iostream>
#include <cstring>
#include "parser.hpp"          // aqui estan los nombres de los tokens (%token del .y)
int errores_lexicos = 0;
%}

%%

[ \t\r\n]+          { /* espacios y saltos de linea no generan token */ }

 /* --- Palabras reservadas: van ANTES de la regla de ID --- */
"program"           { return PROGRAM; }
"main"              { return MAIN; }
"end"               { return END; }
"var"               { return VAR; }
"int"               { return INT; }
"float"             { return FLOAT; }
"void"              { return VOID; }
"if"                { return IF; }
"else"              { return ELSE; }
"while"             { return WHILE; }
"do"                { return DO; }
"print"             { return PRINT; }
"read"              { return READ; }
"return"            { return RETURN; }

 /* --- Operadores de 2 letras: necesitan nombre propio --- */
"!="                { return NE; }

 /* --- Constantes e identificadores: el texto viaja al parser en yylval --- */
[0-9]+\.[0-9]+          { yylval.texto = strdup(yytext); return CTE_FLOAT; }
[0-9]+                  { yylval.texto = strdup(yytext); return CTE_INT; }
\"[^\"\n]\"             { yylval.texto = strdup(yytext); return CTE_STRING; }
[A-Za-z][A-Za-z0-9_]*   { yylval.texto = strdup(yytext); return ID; }

 /* --- Signos de 1 letra: el token es el mismo caracter (en el .y van como ';') --- */
[-+*/=<>;,:(){}\[\]]    { return yytext[0]; }

 /* --- Cualquier otra cosa es error --- */
.                   { errores_lexicos++;
                      std::cerr << "Caracter invalido '" << yytext
                                << "' en linea " << yylineno << "\n"; }

%%
