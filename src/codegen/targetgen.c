#include <stdio.h>
#include <string.h>
#include "targetgen.h"

static const char *cc_for(const char *op) {
    if (!strcmp(op, "<")) return "SETL";
    if (!strcmp(op, ">")) return "SETG";
    if (!strcmp(op, "<=")) return "SETLE";
    if (!strcmp(op, ">=")) return "SETGE";
    if (!strcmp(op, "==")) return "SETE";
    if (!strcmp(op, "!=")) return "SETNE";
    return NULL;
}

static const char *arith_mnemonic(const char *op) {
    if (!strcmp(op, "+")) return "ADD";
    if (!strcmp(op, "-")) return "SUB";
    if (!strcmp(op, "*")) return "MUL";
    if (!strcmp(op, "/")) return "DIV";
    if (!strcmp(op, "%")) return "MOD";
    return NULL;
}

void generate_target_code(TACInstr *head) {
    // printf("; ---- Simplified target assembly (pseudo x86) ----\n\n");
    for (TACInstr *i = head; i; i = i->next) {
        if (!strcmp(i->op, "label")) printf("%s:\n", i->arg1);
        else if (!strcmp(i->op, "goto")) printf("    JMP %s\n", i->arg1);
        else if (!strcmp(i->op, "ifFalse")) { printf("    CMP %s, 0\n", i->arg1); printf("    JE %s\n", i->arg2); }
        else if (!strcmp(i->op, "func_begin")) { printf("\n%s:\n", i->arg1); printf("    PUSH BP\n    MOV BP, SP\n"); }
        else if (!strcmp(i->op, "func_end")) printf("    POP BP\n    RET\n");
        else if (!strcmp(i->op, "param")) printf("    PUSH %s\n", i->arg1);
        else if (!strcmp(i->op, "call")) { printf("    CALL %s\n", i->arg1); printf("    MOV %s, RETVAL\n", i->result); }
        else if (!strcmp(i->op, "print")) printf("    PRINT %s\n", i->arg1);
        else if (!strcmp(i->op, "read")) printf("    READ %s\n", i->result);
        else if (!strcmp(i->op, "return")) { if (i->arg1) printf("    MOV RETVAL, %s\n", i->arg1); printf("    JMP __func_exit\n"); }
        else if (!strcmp(i->op, "=")) printf("    MOV %s, %s\n", i->result, i->arg1);
        else if (!strcmp(i->op, "!")) printf("    MOV %s, %s\n    NOT %s\n", i->result, i->arg1, i->result);
        else if (!strcmp(i->op, "uminus")) printf("    MOV %s, %s\n    NEG %s\n", i->result, i->arg1, i->result);
        else if (arith_mnemonic(i->op)) printf("    MOV %s, %s\n    %s %s, %s\n", i->result, i->arg1, arith_mnemonic(i->op), i->result, i->arg2);
        else if (cc_for(i->op)) printf("    CMP %s, %s\n    %s %s\n", i->arg1, i->arg2, cc_for(i->op), i->result);
        else if (!strcmp(i->op, "&&")) printf("    MOV %s, %s\n    AND %s, %s\n", i->result, i->arg1, i->result, i->arg2);
        else if (!strcmp(i->op, "||")) printf("    MOV %s, %s\n    OR %s, %s\n", i->result, i->arg1, i->result, i->arg2);
    }
}