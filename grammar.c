#include "grammar.h"
#include <stdarg.h>

Production prods[MAX_PRODS];
int        num_prods = 0;

BitSet first_set [NT_COUNT];
BitSet follow_set[NT_COUNT];

ItemSet itemsets[MAX_ITEMSETS];
int     num_itemsets = 0;

int trans[MAX_STATES][TERM_COUNT + NT_COUNT];

Action action_table[MAX_STATES][TERM_COUNT];
int    goto_table  [MAX_STATES][NT_COUNT];

/* ================================================================
   终结符 / 非终结符  <->  连续下标  映射
   ================================================================ */

/* 终结符原始码列表（顺序即下标） */
static const int term_codes[TERM_COUNT] = {
    SY_IF, SY_THEN, SY_ELSE, SY_WHILE, SY_BEGIN, SY_DO, SY_END,
    SEMICOLON, JINGHAO,
    PLUS, TIMES, BECOMES,
    OP_AND, OP_OR, OP_NOT,
    ROP,
    LPARENT, RPARENT,
    IDENT, INTCONST,
    EOF_SYM
};
/* 对应下标：
   0=if 1=then 2=else 3=while 4=begin 5=do 6=end
   7=;  8=#
   9=+  10=*  11=:=
   12=and 13=or 14=not
   15=rop
   16=(  17=)
   18=ident 19=intconst
   20=EOF
*/

static const int nt_codes[NT_COUNT] = {
    NT_Sp, NT_S, NT_L, NT_A, NT_M, NT_N, NT_W,
    NT_B, NT_C, NT_D, NT_E, NT_T, NT_F
};

int term_to_idx(int sym) {
    for (int i = 0; i < TERM_COUNT; i++)
        if (term_codes[i] == sym) return i;
    return -1;
}

int nt_to_idx(int sym) {
    for (int i = 0; i < NT_COUNT; i++)
        if (nt_codes[i] == sym) return i;
    return -1;
}

int idx_to_term(int idx) { return (idx >= 0 && idx < TERM_COUNT) ? term_codes[idx] : -999; }
int idx_to_nt  (int idx) { return (idx >= 0 && idx < NT_COUNT)   ? nt_codes[idx]   : -999; }

static int is_terminal(int sym)    { return term_to_idx(sym) >= 0; }
static int is_nonterminal(int sym) { return nt_to_idx(sym)   >= 0; }

/* ================================================================
   grammar_init: 填写 25 条产生式
   ================================================================ */

static void add_prod(int lhs, int rhs_len, ...) {
    Production *p = &prods[num_prods];
    p->lhs     = lhs;
    p->rhs_len = rhs_len;
    p->prod_id = num_prods;
    va_list ap;
    va_start(ap, rhs_len);
    for (int i = 0; i < rhs_len; i++)
        p->rhs[i] = va_arg(ap, int);
    va_end(ap);
    num_prods++;
}

void grammar_init(void) {
    num_prods = 0;
    /* P0:  S' → S */
    add_prod(NT_Sp, 1, NT_S);
    /* P1:  S → if B then M S else N S */
    add_prod(NT_S, 8, SY_IF, NT_B, SY_THEN, NT_M, NT_S, SY_ELSE, NT_N, NT_S);
    /* P2:  S → while W B do M S */
    add_prod(NT_S, 6, SY_WHILE, NT_W, NT_B, SY_DO, NT_M, NT_S);
    /* P3:  S → begin L end */
    add_prod(NT_S, 3, SY_BEGIN, NT_L, SY_END);
    /* P4:  S → A */
    add_prod(NT_S, 1, NT_A);
    /* P5:  L → L ; M S */
    add_prod(NT_L, 4, NT_L, SEMICOLON, NT_M, NT_S);
    /* P6:  L → S */
    add_prod(NT_L, 1, NT_S);
    /* P7:  A → i := E */
    add_prod(NT_A, 3, IDENT, BECOMES, NT_E);
    /* P8:  M → ε */
    add_prod(NT_M, 0);
    /* P9:  N → ε */
    add_prod(NT_N, 0);
    /* P10: W → ε */
    add_prod(NT_W, 0);
    /* P11: B → B or M C */
    add_prod(NT_B, 4, NT_B, OP_OR, NT_M, NT_C);
    /* P12: B → C */
    add_prod(NT_B, 1, NT_C);
    /* P13: C → C and M D */
    add_prod(NT_C, 4, NT_C, OP_AND, NT_M, NT_D);
    /* P14: C → D */
    add_prod(NT_C, 1, NT_D);
    /* P15: D → not D */
    add_prod(NT_D, 2, OP_NOT, NT_D);
    /* P16: D → ( B ) */
    add_prod(NT_D, 3, LPARENT, NT_B, RPARENT);
    /* P17: D → i rop i */
    add_prod(NT_D, 3, IDENT, ROP, IDENT);
    /* P18: D → i */
    add_prod(NT_D, 1, IDENT);
    /* P19: E → E + T */
    add_prod(NT_E, 3, NT_E, PLUS, NT_T);
    /* P20: E → T */
    add_prod(NT_E, 1, NT_T);
    /* P21: T → T * F */
    add_prod(NT_T, 3, NT_T, TIMES, NT_F);
    /* P22: T → F */
    add_prod(NT_T, 1, NT_F);
    /* P23: F → ( E ) */
    add_prod(NT_F, 3, LPARENT, NT_E, RPARENT);
    /* P24: F → i */
    add_prod(NT_F, 1, IDENT);
    /* P25: F → num */
    add_prod(NT_F, 1, INTCONST);
}

