%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "parser.tab.h"

int yylex(void);
void yyerror(const char *s);

#define MAX_VARS 100
#define OUT_SIZE 100000

typedef struct {
    char *tag;
    char *name;
    char *value;
} sym_entry;

sym_entry sym_table[MAX_VARS];
int sym_count = 0;

int in_gen = 0;   /* 1 — внутри тела gen: накапливаем в gen_items */

char output[OUT_SIZE];
int out_pos = 0;

/* Записать в буфер */
void emit(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    out_pos += vsnprintf(output + out_pos, OUT_SIZE - out_pos, fmt, args);
    va_end(args);
}

sym_entry *sym_find_by_name(const char *name) {
    for (int i = 0; i < sym_count; i++) {
        if (strcmp(sym_table[i].name, name) == 0)
            return &sym_table[i];
    }
    return NULL;
}

void sym_set(const char *tag, const char *name, const char *value) {
    for (int i = 0; i < sym_count; i++) {
        if (strcmp(sym_table[i].name, name) == 0) {
            free(sym_table[i].value);
            sym_table[i].value = strdup(value);
            if (tag && strcmp(tag, "") != 0) {
                free(sym_table[i].tag);
                sym_table[i].tag = strdup(tag);
            }
            return;
        }
    }

    if (sym_count >= MAX_VARS) {
        fprintf(stderr, "Too many variables\n");
        return;
    }

    sym_table[sym_count].tag   = strdup(tag && tag[0] ? tag : "span");
    sym_table[sym_count].name  = strdup(name);
    sym_table[sym_count].value = strdup(value);
    sym_count++;
}

int get_num_value(const char *name) {
    sym_entry *e = sym_find_by_name(name);
    if (e) return atoi(e->value);
    return 0;
}

/* --- Цикл gen: тело вывода накапливается и повторяется N раз --- */
typedef struct {
    int   kind;   /* 0 = переменная, 1 = открыть div, 2 = закрыть div */
    char *name;   /* имя переменной для kind 0 */
} gen_item;

#define MAX_ITEMS 200
gen_item gen_items[MAX_ITEMS];
int gen_items_count = 0;

void emit_item(const gen_item *it) {
    if (it->kind == 1) { emit("<div>\n"); return; }
    if (it->kind == 2) { emit("</div>\n"); return; }
    sym_entry *e = sym_find_by_name(it->name);
    if (e) {
        emit("<%s>%s</%s>\n", e->tag, e->value, e->tag);
    } else {
        fprintf(stderr, "Variable not found: %s\n", it->name);
    }
}

void emit_items(void) {
    for (int i = 0; i < gen_items_count; i++)
        emit_item(&gen_items[i]);
}

void gen_push_var(const char *name) {
    gen_items[gen_items_count].kind = 0;
    gen_items[gen_items_count].name = strdup(name);
    gen_items_count++;
}

void gen_push_div(int kind) {
    gen_items[gen_items_count].kind = kind;
    gen_items[gen_items_count].name = NULL;
    gen_items_count++;
}

/* --- Пользовательские функции (rule) --- */
#define MAX_FUNCS  50
#define MAX_PARAMS 16

typedef struct {
    char *tag;
    char *name;
} param_entry;

typedef struct {
    char *tag;
    char *name;
    char *value;
} assign_t;

typedef struct func_stmt func_stmt;

struct func_stmt {
    int kind;                  /* 0 - присваивание, 1 - if, 2 - make, 3 - gen */
    assign_t asg;              /* kind 0 */
    char *cond_name;           /* kind 1: имя переменной условия */
    int   cond_op;             /* kind 1: код операции сравнения */
    int   cond_num;            /* kind 1: константа */
    char *cond_str;            /* kind 1: строка для сравнения (NULL - число) */
    func_stmt *then_list;      /* kind 1: список операторов ветви then */
    func_stmt *else_list;      /* kind 1: список операторов ветви else */
    gen_item items[MAX_ITEMS]; /* kind 2, 3: список вывода */
    int item_count;
    int gen_n;                 /* kind 3 */
    func_stmt *next;
};

