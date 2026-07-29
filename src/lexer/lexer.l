%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "y.tab.h"   

    int line_num = 1;    
%}

DIGIT       [0-9]
LETTER      [a-zA-Z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
FLOAT_LIT   {DIGIT}+"."{DIGIT}+

%%

"//".*                         
"/*"([^*]|\*+[^*/])*\*+"/"     

[ \t]+                         
\n                              { line_num++; }

"int"                           { return INT; }
"float"                         { return FLOAT; }
"bool"                          { return BOOL; }
"void"                          { return VOID; }
"if"                            { return IF; }
"else"                          { return ELSE; }
"while"                         { return WHILE; }
"for"                           { return FOR; }
"return"                        { return RETURN; }
"print"                         { return PRINT; }
"true"                          { yylval.bval = 1; return BOOL_LIT; }
"false"                         { yylval.bval = 0; return BOOL_LIT; }

{FLOAT_LIT}                     { yylval.fval = atof(yytext); return FLOAT_LIT; }
{INT_LIT}                       { yylval.ival = atoi(yytext); return INT_LIT; }
{ID}                             { yylval.sval = strdup(yytext); return ID; }

"+"                              { return PLUS; }
"-"                              { return MINUS; }
"*"                              { return STAR; }
"/"                              { return SLASH; }
"%"                              { return PERCENT; }

"<="                             { return LE; }
">="                             { return GE; }
"=="                             { return EQ; }
"!="                             { return NE; }
"<"                              { return LT; }
">"                              { return GT; }

"&&"                             { return AND; }
"||"                             { return OR; }
"!"                              { return NOT; }

"="                              { return ASSIGN; }
"("                              { return LPAREN; }
")"                              { return RPAREN; }
"{"                              { return LBRACE; }
"}"                              { return RBRACE; }
";"                              { return SEMI; }
","                              { return COMMA; }

.                                {
                                    fprintf(stderr,
                                        "Lexical Error at line %d: unrecognized character '%s'\n",
                                        line_num, yytext);
                                 }

%%

int yywrap(void) {
    return 1;
}
