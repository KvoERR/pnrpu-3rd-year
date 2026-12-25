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
%token ALERT LOG MAKE

%token <val> VAL
%token <var> VAR STRING

%type <var> html_stmts html_stmt js_stmts js_stmt js_handler js_op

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
      | 
  | TAG_P VAR '=' VAL
        { sprintf($$, "<p id=\"%s\">%d</p>", $2, $4);
          sprintf(js_head + strlen(js_head), "let %s = %d;\nconst %sEl = document.getElementById('%s');\n",
                $2, $4, $2, $2); }
  | TAG_P VAR
        { sprintf($$, "<p id=\"%s\"></p>", $2);
          sprintf(js_head + strlen(js_head), "const %s = document.getElementById('%s');\n", $2, $2); }
  | TAG_BUTTON VAR '=' STRING
        { sprintf($$, "<button id=\"%s\">%s</button>", $2, $4);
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

js_stmts:
    js_stmt
        { sprintf($$, "%s", $1); }
  | js_stmts js_stmt
        { sprintf($$, "%s\n%s", $1, $2); }
;

js_stmt:
    js_handler
        { sprintf($$, "%s", $1); }
  | js_op
        { sprintf($$, "%s", $1); }
;

js_handler:
    VAR '.' VAR '=' js_op
        {
            if (strcmp($3, "submit") == 0)
                sprintf($$, "%s.addEventListener('submit', (event) => {\n"
                            "event.preventDefault();\n%s\n});", $1, $5);
            else
                sprintf($$, "%s.addEventListener('%s', () => {\n%s\n});",
                        $1, $3, $5);
        }
;

js_op:
    ALERT '(' STRING ')'
        { sprintf($$, "alert(\"%s\");", $3); }
  | MAKE '(' STRING ')'
        { sprintf($$, "const card = document.createElement('div');\n"
                      "card.textContent = \"%s\";\n"
                      "document.body.append(card);", $3); }
  | LOG '(' VAR ')'
        { sprintf($$, "console.log(%s);", $3); }
  | LOG '(' VAL ')'
        { sprintf($$, "console.log(%d);", $3); }
  | VAR '(' STRING ')'
        { sprintf($$, "%s(\"%s\");", $1, $3); }
  | VAR '(' VAR ')'
        {
            if (strcmp($1, "console") == 0)
                sprintf($$, "console.log(%s);", $3);
            else
                sprintf($$, "%s(%s);", $1, $3);
        }
  | VAR '(' ')'
        { sprintf($$, "%s();", $1); }
  | VAR INC
        { sprintf($$, "%s++; %sEl.textContent = %s;", $1, $1, $1); }
  | VAR '=' STRING
        { sprintf($$, "%s.textContent = \"%s\";", $1, $3); }
  | VAR '=' VAL
        { sprintf($$, "%s.textContent = %d;", $1, $3); }
  | IF VAR '<' VAL js_op
        { sprintf($$, "if (%s < %d) {\n%s\n}", $2, $4, $5); }
  | FOR VAR js_op
        { sprintf($$, "for (let i = 0; i < %s; i++) {\n%s\n}", $2, $3); }
  | '(' js_stmts ')'
        { sprintf($$, "%s", $2); }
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
