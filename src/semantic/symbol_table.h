#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

typedef struct Symbol {
    char *name;
    int type;
    int line;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    Symbol *symbols;
    struct Scope *parent;
} Scope;

typedef struct FuncSymbol {
    char *name;
    int return_type;
    int *param_types;
    int param_count;
    int line;
    struct FuncSymbol *next;
} FuncSymbol;

void enter_scope(void);
void exit_scope(void);
int declare_symbol(const char *name, int type, int line);   /* 1 = ok, 0 = redeclared in this scope */
Symbol *lookup_symbol(const char *name);

int declare_function(const char *name, int return_type, int *param_types, int param_count, int line);
FuncSymbol *lookup_function(const char *name);

#endif