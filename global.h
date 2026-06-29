#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* -------- 终结符编码 -------- */
#define SY_IF       0
#define SY_THEN     1
#define SY_ELSE     2
#define SY_WHILE    3
#define SY_BEGIN    4
#define SY_DO       5
#define SY_END      6
#define SEMICOLON   8
#define JINGHAO     10
#define PLUS        34
#define TIMES       36
#define BECOMES     38
#define OP_AND      39
#define OP_OR       40
#define OP_NOT      41
#define ROP         42
#define LPARENT     48
#define RPARENT     49
#define IDENT       56
#define INTCONST    57
#define EOF_SYM     (-1)

/* -------- 非终结符编码 -------- */
#define NT_Sp   100   /* S' 增广 */
#define NT_S    101
#define NT_L    102
#define NT_A    103
#define NT_M    104
#define NT_N    105
#define NT_W    106
#define NT_B    107
#define NT_C    108
#define NT_D    109
#define NT_E    110
#define NT_T    111
#define NT_F    112

/* -------- 表尺寸 -------- */
#define MAX_STATES    300
#define MAX_PRODS     30
#define MAX_RHS_LEN   10
#define TERM_COUNT    21   /* 终结符种数（含EOF） */
#define NT_COUNT      13   /* 非终结符种数 */
#define MAX_ITEMS     500
#define MAX_ITEMSETS  300
#define MAX_QUADS     4096

/* -------- 语义值类型标记 -------- */
#define BOOL_ATTR   1
#define EXPR_ATTR   2
#define STMT_ATTR   3
#define MARKER_ATTR 4
#define TERM_ATTR   5

#endif /* GLOBAL_H */
