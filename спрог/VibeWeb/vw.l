%{
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "vw_y.h"
%}
%option noyywrap noinput nounput
ID  ([a-zA-Z_]|[\xD0\xD1][\x80-\xBF])([a-zA-Z0-9_]|[\xD0\xD1][\x80-\xBF])*
digit [0-9]
%%

"HTML"       { return SECTION_HTML; }
"JS"         { return SECTION_JS; }
"h1"         { return TAG_H1; }
"p"          { return TAG_P; }
"button"     { return TAG_BUTTON; }
"form"       { return TAG_FORM; }
"label"      { return TAG_LABEL; }
"input"      { return TAG_INPUT; }

"alert"      { return ALERT; }

"log"        { return LOG; }
"make"       { return MAKE; }
"text"       { return TEXT; }
"rule"       { return RULE; }
"ans"        { return ANS; }
"else"       { return ELSE; }
"if"         { return IF; }
"for"        { return FOR; }

\"[^"\n]*\"  { snprintf(yylval.var, sizeof(yylval.var), "%.*s",
                        (int)yyleng - 2, yytext + 1);
               return STRING; }

{digit}+       { yylval.val = atoi(yytext); return VAL; }
{ID}  { snprintf(yylval.var, sizeof(yylval.var), "%s", yytext);
        return VAR; }

"++"         { return INC; }
"=="         { return EQ; }
"!="         { return NE; }
">="         { return GE; }
"<="         { return LE; }
">"          { return '>'; }
"<"          { return '<'; }
"="          { return '='; }
"+"          { return '+'; }
"-"          { return '-'; }
"*"          { return '*'; }
"/"          { return '/'; }
"("          { return '('; }
")"          { return ')'; }
"."          { return '.'; }

[ \t\r\n]+   { /* пропускаем */ }
.            { return (unsigned char)yytext[0]; }
%%