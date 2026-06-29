#include "lexer.h"

static FILE *src;
static int   ch;

static const struct { const char *word; int sym; } keywords[] = {
    {"if",    SY_IF},
    {"then",  SY_THEN},
    {"else",  SY_ELSE},
    {"while", SY_WHILE},
    {"begin", SY_BEGIN},
    {"do",    SY_DO},
    {"end",   SY_END},
    {"and",   OP_AND},
    {"or",    OP_OR},
    {"not",   OP_NOT},
    {NULL, 0}
};

void lexer_init(FILE *fp) {
    src = fp;
    ch  = fgetc(src);
}

Token lexer_next(void) {
    Token tok;
    memset(&tok, 0, sizeof(tok));

    /* 跳过空白 */
    while (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r')
        ch = fgetc(src);

    if (ch == EOF) {
        tok.sym = EOF_SYM;
        return tok;
    }

    /* 标识符或关键字 */
    if (isalpha(ch)) {
        int i = 0;
        while (isalnum(ch) || ch == '_') {
            if (i < 63) tok.val[i++] = (char)ch;
            ch = fgetc(src);
        }
        tok.val[i] = '\0';
        tok.sym = IDENT;
        for (int k = 0; keywords[k].word; k++) {
            if (strcmp(tok.val, keywords[k].word) == 0) {
                tok.sym = keywords[k].sym;
                break;
            }
        }
        return tok;
    }

    /* 整常量 */
    if (isdigit(ch)) {
        int i = 0;
        while (isdigit(ch)) {
            if (i < 63) tok.val[i++] = (char)ch;
            ch = fgetc(src);
        }
        tok.val[i] = '\0';
        tok.sym = INTCONST;
        return tok;
    }

    /* 运算符与分隔符 */
    switch (ch) {
        case '+': tok.sym = PLUS;     ch = fgetc(src); return tok;
        case '*': tok.sym = TIMES;    ch = fgetc(src); return tok;
        case '(': tok.sym = LPARENT;  ch = fgetc(src); return tok;
        case ')': tok.sym = RPARENT;  ch = fgetc(src); return tok;
        case ';': tok.sym = SEMICOLON;ch = fgetc(src); return tok;
        case '#':
            /* # 和后续的 ~ 都视为程序结束符，返回 EOF_SYM */
            tok.sym = EOF_SYM;
            ch = fgetc(src);
            return tok;
        case '~': ch = fgetc(src); return lexer_next();
        case ':':
            ch = fgetc(src);
            if (ch == '=') { tok.sym = BECOMES; ch = fgetc(src); }
            else { tok.sym = BECOMES; } /* 单独冒号当错误处理 */
            return tok;
        case '<':
            ch = fgetc(src);
            tok.sym = ROP;
            if      (ch == '=') { tok.rop_type = 1; ch = fgetc(src); }
            else if (ch == '>') { tok.rop_type = 5; ch = fgetc(src); }
            else                { tok.rop_type = 0; }
            return tok;
        case '>':
            ch = fgetc(src);
            tok.sym = ROP;
            if (ch == '=') { tok.rop_type = 3; ch = fgetc(src); }
            else           { tok.rop_type = 2; }
            return tok;
        case '=':
            ch = fgetc(src);
            tok.sym = ROP; tok.rop_type = 4;
            return tok;
        default:
            ch = fgetc(src);
            return lexer_next();
    }
}
