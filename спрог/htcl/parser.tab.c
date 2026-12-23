/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "parser.y"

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

void func_add_output(int times) {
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

#line 500 "parser.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_TOK_IDENT = 3,                  /* TOK_IDENT  */
  YYSYMBOL_TOK_STRING = 4,                 /* TOK_STRING  */
  YYSYMBOL_TOK_NUMBER = 5,                 /* TOK_NUMBER  */
  YYSYMBOL_TOK_IF = 6,                     /* TOK_IF  */
  YYSYMBOL_TOK_ELSE = 7,                   /* TOK_ELSE  */
  YYSYMBOL_TOK_GEN = 8,                    /* TOK_GEN  */
  YYSYMBOL_TOK_FUNC = 9,                   /* TOK_FUNC  */
  YYSYMBOL_TOK_GT = 10,                    /* TOK_GT  */
  YYSYMBOL_TOK_LT = 11,                    /* TOK_LT  */
  YYSYMBOL_TOK_GTE = 12,                   /* TOK_GTE  */
  YYSYMBOL_TOK_LTE = 13,                   /* TOK_LTE  */
  YYSYMBOL_TOK_EQ = 14,                    /* TOK_EQ  */
  YYSYMBOL_TOK_NEQ = 15,                   /* TOK_NEQ  */
  YYSYMBOL_TOK_P = 16,                     /* TOK_P  */
  YYSYMBOL_TOK_H1 = 17,                    /* TOK_H1  */
  YYSYMBOL_TOK_QUA = 18,                   /* TOK_QUA  */
  YYSYMBOL_TOK_MAKE = 19,                  /* TOK_MAKE  */
  YYSYMBOL_TOK_ASSIGN = 20,                /* TOK_ASSIGN  */
  YYSYMBOL_IF_END = 21,                    /* IF_END  */
  YYSYMBOL_22_n_ = 22,                     /* '\n'  */
  YYSYMBOL_23_ = 23,                       /* ','  */
  YYSYMBOL_24_ = 24,                       /* '('  */
  YYSYMBOL_25_ = 25,                       /* ')'  */
  YYSYMBOL_26_ = 26,                       /* '['  */
  YYSYMBOL_27_ = 27,                       /* ']'  */
  YYSYMBOL_YYACCEPT = 28,                  /* $accept  */
  YYSYMBOL_input = 29,                     /* input  */
  YYSYMBOL_line = 30,                      /* line  */
  YYSYMBOL_stmt = 31,                      /* stmt  */
  YYSYMBOL_32_1 = 32,                      /* $@1  */
  YYSYMBOL_33_2 = 33,                      /* $@2  */
  YYSYMBOL_34_3 = 34,                      /* $@3  */
  YYSYMBOL_35_4 = 35,                      /* $@4  */
  YYSYMBOL_assign = 36,                    /* assign  */
  YYSYMBOL_name_list = 37,                 /* name_list  */
  YYSYMBOL_name_item = 38,                 /* name_item  */
  YYSYMBOL_param_list = 39,                /* param_list  */
  YYSYMBOL_params = 40,                    /* params  */
  YYSYMBOL_param = 41,                     /* param  */
  YYSYMBOL_arg_list = 42,                  /* arg_list  */
  YYSYMBOL_args = 43,                      /* args  */
  YYSYMBOL_arg = 44,                       /* arg  */
  YYSYMBOL_fcond = 45,                     /* fcond  */
  YYSYMBOL_func_body = 46,                 /* func_body  */
  YYSYMBOL_fblock = 47,                    /* fblock  */
  YYSYMBOL_fblock_stmt = 48,               /* fblock_stmt  */
  YYSYMBOL_49_5 = 49,                      /* $@5  */
  YYSYMBOL_50_6 = 50,                      /* $@6  */
  YYSYMBOL_func_name_list = 51,            /* func_name_list  */
  YYSYMBOL_func_name_item = 52             /* func_name_item  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  2
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   114

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  28
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  25
/* YYNRULES -- Number of rules.  */
#define YYNRULES  65
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  116

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   276


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      22,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      24,    25,     2,     2,    23,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    26,     2,    27,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   469,   469,   471,   475,   476,   480,   488,   492,   498,
     491,   509,   509,   520,   520,   523,   526,   531,   537,   543,
     551,   560,   561,   565,   581,   585,   591,   593,   597,   598,
     602,   604,   606,   612,   613,   617,   618,   622,   624,   630,
     644,   645,   646,   647,   648,   649,   650,   651,   652,   653,
     654,   655,   659,   663,   664,   668,   674,   680,   673,   685,
     687,   692,   693,   697,   699,   701
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "TOK_IDENT",
  "TOK_STRING", "TOK_NUMBER", "TOK_IF", "TOK_ELSE", "TOK_GEN", "TOK_FUNC",
  "TOK_GT", "TOK_LT", "TOK_GTE", "TOK_LTE", "TOK_EQ", "TOK_NEQ", "TOK_P",
  "TOK_H1", "TOK_QUA", "TOK_MAKE", "TOK_ASSIGN", "IF_END", "'\\n'", "','",
  "'('", "')'", "'['", "']'", "$accept", "input", "line", "stmt", "$@1",
  "$@2", "$@3", "$@4", "assign", "name_list", "name_item", "param_list",
  "params", "param", "arg_list", "args", "arg", "fcond", "func_body",
  "fblock", "fblock_stmt", "$@5", "$@6", "func_name_list",
  "func_name_item", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-95)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int8 yypact[] =
{
     -95,    38,   -95,   -10,     4,     7,    12,    19,    21,    34,
      -1,   -95,   -95,    17,   -95,    39,    26,    54,    22,    23,
      35,    42,    50,    57,   -95,   -95,   -95,    -1,   -95,   -95,
     -95,   -95,   -95,   -95,    63,    52,   -95,    28,    48,    78,
      80,    82,    89,   -95,   -95,   -95,    76,    91,    92,   -95,
     -95,    26,   -95,   -95,   -95,   -95,   -95,   -95,   -95,   -95,
     -95,   -95,   -95,   -95,    73,    -1,    32,   -95,   -95,   -95,
     -95,    79,     4,    93,     1,   -95,     0,   -95,    -1,    97,
      98,    99,    71,    81,   -95,    83,    84,   -95,   -95,   -95,
       1,   -95,   100,   -95,   -95,   -95,   -95,    85,    32,   -95,
       1,   -95,   -95,    73,   -95,    73,     1,    73,   -95,    73,
      55,    73,   102,   -95,    73,   -95
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     1,    16,     0,     0,     0,     0,     0,     0,
       0,     4,     3,     0,     6,     0,    33,     0,     0,     0,
       0,     0,     0,     0,    23,    24,    25,     7,    21,     5,
      20,    39,    37,    38,     0,    34,    35,     0,     0,     0,
       0,     0,     0,     8,    11,    13,     0,     0,     0,    22,
      15,     0,    46,    40,    47,    41,    48,    42,    49,    43,
      50,    44,    51,    45,     0,     0,    26,    18,    17,    19,
      36,     0,     0,     0,     0,    55,     0,    53,    12,     0,
       0,     0,     0,    27,    28,     0,     0,    63,    64,    65,
      59,    61,     0,    54,    30,    31,    32,     0,     0,    56,
       0,    62,     9,     0,    29,     0,    60,     0,    14,    52,
       0,    10,     0,    57,     0,    58
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -95,   -95,   -95,   -95,   -95,   -95,   -95,   -95,   104,    45,
     -27,   -95,   -95,    13,   -95,   -95,    61,    41,   -95,   -94,
     -75,   -95,   -95,    14,   -85
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     1,    12,    13,    64,   107,    65,    66,    75,    27,
      28,    82,    83,    84,    34,    35,    36,    18,   108,    76,
      77,   105,   114,    90,    91
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int8 yytable[] =
{
      49,    93,    24,    71,    87,   101,    72,    17,    73,   109,
      15,   110,    19,   111,    16,    20,     7,     8,     9,    74,
     115,   101,    21,    92,    22,    25,    26,    88,    89,    31,
      32,    33,    52,    53,    93,    93,    93,    23,     2,    29,
      93,     3,    44,    30,     4,    43,     5,     6,    79,    80,
      81,    49,    54,    55,     7,     8,     9,    10,    71,    45,
      11,    72,    46,    73,    37,    38,    39,    40,    41,    42,
      47,     7,     8,     9,    74,    51,    71,    48,   112,    72,
      67,    73,    56,    57,    58,    59,    60,    61,    50,     7,
       8,     9,    74,    62,    63,    68,    97,    69,    86,    15,
      94,    95,    96,   100,    98,    14,    99,   102,   103,   113,
      78,   104,    70,    85,   106
};

static const yytype_int8 yycheck[] =
{
      27,    76,     3,     3,     3,    90,     6,     3,     8,   103,
      20,   105,     5,   107,    24,     3,    16,    17,    18,    19,
     114,   106,     3,    23,     3,    26,    27,    26,    27,     3,
       4,     5,     4,     5,   109,   110,   111,     3,     0,    22,
     115,     3,    19,     4,     6,    23,     8,     9,    16,    17,
      18,    78,     4,     5,    16,    17,    18,    19,     3,    24,
      22,     6,    20,     8,    10,    11,    12,    13,    14,    15,
      20,    16,    17,    18,    19,    23,     3,    20,    23,     6,
       4,     8,     4,     5,     4,     5,     4,     5,    25,    16,
      17,    18,    19,     4,     5,     4,    25,     5,     5,    20,
       3,     3,     3,    19,    23,     1,    23,     7,    23,     7,
      65,    98,    51,    72,   100
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    29,     0,     3,     6,     8,     9,    16,    17,    18,
      19,    22,    30,    31,    36,    20,    24,     3,    45,     5,
       3,     3,     3,     3,     3,    26,    27,    37,    38,    22,
       4,     3,     4,     5,    42,    43,    44,    10,    11,    12,
      13,    14,    15,    23,    19,    24,    20,    20,    20,    38,
      25,    23,     4,     5,     4,     5,     4,     5,     4,     5,
       4,     5,     4,     5,    32,    34,    35,     4,     4,     5,
      44,     3,     6,     8,    19,    36,    47,    48,    37,    16,
      17,    18,    39,    40,    41,    45,     5,     3,    26,    27,
      51,    52,    23,    48,     3,     3,     3,    25,    23,    23,
      19,    52,     7,    23,    41,    49,    51,    33,    46,    47,
      47,    47,    23,     7,    50,    47
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    28,    29,    29,    30,    30,    31,    31,    32,    33,
      31,    34,    31,    35,    31,    31,    31,    36,    36,    36,
      36,    37,    37,    38,    38,    38,    39,    39,    40,    40,
      41,    41,    41,    42,    42,    43,    43,    44,    44,    44,
      45,    45,    45,    45,    45,    45,    45,    45,    45,    45,
      45,    45,    46,    47,    47,    48,    49,    50,    48,    48,
      48,    51,    51,    52,    52,    52
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     2,     1,     2,     0,     0,
       9,     0,     5,     0,     8,     4,     1,     4,     4,     4,
       3,     1,     2,     1,     1,     1,     0,     1,     1,     3,
       2,     2,     2,     0,     1,     1,     3,     1,     1,     1,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     1,     1,     2,     1,     0,     0,     9,     2,
       4,     1,     2,     1,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 6: /* stmt: assign  */
#line 481 "parser.y"
      {
          sym_set((yyvsp[0].assign).tag, (yyvsp[0].assign).name, (yyvsp[0].assign).value);
          free((yyvsp[0].assign).tag);
          free((yyvsp[0].assign).name);
          free((yyvsp[0].assign).value);
      }
#line 1616 "parser.tab.c"
    break;

  case 7: /* stmt: TOK_MAKE name_list  */
#line 489 "parser.y"
      { }
#line 1622 "parser.tab.c"
    break;

  case 8: /* $@1: %empty  */
#line 492 "parser.y"
      {
          if_capture_begin((yyvsp[-1].cond).name, (yyvsp[-1].cond).op, (yyvsp[-1].cond).num, (yyvsp[-1].cond).str);
          free((yyvsp[-1].cond).name);
          free((yyvsp[-1].cond).str);
      }
#line 1632 "parser.tab.c"
    break;

  case 9: /* $@2: %empty  */
#line 498 "parser.y"
      {
          if_capture_switch();
      }
#line 1640 "parser.tab.c"
    break;

  case 10: /* stmt: TOK_IF fcond ',' $@1 fblock ',' TOK_ELSE $@2 fblock  */
#line 502 "parser.y"
      {
          func_stmt *ifn = if_capture_end();
          if (ifn) exec_func_stmt(ifn);
          cap_head = NULL;
          cap_tail = NULL;
      }
#line 1651 "parser.tab.c"
    break;

  case 11: /* $@3: %empty  */
#line 509 "parser.y"
                                  { in_gen = 1; gen_items_count = 0; }
#line 1657 "parser.tab.c"
    break;

  case 12: /* stmt: TOK_GEN TOK_NUMBER TOK_MAKE $@3 name_list  */
#line 511 "parser.y"
      {
          in_gen = 0;
          int n = (yyvsp[-3].num);
          if (n < 0) n = 0;
          for (int i = 0; i < n; i++)
              emit_items();
          gen_items_count = 0;
      }
#line 1670 "parser.tab.c"
    break;

  case 13: /* $@4: %empty  */
#line 520 "parser.y"
                             { func_begin((yyvsp[-1].str)); }
#line 1676 "parser.tab.c"
    break;

  case 14: /* stmt: TOK_FUNC TOK_IDENT '(' $@4 param_list ')' ',' func_body  */
#line 521 "parser.y"
      { func_end(); free((yyvsp[-6].str)); }
#line 1682 "parser.tab.c"
    break;

  case 15: /* stmt: TOK_IDENT '(' arg_list ')'  */
#line 524 "parser.y"
      { func_call((yyvsp[-3].str)); free((yyvsp[-3].str)); }
#line 1688 "parser.tab.c"
    break;

  case 16: /* stmt: TOK_IDENT  */
#line 527 "parser.y"
      { func_call((yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1694 "parser.tab.c"
    break;

  case 17: /* assign: TOK_H1 TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 532 "parser.y"
      {
          (yyval.assign).tag   = strdup("h1");
          (yyval.assign).name  = (yyvsp[-2].str);
          (yyval.assign).value = (yyvsp[0].str);
      }
#line 1704 "parser.tab.c"
    break;

  case 18: /* assign: TOK_P TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 538 "parser.y"
      {
          (yyval.assign).tag   = strdup("p");
          (yyval.assign).name  = (yyvsp[-2].str);
          (yyval.assign).value = (yyvsp[0].str);
      }
#line 1714 "parser.tab.c"
    break;

  case 19: /* assign: TOK_QUA TOK_IDENT TOK_ASSIGN TOK_NUMBER  */
#line 544 "parser.y"
      {
          char buf[64];
          sprintf(buf, "%d", (yyvsp[0].num));
          (yyval.assign).tag   = strdup("qua");
          (yyval.assign).name  = (yyvsp[-2].str);
          (yyval.assign).value = strdup(buf);
      }
#line 1726 "parser.tab.c"
    break;

  case 20: /* assign: TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 552 "parser.y"
      {
          (yyval.assign).tag   = strdup("");
          (yyval.assign).name  = (yyvsp[-2].str);
          (yyval.assign).value = (yyvsp[0].str);
      }
#line 1736 "parser.tab.c"
    break;

  case 23: /* name_item: TOK_IDENT  */
#line 566 "parser.y"
      {
          if (in_gen) {
              if (gen_items_count < MAX_ITEMS)
                  gen_push_var((yyvsp[0].str));
              free((yyvsp[0].str));
          } else {
              sym_entry *e = sym_find_by_name((yyvsp[0].str));
              if (e) {
                  emit("<%s>%s</%s>\n", e->tag, e->value, e->tag);
              } else {
                  fprintf(stderr, "Variable not found: %s\n", (yyvsp[0].str));
              }
              free((yyvsp[0].str));
          }
      }
#line 1756 "parser.tab.c"
    break;

  case 24: /* name_item: '['  */
#line 582 "parser.y"
      {
          if (in_gen) gen_push_div(1); else emit("<div>\n");
      }
#line 1764 "parser.tab.c"
    break;

  case 25: /* name_item: ']'  */
#line 586 "parser.y"
      {
          if (in_gen) gen_push_div(2); else emit("</div>\n");
      }
#line 1772 "parser.tab.c"
    break;

  case 30: /* param: TOK_P TOK_IDENT  */
#line 603 "parser.y"
      { func_add_param("p", (yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1778 "parser.tab.c"
    break;

  case 31: /* param: TOK_H1 TOK_IDENT  */
#line 605 "parser.y"
      { func_add_param("h1", (yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1784 "parser.tab.c"
    break;

  case 32: /* param: TOK_QUA TOK_IDENT  */
#line 607 "parser.y"
      { func_add_param("qua", (yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1790 "parser.tab.c"
    break;

  case 33: /* arg_list: %empty  */
#line 612 "parser.y"
      { call_arg_count = 0; }
#line 1796 "parser.tab.c"
    break;

  case 37: /* arg: TOK_STRING  */
#line 623 "parser.y"
      { call_arg_push((yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1802 "parser.tab.c"
    break;

  case 38: /* arg: TOK_NUMBER  */
#line 625 "parser.y"
      {
          char buf[64];
          sprintf(buf, "%d", (yyvsp[0].num));
          call_arg_push(buf);
      }
#line 1812 "parser.tab.c"
    break;

  case 39: /* arg: TOK_IDENT  */
#line 631 "parser.y"
      {
          sym_entry *e = sym_find_by_name((yyvsp[0].str));
          if (e) {
              call_arg_push(e->value);
          } else {
              fprintf(stderr, "Variable not found: %s\n", (yyvsp[0].str));
              call_arg_push("");
          }
          free((yyvsp[0].str));
      }
#line 1827 "parser.tab.c"
    break;

  case 40: /* fcond: TOK_IDENT TOK_GT TOK_NUMBER  */
#line 644 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 1; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1833 "parser.tab.c"
    break;

  case 41: /* fcond: TOK_IDENT TOK_LT TOK_NUMBER  */
#line 645 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 2; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1839 "parser.tab.c"
    break;

  case 42: /* fcond: TOK_IDENT TOK_GTE TOK_NUMBER  */
#line 646 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 3; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1845 "parser.tab.c"
    break;

  case 43: /* fcond: TOK_IDENT TOK_LTE TOK_NUMBER  */
#line 647 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 4; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1851 "parser.tab.c"
    break;

  case 44: /* fcond: TOK_IDENT TOK_EQ TOK_NUMBER  */
#line 648 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 5; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1857 "parser.tab.c"
    break;

  case 45: /* fcond: TOK_IDENT TOK_NEQ TOK_NUMBER  */
#line 649 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 6; (yyval.cond).num = (yyvsp[0].num); (yyval.cond).str = NULL; }
#line 1863 "parser.tab.c"
    break;

  case 46: /* fcond: TOK_IDENT TOK_GT TOK_STRING  */
#line 650 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 1; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1869 "parser.tab.c"
    break;

  case 47: /* fcond: TOK_IDENT TOK_LT TOK_STRING  */
#line 651 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 2; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1875 "parser.tab.c"
    break;

  case 48: /* fcond: TOK_IDENT TOK_GTE TOK_STRING  */
#line 652 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 3; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1881 "parser.tab.c"
    break;

  case 49: /* fcond: TOK_IDENT TOK_LTE TOK_STRING  */
#line 653 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 4; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1887 "parser.tab.c"
    break;

  case 50: /* fcond: TOK_IDENT TOK_EQ TOK_STRING  */
#line 654 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 5; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1893 "parser.tab.c"
    break;

  case 51: /* fcond: TOK_IDENT TOK_NEQ TOK_STRING  */
#line 655 "parser.y"
                                   { (yyval.cond).name = (yyvsp[-2].str); (yyval.cond).op = 6; (yyval.cond).num = 0; (yyval.cond).str = (yyvsp[0].str); }
#line 1899 "parser.tab.c"
    break;

  case 55: /* fblock_stmt: assign  */
#line 669 "parser.y"
      {
          func_add_assign((yyvsp[0].assign).tag, (yyvsp[0].assign).name, (yyvsp[0].assign).value);
          free((yyvsp[0].assign).tag); free((yyvsp[0].assign).name); free((yyvsp[0].assign).value);
      }
#line 1908 "parser.tab.c"
    break;

  case 56: /* $@5: %empty  */
#line 674 "parser.y"
      {
          if_capture_begin((yyvsp[-1].cond).name, (yyvsp[-1].cond).op, (yyvsp[-1].cond).num, (yyvsp[-1].cond).str);
          free((yyvsp[-1].cond).name);
          free((yyvsp[-1].cond).str);
      }
#line 1918 "parser.tab.c"
    break;

  case 57: /* $@6: %empty  */
#line 680 "parser.y"
      {
          if_capture_switch();
      }
#line 1926 "parser.tab.c"
    break;

  case 58: /* fblock_stmt: TOK_IF fcond ',' $@5 fblock ',' TOK_ELSE $@6 fblock  */
#line 684 "parser.y"
      { if_capture_end(); }
#line 1932 "parser.tab.c"
    break;

  case 59: /* fblock_stmt: TOK_MAKE func_name_list  */
#line 686 "parser.y"
      { func_add_output(1); }
#line 1938 "parser.tab.c"
    break;

  case 60: /* fblock_stmt: TOK_GEN TOK_NUMBER TOK_MAKE func_name_list  */
#line 688 "parser.y"
      { func_add_output((yyvsp[-2].num)); }
#line 1944 "parser.tab.c"
    break;

  case 63: /* func_name_item: TOK_IDENT  */
#line 698 "parser.y"
      { func_body_var((yyvsp[0].str)); free((yyvsp[0].str)); }
#line 1950 "parser.tab.c"
    break;

  case 64: /* func_name_item: '['  */
#line 700 "parser.y"
      { func_body_div(1); }
#line 1956 "parser.tab.c"
    break;

  case 65: /* func_name_item: ']'  */
#line 702 "parser.y"
      { func_body_div(2); }
#line 1962 "parser.tab.c"
    break;


#line 1966 "parser.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 705 "parser.y"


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