typedef struct {
    char *name;
    param_entry params[MAX_PARAMS];
    int param_count;
    gen_item body[MAX_ITEMS];
    int body_count;
    func_stmt *stmts;
    func_stmt *last_stmt;
} func_entry;

func_entry func_table[MAX_FUNCS];
int func_count = 0;

func_entry *cur_func = NULL;

/* Текущий накапливаемый список операторов (тело функции или ветка if) */
func_stmt *cap_head = NULL;
func_stmt *cap_tail = NULL;

/* Буфер элементов вывода для текущего make/gen */
gen_item cur_items[MAX_ITEMS];
int cur_items_count = 0;

func_entry *func_find(const char *name) {
    for (int i = 0; i < func_count; i++) {
        if (strcmp(func_table[i].name, name) == 0)
            return &func_table[i];
    }
    return NULL;
}

void func_begin(const char *name) {
    if (func_count >= MAX_FUNCS) {
        fprintf(stderr, "Too many functions\n");
        cur_func = NULL;
        return;
    }
    cur_func = &func_table[func_count++];
    cur_func->name = strdup(name);
    cur_func->param_count = 0;
    cur_func->body_count = 0;
    cur_func->stmts = NULL;
    cur_func->last_stmt = NULL;
    cap_head = NULL;
    cap_tail = NULL;
    cur_items_count = 0;
}

void func_add_param(const char *tag, const char *name) {
    if (!cur_func || cur_func->param_count >= MAX_PARAMS) return;
    cur_func->params[cur_func->param_count].tag = strdup(tag);
    cur_func->params[cur_func->param_count].name = strdup(name);
    cur_func->param_count++;
}

void func_body_var(const char *name) {
    if (cur_items_count >= MAX_ITEMS) return;
    cur_items[cur_items_count].kind = 0;
    cur_items[cur_items_count].name = strdup(name);
    cur_items_count++;
}

void func_body_div(int kind) {
    if (cur_items_count >= MAX_ITEMS) return;
    cur_items[cur_items_count].kind = kind;
    cur_items[cur_items_count].name = NULL;
    cur_items_count++;
}

void func_end(void) {
    if (cur_func) {
        cur_func->stmts = cap_head;
        cur_func->last_stmt = cap_tail;
    }
    cap_head = NULL;
    cap_tail = NULL;
    cur_func = NULL;
}

/* --- Операторы тела функции и ветвей if --- */
func_stmt *func_new_stmt(int kind) {
    func_stmt *s = calloc(1, sizeof(func_stmt));
    if (!s) return NULL;
    s->kind = kind;
    if (cap_tail) cap_tail->next = s;
    else cap_head = s;
    cap_tail = s;
    return s;
}

void func_add_assign(const char *tag, const char *name, const char *value) {
    func_stmt *s = func_new_stmt(0);
    if (!s) return;
    s->asg.tag = strdup(tag);
    s->asg.name = strdup(name);
    s->asg.value = strdup(value);
}

void func_add_make(int times) {
    func_stmt *s = func_new_stmt(times == 1 ? 2 : 3);
    if (s) {
        s->item_count = cur_items_count;
        for (int i = 0; i < cur_items_count; i++)
            s->items[i] = cur_items[i];
        s->gen_n = times;
    }
    cur_items_count = 0;
}

/* --- Ветви if: накопление отдельных списков операторов --- */
#define MAX_IF_DEPTH 64
typedef struct {
    func_stmt *saved_head;
    func_stmt *saved_tail;
    func_stmt *then_head;
    func_stmt *then_tail;
    char *cond_name;
    int cond_op;
    int cond_num;
    char *cond_str;
} if_frame;

if_frame if_frames[MAX_IF_DEPTH];
int if_depth = 0;

void if_capture_begin(const char *name, int op, int num, const char *str) {
    if (if_depth >= MAX_IF_DEPTH) return;
    if_frame *f = &if_frames[if_depth++];
    f->saved_head = cap_head;
    f->saved_tail = cap_tail;
    f->then_head = NULL;
    f->then_tail = NULL;
    f->cond_name = strdup(name);
    f->cond_op = op;
    f->cond_num = num;
    f->cond_str = str ? strdup(str) : NULL;
    cap_head = NULL;
    cap_tail = NULL;
}

