#!/bin/bash
make clean
make all
cat test.lang | ./mycompiler.exe
gcc -o out.exe out.c && ./out.exe > output.html
echo "Готово: результат в output.html"
