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

%token INT FLOAT DOUBLE BOOL VOID IF ELSE WHILE FOR RETURN PRINTF SCANF
%token USING NAMESPACE STD COUT CIN ENDL SHL SHR DCOLON
%token INCR DECR AMP
%token <sval> STRING_LIT
%token PLUS MINUS STAR SLASH PERCENT
%token LE GE EQ NE LT GT
%token AND OR NOT
%token ASSIGN LPAREN RPAREN LBRACE RBRACE SEMI COMMA

%type <node> program top_items top_item function
%type <node> param_list_opt param_list param
%type <node> block stmt_list stmt
%type <node> decl_stmt declarator_list declarator assign_stmt if_stmt while_stmt for_stmt for_init for_update print_stmt scan_stmt return_stmt expr_stmt
%type <node> using_stmt cout_stmt cin_stmt cout_chain cout_item cin_chain ref_list opt_std
%type <node> incr_stmt
%type <node> expr
%type <node> arg_list_opt arg_list
%type <ival> type_spec

/* Precedence, lowest to highest */
%left OR
%left AND
%nonassoc EQ NE
%nonassoc LT GT LE GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%right NOT UMINUS

%%

program:
      top_items {
          program_root = new_node(NODE_PROGRAM);
          for (int i = 0; i < $1->child_count; i++) add_child(program_root, $1->children[i]);
          $$ = program_root;
      }
    ;

top_items:
      top_item             { $$ = new_node(NODE_PROGRAM); add_child($$, $1); }
    | top_items top_item    { add_child($1, $2); $$ = $1; }
    ;

top_item:
      function     { $$ = $1; }
    | using_stmt   { $$ = $1; }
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
    | DOUBLE { $$ = TYPE_FLOAT; }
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
    | scan_stmt
    | using_stmt
    | cout_stmt
    | cin_stmt
    | incr_stmt
    | return_stmt
    | expr_stmt
    | block
    ;

decl_stmt:
      type_spec declarator_list SEMI {
          ASTNode *list = $2;
          for (int i = 0; i < list->child_count; i++) list->children[i]->ival = $1;
          $$ = list;
      }
    ;

declarator_list:
      declarator                       { $$ = new_node(NODE_DECL_LIST); add_child($$, $1); }
    | declarator_list COMMA declarator  { add_child($1, $3); $$ = $1; }
    ;

