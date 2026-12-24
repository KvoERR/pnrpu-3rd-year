%{
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "vw_y.h"

void yyerror(const char *s);
int yylex(void);

/* JS-пролог: объявления переменных и ссылок на элементы по id */
static char js_head[2048];

static void headf(const char *fmt, ...)
{
    size_t len = strlen(js_head);
    va_list ap;
    if (len >= sizeof(js_head) - 1)
        return;
    va_start(ap, fmt);
    vsnprintf(js_head + len, sizeof(js_head) - len, fmt, ap);
    va_end(ap);
}

/* Безопасная запись в буфер yyval.var (без переполнения) */
static void outf(char *dst, size_t size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(dst, size, fmt, ap);
    va_end(ap);
}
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
        { outf($$, sizeof($$), "%s", $1); }
  | html_stmts html_stmt
        { outf($$, sizeof($$), "%s\n%s", $1, $2); }
;

html_stmt:
    TAG_H1 VAR '=' STRING
        { outf($$, sizeof($$), "<h1 id=\"%s\">%s</h1>", $2, $4);
          headf("const %s = document.getElementById('%s');\n", $2, $2); }
  | TAG_P VAR '=' VAL
        { outf($$, sizeof($$), "<p id=\"%s\">%d</p>", $2, $4);
          headf("let %s = %d;\nconst %sEl = document.getElementById('%s');\n",
                $2, $4, $2, $2); }
  | TAG_P VAR
        { outf($$, sizeof($$), "<p id=\"%s\"></p>", $2);
          headf("const %s = document.getElementById('%s');\n", $2, $2); }
  | TAG_BUTTON VAR '=' STRING
        { outf($$, sizeof($$), "<button id=\"%s\">%s</button>", $2, $4);
          headf("const %s = document.getElementById('%s');\n", $2, $2); }
  | TAG_LABEL VAR '=' STRING
        { outf($$, sizeof($$), "<label for=\"%s\">%s</label>", $2, $4); }
  | TAG_INPUT VAR
        { outf($$, sizeof($$), "<input id=\"%s\"/>", $2);
          headf("const %s = document.getElementById('%s');\n", $2, $2); }
  | TAG_FORM VAR '(' html_stmts ')'
        { outf($$, sizeof($$), "<form id=\"%s\">\n%s\n</form>", $2, $4);
          headf("const %s = document.getElementById('%s');\n", $2, $2); }
;

js_stmts:
    js_stmt
        { outf($$, sizeof($$), "%s", $1); }
  | js_stmts js_stmt
        { outf($$, sizeof($$), "%s\n%s", $1, $2); }
;

js_stmt:
    js_handler
        { outf($$, sizeof($$), "%s", $1); }
  | js_op
        { outf($$, sizeof($$), "%s", $1); }
;

js_handler:
    VAR '.' VAR '=' js_op
        {
            if (strcmp($3, "submit") == 0)
                outf($$, sizeof($$), "%s.addEventListener('submit', (event) => {\n"
                            "event.preventDefault();\n%s\n});", $1, $5);
            else
                outf($$, sizeof($$), "%s.addEventListener('%s', () => {\n%s\n});",
                        $1, $3, $5);
        }
;

js_op:
    ALERT '(' STRING ')'
        { outf($$, sizeof($$), "alert(\"%s\");", $3); }
  | MAKE '(' STRING ')'
        { outf($$, sizeof($$), "const card = document.createElement('div');\n"
                      "card.textContent = \"%s\";\n"
                      "document.body.append(card);", $3); }
  | LOG '(' VAR ')'
        { outf($$, sizeof($$), "console.log(%s);", $3); }
  | LOG '(' VAL ')'
        { outf($$, sizeof($$), "console.log(%d);", $3); }
  | VAR '(' STRING ')'
        { outf($$, sizeof($$), "%s(\"%s\");", $1, $3); }
  | VAR '(' VAR ')'
        {
            if (strcmp($1, "console") == 0)
                outf($$, sizeof($$), "console.log(%s);", $3);
            else
                outf($$, sizeof($$), "%s(%s);", $1, $3);
        }
  | VAR '(' ')'
        { outf($$, sizeof($$), "%s();", $1); }
  | VAR INC
        { outf($$, sizeof($$), "%s++; %sEl.textContent = %s;", $1, $1, $1); }
  | VAR '=' STRING
        { outf($$, sizeof($$), "%s.textContent = \"%s\";", $1, $3); }
  | VAR '=' VAL
        { outf($$, sizeof($$), "%s.textContent = %d;", $1, $3); }
  | IF VAR '<' VAL js_op
        { outf($$, sizeof($$), "if (%s < %d) {\n%s\n}", $2, $4, $5); }
  | FOR VAR js_op
        { outf($$, sizeof($$), "for (let i = 0; i < %s; i++) {\n%s\n}", $2, $3); }
  | '(' js_stmts ')'
        { outf($$, sizeof($$), "%s", $2); }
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
