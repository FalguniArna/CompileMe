#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "interpreter.h"

/* ---------- Runtime value ---------- */
typedef struct {
    int type; /* TYPE_INT, TYPE_FLOAT, TYPE_BOOL */
    union { int ival; float fval; int bval; } as;
} Value;

/* ---------- Variable environment (scope chain) ---------- */
typedef struct VarEntry {
    char *name;
    Value value;
    struct VarEntry *next;
} VarEntry;

typedef struct Env {
    VarEntry *vars;
    struct Env *parent;
} Env;

static Env *env_new(Env *parent) {
    Env *e = malloc(sizeof(Env));
    e->vars = NULL;
    e->parent = parent;
    return e;
}

static VarEntry *env_find(Env *env, const char *name) {
    for (Env *e = env; e; e = e->parent)
        for (VarEntry *v = e->vars; v; v = v->next)
            if (!strcmp(v->name, name)) return v;
    return NULL;
}

static void env_declare(Env *env, const char *name, Value v) {
    VarEntry *ve = malloc(sizeof(VarEntry));
    ve->name = strdup(name);
    ve->value = v;
    ve->next = env->vars;
    env->vars = ve;
}

static void env_assign(Env *env, const char *name, Value v) {
    VarEntry *ve = env_find(env, name);
    if (ve) ve->value = v;
    else env_declare(env, name, v);
}

static Value env_lookup(Env *env, const char *name) {
    VarEntry *ve = env_find(env, name);
    if (ve) return ve->value;
    Value zero = {TYPE_INT, {0}};
    return zero;
}

/* ---------- Function table ---------- */
typedef struct { char *name; ASTNode *node; } FuncEntry;
static FuncEntry functions[64];
static int func_count = 0;

static ASTNode *find_function(const char *name) {
    for (int i = 0; i < func_count; i++)
        if (!strcmp(functions[i].name, name)) return functions[i].node;
    return NULL;
}

/* ---------- Execution control (for handling 'return') ---------- */
typedef struct { int has_return; Value value; } ExecResult;

static Value eval_expr(ASTNode *node, Env *env);
static ExecResult exec_stmt(ASTNode *node, Env *env);
static ExecResult exec_block(ASTNode *block, Env *env, int new_scope);

static double to_double(Value v) {
    if (v.type == TYPE_FLOAT) return v.as.fval;
    if (v.type == TYPE_BOOL) return v.as.bval;
    return v.as.ival;
}

static Value call_function(const char *name, Value *args, int argc) {
    ASTNode *fn = find_function(name);
    Value result = {TYPE_INT, {0}};
    if (!fn) {
        fprintf(stderr, "Runtime Error: call to undefined function '%s'\n", name);
        return result;
    }
    Env *fenv = env_new(NULL); /* no closures: fresh scope per call */
    ASTNode *params = fn->children[0];
    for (int i = 0; i < params->child_count && i < argc; i++) {
        env_declare(fenv, params->children[i]->name, args[i]);
    }
    ExecResult res = exec_block(fn->children[1], fenv, 0);
    return res.has_return ? res.value : result;
}