declarator:
      ID {
          ASTNode *d = new_node(NODE_DECL); d->name = $1; d->line = line_num;
          $$ = d;
      }
    | ID ASSIGN expr {
          ASTNode *d = new_node(NODE_DECL); d->name = $1; d->line = line_num;
          add_child(d, $3);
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

incr_stmt:
      ID INCR SEMI {
          ASTNode *a = new_node(NODE_ASSIGN); a->name = $1; a->line = line_num;
          ASTNode *bin = new_node(NODE_BINOP); bin->name = strdup("+"); bin->line = line_num;
          ASTNode *idn = new_node(NODE_ID); idn->name = strdup($1); idn->line = line_num;
          ASTNode *one = new_node(NODE_INT_LIT); one->ival = 1; one->line = line_num;
          add_child(bin, idn); add_child(bin, one);
          add_child(a, bin);
          $$ = a;
      }
    | ID DECR SEMI {
          ASTNode *a = new_node(NODE_ASSIGN); a->name = $1; a->line = line_num;
          ASTNode *bin = new_node(NODE_BINOP); bin->name = strdup("-"); bin->line = line_num;
          ASTNode *idn = new_node(NODE_ID); idn->name = strdup($1); idn->line = line_num;
          ASTNode *one = new_node(NODE_INT_LIT); one->ival = 1; one->line = line_num;
          add_child(bin, idn); add_child(bin, one);
          add_child(a, bin);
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
    | ID INCR {
          ASTNode *a = new_node(NODE_ASSIGN); a->name = $1; a->line = line_num;
          ASTNode *bin = new_node(NODE_BINOP); bin->name = strdup("+"); bin->line = line_num;
          ASTNode *idn = new_node(NODE_ID); idn->name = strdup($1); idn->line = line_num;
          ASTNode *one = new_node(NODE_INT_LIT); one->ival = 1; one->line = line_num;
          add_child(bin, idn); add_child(bin, one);
          add_child(a, bin);
          $$ = a;
      }
    | ID DECR {
          ASTNode *a = new_node(NODE_ASSIGN); a->name = $1; a->line = line_num;
          ASTNode *bin = new_node(NODE_BINOP); bin->name = strdup("-"); bin->line = line_num;
          ASTNode *idn = new_node(NODE_ID); idn->name = strdup($1); idn->line = line_num;
          ASTNode *one = new_node(NODE_INT_LIT); one->ival = 1; one->line = line_num;
          add_child(bin, idn); add_child(bin, one);
          add_child(a, bin);
          $$ = a;
      }
    ;

print_stmt:
      PRINTF LPAREN STRING_LIT RPAREN SEMI {
          ASTNode *n = new_node(NODE_PRINT); n->line = line_num;
          ASTNode *fmt = new_node(NODE_STRING_LIT); fmt->name = $3; fmt->line = line_num;
          add_child(n, fmt);
          $$ = n;
      }
    | PRINTF LPAREN STRING_LIT COMMA arg_list RPAREN SEMI {
          ASTNode *n = new_node(NODE_PRINT); n->line = line_num;
          ASTNode *fmt = new_node(NODE_STRING_LIT); fmt->name = $3; fmt->line = line_num;
          add_child(n, fmt);
          for (int i = 0; i < $5->child_count; i++) add_child(n, $5->children[i]);
          $$ = n;
      }
    ;

scan_stmt:
      SCANF LPAREN STRING_LIT COMMA ref_list RPAREN SEMI {
          ASTNode *n = new_node(NODE_SCAN); n->line = line_num;
          ASTNode *fmt = new_node(NODE_STRING_LIT); fmt->name = $3; fmt->line = line_num;
          add_child(n, fmt);
          for (int i = 0; i < $5->child_count; i++) add_child(n, $5->children[i]);
          $$ = n;
      }
    ;

ref_list:
      AMP ID                 { $$ = new_node(NODE_BLOCK); ASTNode *idn = new_node(NODE_ID); idn->name = $2; idn->line = line_num; add_child($$, idn); }
    | ref_list COMMA AMP ID   { ASTNode *idn = new_node(NODE_ID); idn->name = $4; idn->line = line_num; add_child($1, idn); $$ = $1; }
    ;

using_stmt:
      USING NAMESPACE STD SEMI { $$ = new_node(NODE_USING); $$->line = line_num; }
    ;

opt_std:
      /* empty */  { $$ = NULL; }
    | STD DCOLON    { $$ = NULL; }
    ;

cout_stmt:
      opt_std COUT cout_chain SEMI {
          ASTNode *n = new_node(NODE_COUT); n->line = line_num;
          for (int i = 0; i < $3->child_count; i++) add_child(n, $3->children[i]);
          $$ = n;
      }
    ;

cout_chain:
      SHL cout_item              { $$ = new_node(NODE_BLOCK); add_child($$, $2); }
    | cout_chain SHL cout_item   { add_child($1, $3); $$ = $1; }
    ;

cout_item:
      expr  { $$ = $1; }
    | ENDL  { $$ = new_node(NODE_ENDL); $$->line = line_num; }
    ;

cin_stmt:
      opt_std CIN cin_chain SEMI {
          ASTNode *n = new_node(NODE_CIN); n->line = line_num;
          for (int i = 0; i < $3->child_count; i++) add_child(n, $3->children[i]);
          $$ = n;
      }
    ;

cin_chain:
      SHR ID               { $$ = new_node(NODE_BLOCK); ASTNode *idn = new_node(NODE_ID); idn->name = $2; idn->line = line_num; add_child($$, idn); }
    | cin_chain SHR ID      { ASTNode *idn = new_node(NODE_ID); idn->name = $3; idn->line = line_num; add_child($1, idn); $$ = $1; }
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
    | STRING_LIT { ASTNode *n = new_node(NODE_STRING_LIT); n->name = $1; n->line = line_num; $$ = n; }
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
