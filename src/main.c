/* MiniLang: analisador léxico/sintático + interpretador.
 *
 * Uso: minilang [opções] arquivo.ml [valores de entrada...]
 * Códigos de saída: 0 = ok, 1 = erros léxicos/sintáticos,
 *                   2 = erro de uso ou de arquivo, 3 = erro de execução. */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "interp.h"
#include "lexer.h"
#include "parser.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#define TokenType WinTokenType
#include <windows.h>
#undef TokenType

static UINT saved_cp;

static void restore_console(void) {
    SetConsoleOutputCP(saved_cp);
}

/* Acentos corretos no console e quebras de linha só com \n na saída. */
static void setup_console(void) {
    saved_cp = GetConsoleOutputCP();
    if (saved_cp != CP_UTF8) {
        SetConsoleOutputCP(CP_UTF8);
        atexit(restore_console);
    }
    _setmode(_fileno(stdout), _O_BINARY);
}
#else
static void setup_console(void) {}
#endif

typedef struct {
    int   *v;
    size_t n, cap;
} IntList;

static void list_push(IntList *l, int x) {
    if (l->n == l->cap) {
        size_t ncap = l->cap ? l->cap * 2 : 16;
        int *nv = realloc(l->v, ncap * sizeof(int));
        if (!nv) {
            fprintf(stderr, "Erro fatal: memória insuficiente\n");
            exit(1);
        }
        l->v   = nv;
        l->cap = ncap;
    }
    l->v[l->n++] = x;
}

static int parse_int(const char *s, int *out) {
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || errno == ERANGE || v > INT_MAX || v < INT_MIN)
        return 0;
    *out = (int)v;
    return 1;
}

/* Lê inteiros separados por espaço/quebra de linha. Devolve 0 se der certo. */
static int read_input_file(const char *path, IntList *l) {
    FILE *f = fopen(path, "r");
    if (!f) {
        perror(path);
        return -1;
    }
    char tok[64];
    while (fscanf(f, "%63s", tok) == 1) {
        int v;
        if (!parse_int(tok, &v)) {
            fprintf(stderr, "Erro: valor de entrada inválido '%s' em %s\n", tok, path);
            fclose(f);
            return -1;
        }
        list_push(l, v);
    }
    fclose(f);
    return 0;
}

static void usage(FILE *out, const char *prog) {
    fprintf(out,
        "Uso: %s [opções] arquivo.ml [valores de entrada...]\n"
        "\n"
        "Executa um programa MiniLang. Os valores de entrada (inteiros) alimentam\n"
        "os comandos read. Se nenhum valor for informado, o read lê do teclado.\n"
        "\n"
        "Opções:\n"
        "  --ast        só analisa o programa e imprime a AST (não executa)\n"
        "  --trace      executa mostrando o rastreamento passo a passo\n"
        "  -i arquivo   lê os valores de entrada de um arquivo\n"
        "  -h, --help   mostra esta ajuda\n",
        prog);
}

int main(int argc, char **argv) {
    const char *path = NULL;
    int ast_only = 0, trace = 0, have_input = 0;
    IntList in = {0, 0, 0};      /* valores de -i, lidos primeiro */
    IntList extra = {0, 0, 0};   /* valores escritos depois do arquivo .ml */

    setup_console();

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage(stdout, argv[0]);
            return 0;
        } else if (strcmp(a, "--ast") == 0) {
            ast_only = 1;
        } else if (strcmp(a, "--trace") == 0) {
            trace = 1;
        } else if (strcmp(a, "-i") == 0) {
            if (++i >= argc) {
                fprintf(stderr, "Erro: a opção -i precisa de um arquivo\n");
                return 2;
            }
            if (read_input_file(argv[i], &in) != 0) return 2;
            have_input = 1;
        } else if (!path) {
            path = a;                       /* primeiro argumento que não é opção */
        } else {
            int v;
            if (!parse_int(a, &v)) {
                fprintf(stderr, "Erro: valor de entrada inválido '%s'\n", a);
                return 2;
            }
            list_push(&extra, v);
            have_input = 1;
        }
    }
    for (size_t k = 0; k < extra.n; k++) list_push(&in, extra.v[k]);
    free(extra.v);

    if (!path) {
        usage(stderr, argv[0]);
        return 2;
    }

    char *src = read_file(path);
    if (!src) {
        perror(path);
        return 2;
    }

    int   errors = 0;
    Node *ast    = parse_source(src, &errors);
    free(src);

    if (!ast) {
        fprintf(stderr, "\nAnálise falhou: %d erro(s).\n", errors);
        free(in.v);
        return 1;
    }

    int code = 0;
    if (ast_only) {
        printf("Análise concluída sem erros. AST:\n\n");
        print_ast(ast, 0);
    } else {
        FILE *fallback = have_input ? NULL : stdin;
        int rc = interpret_ex(ast, in.v, (int)in.n, fallback, trace);
        code = (rc == INTERP_OK) ? 0 : 3;
    }

    free_ast(ast);
    free(in.v);
    return code;
}
