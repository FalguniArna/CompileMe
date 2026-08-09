#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"

static TACInstr *head = NULL;
static TACInstr *tail = NULL;
static int temp_count = 0;
static int label_count = 0;

static char *new_temp(void) {
    char buf[16];
    snprintf(buf, sizeof(buf), "t%d", ++temp_count);
    return strdup(buf);
}

static char *new_label(void) {
    char buf[16];
    snprintf(buf, sizeof(buf), "L%d", ++label_count);
    return strdup(buf);
}

static void emit(char *result, char *op, char *arg1, char *arg2) {
    TACInstr *ins = malloc(sizeof(TACInstr));
    ins->result = result; ins->op = op; ins->arg1 = arg1; ins->arg2 = arg2; ins->next = NULL;
    if (!head) { head = tail = ins; } else { tail->next = ins; tail = ins; }
}

static char *gen_expr(ASTNode *node);
static void gen_stmt(ASTNode *node);
static void gen_block(ASTNode *block);

static char *gen_expr(ASTNode *node) {
    char buf[64];
    switch (node->type) {
        case NODE_ID: return strdup(node->name);
        case NODE_INT_LIT: snprintf(buf, sizeof(buf), "%d", node->ival); return strdup(buf);
        case NODE_FLOAT_LIT: snprintf(buf, sizeof(buf), "%g", node->fval); return strdup(buf);
        case NODE_BOOL_LIT: return strdup(node->bval ? "1" : "0");
        case NODE_STRING_LIT: {
            char buf[600];
            snprintf(buf, sizeof(buf), "\"%s\"", node->name);
            return strdup(buf);
        }
        case NODE_BINOP: {
            char *l = gen_expr(node->children[0]);
            char *r = gen_expr(node->children[1]);
            char *t = new_temp();
            emit(t, node->name, l, r);
            return t;
        }
        case NODE_UNOP: {
            char *operand = gen_expr(node->children[0]);
            char *t = new_temp();
            emit(t, strcmp(node->name, "!") == 0 ? "!" : "uminus", operand, NULL);
            return t;
        }
        case NODE_CALL: {
            for (int i = 0; i < node->child_count; i++) {
                char *place = gen_expr(node->children[i]);
                emit(NULL, "param", place, NULL);
            }
            char *t = new_temp();
            char argc[16];
            snprintf(argc, sizeof(argc), "%d", node->child_count);
            emit(t, "call", node->name, strdup(argc));
            return t;
        }
        default: return strdup("?");
    }
}

static void gen_block(ASTNode *block) {
    for (int i = 0; i < block->child_count; i++) gen_stmt(block->children[i]);
}