/* ================================================================
   FIRST / FOLLOW
   ================================================================ */

BitSet first_of_string(int *syms, int len) {
    BitSet res = 0;
    for (int i = 0; i < len; i++) {
        int s = syms[i];
        if (is_terminal(s)) {
            res |= BSET(term_to_idx(s));
            return res;   /* 终结符后不含 ε */
        } else {
            int ni = nt_to_idx(s);
            res |= (first_set[ni] & ~BIT_EPS);
            if (!(first_set[ni] & BIT_EPS)) return res;
        }
    }
    res |= BIT_EPS;
    return res;
}

void compute_first(void) {
    memset(first_set, 0, sizeof(first_set));
    /* M/N/W → ε */
    first_set[nt_to_idx(NT_M)] |= BIT_EPS;
    first_set[nt_to_idx(NT_N)] |= BIT_EPS;
    first_set[nt_to_idx(NT_W)] |= BIT_EPS;

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int p = 0; p < num_prods; p++) {
            Production *pr = &prods[p];
            int ni = nt_to_idx(pr->lhs);
            BitSet old = first_set[ni];

            if (pr->rhs_len == 0) {
                first_set[ni] |= BIT_EPS;
            } else {
                BitSet add = first_of_string(pr->rhs, pr->rhs_len);
                first_set[ni] |= add;
            }
            if (first_set[ni] != old) changed = 1;
        }
    }
}

void compute_follow(void) {
    memset(follow_set, 0, sizeof(follow_set));
    /* FOLLOW(S') = {EOF} */
    follow_set[nt_to_idx(NT_Sp)] |= BSET(term_to_idx(EOF_SYM));

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int p = 0; p < num_prods; p++) {
            Production *pr = &prods[p];
            int lhs_ni = nt_to_idx(pr->lhs);
            for (int i = 0; i < pr->rhs_len; i++) {
                int sym = pr->rhs[i];
                if (!is_nonterminal(sym)) continue;
                int ni = nt_to_idx(sym);
                BitSet old = follow_set[ni];

                /* FIRST(β) 中非ε部分加入 FOLLOW(sym) */
                BitSet fb = first_of_string(pr->rhs + i + 1, pr->rhs_len - i - 1);
                follow_set[ni] |= (fb & ~BIT_EPS);

                /* 若 β 可推出 ε，加入 FOLLOW(lhs) */
                if (fb & BIT_EPS)
                    follow_set[ni] |= follow_set[lhs_ni];

                if (follow_set[ni] != old) changed = 1;
            }
        }
    }
}

/* ================================================================
   LR(0) 规范项目集
   ================================================================ */

static int item_equal(Item a, Item b) {
    return a.prod == b.prod && a.dot == b.dot;
}

static void itemset_add(ItemSet *I, Item it) {
    for (int i = 0; i < I->num_items; i++)
        if (item_equal(I->items[i], it)) return;
    I->items[I->num_items++] = it;
}

static ItemSet closure_of(ItemSet *I) {
    ItemSet J = *I;
    int changed = 1;
    while (changed) {
        changed = 0;
        int sz = J.num_items;
        for (int k = 0; k < sz; k++) {
            Item it = J.items[k];
            Production *pr = &prods[it.prod];
            if (it.dot >= pr->rhs_len) continue;
            int sym = pr->rhs[it.dot];
            if (!is_nonterminal(sym)) continue;
            for (int p = 0; p < num_prods; p++) {
                if (prods[p].lhs == sym) {
                    Item ni; ni.prod = p; ni.dot = 0;
                    int old = J.num_items;
                    itemset_add(&J, ni);
                    if (J.num_items > old) changed = 1;
                }
            }
        }
        sz = J.num_items;  /* 更新大小再循环 */
        (void)sz;
    }
    return J;
}

static ItemSet goto_set(ItemSet *I, int sym) {
    ItemSet moved; moved.num_items = 0;
    for (int k = 0; k < I->num_items; k++) {
        Item it = I->items[k];
        Production *pr = &prods[it.prod];
        if (it.dot < pr->rhs_len && pr->rhs[it.dot] == sym) {
            Item ni; ni.prod = it.prod; ni.dot = it.dot + 1;
            itemset_add(&moved, ni);
        }
    }
    if (moved.num_items == 0) return moved;
    return closure_of(&moved);
}

