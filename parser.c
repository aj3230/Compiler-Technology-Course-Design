#include "parser.h"

BoolAttr bool_stack[BOOL_STACK_MAX];
int      bool_stack_top = -1;

StackEntry parse_stack[PARSE_STACK_MAX];
int        stack_top = 0;

void push_bool(int tl, int fl) {
    if (bool_stack_top + 1 >= BOOL_STACK_MAX) {
        fprintf(stderr, "bool_stack overflow\n"); exit(1);
    }
    bool_stack_top++;
    bool_stack[bool_stack_top].true_list  = tl;
    bool_stack[bool_stack_top].false_list = fl;
}

BoolAttr peek_bool(void) {
    if (bool_stack_top < 0) {
        fprintf(stderr, "bool_stack underflow (peek)\n"); exit(1);
    }
    return bool_stack[bool_stack_top];
}

BoolAttr pop_bool(void) {
    if (bool_stack_top < 0) {
        fprintf(stderr, "bool_stack underflow (pop)\n"); exit(1);
    }
    return bool_stack[bool_stack_top--];
}

/* ====================================================
   辅助：关系运算符 → 跳转操作符字符串
   ==================================================== */
static const char *rop_to_jop(int rop_type) {
    switch (rop_type) {
        case 0: return "j<";
        case 1: return "j<=";
        case 2: return "j>";
        case 3: return "j>=";
        case 4: return "j=";
        case 5: return "j<>";
        default: return "j=";
    }
}

/* ====================================================
   语义动作：根据产生式编号执行
   rhs[0..rhs_len-1] 是语义栈上对应的条目（从左到右）
   ==================================================== */
