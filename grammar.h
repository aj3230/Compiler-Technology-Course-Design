#ifndef GRAMMAR_H
#define GRAMMAR_H
#include "global.h"

/* -------- 产生式 -------- */
typedef struct {
    int lhs;
    int rhs[MAX_RHS_LEN];
    int rhs_len;
    int prod_id;
} Production;

extern Production prods[MAX_PRODS];
extern int        num_prods;

/* -------- FIRST / FOLLOW（位向量） -------- */
/* 终结符索引 0..TERM_COUNT-1，ε用最高位 bit31 */
typedef unsigned int BitSet;
#define BIT_EPS   (1u << 31)
#define BSET(i)   (1u << (i))

extern BitSet first_set [NT_COUNT];
extern BitSet follow_set[NT_COUNT];

/* -------- LR(0) 项目集 -------- */
typedef struct { int prod; int dot; } Item;

typedef struct {
    Item items[MAX_ITEMS];
    int  num_items;
} ItemSet;

extern ItemSet itemsets[MAX_ITEMSETS];
extern int     num_itemsets;

/* trans[state][sym_idx] = 目标状态，-1=无转移
   sym_idx: 0..TERM_COUNT-1 为终结符，TERM_COUNT.. 为非终结符 */
extern int trans[MAX_STATES][TERM_COUNT + NT_COUNT];

/* -------- SLR(1) 分析表 -------- */
typedef enum { ACT_ERROR=0, ACT_SHIFT, ACT_REDUCE, ACT_ACCEPT } ActType;
typedef struct { ActType type; int val; } Action;

extern Action action_table[MAX_STATES][TERM_COUNT];
extern int    goto_table  [MAX_STATES][NT_COUNT];

/* -------- API -------- */
void grammar_init(void);
int  term_to_idx (int sym);   /* 终结符原始码 → 0..TERM_COUNT-1 */
int  nt_to_idx   (int sym);   /* 非终结符原始码 → 0..NT_COUNT-1 */
int  idx_to_term (int idx);
int  idx_to_nt   (int idx);

void compute_first (void);
void compute_follow(void);
void build_lr0_automaton(void);
void build_slr_table(void);

/* 计算符号串 syms[0..len-1] 的 FIRST 集 */
BitSet first_of_string(int *syms, int len);

#endif /* GRAMMAR_H */
