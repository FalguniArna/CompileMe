#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic.h"
#include "symbol_table.h"
extern int g_language_mode;

static int error_count = 0;
static int current_return_type = TYPE_VOID;

static void semantic_error(int line, const char *msg) {
    fprintf(stderr, "Semantic Error at line %d: %s\n", line, msg);
    error_count++;
}

static int is_numeric(int t) { return t == TYPE_INT || t == TYPE_FLOAT; }

static int check_assignable(int target, int source) {
    if (target == source) return 1;
    if (target == TYPE_FLOAT && source == TYPE_INT) return 1; /* widening, like C */
    return 0;
}

static int analyze_expr(ASTNode *node);
static void analyze_stmt(ASTNode *node);
static void analyze_block(ASTNode *block, int new_scope);

static int analyze_expr(ASTNode *node) {
    if (!node) return TYPE_VOID;
    char buf[256];

    switch (node->type) {
        case NODE_INT_LIT:   node->expr_type = TYPE_INT;   return TYPE_INT;
        case NODE_FLOAT_LIT: node->expr_type = TYPE_FLOAT; return TYPE_FLOAT;
        case NODE_BOOL_LIT:  node->expr_type = TYPE_BOOL;  return TYPE_BOOL;
        case NODE_STRING_LIT: node->expr_type = TYPE_STRING; return TYPE_STRING;

        case NODE_ID: {
            Symbol *s = lookup_symbol(node->name);
            if (!s) {
                snprintf(buf, sizeof(buf), "undeclared variable '%s'", node->name);
                semantic_error(node->line, buf);
                node->expr_type = TYPE_INT; /* fallback, keeps analysis going */
            } else {
                node->expr_type = s->type;
            }
            return node->expr_type;
        }

        case NODE_UNOP: {
            int operand = analyze_expr(node->children[0]);
            if (strcmp(node->name, "!") == 0) {
                if (operand != TYPE_BOOL)
                    semantic_error(node->line, "logical NOT (!) requires a bool operand");
                node->expr_type = TYPE_BOOL;
            } else {
                if (!is_numeric(operand))
                    semantic_error(node->line, "unary minus requires a numeric operand");
                node->expr_type = operand;
            }
            return node->expr_type;
        }

        case NODE_BINOP: {
            int lt = analyze_expr(node->children[0]);
            int rt = analyze_expr(node->children[1]);
            char *op = node->name;

            if (!strcmp(op,"+")||!strcmp(op,"-")||!strcmp(op,"*")||!strcmp(op,"/")||!strcmp(op,"%")) {
                if (!is_numeric(lt) || !is_numeric(rt)) {
                    snprintf(buf, sizeof(buf), "arithmetic operator '%s' requires numeric operands", op);
                    semantic_error(node->line, buf);
                    node->expr_type = TYPE_INT;
                } else {
                    node->expr_type = (lt == TYPE_FLOAT || rt == TYPE_FLOAT) ? TYPE_FLOAT : TYPE_INT;
                }
            } else if (!strcmp(op,"<")||!strcmp(op,">")||!strcmp(op,"<=")||!strcmp(op,">=")) {
                if (!is_numeric(lt) || !is_numeric(rt)) {
                    snprintf(buf, sizeof(buf), "relational operator '%s' requires numeric operands", op);
                    semantic_error(node->line, buf);
                }
                node->expr_type = TYPE_BOOL;
            } else if (!strcmp(op,"==")||!strcmp(op,"!=")) {
                if (lt != rt) {
                    snprintf(buf, sizeof(buf), "type mismatch: cannot compare %s with %s",
                             type_code_to_str(lt), type_code_to_str(rt));
                    semantic_error(node->line, buf);
                }
                node->expr_type = TYPE_BOOL;
            } else if (!strcmp(op,"&&")||!strcmp(op,"||")) {
                if (lt != TYPE_BOOL || rt != TYPE_BOOL) {
                    snprintf(buf, sizeof(buf), "logical operator '%s' requires bool operands", op);
                    semantic_error(node->line, buf);
                }
                node->expr_type = TYPE_BOOL;
            }
            return node->expr_type;
        }

        case NODE_CALL: {
            FuncSymbol *f = lookup_function(node->name);
            if (!f) {
                snprintf(buf, sizeof(buf), "call to undeclared function '%s'", node->name);
                semantic_error(node->line, buf);
                for (int i = 0; i < node->child_count; i++) analyze_expr(node->children[i]);
                node->expr_type = TYPE_INT;
                return node->expr_type;
            }
            if (node->child_count != f->param_count) {
                snprintf(buf, sizeof(buf), "function '%s' expects %d argument(s), got %d",
                         node->name, f->param_count, node->child_count);
                semantic_error(node->line, buf);
            }
            int n = node->child_count < f->param_count ? node->child_count : f->param_count;
            for (int i = 0; i < node->child_count; i++) {
                int at = analyze_expr(node->children[i]);
                if (i < n) {
                    int expected = f->param_types[i];
                    if (at != expected && !(is_numeric(at) && is_numeric(expected))) {
                        snprintf(buf, sizeof(buf), "argument %d of '%s' expects %s, got %s",
                                 i + 1, node->name, type_code_to_str(expected), type_code_to_str(at));
                        semantic_error(node->line, buf);
                    }
                }
            }
            node->expr_type = f->return_type;
            return node->expr_type;
        }

        default: return TYPE_VOID;
    }
}

