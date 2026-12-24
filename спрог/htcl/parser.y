%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "parser.tab.h"

int yylex(void);
void yyerror(const char *s);

#define MAX_VARS   200
#define MAX_PARAMS 16
#define MAX_ARGS   16
#define BUF_SIZE   65536

/* 0 - код main, 1 - код функций */
static char code[2][BUF_SIZE];
static int  clen[2];
static int  cbuf = 0;

static char vars[MAX_VARS][64];
static int  nvars = 0;

static char fname[64];
static char pname[MAX_PARAMS][64];
static char ptag[MAX_PARAMS][16];
static int  nparam = 0;

static char argbuf[MAX_ARGS][2048];
static int  nargs = 0;

void usevar(const char *name) {
    for (int i = 0; i < nvars; i++)
        if (strcmp(vars[i], name) == 0) return;
    if (nvars < MAX_VARS) strcpy(vars[nvars++], name);
}

void emit(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(code[cbuf] + clen[cbuf], BUF_SIZE - clen[cbuf], fmt, ap);
    va_end(ap);
    if (n > 0) clen[cbuf] += n;
}

void out_var(const char *name) {
    usevar(name);
    emit("printf(\"<%%s>%%s</%%s>\\n\", v_%s.tag, v_%s.val, v_%s.tag);\n",
         name, name, name);
}

void fun_begin(const char *name) {
    strcpy(fname, name);
    nparam = 0;
    cbuf = 1;
}

void add_param(const char *tag, const char *name) {
    if (nparam < MAX_PARAMS) {
        strcpy(ptag[nparam], tag);
        strcpy(pname[nparam], name);
        nparam++;
    }
}

void fun_header(void) {
    emit("static void hf_%s(", fname);
    if (nparam == 0) emit("void");
    for (int i = 0; i < nparam; i++) {
        if (i) emit(", ");
        emit("V v_%s", pname[i]);
    }
    emit(") {\n");
    for (int i = 0; i < nparam; i++)
        emit("v_%s.tag = \"%s\";\n", pname[i], ptag[i]);
}

void fun_end(void) {
    emit("}\n\n");
    cbuf = 0;
}

void emit_call(const char *name) {
    emit("hf_%s(", name);
    for (int i = 0; i < nargs; i++) {
        if (i) emit(", ");
        emit("%s", argbuf[i]);
    }
    emit(");\n");
    nargs = 0;
}

void save_file(void) {
    FILE *f = fopen("out.c", "w");
    if (!f) {
        fprintf(stderr, "Cannot create out.c\n");
        return;
    }
    fprintf(f, "#include <stdio.h>\n#include <string.h>\n#include <stdlib.h>\n");
    fprintf(f, "typedef struct { const char *tag; const char *val; } V;\n");
    fprintf(f, "static V mkval(const char *s) { V r = {\"span\", s}; return r; }\n");
    for (int i = 0; i < nvars; i++)
        fprintf(f, "V v_%s = {\"span\", \"\"};\n", vars[i]);
    fputs(code[1], f);
    fprintf(f, "int main(void) {\n");
    fprintf(f, "printf(\"<!DOCTYPE html>\\n<html>\\n<head>\\n<meta charset=\\\"UTF-8\\\">\\n<title>Generated</title>\\n</head>\\n<body>\\n\");\n");
    fputs(code[0], f);
    fprintf(f, "printf(\"</body>\\n</html>\\n\");\nreturn 0;\n}\n");
    fclose(f);
}
%}

%union {
    int  val;
    char var[2048];
}

%token <val> TOK_NUMBER
%token <var> TOK_IDENT TOK_STRING
%token TOK_IF TOK_ELSE TOK_GEN TOK_FUNC
%token TOK_GT TOK_LT TOK_GTE TOK_LTE TOK_EQ TOK_NEQ
%token TOK_P TOK_H1 TOK_QUA TOK_MAKE TOK_ASSIGN

%precedence TOK_IDENT TOK_IF TOK_GEN TOK_P TOK_H1 TOK_QUA TOK_MAKE
%precedence IF_END

%type <var> fcond

%expect 2

%%

input:
    /* пусто */
  | input line
;

line:
    '\n'
  | stmt '\n'
;

