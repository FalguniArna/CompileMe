#ifndef TAC_H
#define TAC_H
#include "ast.h"

typedef struct TACInstr {
    char *result;
    char *op;
    char *arg1;
    char *arg2;
    struct TACInstr *next;
} TACInstr;

TACInstr *generate_tac(ASTNode *root);
void tac_print(TACInstr *head);

#endif