static void gen_stmt(ASTNode *node) {
    if (!node) return;
    switch (node->type) {
        case NODE_DECL:
            if (node->child_count > 0) {
                char *place = gen_expr(node->children[0]);
                emit(strdup(node->name), "=", place, NULL);
            }
            break;
        case NODE_ASSIGN: {
            char *place = gen_expr(node->children[0]);
            emit(strdup(node->name), "=", place, NULL);
            break;
        }
        case NODE_IF: {
            char *cond = gen_expr(node->children[0]);
            char *Lelse = new_label();
            emit(NULL, "ifFalse", cond, Lelse);
            gen_block(node->children[1]);
            if (node->child_count > 2) {
                char *Lend = new_label();
                emit(NULL, "goto", Lend, NULL);
                emit(NULL, "label", Lelse, NULL);
                if (node->children[2]->type == NODE_IF) gen_stmt(node->children[2]);
                else gen_block(node->children[2]);
                emit(NULL, "label", Lend, NULL);
            } else {
                emit(NULL, "label", Lelse, NULL);
            }
            break;
        }
        case NODE_WHILE: {
            char *Lstart = new_label();
            char *Lend = new_label();
            emit(NULL, "label", Lstart, NULL);
            char *cond = gen_expr(node->children[0]);
            emit(NULL, "ifFalse", cond, Lend);
            gen_block(node->children[1]);
            emit(NULL, "goto", Lstart, NULL);
            emit(NULL, "label", Lend, NULL);
            break;
        }
        case NODE_FOR: {
            gen_stmt(node->children[0]);
            char *Lstart = new_label();
            char *Lend = new_label();
            emit(NULL, "label", Lstart, NULL);
            char *cond = gen_expr(node->children[1]);
            emit(NULL, "ifFalse", cond, Lend);
            gen_block(node->children[3]);
            gen_stmt(node->children[2]);
            emit(NULL, "goto", Lstart, NULL);
            emit(NULL, "label", Lend, NULL);
            break;
        }
        case NODE_DECL_LIST:
            for (int i = 0; i < node->child_count; i++) gen_stmt(node->children[i]);
            break;

        case NODE_COUT: {
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *item = node->children[i];
                if (item->type == NODE_STRING_LIT) {
                    char buf[600];
                    snprintf(buf, sizeof(buf), "\"%s\"", item->name);
                    emit(NULL, "print", strdup(buf), NULL);
                } else if (item->type == NODE_ENDL) {
                    emit(NULL, "print", strdup("\"\\n\""), NULL);
                } else {
                    char *place = gen_expr(item);
                    emit(NULL, "print", place, NULL);
                }
            }
            break;
        }
        case NODE_CIN: {
            for (int i = 0; i < node->child_count; i++) {
                emit(strdup(node->children[i]->name), "read", NULL, NULL);
            }
            break;
        }
        case NODE_PRINT: {
            char *place = gen_expr(node->children[0]);
            emit(NULL, "print", place, NULL);
            break;
        }
        case NODE_RETURN:
            if (node->child_count > 0) emit(NULL, "return", gen_expr(node->children[0]), NULL);
            else emit(NULL, "return", NULL, NULL);
            break;
        case NODE_EXPR_STMT: gen_expr(node->children[0]); break;
        case NODE_BLOCK: gen_block(node); break;
        default: break;
    }
}

TACInstr *generate_tac(ASTNode *root) {
    head = tail = NULL; temp_count = 0; label_count = 0;
    for (int i = 0; i < root->child_count; i++) {
        ASTNode *fn = root->children[i];
        if (fn->type != NODE_FUNC) continue;
        emit(NULL, "func_begin", strdup(fn->name), NULL);
        gen_block(fn->children[1]);
        emit(NULL, "func_end", strdup(fn->name), NULL);
    }
    return head;
}

void tac_print(TACInstr *h) {
    for (TACInstr *i = h; i; i = i->next) {
        if (!strcmp(i->op, "label")) printf("%s:\n", i->arg1);
        else if (!strcmp(i->op, "goto")) printf("    goto %s\n", i->arg1);
        else if (!strcmp(i->op, "ifFalse")) printf("    ifFalse %s goto %s\n", i->arg1, i->arg2);
        else if (!strcmp(i->op, "func_begin")) printf("\nFUNCTION %s:\n", i->arg1);
        else if (!strcmp(i->op, "func_end")) printf("END FUNCTION %s\n", i->arg1);
        else if (!strcmp(i->op, "param")) printf("    param %s\n", i->arg1);
        else if (!strcmp(i->op, "call")) printf("    %s = call %s, %s\n", i->result, i->arg1, i->arg2);
        else if (!strcmp(i->op, "print")) printf("    print %s\n", i->arg1);
        else if (!strcmp(i->op, "read")) printf("    read %s\n", i->result);
        else if (!strcmp(i->op, "return")) { if (i->arg1) printf("    return %s\n", i->arg1); else printf("    return\n"); }
        else if (!strcmp(i->op, "=")) printf("    %s = %s\n", i->result, i->arg1);
        else if (!strcmp(i->op, "!") || !strcmp(i->op, "uminus")) printf("    %s = %s %s\n", i->result, i->op, i->arg1);
        else printf("    %s = %s %s %s\n", i->result, i->arg1, i->op, i->arg2);
    }
}