stmt:
      assign
    | TOK_MAKE name_list
    | TOK_IF fcond ','
      { emit("if (%s) {\n", $2); }
      fblock ',' TOK_ELSE
      { emit("} else {\n"); }
      fblock
      { emit("}\n"); }
    | TOK_GEN TOK_NUMBER TOK_MAKE
      { emit("for (int _i = 0; _i < %d; _i++) {\n", $2); }
      name_list
      { emit("}\n"); }
    | TOK_FUNC TOK_IDENT
      { fun_begin($2); }
      '(' param_list ')' ','
      { fun_header(); }
      func_body
      { fun_end(); }
    | TOK_IDENT '(' { nargs = 0; } arg_list ')'
      { emit_call($1); }
    | TOK_IDENT
      { emit("hf_%s();\n", $1); }
;

assign:
      TOK_H1 TOK_IDENT TOK_ASSIGN TOK_STRING
      { usevar($2);
        emit("v_%s.tag = \"h1\"; v_%s.val = \"%s\";\n", $2, $2, $4); }
    | TOK_P TOK_IDENT TOK_ASSIGN TOK_STRING
      { usevar($2);
        emit("v_%s.tag = \"p\"; v_%s.val = \"%s\";\n", $2, $2, $4); }
    | TOK_QUA TOK_IDENT TOK_ASSIGN TOK_NUMBER
      { usevar($2);
        emit("v_%s.tag = \"qua\"; v_%s.val = \"%d\";\n", $2, $2, $4); }
    | TOK_IDENT TOK_ASSIGN TOK_STRING
      { usevar($1);
        emit("v_%s.val = \"%s\";\n", $1, $3); }
;

name_list:
      name_item
    | name_list name_item
;

name_item:
      TOK_IDENT
      { out_var($1); }
    | '['
      { emit("printf(\"<div>\\n\");\n"); }
    | ']'
      { emit("printf(\"</div>\\n\");\n"); }
;

param_list:
      /* пусто */
    | params
;

params:
      param
    | params ',' param
;

param:
      TOK_P TOK_IDENT  { add_param("p",  $2); }
    | TOK_H1 TOK_IDENT { add_param("h1", $2); }
    | TOK_QUA TOK_IDENT { add_param("qua", $2); }
;

arg_list:
      /* пусто */
    | args
;

args:
      arg
    | args ',' arg
;

arg:
      TOK_STRING
      { if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "mkval(\"%s\")", $1); }
    | TOK_NUMBER
      { if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "mkval(\"%d\")", $1); }
    | TOK_IDENT
      { usevar($1);
        if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "v_%s", $1); }
;

fcond:
      TOK_IDENT TOK_GT  TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) > %d",  $1, $3); }
    | TOK_IDENT TOK_LT  TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) < %d",  $1, $3); }
    | TOK_IDENT TOK_GTE TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) >= %d", $1, $3); }
    | TOK_IDENT TOK_LTE TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) <= %d", $1, $3); }
    | TOK_IDENT TOK_EQ  TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) == %d", $1, $3); }
    | TOK_IDENT TOK_NEQ TOK_NUMBER { usevar($1); sprintf($$, "atoi(v_%s.val) != %d", $1, $3); }
    | TOK_IDENT TOK_GT  TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") > 0",  $1, $3); }
    | TOK_IDENT TOK_LT  TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") < 0",  $1, $3); }
    | TOK_IDENT TOK_GTE TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") >= 0", $1, $3); }
    | TOK_IDENT TOK_LTE TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") <= 0", $1, $3); }
    | TOK_IDENT TOK_EQ  TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") == 0", $1, $3); }
    | TOK_IDENT TOK_NEQ TOK_STRING { usevar($1); sprintf($$, "strcmp(v_%s.val, \"%s\") != 0", $1, $3); }
;

func_body:
      fblock
;

fblock:
      fblock_stmt
    | fblock fblock_stmt
;

fblock_stmt:
      assign
    | TOK_IF fcond ','
      { emit("if (%s) {\n", $2); }
      fblock ',' TOK_ELSE
      { emit("} else {\n"); }
      fblock %prec IF_END
      { emit("}\n"); }
    | TOK_MAKE name_list
    | TOK_GEN TOK_NUMBER TOK_MAKE
      { emit("for (int _i = 0; _i < %d; _i++) {\n", $2); }
      name_list
      { emit("}\n"); }
;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}

int main(void) {
    if (yyparse() == 0) {
        save_file();
        printf("compiled to out.c\n");
    }
    return 0;
}
