CC     = gcc
CFLAGS = -Wall -Wextra -g
BISON  = bison
FLEX   = flex

INPUT  = input.txt
OUTPUT = out.html

all: vw

vw_y.c vw_y.h: vw.y
	$(BISON) -d -o vw_y.c vw.y

vw_l.c: vw.l vw_y.h
	$(FLEX) -o vw_l.c vw.l

vw: vw_l.c vw_y.c
	$(CC) $(CFLAGS) -o vw vw_l.c vw_y.c

run: vw
	./vw < $(INPUT) > $(OUTPUT)

clean:
	rm -f vw vw_l.c vw_y.c vw_y.h

.PHONY: all run clean
