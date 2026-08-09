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
"double"                        { return DOUBLE; }
"bool"                          { return BOOL; }
"void"                          { return VOID; }
"if"                            { return IF; }
"else"                          { return ELSE; }
"while"                         { return WHILE; }
"for"                           { return FOR; }
"return"                        { return RETURN; }
"printf"                        { return PRINTF; }
"scanf"                         { return SCANF; }
"using"                         { return USING; }
"namespace"                     { return NAMESPACE; }
"std"                           { return STD; }
"cout"                          { return COUT; }
"cin"                           { return CIN; }
"endl"                          { return ENDL; }
"true"                          { yylval.bval = 1; return BOOL_LIT; }
"false"                         { yylval.bval = 0; return BOOL_LIT; }

{FLOAT_LIT}                     { yylval.fval = atof(yytext); return FLOAT_LIT; }
{INT_LIT}                       { yylval.ival = atoi(yytext); return INT_LIT; }
{ID}                             { yylval.sval = strdup(yytext); return ID; }

"++"                             { return INCR; }
"--"                             { return DECR; }
"+"                              { return PLUS; }
"-"                              { return MINUS; }
"*"                              { return STAR; }
"/"                              { return SLASH; }
"%"                              { return PERCENT; }

"<<"                             { return SHL; }
">>"                             { return SHR; }
"::"                             { return DCOLON; }

"<="                             { return LE; }
">="                             { return GE; }
"=="                             { return EQ; }
"!="                             { return NE; }
"<"                              { return LT; }
">"                              { return GT; }

"&&"                             { return AND; }
"&"                              { return AMP; }
"||"                             { return OR; }
"!"                              { return NOT; }

"="                              { return ASSIGN; }
"("                              { return LPAREN; }
")"                              { return RPAREN; }
"{"                              { return LBRACE; }
"}"                              { return RBRACE; }
";"                              { return SEMI; }
","                              { return COMMA; }

\"(\\.|[^\\"\n])*\"             {
                                    int rawlen = strlen(yytext) - 2;
                                    char *raw = yytext + 1;
                                    char *content = malloc(rawlen + 1);
                                    int ci = 0;
                                    for (int ri = 0; ri < rawlen; ri++) {
                                        if (raw[ri] == '\\' && ri + 1 < rawlen) {
                                            ri++;
                                            switch (raw[ri]) {
                                                case 'n': content[ci++] = '\n'; break;
                                                case 't': content[ci++] = '\t'; break;
                                                case '\\': content[ci++] = '\\'; break;
                                                case '"': content[ci++] = '"'; break;
                                                default: content[ci++] = raw[ri]; break;
                                            }
                                        } else {
                                            content[ci++] = raw[ri];
                                        }
                                    }
                                    content[ci] = '\0';
                                    yylval.sval = content;
                                    return STRING_LIT;
                                 }

.                                {
                                    fprintf(stderr,
                                        "Lexical Error at line %d: unrecognized character '%s'\n",
                                        line_num, yytext);
                                 }

%%

int yywrap(void) {
    return 1;
}
