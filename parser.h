#ifndef PARSER_H
#define PARSER_H
#include "global.h"
#include "codegen.h"
#include "grammar.h"
#include "lexer.h"

/* -------- 语义值 -------- */
typedef struct {
    int type;
    union {
        struct { int true_list; int false_list; } b;
        struct { char place[32]; } e;
        struct { int next_list; } s;
        struct { int quad; } m;
        char token_val[64];
    };
    int rop_type;
} SemVal;

/* -------- bool_stack 侧道 -------- */
#define BOOL_STACK_MAX 64
typedef struct { int true_list; int false_list; } BoolAttr;

extern BoolAttr bool_stack[BOOL_STACK_MAX];
extern int      bool_stack_top;

void     push_bool(int tl, int fl);
BoolAttr peek_bool(void);
BoolAttr pop_bool (void);

/* -------- 分析栈 -------- */
#define PARSE_STACK_MAX 1024
typedef struct {
    int    state;
    int    sym;
    SemVal semval;
} StackEntry;

extern StackEntry parse_stack[PARSE_STACK_MAX];
extern int        stack_top;

void parse(FILE *input, FILE *output);

#endif /* PARSER_H */
