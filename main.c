#include "global.h"
#include "grammar.h"
#include "codegen.h"
#include "parser.h"

int main(void) {
    /* 1. 初始化文法，计算 FIRST/FOLLOW，构造 LR(0) 自动机，生成 SLR(1) 表 */
    grammar_init();
    compute_first();
    compute_follow();
    build_lr0_automaton();
    build_slr_table();

    /* 2. 打开输入输出文件 */
    FILE *fin  = fopen("PAS.DAT", "r");
    FILE *fout = fopen("PAS.MED", "w");
    if (!fin)  { perror("Cannot open PAS.DAT"); return 1; }
    if (!fout) { perror("Cannot open PAS.MED"); return 1; }

    /* 3. 初始化四元式表，启动分析 */
    codegen_init();
    parse(fin, fout);

    fclose(fin);
    fclose(fout);
    printf("Done. Output written to PAS.MED\n");
    return 0;
}