static Value eval_expr(ASTNode *node, Env *env) {
    Value v = {TYPE_INT, {0}};
    switch (node->type) {
        case NODE_INT_LIT:   v.type = TYPE_INT;   v.as.ival = node->ival; return v;
        case NODE_FLOAT_LIT: v.type = TYPE_FLOAT; v.as.fval = node->fval; return v;
        case NODE_BOOL_LIT:  v.type = TYPE_BOOL;  v.as.bval = node->bval; return v;
        case NODE_ID: return env_lookup(env, node->name);

        case NODE_UNOP: {
            Value a = eval_expr(node->children[0], env);
            if (!strcmp(node->name, "!")) { v.type = TYPE_BOOL; v.as.bval = !a.as.bval; }
            else if (a.type == TYPE_FLOAT) { v.type = TYPE_FLOAT; v.as.fval = -a.as.fval; }
            else { v.type = TYPE_INT; v.as.ival = -a.as.ival; }
            return v;
        }

        case NODE_BINOP: {
            Value a = eval_expr(node->children[0], env);
            Value b = eval_expr(node->children[1], env);
            char *op = node->name;
            int is_float = (a.type == TYPE_FLOAT || b.type == TYPE_FLOAT);
            double da = to_double(a), db = to_double(b);

            if (!strcmp(op, "+") || !strcmp(op, "-") || !strcmp(op, "*") || !strcmp(op, "/") || !strcmp(op, "%")) {
                double r = 0;
                if (!strcmp(op, "+")) r = da + db;
                else if (!strcmp(op, "-")) r = da - db;
                else if (!strcmp(op, "*")) r = da * db;
                else if (!strcmp(op, "/")) r = db != 0 ? da / db : 0;
                else r = (int)db != 0 ? (int)da % (int)db : 0;
                if (is_float) { v.type = TYPE_FLOAT; v.as.fval = (float)r; }
                else { v.type = TYPE_INT; v.as.ival = (int)r; }
                return v;
            }
            v.type = TYPE_BOOL;
            if (!strcmp(op, "<")) v.as.bval = da < db;
            else if (!strcmp(op, ">")) v.as.bval = da > db;
            else if (!strcmp(op, "<=")) v.as.bval = da <= db;
            else if (!strcmp(op, ">=")) v.as.bval = da >= db;
            else if (!strcmp(op, "==")) v.as.bval = da == db;
            else if (!strcmp(op, "!=")) v.as.bval = da != db;
            else if (!strcmp(op, "&&")) v.as.bval = a.as.bval && b.as.bval;
            else if (!strcmp(op, "||")) v.as.bval = a.as.bval || b.as.bval;
            return v;
        }

        case NODE_CALL: {
            Value args[16];
            int n = node->child_count > 16 ? 16 : node->child_count;
            for (int i = 0; i < n; i++) args[i] = eval_expr(node->children[i], env);
            return call_function(node->name, args, n);
        }

        default: return v;
    }
}

static ExecResult exec_block(ASTNode *block, Env *env, int new_scope) {
    Env *scope = new_scope ? env_new(env) : env;
    ExecResult none = {0, {TYPE_INT, {0}}};
    for (int i = 0; i < block->child_count; i++) {
        ExecResult r = exec_stmt(block->children[i], scope);
        if (r.has_return) return r;
    }
    return none;
}

