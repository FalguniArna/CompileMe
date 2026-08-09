#ifndef AST_H
#define AST_H

/* Every construct in the language becomes one of these node kinds */
typedef enum {
    NODE_PROGRAM,
    NODE_FUNC,
    NODE_PARAM,
    NODE_BLOCK,
    NODE_DECL,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_FOR,
    NODE_PRINT,
    NODE_RETURN,
    NODE_EXPR_STMT,
    NODE_BINOP,
    NODE_UNOP,
    NODE_INT_LIT,
    NODE_FLOAT_LIT,
    NODE_BOOL_LIT,
    NODE_ID,
    NODE_CALL,
    NODE_STRING_LIT,
    NODE_SCAN,
    NODE_COUT,
    NODE_CIN,
    NODE_ENDL,
    NODE_USING,
    NODE_DECL_LIST
} NodeType;

#define TYPE_INT   0
#define TYPE_FLOAT 1
#define TYPE_BOOL  2
#define TYPE_VOID  3
#define TYPE_STRING 4

typedef struct ASTNode {
    NodeType type;
    char *name;      /* identifier / operator symbol / function name */
    int ival;         /* int literal value, OR type code for DECL/PARAM/FUNC */
    float fval;        /* float literal value */
    int bval;            /* bool literal value */
    int line;
    int expr_type;

    struct ASTNode **children;
    int child_count;
    int child_capacity;
} ASTNode;

ASTNode *new_node(NodeType type);
void add_child(ASTNode *parent, ASTNode *child);
const char *type_code_to_str(int code);
void ast_print(ASTNode *node, int indent);

#endif
