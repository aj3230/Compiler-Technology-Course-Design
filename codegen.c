#include "codegen.h"

Quad quads[MAX_QUADS];
int  next_quad = 100;
static int temp_cnt = 0;

void codegen_init(void) {
    next_quad = 100;
    temp_cnt  = 0;
    memset(quads, 0, sizeof(quads));
}

int emit(const char *op, const char *a1, const char *a2, const char *res) {
    int n = next_quad++;
    strncpy(quads[n].op,     op  ? op  : "-", 7);
    strncpy(quads[n].arg1,   a1  ? a1  : "-", 31);
    strncpy(quads[n].arg2,   a2  ? a2  : "-", 31);
    strncpy(quads[n].result, res ? res : "0",  31);
    quads[n].op[7] = quads[n].arg1[31] = quads[n].arg2[31] = quads[n].result[31] = '\0';
    return n;
}

/* 遍历回填链，将所有 result 改为 target */
void backpatch(int list, int target) {
    char tgt[16];
    sprintf(tgt, "%d", target);
    int cur = list;
    while (cur != 0) {
        int nxt = atoi(quads[cur].result);
        strcpy(quads[cur].result, tgt);
        cur = nxt;
    }
}

/* 合并两条回填链，返回新链头 */
int merge_list(int l1, int l2) {
    if (l1 == 0) return l2;
    if (l2 == 0) return l1;
    int cur = l1;
    while (atoi(quads[cur].result) != 0)
        cur = atoi(quads[cur].result);
    char buf[16];
    sprintf(buf, "%d", l2);
    strcpy(quads[cur].result, buf);
    return l1;
}

/* 以 quad_no 为唯一节点构造链表 */
int make_list(int quad_no) {
    /* quad_no 的 result 在 emit 时已初始化为 "0" */
    return quad_no;
}

void new_temp(char *buf) {
    sprintf(buf, "T%d", ++temp_cnt);
}

void output_quads(FILE *fp) {
    for (int i = 100; i < next_quad; i++) {
        fprintf(fp, "%d (%s, %s, %s, %s)\n",
                i,
                quads[i].op,
                quads[i].arg1,
                quads[i].arg2,
                quads[i].result);
    }
    fprintf(fp, "%d\n", next_quad);
}
