#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

static Scope *current_scope = NULL;
static FuncSymbol *func_table = NULL;

void enter_scope(void) {
    Scope *s = malloc(sizeof(Scope));
    s->symbols = NULL;
    s->parent = current_scope;
    current_scope = s;
}

void exit_scope(void) {
    if (!current_scope) return;
    Scope *old = current_scope;
    current_scope = old->parent;
    Symbol *sym = old->symbols;
    while (sym) {
        Symbol *next = sym->next;
        free(sym);
        sym = next;
    }
    free(old);
}

int declare_symbol(const char *name, int type, int line) {
    if (!current_scope) enter_scope();
    for (Symbol *s = current_scope->symbols; s; s = s->next) {
        if (strcmp(s->name, name) == 0) return 0; /* already declared in THIS exact scope */
    }
    Symbol *sym = malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->type = type;
    sym->line = line;
    sym->next = current_scope->symbols;
    current_scope->symbols = sym;
    return 1;
}

Symbol *lookup_symbol(const char *name) {
    for (Scope *sc = current_scope; sc; sc = sc->parent) {
        for (Symbol *s = sc->symbols; s; s = s->next) {
            if (strcmp(s->name, name) == 0) return s;
        }
    }
    return NULL;
}

int declare_function(const char *name, int return_type, int *param_types, int param_count, int line) {
    for (FuncSymbol *f = func_table; f; f = f->next) {
        if (strcmp(f->name, name) == 0) return 0;
    }
    FuncSymbol *f = malloc(sizeof(FuncSymbol));
    f->name = strdup(name);
    f->return_type = return_type;
    f->param_types = param_types;
    f->param_count = param_count;
    f->line = line;
    f->next = func_table;
    func_table = f;
    return 1;
}

FuncSymbol *lookup_function(const char *name) {
    for (FuncSymbol *f = func_table; f; f = f->next) {
        if (strcmp(f->name, name) == 0) return f;
    }
    return NULL;
}