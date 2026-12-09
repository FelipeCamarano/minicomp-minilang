/* Programa de teste do lexer: imprime a sequência de tokens de um arquivo.
 * Uso: ./lextest arquivo.ml */
#include <stdio.h>
#include <stdlib.h>

#include "lexer.h"

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <arquivo.ml>\n", argv[0]);
        return 2;
    }

    char *src = read_file(argv[1]);
    if (!src) {
        perror(argv[1]);
        return 2;
    }

    Lexer lx;
    lexer_init(&lx, src);

    Token t;
    do {
        t = lexer_next(&lx);
        printf("%3d:%-3d %-10s '%s'\n", t.line, t.col, token_name(t.type), t.lexeme);
    } while (t.type != TOK_EOF);

    int errors = lx.errors;
    free(src);

    if (errors > 0) {
        fprintf(stderr, "\n%d erro(s) léxico(s).\n", errors);
        return 1;
    }
    return 0;
}
