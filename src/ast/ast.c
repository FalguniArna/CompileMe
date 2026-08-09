#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

ASTNode *new_node(NodeType type) {
    ASTNode *n = malloc(sizeof(ASTNode));
    n->type = type;
    n->name = NULL;
    n->ival = 0;
    n->fval = 0.0f;
    n->bval = 0;
    n->line = 0;
    n->expr_type = -1;
    n->children = NULL;
    n->child_count = 0;
    n->child_capacity = 0;
    return n;
}

void add_child(ASTNode *parent, ASTNode *child) {
    if (!child) return;
    if (parent->child_count == parent->child_capacity) {
        parent->child_capacity = parent->child_capacity == 0 ? 4 : parent->child_capacity * 2;
        parent->children = realloc(parent->children, sizeof(ASTNode *) * parent->child_capacity);
    }
    parent->children[parent->child_count++] = child;
}

const char *type_code_to_str(int code) {
    switch (code) {
        case TYPE_INT: return "int";
        case TYPE_FLOAT: return "float";
        case TYPE_BOOL: return "bool";
        case TYPE_VOID: return "void";
        default: return "unknown";
    }
}

static const char *node_type_name(NodeType t) {
    switch (t) {
        case NODE_PROGRAM: return "Program";
        case NODE_FUNC: return "Function";
        case NODE_PARAM: return "Param";
        case NODE_BLOCK: return "Block";
        case NODE_DECL: return "Decl";
        case NODE_ASSIGN: return "Assign";
        case NODE_IF: return "If";
        case NODE_WHILE: return "While";
        case NODE_FOR: return "For";
        case NODE_PRINT: return "Print";
        case NODE_RETURN: return "Return";
        case NODE_EXPR_STMT: return "ExprStmt";
        case NODE_BINOP: return "BinOp";
        case NODE_UNOP: return "UnOp";
        case NODE_INT_LIT: return "IntLit";
        case NODE_FLOAT_LIT: return "FloatLit";
        case NODE_BOOL_LIT: return "BoolLit";
        case NODE_ID: return "Id";
        case NODE_CALL: return "Call";
        case NODE_STRING_LIT: return "StringLit";
        case NODE_SCAN: return "Scan";
        case NODE_COUT: return "Cout";
        case NODE_CIN: return "Cin";
        case NODE_ENDL: return "Endl";
        case NODE_USING: return "UsingNamespace";
        case NODE_DECL_LIST: return "DeclList";
        default: return "Unknown";
    }
}

void ast_print(ASTNode *node, int indent) {
    if (!node) return;
    for (int i = 0; i < indent; i++) printf("  ");
    printf("%s", node_type_name(node->type));

    switch (node->type) {
        case NODE_FUNC:
            printf(" [name=%s, return_type=%s]", node->name, type_code_to_str(node->ival));
            break;
        case NODE_PARAM:
        case NODE_DECL:
            printf(" [name=%s, type=%s]", node->name, type_code_to_str(node->ival));
            break;
        case NODE_ASSIGN:
        case NODE_ID:
        case NODE_CALL:
            printf(" [name=%s]", node->name);
            break;
        case NODE_BINOP:
        case NODE_UNOP:
            printf(" [op=%s]", node->name);
            break;
        case NODE_INT_LIT:
            printf(" [value=%d]", node->ival);
            break;
        case NODE_FLOAT_LIT:
            printf(" [value=%.2f]", node->fval);
            break;
        case NODE_BOOL_LIT:
            printf(" [value=%s]", node->bval ? "true" : "false");
            break;
        default:
            break;
    }
    printf("  (line %d)\n", node->line);

    for (int i = 0; i < node->child_count; i++) {
        ast_print(node->children[i], indent + 1);
    }
}