/* Scans a format string and records the expected type for each %specifier found */
static int format_spec_types(const char *fmt, int *types, int max) {
    int count = 0;
    for (int i = 0; fmt[i] && count < max; i++) {
        if (fmt[i] == '%') {
            if (fmt[i+1] == 'l' && fmt[i+2] == 'f') { types[count++] = TYPE_FLOAT; i += 2; }
            else if (fmt[i+1] == 'd') { types[count++] = TYPE_INT;   i += 1; }
            else if (fmt[i+1] == 'f') { types[count++] = TYPE_FLOAT; i += 1; }
            else if (fmt[i+1] == 'c') { types[count++] = TYPE_INT;   i += 1; }
        }
    }
    return count;
}

static void analyze_stmt(ASTNode *node) {
    if (!node) return;
    char buf[256];

    switch (node->type) {
        case NODE_DECL: {
            if (!declare_symbol(node->name, node->ival, node->line)) {
                snprintf(buf, sizeof(buf), "redeclaration of variable '%s' in the same scope", node->name);
                semantic_error(node->line, buf);
            }
            if (node->child_count > 0) {
                int rt = analyze_expr(node->children[0]);
                if (!check_assignable(node->ival, rt)) {
                    snprintf(buf, sizeof(buf), "cannot assign %s to variable '%s' of type %s",
                             type_code_to_str(rt), node->name, type_code_to_str(node->ival));
                    semantic_error(node->line, buf);
                }
            }
            break;
        }
        case NODE_ASSIGN: {
            Symbol *s = lookup_symbol(node->name);
            int rt = analyze_expr(node->children[0]);
            if (!s) {
                snprintf(buf, sizeof(buf), "assignment to undeclared variable '%s'", node->name);
                semantic_error(node->line, buf);
            } else if (!check_assignable(s->type, rt)) {
                snprintf(buf, sizeof(buf), "cannot assign %s to variable '%s' of type %s",
                         type_code_to_str(rt), node->name, type_code_to_str(s->type));
                semantic_error(node->line, buf);
            }
            break;
        }
        case NODE_IF: {
            if (analyze_expr(node->children[0]) != TYPE_BOOL)
                semantic_error(node->line, "if condition must be of type bool");
            analyze_block(node->children[1], 1);
            if (node->child_count > 2) {
                if (node->children[2]->type == NODE_IF) analyze_stmt(node->children[2]);
                else analyze_block(node->children[2], 1);
            }
            break;
        }
        case NODE_WHILE: {
            if (analyze_expr(node->children[0]) != TYPE_BOOL)
                semantic_error(node->line, "while condition must be of type bool");
            analyze_block(node->children[1], 1);
            break;
        }
        case NODE_FOR: {
            enter_scope();
            analyze_stmt(node->children[0]);
            if (analyze_expr(node->children[1]) != TYPE_BOOL)
                semantic_error(node->line, "for condition must be of type bool");
            analyze_stmt(node->children[2]);
            analyze_block(node->children[3], 1);
            exit_scope();
            break;
        }
        case NODE_DECL_LIST: {
            for (int i = 0; i < node->child_count; i++) analyze_stmt(node->children[i]);
            break;
        }
        case NODE_PRINT: {
            ASTNode *fmtNode = node->children[0];
            int specTypes[16];
            int specCount = format_spec_types(fmtNode->name, specTypes, 16);
            int argCount = node->child_count - 1;
            if (specCount != argCount) {
                snprintf(buf, sizeof(buf), "printf format string expects %d argument(s), got %d", specCount, argCount);
                semantic_error(node->line, buf);
            }
            int n = specCount < argCount ? specCount : argCount;
            for (int i = 0; i < n; i++) {
                int at = analyze_expr(node->children[i + 1]);
                int expected = specTypes[i];
                if (!(at == expected || (is_numeric(at) && is_numeric(expected)))) {
                    snprintf(buf, sizeof(buf), "printf argument %d: format expects %s, got %s",
                             i + 1, type_code_to_str(expected), type_code_to_str(at));
                    semantic_error(node->line, buf);
                }
            }
            for (int i = n; i < argCount; i++) analyze_expr(node->children[i + 1]);
            break;
        }
        case NODE_SCAN: {
            ASTNode *fmtNode = node->children[0];
            int specTypes[16];
            int specCount = format_spec_types(fmtNode->name, specTypes, 16);
            int varCount = node->child_count - 1;
            if (specCount != varCount) {
                snprintf(buf, sizeof(buf), "scanf format string expects %d variable(s), got %d", specCount, varCount);
                semantic_error(node->line, buf);
            }
            int n = specCount < varCount ? specCount : varCount;
            for (int i = 0; i < varCount; i++) {
                ASTNode *idNode = node->children[i + 1];
                Symbol *s = lookup_symbol(idNode->name);
                if (!s) {
                    snprintf(buf, sizeof(buf), "scanf into undeclared variable '%s'", idNode->name);
                    semantic_error(node->line, buf);
                    continue;
                }
                if (i < n) {
                    int expected = specTypes[i];
                    if (!(s->type == expected || (is_numeric(s->type) && is_numeric(expected)))) {
                        snprintf(buf, sizeof(buf), "scanf variable %d ('%s'): format expects %s, variable is %s",
                                 i + 1, idNode->name, type_code_to_str(expected), type_code_to_str(s->type));
                        semantic_error(node->line, buf);
                    }
                }
            }
            break;
        }
        case NODE_COUT: {
            if (!g_language_mode) semantic_error(node->line, "'cout' is not valid in C mode — use printf instead");
            for (int i = 0; i < node->child_count; i++) {
                if (node->children[i]->type != NODE_ENDL) analyze_expr(node->children[i]);
            }
            break;
        }
        case NODE_CIN: {
            if (!g_language_mode) semantic_error(node->line, "'cin' is not valid in C mode — use scanf instead");
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *idNode = node->children[i];
                if (!lookup_symbol(idNode->name)) {
                    snprintf(buf, sizeof(buf), "cin into undeclared variable '%s'", idNode->name);
                    semantic_error(node->line, buf);
                }
            }
            break;
        }
        case NODE_USING:
            if (!g_language_mode) semantic_error(node->line, "'using namespace std' is not valid in C mode");
            break;
        case NODE_EXPR_STMT: analyze_expr(node->children[0]); break;
        case NODE_RETURN: {
            int rt = node->child_count > 0 ? analyze_expr(node->children[0]) : TYPE_VOID;
            if (!(current_return_type == TYPE_VOID && node->child_count == 0) &&
                !check_assignable(current_return_type, rt)) {
                snprintf(buf, sizeof(buf), "return type mismatch: function returns %s, got %s",
                         type_code_to_str(current_return_type), type_code_to_str(rt));
                semantic_error(node->line, buf);
            }
            break;
        }
        case NODE_BLOCK: analyze_block(node, 1); break;
        default: break;
    }
}