void if_capture_switch(void) {
    if (if_depth <= 0) return;
    if_frame *f = &if_frames[if_depth - 1];
    f->then_head = cap_head;
    f->then_tail = cap_tail;
    cap_head = NULL;
    cap_tail = NULL;
}

func_stmt *if_capture_end(void) {
    if (if_depth <= 0) return NULL;
    if_frame *f = &if_frames[--if_depth];
    func_stmt *else_head = cap_head;
    /* восстановить внешний список и добавить в него узел if */
    cap_head = f->saved_head;
    cap_tail = f->saved_tail;
    func_stmt *s = func_new_stmt(1);
    if (s) {
        s->cond_name = f->cond_name;
        s->cond_op = f->cond_op;
        s->cond_num = f->cond_num;
        s->cond_str = f->cond_str;
        s->then_list = f->then_head;
        s->else_list = else_head;
    }
    return s;
}

void exec_func_stmt(const func_stmt *s) {
    if (s->kind == 0) {
        sym_set(s->asg.tag, s->asg.name, s->asg.value);
    } else if (s->kind == 1) {
        int ok = 0;
        if (s->cond_str) {
            sym_entry *e = sym_find_by_name(s->cond_name);
            const char *v = e ? e->value : "";
            int c = strcmp(v, s->cond_str);
            switch (s->cond_op) {
                case 1: ok = (c >  0); break;
                case 2: ok = (c <  0); break;
                case 3: ok = (c >= 0); break;
                case 4: ok = (c <= 0); break;
                case 5: ok = (c == 0); break;
                case 6: ok = (c != 0); break;
            }
        } else {
            int v = get_num_value(s->cond_name);
            switch (s->cond_op) {
                case 1: ok = (v >  s->cond_num); break;
                case 2: ok = (v <  s->cond_num); break;
                case 3: ok = (v >= s->cond_num); break;
                case 4: ok = (v <= s->cond_num); break;
                case 5: ok = (v == s->cond_num); break;
                case 6: ok = (v != s->cond_num); break;
            }
        }
        func_stmt *b = ok ? s->then_list : s->else_list;
        for (; b; b = b->next)
            exec_func_stmt(b);
    } else if (s->kind == 2 || s->kind == 3) {
        int n = s->kind == 2 ? 1 : s->gen_n;
        if (n < 0) n = 0;
        for (int r = 0; r < n; r++)
            for (int i = 0; i < s->item_count; i++)
                emit_item(&s->items[i]);
    }
}

void sym_remove(const char *name) {
    for (int i = 0; i < sym_count; i++) {
        if (strcmp(sym_table[i].name, name) == 0) {
            free(sym_table[i].tag);
            free(sym_table[i].name);
            free(sym_table[i].value);
            sym_table[i] = sym_table[sym_count - 1];
            sym_count--;
            return;
        }
    }
}

/* --- Аргументы вызова функции --- */
char *call_args[MAX_PARAMS];
int call_arg_count = 0;

void call_arg_push(const char *value) {
    if (call_arg_count < MAX_PARAMS)
        call_args[call_arg_count++] = strdup(value);
}

void call_args_clear(void) {
    for (int i = 0; i < call_arg_count; i++) {
        free(call_args[i]);
        call_args[i] = NULL;
    }
    call_arg_count = 0;
}

void func_call(const char *name) {
    func_entry *f = func_find(name);
    if (!f) {
        fprintf(stderr, "Function not found: %s\n", name);
        call_args_clear();
        return;
    }

    if (call_arg_count != f->param_count) {
        fprintf(stderr, "Function %s: expected %d arguments, got %d\n",
                name, f->param_count, call_arg_count);
    }

    int n = f->param_count < call_arg_count ? f->param_count : call_arg_count;
    sym_entry saved[MAX_PARAMS];
    int saved_exists[MAX_PARAMS];

    for (int i = 0; i < n; i++) {
        sym_entry *e = sym_find_by_name(f->params[i].name);
        if (e) {
            saved_exists[i] = 1;
            saved[i].tag = strdup(e->tag);
            saved[i].name = strdup(e->name);
            saved[i].value = strdup(e->value);
        } else {
            saved_exists[i] = 0;
        }
        sym_set(f->params[i].tag, f->params[i].name, call_args[i]);
    }

    for (func_stmt *s = f->stmts; s; s = s->next)
        exec_func_stmt(s);

    for (int i = 0; i < n; i++) {
        if (saved_exists[i]) {
            sym_set(saved[i].tag, saved[i].name, saved[i].value);
            free(saved[i].tag);
            free(saved[i].name);
            free(saved[i].value);
        } else {
            sym_remove(f->params[i].name);
        }
    }

    call_args_clear();
}
%}

