#ifndef CODEGEN_H
#define CODEGEN_H
#include "global.h"

typedef struct {
    char op    [8];
    char arg1  [32];
    char arg2  [32];
    char result[32];
} Quad;

extern Quad quads[MAX_QUADS];
extern int  next_quad;   /* 从 100 开始 */

void codegen_init(void);
int  emit(const char *op, const char *a1, const char *a2, const char *res);
void backpatch(int list, int target);
int  merge_list(int l1, int l2);
int  make_list(int quad_no);
void new_temp(char *buf);
void output_quads(FILE *fp);

#endif /* CODEGEN_H */