static SemVal semantic_action(int prod_id, StackEntry *rhs, int rhs_len) {
    SemVal res;
    memset(&res, 0, sizeof(res));
    char tmp[32];

    switch (prod_id) {

    /* P0: S' → S  (接受，不需要额外动作) */
    case 0:
        res = rhs[0].semval;
        break;

    /* P1: S → if B then M S1 else N S2
       rhs: [0]=if [1]=B [2]=then [3]=M [4]=S1 [5]=else [6]=N [7]=S2 */
    case 1: {
        BoolAttr b = pop_bool();
        SemVal M1  = rhs[3].semval;   /* M after then */
        SemVal S1  = rhs[4].semval;
        SemVal N_  = rhs[6].semval;   /* N */
        SemVal S2  = rhs[7].semval;

        backpatch(b.true_list, M1.m.quad);   /* B真 → then分支入口 */

        res.type       = STMT_ATTR;
        res.s.next_list = merge_list(S1.s.next_list,
                          merge_list(make_list(N_.m.quad), S2.s.next_list));
        break;
    }

    /* P2: S → while W B do M S1
       rhs: [0]=while [1]=W [2]=B [3]=do [4]=M [5]=S1 */
    case 2: {
        BoolAttr b = pop_bool();
        SemVal W_  = rhs[1].semval;
        SemVal M_  = rhs[4].semval;
        SemVal S1  = rhs[5].semval;

        backpatch(b.true_list, M_.m.quad);        /* B真 → 循环体入口 */
        backpatch(S1.s.next_list, W_.m.quad);     /* 循环体出口 → while头 */
        sprintf(tmp, "%d", W_.m.quad);
        emit("j", "-", "-", tmp);                 /* 无条件跳回 */

        res.type       = STMT_ATTR;
        res.s.next_list = b.false_list;
        break;
    }

    /* P3: S → begin L end */
    case 3:
        res.type        = STMT_ATTR;
        res.s.next_list = rhs[1].semval.s.next_list;
        break;

    /* P4: S → A */
    case 4:
        res.type        = STMT_ATTR;
        res.s.next_list = rhs[0].semval.s.next_list;
        break;

    /* P5: L → L ; M S
       rhs: [0]=L1 [1]=; [2]=M [3]=S */
    case 5:
        backpatch(rhs[0].semval.s.next_list, rhs[2].semval.m.quad);
        res.type        = STMT_ATTR;
        res.s.next_list = rhs[3].semval.s.next_list;
        break;

    /* P6: L → S */
    case 6:
        res.type        = STMT_ATTR;
        res.s.next_list = rhs[0].semval.s.next_list;
        break;

    /* P7: A → i := E
       rhs: [0]=i [1]=:= [2]=E */
    case 7:
        emit(":=", rhs[2].semval.e.place, "-", rhs[0].semval.token_val);
        res.type        = STMT_ATTR;
        res.s.next_list = 0;
        break;

    /* P8: M → ε */
    case 8:
        res.type   = MARKER_ATTR;
        res.m.quad = next_quad;
        break;

    /* P9: N → ε  (else 前，生成无条件跳转，回填 B.false_list) */
    case 9: {
        BoolAttr b = peek_bool();   /* 不弹出 */
        int q = emit("j", "-", "-", "0");
        backpatch(b.false_list, next_quad);  /* B假 → else入口 */
        res.type   = MARKER_ATTR;
        res.m.quad = q;
        break;
    }

    /* P10: W → ε */
    case 10:
        res.type   = MARKER_ATTR;
        res.m.quad = next_quad;
        break;

    /* P11: B → B1 or M C
       rhs: [0]=B1 [1]=or [2]=M [3]=C */
    case 11: {
        int tl = merge_list(rhs[0].semval.b.true_list,  rhs[3].semval.b.true_list);
        int fl = rhs[3].semval.b.false_list;
        backpatch(rhs[0].semval.b.false_list, rhs[2].semval.m.quad); /* B1假→C入口 */
        /* B1 在规约时已经 push（由其自身的 P12 链），现在弹出 B1 的，换成合并后的 */
        pop_bool();
        res.type         = BOOL_ATTR;
        res.b.true_list  = tl;
        res.b.false_list = fl;
        push_bool(tl, fl);
        break;
    }

    /* P12: B → C
       B→C 表明这个 B 是一个完整的布尔表达式
       push 到 bool_stack 供 N→ε 和 S→if/while 使用 */
    case 12:
        res.type         = BOOL_ATTR;
        res.b.true_list  = rhs[0].semval.b.true_list;
        res.b.false_list = rhs[0].semval.b.false_list;
        push_bool(res.b.true_list, res.b.false_list);
        break;

    /* P13: C → C1 and M D
       rhs: [0]=C1 [1]=and [2]=M [3]=D */
    case 13: {
        backpatch(rhs[0].semval.b.true_list, rhs[2].semval.m.quad); /* C1真→D入口 */
        res.type         = BOOL_ATTR;
        res.b.true_list  = rhs[3].semval.b.true_list;
        res.b.false_list = merge_list(rhs[0].semval.b.false_list, rhs[3].semval.b.false_list);
        break;
    }

    /* P14: C → D */
    case 14:
        res.type         = BOOL_ATTR;
        res.b.true_list  = rhs[0].semval.b.true_list;
        res.b.false_list = rhs[0].semval.b.false_list;
        break;

    /* P15: D → not D1 */
    case 15:
        res.type         = BOOL_ATTR;
        res.b.true_list  = rhs[1].semval.b.false_list;
        res.b.false_list = rhs[1].semval.b.true_list;
        break;

    /* P16: D → ( B ) */
    case 16:
        /* B 被 push 了（由 P11/P12 push），括号上下文中弹出 */
        pop_bool();
        res.type         = BOOL_ATTR;
        res.b.true_list  = rhs[1].semval.b.true_list;
        res.b.false_list = rhs[1].semval.b.false_list;
        break;

    /* P17: D → i rop i
       rhs: [0]=i [1]=rop [2]=i */
    case 17: {
        const char *jop = rop_to_jop(rhs[1].semval.rop_type);
        int qt = emit(jop, rhs[0].semval.token_val, rhs[2].semval.token_val, "0");
        int qf = emit("j", "-", "-", "0");
        res.type         = BOOL_ATTR;
        res.b.true_list  = make_list(qt);
        res.b.false_list = make_list(qf);
        break;
    }

    /* P18: D → i（单个标识符当布尔值，jt/jf） */
    case 18: {
        int qt = emit("jt", rhs[0].semval.token_val, "-", "0");
        int qf = emit("jf", rhs[0].semval.token_val, "-", "0");
        res.type         = BOOL_ATTR;
        res.b.true_list  = make_list(qt);
        res.b.false_list = make_list(qf);
        break;
    }

    /* P19: E → E + T */
    case 19:
        new_temp(tmp);
        emit("+", rhs[0].semval.e.place, rhs[2].semval.e.place, tmp);
        res.type = EXPR_ATTR;
        strcpy(res.e.place, tmp);
        break;

    /* P20: E → T */
    case 20:
        res.type = EXPR_ATTR;
        strcpy(res.e.place, rhs[0].semval.e.place);
        break;

    /* P21: T → T * F */
    case 21:
        new_temp(tmp);
        emit("*", rhs[0].semval.e.place, rhs[2].semval.e.place, tmp);
        res.type = EXPR_ATTR;
        strcpy(res.e.place, tmp);
        break;

    /* P22: T → F */
    case 22:
        res.type = EXPR_ATTR;
        strcpy(res.e.place, rhs[0].semval.e.place);
        break;

    /* P23: F → ( E ) */
    case 23:
        res.type = EXPR_ATTR;
        strcpy(res.e.place, rhs[1].semval.e.place);
        break;

    /* P24: F → i（ident） */
    case 24:
        res.type = EXPR_ATTR;
        strcpy(res.e.place, rhs[0].semval.token_val);
        break;

    /* P25: F → num（intconst） */
    case 25:
        res.type = EXPR_ATTR;
        strcpy(res.e.place, rhs[0].semval.token_val);
        break;

    default:
        fprintf(stderr, "Unknown prod_id %d\n", prod_id);
        break;
    }

    return res;
}