%union {
    char *str;
    int   num;

    struct {
        char *tag;
        char *name;
        char *value;
    } assign;

    struct {
        char *name;
        int   op;   /* 1: >, 2: <, 3: >=, 4: <=, 5: ==, 6: != */
        int   num;  /* числовая константа (для сравнения чисел) */
        char *str;  /* строковая константа (NULL - число) */
    } cond;
}

%token <str> TOK_IDENT TOK_STRING
%token <num> TOK_NUMBER

%token TOK_IF TOK_ELSE
%token TOK_GEN
%token TOK_FUNC
%token TOK_GT TOK_LT TOK_GTE TOK_LTE TOK_EQ TOK_NEQ
%token TOK_P TOK_H1 TOK_QUA TOK_MAKE TOK_ASSIGN

/* Токены, с которых может начинаться оператор: меньший приоритет, чем у IF_END,
   чтобы после ветви else if закрывался, а не продолжал вбирать операторы */
%precedence TOK_IDENT TOK_IF TOK_GEN TOK_P TOK_H1 TOK_QUA TOK_MAKE
%precedence IF_END

%type <assign> assign
%type <cond>   fcond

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

//операция
stmt:
      assign
      {
          sym_set($1.tag, $1.name, $1.value);
          free($1.tag);
          free($1.name);
          free($1.value);
      }

    | TOK_MAKE name_list
      { }

    | TOK_IF fcond ','
      {
          if_capture_begin($2.name, $2.op, $2.num, $2.str);
          free($2.name);
          free($2.str);
      }
      fblock ',' TOK_ELSE
      {
          if_capture_switch();
      }
      fblock
      {
          func_stmt *ifn = if_capture_end();
          if (ifn) exec_func_stmt(ifn);
          cap_head = NULL;
          cap_tail = NULL;
      }

    | TOK_GEN TOK_NUMBER TOK_MAKE { in_gen = 1; gen_items_count = 0; }
        name_list
      {
          in_gen = 0;
          int n = $2;
          if (n < 0) n = 0;
          for (int i = 0; i < n; i++)
              emit_items();
          gen_items_count = 0;
      }

    | TOK_FUNC TOK_IDENT '(' { func_begin($2); } param_list ')' ',' func_body
      { func_end(); free($2); }

    | TOK_IDENT '(' arg_list ')'
      { func_call($1); free($1); }

    | TOK_IDENT
      { func_call($1); free($1); }
;

//присваивание
assign:
      TOK_H1 TOK_IDENT TOK_ASSIGN TOK_STRING
      {
          $$.tag   = strdup("h1");
          $$.name  = $2;
          $$.value = $4;
      }
    | TOK_P TOK_IDENT TOK_ASSIGN TOK_STRING
      {
          $$.tag   = strdup("p");
          $$.name  = $2;
          $$.value = $4;
      }
    | TOK_QUA TOK_IDENT TOK_ASSIGN TOK_NUMBER
      {
          char buf[64];
          sprintf(buf, "%d", $4);
          $$.tag   = strdup("qua");
          $$.name  = $2;
          $$.value = strdup(buf);
      }
    | TOK_IDENT TOK_ASSIGN TOK_STRING
      {
          $$.tag   = strdup("");
          $$.name  = $1;
          $$.value = $3;
      }
;

name_list:
      name_item
    | name_list name_item
;

