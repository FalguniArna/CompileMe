#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "ast.h"
int analyze_program(ASTNode *root);  /* returns number of semantic errors found */
#endif