static ExecResult exec_stmt(ASTNode *node, Env *env) {
    ExecResult none = {0, {TYPE_INT, {0}}};
    switch (node->type) {
        case NODE_DECL: {
            Value v = {node->ival, {0}};
            if (node->child_count > 0) v = eval_expr(node->children[0], env);
            env_declare(env, node->name, v);
            return none;
        }
        case NODE_ASSIGN: {
            Value v = eval_expr(node->children[0], env);
            env_assign(env, node->name, v);
            return none;
        }
        case NODE_IF: {
            Value cond = eval_expr(node->children[0], env);
            if (cond.as.bval) return exec_block(node->children[1], env, 1);
            if (node->child_count > 2) {
                if (node->children[2]->type == NODE_IF) return exec_stmt(node->children[2], env);
                return exec_block(node->children[2], env, 1);
            }
            return none;
        }
        case NODE_WHILE: {
            while (eval_expr(node->children[0], env).as.bval) {
                ExecResult r = exec_block(node->children[1], env, 1);
                if (r.has_return) return r;
            }
            return none;
        }
        case NODE_FOR: {
            Env *loopEnv = env_new(env);
            exec_stmt(node->children[0], loopEnv);
            while (eval_expr(node->children[1], loopEnv).as.bval) {
                ExecResult r = exec_block(node->children[3], loopEnv, 1);
                if (r.has_return) return r;
                exec_stmt(node->children[2], loopEnv);
            }
            return none;
        }
        case NODE_DECL_LIST: {
            for (int i = 0; i < node->child_count; i++) exec_stmt(node->children[i], env);
            return none;
        }
        case NODE_PRINT: {
            ASTNode *first = node->children[0];
            if (node->child_count == 1) {
                printf("%s", first->name);
                return none;
            }
            /* Formatted printf with %d / %f / %lf / %c */
            const char *fmt = first->name;
            int argIndex = 1;
            for (int i = 0; fmt[i]; i++) {
                if (fmt[i] == '%' && fmt[i+1] == 'l' && fmt[i+2] == 'f') {
                    Value v = eval_expr(node->children[argIndex++], env);
                    printf("%f", (double)(v.type == TYPE_FLOAT ? v.as.fval : v.as.ival));
                    i += 2;
                } else if (fmt[i] == '%' && fmt[i+1] == 'd') {
                    Value v = eval_expr(node->children[argIndex++], env);
                    printf("%d", v.type == TYPE_FLOAT ? (int)v.as.fval : v.as.ival);
                    i += 1;
                } else if (fmt[i] == '%' && fmt[i+1] == 'f') {
                    Value v = eval_expr(node->children[argIndex++], env);
                    printf("%g", (double)(v.type == TYPE_FLOAT ? v.as.fval : v.as.ival));
                    i += 1;
                } else if (fmt[i] == '%' && fmt[i+1] == 'c') {
                    Value v = eval_expr(node->children[argIndex++], env);
                    printf("%c", (char)v.as.ival);
                    i += 1;
                } else {
                    putchar(fmt[i]);
                }
            }
            return none;
        }
        case NODE_SCAN: {
            const char *fmt = node->children[0]->name;
            int argIndex = 1;
            for (int i = 0; fmt[i]; i++) {
                if (fmt[i] == '%' && fmt[i+1] == 'l' && fmt[i+2] == 'f') {
                    float f; scanf("%f", &f);
                    Value v; v.type = TYPE_FLOAT; v.as.fval = f;
                    env_assign(env, node->children[argIndex++]->name, v);
                    i += 2;
                } else if (fmt[i] == '%' && fmt[i+1] == 'd') {
                    int iv; scanf("%d", &iv);
                    Value v; v.type = TYPE_INT; v.as.ival = iv;
                    env_assign(env, node->children[argIndex++]->name, v);
                    i += 1;
                } else if (fmt[i] == '%' && fmt[i+1] == 'f') {
                    float f; scanf("%f", &f);
                    Value v; v.type = TYPE_FLOAT; v.as.fval = f;
                    env_assign(env, node->children[argIndex++]->name, v);
                    i += 1;
                } else if (fmt[i] == '%' && fmt[i+1] == 'c') {
                    char c; scanf(" %c", &c);
                    Value v; v.type = TYPE_INT; v.as.ival = c;
                    env_assign(env, node->children[argIndex++]->name, v);
                    i += 1;
                }
            }
            return none;
        }
        case NODE_COUT: {
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *item = node->children[i];
                if (item->type == NODE_ENDL) { printf("\n"); continue; }
                if (item->type == NODE_STRING_LIT) { printf("%s", item->name); continue; }
                Value v = eval_expr(item, env);
                if (v.type == TYPE_INT) printf("%d", v.as.ival);
                else if (v.type == TYPE_FLOAT) printf("%g", v.as.fval);
                else printf("%s", v.as.bval ? "true" : "false");
            }
            return none;
        }
        case NODE_CIN: {
            for (int i = 0; i < node->child_count; i++) {
                ASTNode *idNode = node->children[i];
                VarEntry *ve = env_find(env, idNode->name);
                int type = ve ? ve->value.type : TYPE_INT;
                Value v;
                if (type == TYPE_FLOAT) { float f; scanf("%f", &f); v.type = TYPE_FLOAT; v.as.fval = f; }
                else if (type == TYPE_BOOL) { int b; scanf("%d", &b); v.type = TYPE_BOOL; v.as.bval = b; }
                else { int iv; scanf("%d", &iv); v.type = TYPE_INT; v.as.ival = iv; }
                env_assign(env, idNode->name, v);
            }
            return none;
        }
        case NODE_USING: return none;
        case NODE_RETURN: {
            ExecResult r = {1, {TYPE_INT, {0}}};
            if (node->child_count > 0) r.value = eval_expr(node->children[0], env);
            return r;
        }
        case NODE_EXPR_STMT:
            eval_expr(node->children[0], env);
            return none;
        case NODE_BLOCK:
            return exec_block(node, env, 1);
        default:
            return none;
    }
}

void run_interpreter(ASTNode *root) {
    func_count = 0;
    for (int i = 0; i < root->child_count; i++) {
        if (root->children[i]->type != NODE_FUNC) continue;
        functions[func_count].name = root->children[i]->name;
        functions[func_count].node = root->children[i];
        func_count++;
    }

    if (!find_function("main")) {
        fprintf(stderr, "Runtime Error: no 'main' function found to execute.\n");
        return;
    }

    Value noargs[1];
    call_function("main", noargs, 0);
}