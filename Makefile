CC = gcc
CFLAGS = -Wall -Isrc/ast -Isrc/semantic -Isrc/codegen -Isrc/interpreter -Isrc/preprocessor

SRCS = build/y.tab.c build/lex.yy.c src/ast/ast.c src/semantic/symbol_table.c src/semantic/semantic.c \
       src/codegen/tac.c src/codegen/optimizer.c src/codegen/targetgen.c src/interpreter/interpreter.c \
       src/preprocessor/preprocessor.c src/main.c

all: compiler

compiler: build/y.tab.c build/lex.yy.c
	$(CC) $(CFLAGS) -o compiler $(SRCS)

build/y.tab.c: src/parser/parser.y
	mkdir -p build
	bison -d -o build/y.tab.c src/parser/parser.y

build/lex.yy.c: src/lexer/lexer.l build/y.tab.c
	flex -o build/lex.yy.c src/lexer/lexer.l

clean:
	rm -rf build compiler compiler.exe

.PHONY: all clean