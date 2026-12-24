%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"
%}
%option noyywrap
%option yylineno
%%
[ \t\r]+        { }
\n              { return '\n'; }
"p"             { return TOK_P; }
"h1"            { return TOK_H1; }
"qua"           { return TOK_QUA; }
"make"          { return TOK_MAKE; }
"gen"           { return TOK_GEN; }
"if"            { return TOK_IF; }
"else"          { return TOK_ELSE; }
"rule"          { return TOK_FUNC; }
[a-zA-Z_][a-zA-Z0-9_]* {
                    strcpy(yylval.var, yytext);
                    return TOK_IDENT;
                }
\"[^\"\n]*\"    {
                    memcpy(yylval.var, yytext + 1, yyleng - 2);
                    yylval.var[yyleng - 2] = '\0';
                    return TOK_STRING;
                }
[0-9]+          {
                    yylval.val = atoi(yytext);
                    return TOK_NUMBER;
                }
">="            { return TOK_GTE; }
"<="            { return TOK_LTE; }
"=="            { return TOK_EQ; }
"!="            { return TOK_NEQ; }
">"             { return TOK_GT; }
"<"             { return TOK_LT; }
"="             { return TOK_ASSIGN; }
","             { return ','; }
"("             { return '('; }
")"             { return ')'; }
"["             { return '['; }
"]"             { return ']'; }
.               { fprintf(stderr, "Lexer error: %s\n", yytext); }
%%
