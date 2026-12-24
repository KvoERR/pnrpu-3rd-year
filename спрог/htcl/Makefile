all: lexsin
	gcc -o mycompiler.exe parser.tab.c lex.yy.c
lexsin:
	flex -o lex.yy.c lexer.l
	bison -d -o parser.tab.c parser.y
clean:
	rm -f parser.tab.c lex.yy.c out.c out.exe output.html