static void analyze_block(ASTNode *block, int new_scope) {
    if (new_scope) enter_scope();
    for (int i = 0; i < block->child_count; i++) analyze_stmt(block->children[i]);
    if (new_scope) exit_scope();
}

int analyze_program(ASTNode *root) {
    error_count = 0;
    char buf[256];

    /* Pass 1: register every function signature first, so calls can appear anywhere */
    for (int i = 0; i < root->child_count; i++) {
        ASTNode *fn = root->children[i];
        if (fn->type != NODE_FUNC) {
            if (fn->type == NODE_USING && !g_language_mode) {
                semantic_error(fn->line, "'using namespace std' is not valid in C mode");
            }
            continue;
        }
        ASTNode *params = fn->children[0];
        int *ptypes = malloc(sizeof(int) * (params->child_count > 0 ? params->child_count : 1));
        for (int p = 0; p < params->child_count; p++) ptypes[p] = params->children[p]->ival;

        if (!declare_function(fn->name, fn->ival, ptypes, params->child_count, fn->line)) {
            snprintf(buf, sizeof(buf), "redeclaration of function '%s'", fn->name);
            semantic_error(fn->line, buf);
        }
    }

    /* Pass 2: check each function body */
    for (int i = 0; i < root->child_count; i++) {
        ASTNode *fn = root->children[i];
        if (fn->type != NODE_FUNC) continue;
        ASTNode *params = fn->children[0];
        ASTNode *body = fn->children[1];

        current_return_type = fn->ival;
        enter_scope();
        for (int p = 0; p < params->child_count; p++) {
            ASTNode *param = params->children[p];
            declare_symbol(param->name, param->ival, param->line);
        }
        analyze_block(body, 0);
        exit_scope();
    }

    return error_count;
}