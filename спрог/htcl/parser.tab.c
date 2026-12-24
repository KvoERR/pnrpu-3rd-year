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

#line 183 "parser.tab.c"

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
  YYSYMBOL_TOK_NUMBER = 3,                 /* TOK_NUMBER  */
  YYSYMBOL_TOK_IDENT = 4,                  /* TOK_IDENT  */
  YYSYMBOL_TOK_STRING = 5,                 /* TOK_STRING  */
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
  YYSYMBOL_36_5 = 36,                      /* $@5  */
  YYSYMBOL_37_6 = 37,                      /* $@6  */
  YYSYMBOL_assign = 38,                    /* assign  */
  YYSYMBOL_name_list = 39,                 /* name_list  */
  YYSYMBOL_name_item = 40,                 /* name_item  */
  YYSYMBOL_param_list = 41,                /* param_list  */
  YYSYMBOL_params = 42,                    /* params  */
  YYSYMBOL_param = 43,                     /* param  */
  YYSYMBOL_arg_list = 44,                  /* arg_list  */
  YYSYMBOL_args = 45,                      /* args  */
  YYSYMBOL_arg = 46,                       /* arg  */
  YYSYMBOL_fcond = 47,                     /* fcond  */
  YYSYMBOL_func_body = 48,                 /* func_body  */
  YYSYMBOL_fblock = 49,                    /* fblock  */
  YYSYMBOL_fblock_stmt = 50,               /* fblock_stmt  */
  YYSYMBOL_51_7 = 51,                      /* $@7  */
  YYSYMBOL_52_8 = 52,                      /* $@8  */
  YYSYMBOL_53_9 = 53                       /* $@9  */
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
#define YYLAST   113

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  28
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  26
/* YYNRULES -- Number of rules.  */
#define YYNRULES  63
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  114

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
       0,   133,   133,   135,   139,   140,   144,   145,   147,   149,
     146,   153,   152,   157,   159,   156,   162,   162,   164,   169,
     172,   175,   178,   184,   185,   189,   191,   193,   197,   199,
     203,   204,   208,   209,   210,   213,   215,   219,   220,   224,
     226,   228,   234,   235,   236,   237,   238,   239,   240,   241,
     242,   243,   244,   245,   249,   253,   254,   258,   260,   262,
     259,   265,   267,   266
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
  "\"end of file\"", "error", "\"invalid token\"", "TOK_NUMBER",
  "TOK_IDENT", "TOK_STRING", "TOK_IF", "TOK_ELSE", "TOK_GEN", "TOK_FUNC",
  "TOK_GT", "TOK_LT", "TOK_GTE", "TOK_LTE", "TOK_EQ", "TOK_NEQ", "TOK_P",
  "TOK_H1", "TOK_QUA", "TOK_MAKE", "TOK_ASSIGN", "IF_END", "'\\n'", "','",
  "'('", "')'", "'['", "']'", "$accept", "input", "line", "stmt", "$@1",
  "$@2", "$@3", "$@4", "$@5", "$@6", "assign", "name_list", "name_item",
  "param_list", "params", "param", "arg_list", "args", "arg", "fcond",
  "func_body", "fblock", "fblock_stmt", "$@7", "$@8", "$@9", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-86)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int8 yypact[] =
{
     -86,     4,   -86,   -15,     2,    11,     3,    24,    26,    34,
      -2,   -86,   -86,    28,   -86,    50,   -86,    58,    23,    37,
     -86,    42,    46,    54,   -86,   -86,   -86,    -2,   -86,   -86,
     -86,    49,    12,    32,    80,    81,    84,    85,   -86,   -86,
      67,    87,    88,    91,   -86,   -86,   -86,   -86,    70,    73,
     -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,
     -86,   -86,   -86,    59,    -2,    64,   -86,   -86,   -86,   -86,
      49,    77,     2,    95,    -2,   -86,    25,   -86,    -2,    96,
      97,    98,    74,    82,   -86,   -86,    83,    89,    -2,   100,
     -86,   -86,   -86,   -86,    86,    64,   -86,   -86,   -86,   -86,
     -86,    59,    -2,    59,    59,    41,    -2,    59,   -86,    59,
     103,   -86,    59,   -86
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     1,    18,     0,     0,     0,     0,     0,     0,
       0,     4,     3,     0,     6,     0,    16,     0,     0,     0,
      13,     0,     0,     0,    25,    26,    27,     7,    23,     5,
      22,    35,     0,     0,     0,     0,     0,     0,     8,    11,
       0,     0,     0,     0,    24,    40,    41,    39,     0,    36,
      37,    42,    48,    43,    49,    44,    50,    45,    51,    46,
      52,    47,    53,     0,     0,    28,    20,    19,    21,    17,
       0,     0,     0,     0,     0,    57,     0,    55,    12,     0,
       0,     0,     0,    29,    30,    38,     0,     0,    61,     0,
      56,    32,    33,    34,     0,     0,    58,    62,     9,    14,
      31,     0,     0,     0,     0,     0,    63,    10,    15,    54,
       0,    59,     0,    60
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,   -86,
     102,   -63,   -27,   -86,   -86,     9,   -86,   -86,    43,    39,
     -86,   -85,   -73,   -86,   -86,   -86
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     1,    12,    13,    63,   103,    64,    40,   104,    31,
      75,    27,    28,    82,    83,    84,    48,    49,    50,    18,
     108,    76,    77,   101,   112,   102
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int8 yytable[] =
{
      44,    78,    24,    90,     2,    15,    17,    20,     3,    16,
       4,    88,     5,     6,    19,    51,   105,    52,   107,   109,
       7,     8,     9,    10,    25,    26,    11,   113,    21,    71,
      22,    72,    90,    73,    90,    53,    90,    54,    23,   106,
      90,     7,     8,     9,    74,    71,    38,    72,    89,    73,
      29,    44,    45,    46,    47,    30,    39,     7,     8,     9,
      74,    44,    41,    71,   110,    72,    42,    73,    32,    33,
      34,    35,    36,    37,    43,     7,     8,     9,    74,    44,
      79,    80,    81,    55,    57,    56,    58,    59,    61,    60,
      62,    65,    66,    67,    68,    69,    70,    15,    87,    94,
      91,    92,    93,    14,   100,    95,    96,    98,    97,    99,
     111,    86,     0,    85
};

static const yytype_int8 yycheck[] =
{
      27,    64,     4,    76,     0,    20,     4,     4,     4,    24,
       6,    74,     8,     9,     3,     3,   101,     5,   103,   104,
      16,    17,    18,    19,    26,    27,    22,   112,     4,     4,
       4,     6,   105,     8,   107,     3,   109,     5,     4,   102,
     113,    16,    17,    18,    19,     4,    23,     6,    23,     8,
      22,    78,     3,     4,     5,     5,    19,    16,    17,    18,
      19,    88,    20,     4,    23,     6,    20,     8,    10,    11,
      12,    13,    14,    15,    20,    16,    17,    18,    19,   106,
      16,    17,    18,     3,     3,     5,     5,     3,     3,     5,
       5,    24,     5,     5,     3,    25,    23,    20,     3,    25,
       4,     4,     4,     1,    95,    23,    23,     7,    19,    23,
       7,    72,    -1,    70
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    29,     0,     4,     6,     8,     9,    16,    17,    18,
      19,    22,    30,    31,    38,    20,    24,     4,    47,     3,
       4,     4,     4,     4,     4,    26,    27,    39,    40,    22,
       5,    37,    10,    11,    12,    13,    14,    15,    23,    19,
      35,    20,    20,    20,    40,     3,     4,     5,    44,    45,
      46,     3,     5,     3,     5,     3,     5,     3,     5,     3,
       5,     3,     5,    32,    34,    24,     5,     5,     3,    25,
      23,     4,     6,     8,    19,    38,    49,    50,    39,    16,
      17,    18,    41,    42,    43,    46,    47,     3,    39,    23,
      50,     4,     4,     4,    25,    23,    23,    19,     7,    23,
      43,    51,    53,    33,    36,    49,    39,    49,    48,    49,
      23,     7,    52,    49
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    28,    29,    29,    30,    30,    31,    31,    32,    33,
      31,    34,    31,    35,    36,    31,    37,    31,    31,    38,
      38,    38,    38,    39,    39,    40,    40,    40,    41,    41,
      42,    42,    43,    43,    43,    44,    44,    45,    45,    46,
      46,    46,    47,    47,    47,    47,    47,    47,    47,    47,
      47,    47,    47,    47,    48,    49,    49,    50,    51,    52,
      50,    50,    53,    50
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     2,     1,     2,     0,     0,
       9,     0,     5,     0,     0,     9,     0,     5,     1,     4,
       4,     4,     3,     1,     2,     1,     1,     1,     0,     1,
       1,     3,     2,     2,     2,     0,     1,     1,     3,     1,
       1,     1,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     1,     1,     2,     1,     0,     0,
       9,     2,     0,     5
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
  case 8: /* $@1: %empty  */
#line 147 "parser.y"
      { emit("if (%s) {\n", (yyvsp[-1].var)); }
#line 1294 "parser.tab.c"
    break;

  case 9: /* $@2: %empty  */
#line 149 "parser.y"
      { emit("} else {\n"); }
#line 1300 "parser.tab.c"
    break;

  case 10: /* stmt: TOK_IF fcond ',' $@1 fblock ',' TOK_ELSE $@2 fblock  */
#line 151 "parser.y"
      { emit("}\n"); }
#line 1306 "parser.tab.c"
    break;

  case 11: /* $@3: %empty  */
#line 153 "parser.y"
      { emit("for (int _i = 0; _i < %d; _i++) {\n", (yyvsp[-1].val)); }
#line 1312 "parser.tab.c"
    break;

  case 12: /* stmt: TOK_GEN TOK_NUMBER TOK_MAKE $@3 name_list  */
#line 155 "parser.y"
      { emit("}\n"); }
#line 1318 "parser.tab.c"
    break;

  case 13: /* $@4: %empty  */
#line 157 "parser.y"
      { fun_begin((yyvsp[0].var)); }
#line 1324 "parser.tab.c"
    break;

  case 14: /* $@5: %empty  */
#line 159 "parser.y"
      { fun_header(); }
#line 1330 "parser.tab.c"
    break;

  case 15: /* stmt: TOK_FUNC TOK_IDENT $@4 '(' param_list ')' ',' $@5 func_body  */
#line 161 "parser.y"
      { fun_end(); }
#line 1336 "parser.tab.c"
    break;

  case 16: /* $@6: %empty  */
#line 162 "parser.y"
                    { nargs = 0; }
#line 1342 "parser.tab.c"
    break;

  case 17: /* stmt: TOK_IDENT '(' $@6 arg_list ')'  */
#line 163 "parser.y"
      { emit_call((yyvsp[-4].var)); }
#line 1348 "parser.tab.c"
    break;

  case 18: /* stmt: TOK_IDENT  */
#line 165 "parser.y"
      { emit("hf_%s();\n", (yyvsp[0].var)); }
#line 1354 "parser.tab.c"
    break;

  case 19: /* assign: TOK_H1 TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 170 "parser.y"
      { usevar((yyvsp[-2].var));
        emit("v_%s.tag = \"h1\"; v_%s.val = \"%s\";\n", (yyvsp[-2].var), (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1361 "parser.tab.c"
    break;

  case 20: /* assign: TOK_P TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 173 "parser.y"
      { usevar((yyvsp[-2].var));
        emit("v_%s.tag = \"p\"; v_%s.val = \"%s\";\n", (yyvsp[-2].var), (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1368 "parser.tab.c"
    break;

  case 21: /* assign: TOK_QUA TOK_IDENT TOK_ASSIGN TOK_NUMBER  */
#line 176 "parser.y"
      { usevar((yyvsp[-2].var));
        emit("v_%s.tag = \"qua\"; v_%s.val = \"%d\";\n", (yyvsp[-2].var), (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1375 "parser.tab.c"
    break;

  case 22: /* assign: TOK_IDENT TOK_ASSIGN TOK_STRING  */
#line 179 "parser.y"
      { usevar((yyvsp[-2].var));
        emit("v_%s.val = \"%s\";\n", (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1382 "parser.tab.c"
    break;

  case 25: /* name_item: TOK_IDENT  */
#line 190 "parser.y"
      { out_var((yyvsp[0].var)); }
#line 1388 "parser.tab.c"
    break;

  case 26: /* name_item: '['  */
#line 192 "parser.y"
      { emit("printf(\"<div>\\n\");\n"); }
#line 1394 "parser.tab.c"
    break;

  case 27: /* name_item: ']'  */
#line 194 "parser.y"
      { emit("printf(\"</div>\\n\");\n"); }
#line 1400 "parser.tab.c"
    break;

  case 32: /* param: TOK_P TOK_IDENT  */
#line 208 "parser.y"
                       { add_param("p",  (yyvsp[0].var)); }
#line 1406 "parser.tab.c"
    break;

  case 33: /* param: TOK_H1 TOK_IDENT  */
#line 209 "parser.y"
                       { add_param("h1", (yyvsp[0].var)); }
#line 1412 "parser.tab.c"
    break;

  case 34: /* param: TOK_QUA TOK_IDENT  */
#line 210 "parser.y"
                        { add_param("qua", (yyvsp[0].var)); }
#line 1418 "parser.tab.c"
    break;

  case 39: /* arg: TOK_STRING  */
#line 225 "parser.y"
      { if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "mkval(\"%s\")", (yyvsp[0].var)); }
#line 1424 "parser.tab.c"
    break;

  case 40: /* arg: TOK_NUMBER  */
#line 227 "parser.y"
      { if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "mkval(\"%d\")", (yyvsp[0].val)); }
#line 1430 "parser.tab.c"
    break;

  case 41: /* arg: TOK_IDENT  */
#line 229 "parser.y"
      { usevar((yyvsp[0].var));
        if (nargs < MAX_ARGS) sprintf(argbuf[nargs++], "v_%s", (yyvsp[0].var)); }
#line 1437 "parser.tab.c"
    break;

  case 42: /* fcond: TOK_IDENT TOK_GT TOK_NUMBER  */
#line 234 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) > %d",  (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1443 "parser.tab.c"
    break;

  case 43: /* fcond: TOK_IDENT TOK_LT TOK_NUMBER  */
#line 235 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) < %d",  (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1449 "parser.tab.c"
    break;

  case 44: /* fcond: TOK_IDENT TOK_GTE TOK_NUMBER  */
#line 236 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) >= %d", (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1455 "parser.tab.c"
    break;

  case 45: /* fcond: TOK_IDENT TOK_LTE TOK_NUMBER  */
#line 237 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) <= %d", (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1461 "parser.tab.c"
    break;

  case 46: /* fcond: TOK_IDENT TOK_EQ TOK_NUMBER  */
#line 238 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) == %d", (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1467 "parser.tab.c"
    break;

  case 47: /* fcond: TOK_IDENT TOK_NEQ TOK_NUMBER  */
#line 239 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "atoi(v_%s.val) != %d", (yyvsp[-2].var), (yyvsp[0].val)); }
#line 1473 "parser.tab.c"
    break;

  case 48: /* fcond: TOK_IDENT TOK_GT TOK_STRING  */
#line 240 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") > 0",  (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1479 "parser.tab.c"
    break;

  case 49: /* fcond: TOK_IDENT TOK_LT TOK_STRING  */
#line 241 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") < 0",  (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1485 "parser.tab.c"
    break;

  case 50: /* fcond: TOK_IDENT TOK_GTE TOK_STRING  */
#line 242 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") >= 0", (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1491 "parser.tab.c"
    break;

  case 51: /* fcond: TOK_IDENT TOK_LTE TOK_STRING  */
#line 243 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") <= 0", (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1497 "parser.tab.c"
    break;

  case 52: /* fcond: TOK_IDENT TOK_EQ TOK_STRING  */
#line 244 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") == 0", (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1503 "parser.tab.c"
    break;

  case 53: /* fcond: TOK_IDENT TOK_NEQ TOK_STRING  */
#line 245 "parser.y"
                                   { usevar((yyvsp[-2].var)); sprintf((yyval.var), "strcmp(v_%s.val, \"%s\") != 0", (yyvsp[-2].var), (yyvsp[0].var)); }
#line 1509 "parser.tab.c"
    break;

  case 58: /* $@7: %empty  */
#line 260 "parser.y"
      { emit("if (%s) {\n", (yyvsp[-1].var)); }
#line 1515 "parser.tab.c"
    break;

  case 59: /* $@8: %empty  */
#line 262 "parser.y"
      { emit("} else {\n"); }
#line 1521 "parser.tab.c"
    break;

  case 60: /* fblock_stmt: TOK_IF fcond ',' $@7 fblock ',' TOK_ELSE $@8 fblock  */
#line 264 "parser.y"
      { emit("}\n"); }
#line 1527 "parser.tab.c"
    break;

  case 62: /* $@9: %empty  */
#line 267 "parser.y"
      { emit("for (int _i = 0; _i < %d; _i++) {\n", (yyvsp[-1].val)); }
#line 1533 "parser.tab.c"
    break;

  case 63: /* fblock_stmt: TOK_GEN TOK_NUMBER TOK_MAKE $@9 name_list  */
#line 269 "parser.y"
      { emit("}\n"); }
#line 1539 "parser.tab.c"
    break;


#line 1543 "parser.tab.c"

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

#line 272 "parser.y"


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