/* ====================================================
   表驱动分析主循环
   ==================================================== */
void parse(FILE *input, FILE *output) {
    lexer_init(input);
    Token tok = lexer_next();

    stack_top = 0;
    parse_stack[0].state = 0;
    parse_stack[0].sym   = -999;
    memset(&parse_stack[0].semval, 0, sizeof(SemVal));

    while (1) {
        int    state = parse_stack[stack_top].state;
        int    a     = tok.sym;
        int    aidx  = term_to_idx(a);

        if (aidx < 0) {
            fprintf(stderr, "Unrecognized token sym=%d val='%s'\n", tok.sym, tok.val);
            exit(1);
        }

        Action act = action_table[state][aidx];

        if (act.type == ACT_SHIFT) {
            stack_top++;
            if (stack_top >= PARSE_STACK_MAX) {
                fprintf(stderr, "Parse stack overflow\n"); exit(1);
            }
            parse_stack[stack_top].state        = act.val;
            parse_stack[stack_top].sym          = a;
            memset(&parse_stack[stack_top].semval, 0, sizeof(SemVal));
            parse_stack[stack_top].semval.type  = TERM_ATTR;
            parse_stack[stack_top].semval.rop_type = tok.rop_type;
            strncpy(parse_stack[stack_top].semval.token_val, tok.val, 63);
            tok = lexer_next();

        } else if (act.type == ACT_REDUCE) {
            int prod = act.val;
            Production *p = &prods[prod];
            int rlen = p->rhs_len;

            StackEntry rhs[MAX_RHS_LEN];
            for (int i = 0; i < rlen; i++)
                rhs[i] = parse_stack[stack_top - rlen + 1 + i];

            SemVal result = semantic_action(prod, rhs, rlen);

            stack_top -= rlen;

            int top_state = parse_stack[stack_top].state;
            int lhs_ni    = nt_to_idx(p->lhs);
            int new_state = goto_table[top_state][lhs_ni];
            if (new_state < 0) {
                fprintf(stderr, "GOTO error at state %d, NT %d\n", top_state, p->lhs);
                exit(1);
            }

            stack_top++;
            parse_stack[stack_top].state  = new_state;
            parse_stack[stack_top].sym    = p->lhs;
            parse_stack[stack_top].semval = result;

        } else if (act.type == ACT_ACCEPT) {
            /* 程序结束，回填剩余 next_list（若有）到 next_quad */
            SemVal top = parse_stack[stack_top].semval;
            if (top.type == STMT_ATTR && top.s.next_list != 0)
                backpatch(top.s.next_list, next_quad);
            output_quads(output);
            break;

        } else {
            fprintf(stderr, "Syntax error: state=%d sym=%d('%s')\n",
                    state, tok.sym, tok.val);
            exit(1);
        }
    }
}
