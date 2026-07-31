CC = gcc
CFLAGS = -Wall -Isrc/ast

all: compiler

compiler: build/y.tab.c build/lex.yy.c src/ast/ast.c src/main.c
	$(CC) $(CFLAGS) -o compiler build/y.tab.c build/lex.yy.c src/ast/ast.c src/main.c

build/y.tab.c: src/parser/parser.y
	mkdir -p build
	bison -d -o build/y.tab.c src/parser/parser.y

build/lex.yy.c: src/lexer/lexer.l build/y.tab.c
	flex -o build/lex.yy.c src/lexer/lexer.l

clean:
	rm -rf build compiler compiler.exe

.PHONY: all clean
