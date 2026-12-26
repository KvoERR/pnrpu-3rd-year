%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vw_y.h"

void yyerror(const char *s);
int yylex(void);

/* JS-пролог: объявления переменных и ссылок на элементы по id */
static char js_head[2048];
%}
%union {
    int  val;
    char var[2048];
}

%token SECTION_HTML SECTION_JS
%token TAG_H1 TAG_P TAG_BUTTON TAG_FORM TAG_LABEL TAG_INPUT
%token IF FOR INC
%token ALERT LOG MAKE TEXT
%token RULE ANS ELSE
%token EQ "=="
%token NE "!="
%token GE ">="
%token LE "<="

%token <val> VAL
%token <var> VAR STRING

%type <var> html_stmts html_stmt tag js_stmts js_stmt js_ops js_op compar arith params

%left '+' '-'
%left '*' '/'

%%
prog:
    VAR SECTION_HTML '(' html_stmts ')' SECTION_JS '(' js_stmts ')'
    {
        printf("<!DOCTYPE html>\n<html><head><meta charset=\"UTF-8\">"
               "<title>%s</title></head>\n<body>\n%s\n<script>\n%s%s\n"
               "</script>\n</body></html>\n",
               $1, $4, js_head, $8);
    }
;

html_stmts:
    html_stmt
        { sprintf($$, "%s", $1); }
  | html_stmts html_stmt
        { sprintf($$, "%s\n%s", $1, $2); }
;

html_stmt:
      tag VAR '=' STRING
            { sprintf($$, "<%s id=\"%s\">%s</%s>", $1, $2, $4, $1);
            sprintf(js_head + strlen(js_head), "const %s = document.getElementById('%s');\n", $2, $2); }
      | tag VAR '=' VAL
            { sprintf($$, "<%s id=\"%s\">%d</%s>", $1, $2, $4, $1);
            sprintf(js_head + strlen(js_head), "let %s = %d;\nconst %sEl = document.getElementById('%s');\n",
                  $2, $4, $2, $2); }
      | tag VAR
            { sprintf($$, "<%s id=\"%s\"></%s>", $1, $2, $1);
            sprintf(js_head + strlen(js_head), "const %s = document.getElementById('%s');\n", $2, $2); }
      | TAG_LABEL VAR '=' STRING
            { sprintf($$, "<label for=\"%s\">%s</label>", $2, $4); }
      | TAG_INPUT VAR
            { sprintf($$, "<input id=\"%s\"/>", $2);
            sprintf(js_head + strlen(js_head), "const %s = document.getElementById('%s');\n", $2, $2); }
      | TAG_FORM VAR '(' html_stmts ')'
            { sprintf($$, "<form id=\"%s\">\n%s\n</form>", $2, $4);
            sprintf(js_head + strlen(js_head), "const %s = document.getElementById('%s');\n", $2, $2); }
;

tag:
      TAG_H1 {sprintf($$, "h1");}
    | TAG_P {sprintf($$, "p");}
    | TAG_BUTTON {sprintf($$, "button");}
;

js_stmts:
    js_stmt
        { sprintf($$, "%s", $1); }
  | js_stmts js_stmt
        { sprintf($$, "%s\n%s", $1, $2); }
;

js_stmt:
      RULE VAR '(' params ')' '=' '(' js_stmts ')'
            { sprintf($$, "function %s(%s) {\n%s\n}", $2, $4, $8); }
      | VAR '.' VAR '=' '(' js_stmts ')'
            {
                if (strcmp($3, "submit") == 0)
                    sprintf($$, "%s.addEventListener('submit', (event) => {\n"
                                "event.preventDefault();\n%s\n});",
                            $1, $6);
                else
                    sprintf($$, "%s.addEventListener('%s', () => {\n%s\n});",
                            $1, $3, $6);
            }
      | ALERT '(' STRING ')'
            { sprintf($$, "alert(\"%s\");", $3); }
      | ANS '(' STRING ')'
            { sprintf($$, "return \"%s\";", $3); }
      | ANS '(' arith ')'
            { sprintf($$, "return %s;", $3); }
      | VAR '(' ')'
            { sprintf($$, "%s();", $1); }
      | VAR '(' STRING ')'
            { sprintf($$, "%s(\"%s\");", $1, $3); }
      | VAR '(' arith ')'
            { sprintf($$, "%s(%s);", $1, $3); }
      | MAKE '(' STRING ')'
            { sprintf($$, "const make = document.createElement('div');\n"
                        "make.textContent = \"%s\";\n"
                        "document.body.append(make);", $3); }
      | LOG '(' arith ')'
            { sprintf($$, "console.log(%s);", $3); }
      | VAR INC
            { sprintf($$, "%s++; %sEl.textContent = %s;", $1, $1, $1); }
      | VAR '=' arith
            { sprintf($$, "%s = %s; %sEl.textContent = %s;", $1, $3, $1, $1); }
      | VAR '.' TEXT '=' STRING
            { sprintf($$, "%s.textContent = \"%s\";", $1, $5); }
      | VAR '.' TEXT '=' arith
            { sprintf($$, "%s.textContent = %s;", $1, $5); }
      | FOR VAR '(' js_stmts ')'
            { sprintf($$, "for (let i = 0; i < %s; i++) {\n%s\n}", $2, $4); }
      | IF arith compar arith '(' js_stmts ')' ELSE '(' js_stmts ')'
            { sprintf($$, "if (%s %s %s) {\n%s\n} else {\n%s\n}",
                        $2, $3, $4, $6, $10); }
      | IF arith compar arith '(' js_stmts ')'
            { sprintf($$, "if (%s %s %s) {\n%s\n}", $2, $3, $4, $6); }
;

params:
      VAR
        { sprintf($$, "%s", $1); }
    | params ',' VAR
        { sprintf($$, "%s, %s", $1, $3); }
;

compar:
      "==" { sprintf($$, "=="); }
    | "!=" { sprintf($$, "!="); }
    | ">=" { sprintf($$, ">="); }
    | "<=" { sprintf($$, "<="); }
    | '>'  { sprintf($$, ">"); }
    | '<'  { sprintf($$, "<"); }
;

arith:
      VAL
        { sprintf($$, "%d", $1); }
    | VAR
        { sprintf($$, "%s", $1); }
    | arith '+' arith
        { sprintf($$, "(%s + %s)", $1, $3); }
    | arith '-' arith
        { sprintf($$, "(%s - %s)", $1, $3); }
    | arith '*' arith
        { sprintf($$, "(%s * %s)", $1, $3); }
    | arith '/' arith
        { sprintf($$, "(%s / %s)", $1, $3); }
;
%%

void yyerror(const char *s)
{
    fprintf(stderr, "err:%s\n", s);
}

int main(void)
{
    return yyparse();
}
