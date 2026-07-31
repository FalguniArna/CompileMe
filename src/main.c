#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "semantic.h"

extern FILE *yyin;
extern int yyparse(void);
extern ASTNode *program_root;

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        fprintf(stderr, "Error: cannot open file %s\n", argv[1]);
        return 1;
    }

    printf("=== Parsing %s ===\n\n", argv[1]);

    int result = yyparse();

    if (result == 0) {
        printf("\nParsing successful. No syntax errors.\n\n");
        printf("=== Abstract Syntax Tree ===\n\n");
        ast_print(program_root, 0);

        printf("\n=== Semantic Analysis ===\n\n");
        int sem_errors = analyze_program(program_root);
        if (sem_errors == 0) {
            printf("No semantic errors found.\n");
        } else {
            printf("\n%d semantic error(s) found.\n", sem_errors);
        }
    } else {
        printf("\nParsing failed due to syntax errors.\n");
    }

    fclose(yyin);
    return result;
}
