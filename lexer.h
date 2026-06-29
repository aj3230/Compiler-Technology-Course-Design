#ifndef LEXER_H
#define LEXER_H
#include "global.h"

typedef struct {
    int  sym;
    char val[64];
    int  rop_type; /* 0=< 1=<= 2=> 3=>= 4== 5!= */
} Token;

void  lexer_init(FILE *fp);
Token lexer_next(void);

#endif /* LEXER_H */
