%{
/* =====================================================
   CompileMe Parser (parser.y)
   Phase 2: Syntax Analysis
   Defines the CFG, verifies token stream structure,
   and builds the Abstract Syntax Tree (AST).
   ===================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern int line_num;
extern int yylex(void);
extern FILE *yyin;
void yyerror(const char *s);

ASTNode *program_root = NULL;
%}

%union {
    int ival;
    float fval;
    int bval;
    char *sval;
    struct ASTNode *node;
}

%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <bval> BOOL_LIT
%token <sval> ID

%token INT FLOAT BOOL VOID IF ELSE WHILE FOR RETURN PRINT
%token PLUS MINUS STAR SLASH PERCENT
%token LE GE EQ NE LT GT
%token AND OR NOT
%token ASSIGN LPAREN RPAREN LBRACE RBRACE SEMI COMMA

%type <node> program function_list function
%type <node> param_list_opt param_list param
%type <node> block stmt_list stmt
%type <node> decl_stmt assign_stmt if_stmt while_stmt for_stmt for_init for_update print_stmt return_stmt expr_stmt
%type <node> expr
%type <node> arg_list_opt arg_list
%type <ival> type_spec

/* Precedence, lowest to highest -- mirrors standard C precedence */
%left OR
%left AND
%nonassoc EQ NE
%nonassoc LT GT LE GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%right NOT UMINUS

%%

program:
      function_list {
          program_root = new_node(NODE_PROGRAM);
          for (int i = 0; i < $1->child_count; i++) add_child(program_root, $1->children[i]);
          $$ = program_root;
      }
    ;

function_list:
      function              { $$ = new_node(NODE_PROGRAM); add_child($$, $1); }
    | function_list function { add_child($1, $2); $$ = $1; }
    ;

function:
      type_spec ID LPAREN param_list_opt RPAREN block {
          ASTNode *f = new_node(NODE_FUNC);
          f->name = $2;
          f->ival = $1;
          f->line = line_num;
          add_child(f, $4);   /* params (wrapped in a Block node) */
          add_child(f, $6);   /* body  (wrapped in a Block node) */
          $$ = f;
      }
    ;

param_list_opt:
      /* empty */  { $$ = new_node(NODE_BLOCK); }
    | param_list    { $$ = $1; }
    ;

param_list:
      param                   { $$ = new_node(NODE_BLOCK); add_child($$, $1); }
    | param_list COMMA param  { add_child($1, $3); $$ = $1; }
    ;

param:
      type_spec ID {
          ASTNode *p = new_node(NODE_PARAM);
          p->name = $2; p->ival = $1; p->line = line_num;
          $$ = p;
      }
    ;

type_spec:
      INT   { $$ = TYPE_INT; }
    | FLOAT { $$ = TYPE_FLOAT; }
    | BOOL  { $$ = TYPE_BOOL; }
    | VOID  { $$ = TYPE_VOID; }
    ;

block:
      LBRACE stmt_list RBRACE { $$ = $2; }
    ;

stmt_list:
      /* empty */        { $$ = new_node(NODE_BLOCK); }
    | stmt_list stmt      { add_child($1, $2); $$ = $1; }
    ;

stmt:
      decl_stmt
    | assign_stmt
    | if_stmt
    | while_stmt
    | for_stmt
    | print_stmt
    | return_stmt
    | expr_stmt
    | block
    ;

decl_stmt:
      type_spec ID SEMI {
          ASTNode *d = new_node(NODE_DECL);
          d->name = $2; d->ival = $1; d->line = line_num;
          $$ = d;
      }
    | type_spec ID ASSIGN expr SEMI {
          ASTNode *d = new_node(NODE_DECL);
          d->name = $2; d->ival = $1; d->line = line_num;
          add_child(d, $4);
          $$ = d;
      }
    ;

assign_stmt:
      ID ASSIGN expr SEMI {
          ASTNode *a = new_node(NODE_ASSIGN);
          a->name = $1; a->line = line_num;
          add_child(a, $3);
          $$ = a;
      }
    ;

if_stmt:
      IF LPAREN expr RPAREN block {
          ASTNode *n = new_node(NODE_IF); n->line = line_num;
          add_child(n, $3); add_child(n, $5);
          $$ = n;
      }
    | IF LPAREN expr RPAREN block ELSE block {
          ASTNode *n = new_node(NODE_IF); n->line = line_num;
          add_child(n, $3); add_child(n, $5); add_child(n, $7);
          $$ = n;
      }
    | IF LPAREN expr RPAREN block ELSE if_stmt {
          ASTNode *n = new_node(NODE_IF); n->line = line_num;
          add_child(n, $3); add_child(n, $5); add_child(n, $7);
          $$ = n;
      }
    ;

while_stmt:
      WHILE LPAREN expr RPAREN block {
          ASTNode *n = new_node(NODE_WHILE); n->line = line_num;
          add_child(n, $3); add_child(n, $5);
          $$ = n;
      }
    ;

for_stmt:
      FOR LPAREN for_init expr SEMI for_update RPAREN block {
          ASTNode *n = new_node(NODE_FOR); n->line = line_num;
          add_child(n, $3);  /* init */
          add_child(n, $4);  /* condition */
          add_child(n, $6);  /* update */
          add_child(n, $8);  /* body */
          $$ = n;
      }
    ;

for_init:
      decl_stmt    { $$ = $1; }
    | assign_stmt   { $$ = $1; }
    ;

for_update:
      ID ASSIGN expr {
          ASTNode *a = new_node(NODE_ASSIGN);
          a->name = $1; a->line = line_num;
          add_child(a, $3);
          $$ = a;
      }
    ;

print_stmt:
      PRINT expr SEMI {
          ASTNode *n = new_node(NODE_PRINT); n->line = line_num;
          add_child(n, $2);
          $$ = n;
      }
    ;

return_stmt:
      RETURN expr SEMI {
          ASTNode *n = new_node(NODE_RETURN); n->line = line_num;
          add_child(n, $2);
          $$ = n;
      }
    | RETURN SEMI {
          $$ = new_node(NODE_RETURN);
          $$->line = line_num;
      }
    ;

expr_stmt:
      expr SEMI {
          ASTNode *n = new_node(NODE_EXPR_STMT); n->line = line_num;
          add_child(n, $1);
          $$ = n;
      }
    ;

expr:
      expr PLUS expr    { $$ = new_node(NODE_BINOP); $$->name = strdup("+");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr MINUS expr   { $$ = new_node(NODE_BINOP); $$->name = strdup("-");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr STAR expr    { $$ = new_node(NODE_BINOP); $$->name = strdup("*");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr SLASH expr   { $$ = new_node(NODE_BINOP); $$->name = strdup("/");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr PERCENT expr { $$ = new_node(NODE_BINOP); $$->name = strdup("%");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr LT expr      { $$ = new_node(NODE_BINOP); $$->name = strdup("<");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr GT expr      { $$ = new_node(NODE_BINOP); $$->name = strdup(">");  $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr LE expr      { $$ = new_node(NODE_BINOP); $$->name = strdup("<="); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr GE expr      { $$ = new_node(NODE_BINOP); $$->name = strdup(">="); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr EQ expr      { $$ = new_node(NODE_BINOP); $$->name = strdup("=="); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr NE expr      { $$ = new_node(NODE_BINOP); $$->name = strdup("!="); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr AND expr     { $$ = new_node(NODE_BINOP); $$->name = strdup("&&"); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | expr OR expr      { $$ = new_node(NODE_BINOP); $$->name = strdup("||"); $$->line = line_num; add_child($$, $1); add_child($$, $3); }
    | NOT expr           { $$ = new_node(NODE_UNOP);  $$->name = strdup("!");  $$->line = line_num; add_child($$, $2); }
    | MINUS expr %prec UMINUS { $$ = new_node(NODE_UNOP); $$->name = strdup("-"); $$->line = line_num; add_child($$, $2); }
    | LPAREN expr RPAREN { $$ = $2; }
    | ID LPAREN arg_list_opt RPAREN {
          ASTNode *c = new_node(NODE_CALL);
          c->name = $1; c->line = line_num;
          for (int i = 0; i < $3->child_count; i++) add_child(c, $3->children[i]);
          $$ = c;
      }
    | ID        { ASTNode *n = new_node(NODE_ID);        n->name = $1;  n->line = line_num; $$ = n; }
    | INT_LIT   { ASTNode *n = new_node(NODE_INT_LIT);   n->ival = $1;  n->line = line_num; $$ = n; }
    | FLOAT_LIT { ASTNode *n = new_node(NODE_FLOAT_LIT); n->fval = $1;  n->line = line_num; $$ = n; }
    | BOOL_LIT  { ASTNode *n = new_node(NODE_BOOL_LIT);  n->bval = $1;  n->line = line_num; $$ = n; }
    ;

arg_list_opt:
      /* empty */ { $$ = new_node(NODE_BLOCK); }
    | arg_list     { $$ = $1; }
    ;

arg_list:
      expr                 { $$ = new_node(NODE_BLOCK); add_child($$, $1); }
    | arg_list COMMA expr  { add_child($1, $3); $$ = $1; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error at line %d: %s\n", line_num, s);
}