static int itemset_equal(ItemSet *A, ItemSet *B) {
    if (A->num_items != B->num_items) return 0;
    for (int i = 0; i < A->num_items; i++) {
        int found = 0;
        for (int j = 0; j < B->num_items; j++)
            if (item_equal(A->items[i], B->items[j])) { found = 1; break; }
        if (!found) return 0;
    }
    return 1;
}

static int find_or_add_itemset(ItemSet *I) {
    for (int i = 0; i < num_itemsets; i++)
        if (itemset_equal(&itemsets[i], I)) return i;
    if (num_itemsets >= MAX_ITEMSETS) {
        fprintf(stderr, "Too many itemsets\n"); exit(1);
    }
    itemsets[num_itemsets] = *I;
    return num_itemsets++;
}

void build_lr0_automaton(void) {
    num_itemsets = 0;
    memset(trans, -1, sizeof(trans));

    /* I0 = closure({[S'→·S]}) */
    ItemSet I0; I0.num_items = 0;
    Item start; start.prod = 0; start.dot = 0;
    itemset_add(&I0, start);
    I0 = closure_of(&I0);
    find_or_add_itemset(&I0);

    /* BFS */
    int queue[MAX_ITEMSETS], head = 0, tail = 0;
    queue[tail++] = 0;

    while (head < tail) {
        int si = queue[head++];
        /* 收集 dot 位置上的符号 */
        for (int k = 0; k < itemsets[si].num_items; k++) {
            Item it = itemsets[si].items[k];
            Production *pr = &prods[it.prod];
            if (it.dot >= pr->rhs_len) continue;
            int sym = pr->rhs[it.dot];

            /* 计算 sym 的通用下标 */
            int sidx;
            if (is_terminal(sym))    sidx = term_to_idx(sym);
            else                     sidx = TERM_COUNT + nt_to_idx(sym);

            if (sidx < 0) continue;
            if (trans[si][sidx] >= 0) continue;  /* 已处理 */

            ItemSet G = goto_set(&itemsets[si], sym);
            if (G.num_items == 0) continue;
            int di = find_or_add_itemset(&G);
            trans[si][sidx] = di;
            /* 若是新状态，加入队列 */
            int already = 0;
            for (int q = head; q < tail; q++) if (queue[q] == di) { already=1; break; }
            if (!already) queue[tail++] = di;
        }
    }
}

/* ================================================================
   SLR(1) 分析表
   ================================================================ */

void build_slr_table(void) {
    memset(action_table, 0, sizeof(action_table));
    for (int i = 0; i < MAX_STATES; i++)
        for (int j = 0; j < NT_COUNT; j++)
            goto_table[i][j] = -1;

    for (int si = 0; si < num_itemsets; si++) {
        for (int k = 0; k < itemsets[si].num_items; k++) {
            Item it = itemsets[si].items[k];
            Production *pr = &prods[it.prod];

            if (it.dot < pr->rhs_len) {
                int sym = pr->rhs[it.dot];
                int sidx;
                if (is_terminal(sym)) {
                    sidx = term_to_idx(sym);
                    int di = trans[si][sidx];
                    if (di >= 0) {
                        Action a; a.type = ACT_SHIFT; a.val = di;
                        /* 冲突检测：else 冲突优先 shift */
                        if (action_table[si][sidx].type == ACT_REDUCE) {
                            action_table[si][sidx] = a; /* shift wins */
                        } else if (action_table[si][sidx].type == ACT_ERROR) {
                            action_table[si][sidx] = a;
                        }
                    }
                } else {
                    /* 非终结符 → GOTO 表 */
                    int ni = nt_to_idx(sym);
                    int di = trans[si][TERM_COUNT + ni];
                    if (di >= 0) goto_table[si][ni] = di;
                }
            } else {
                /* 规约项目 */
                if (pr->lhs == NT_Sp) {
                    /* [S'→S·] → accept */
                    int eof_idx = term_to_idx(EOF_SYM);
                    Action a; a.type = ACT_ACCEPT; a.val = 0;
                    action_table[si][eof_idx] = a;
                } else {
                    int lhs_ni = nt_to_idx(pr->lhs);
                    BitSet fw = follow_set[lhs_ni];
                    for (int ti = 0; ti < TERM_COUNT; ti++) {
                        if (!(fw & BSET(ti))) continue;
                        Action a; a.type = ACT_REDUCE; a.val = pr->prod_id;
                        if (action_table[si][ti].type == ACT_SHIFT) {
                            /* shift-reduce 冲突：保留 shift（悬挂 else 策略） */
                        } else {
                            action_table[si][ti] = a;
                        }
                    }
                }
            }
        }
    }
}