name_item:
      TOK_IDENT
      {
          if (in_gen) {
              if (gen_items_count < MAX_ITEMS)
                  gen_push_var($1);
              free($1);
          } else {
              sym_entry *e = sym_find_by_name($1);
              if (e) {
                  emit("<%s>%s</%s>\n", e->tag, e->value, e->tag);
              } else {
                  fprintf(stderr, "Variable not found: %s\n", $1);
              }
              free($1);
          }
      }
    | '['
      {
          if (in_gen) gen_push_div(1); else emit("<div>\n");
      }
    | ']'
      {
          if (in_gen) gen_push_div(2); else emit("</div>\n");
      }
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
      TOK_P TOK_IDENT
      { func_add_param("p", $2); free($2); }
    | TOK_H1 TOK_IDENT
      { func_add_param("h1", $2); free($2); }
    | TOK_QUA TOK_IDENT
      { func_add_param("qua", $2); free($2); }
;

arg_list:
      /* пусто */
      { call_arg_count = 0; }
    | args
;

args:
      arg
    | args ',' arg
;

arg:
      TOK_STRING
      { call_arg_push($1); free($1); }
    | TOK_NUMBER
      {
          char buf[64];
          sprintf(buf, "%d", $1);
          call_arg_push(buf);
      }
    | TOK_IDENT
      {
          sym_entry *e = sym_find_by_name($1);
          if (e) {
              call_arg_push(e->value);
          } else {
              fprintf(stderr, "Variable not found: %s\n", $1);
              call_arg_push("");
          }
          free($1);
      }
;

fcond:
      TOK_IDENT TOK_GT  TOK_NUMBER { $$.name = $1; $$.op = 1; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_LT  TOK_NUMBER { $$.name = $1; $$.op = 2; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_GTE TOK_NUMBER { $$.name = $1; $$.op = 3; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_LTE TOK_NUMBER { $$.name = $1; $$.op = 4; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_EQ  TOK_NUMBER { $$.name = $1; $$.op = 5; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_NEQ TOK_NUMBER { $$.name = $1; $$.op = 6; $$.num = $3; $$.str = NULL; }
    | TOK_IDENT TOK_GT  TOK_STRING { $$.name = $1; $$.op = 1; $$.num = 0; $$.str = $3; }
    | TOK_IDENT TOK_LT  TOK_STRING { $$.name = $1; $$.op = 2; $$.num = 0; $$.str = $3; }
    | TOK_IDENT TOK_GTE TOK_STRING { $$.name = $1; $$.op = 3; $$.num = 0; $$.str = $3; }
    | TOK_IDENT TOK_LTE TOK_STRING { $$.name = $1; $$.op = 4; $$.num = 0; $$.str = $3; }
    | TOK_IDENT TOK_EQ  TOK_STRING { $$.name = $1; $$.op = 5; $$.num = 0; $$.str = $3; }
    | TOK_IDENT TOK_NEQ TOK_STRING { $$.name = $1; $$.op = 6; $$.num = 0; $$.str = $3; }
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
      {
          func_add_assign($1.tag, $1.name, $1.value);
          free($1.tag); free($1.name); free($1.value);
      }
    | TOK_IF fcond ','
      {
          if_capture_begin($2.name, $2.op, $2.num, $2.str);
          free($2.name);
          free($2.str);
      }
      fblock ',' TOK_ELSE
      {
          if_capture_switch();
      }
      fblock %prec IF_END //приоритет меньший - заканчиваем if
      { if_capture_end(); }
    | TOK_MAKE func_name_list
      { func_add_make(1); }
    | TOK_GEN TOK_NUMBER TOK_MAKE func_name_list
      { func_add_make($2); }
;

func_name_list:
      func_name_item
    | func_name_list func_name_item
;

func_name_item:
      TOK_IDENT
      { func_body_var($1); free($1); }
    | '['
      { func_body_div(1); }
    | ']'
      { func_body_div(2); }
;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}

int main(void) {
    // Начинаем HTML-документ
    emit("<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"UTF-8\">\n<title>Generated</title>\n</head>\n<body>\n");

    if (yyparse() == 0) {
        emit("</body>\n</html>\n");

        FILE *f = fopen("output.html", "w");
        if (f) {
            fputs(output, f);
            fclose(f);
            printf("compiled to output.html\n");
        } else {
            fprintf(stderr, "Failed to create output.html\n");
        }
    }
    return 0;
}