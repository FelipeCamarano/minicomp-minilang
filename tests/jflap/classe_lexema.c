/* Classifica lexemas com o lexer da MiniLang, para comparar com os AFDs.
 * Uso: classe_lexema tests/jflap/lexemas.txt
 * Para cada linha de dados da tabela imprime "linha N CLASSE", onde CLASSE e
 * o token que o lexer reconhece no lexema inteiro (ID, NUMBER, IF, EQ, ...,
 * WHITESPACE ou COMMENT), ou "-" se o lexema nao forma exatamente um token.
 * Inclui lexer.c para usar skip_espacos e skip_comentario, que sao static. */
#include "../../src/lexer.c"

static const char *classifica(const char *s) {
    Lexer  lx;
    size_t n = strlen(s);

    if (n == 0) return "-";

    lexer_init(&lx, s);
    if (skip_espacos(&lx) && lx.pos == n) return "WHITESPACE";

    lexer_init(&lx, s);
    if (skip_comentario(&lx) && lx.pos == n) return "COMMENT";

    lexer_init(&lx, s);
    Token t = lexer_next(&lx);
    if (lx.errors > 0 || t.type == TOK_EOF || t.type == TOK_ERROR) return "-";
    if (t.line != 1 || t.col != 1 || lx.pos != n) return "-";
    return token_name(t.type);
}

/* Desfaz os escapes da tabela: \s espaco, \t, \n, \r, \\ e (vazio). */
static void desescapa(const char *in, char *out) {
    if (strcmp(in, "(vazio)") == 0) {
        out[0] = '\0';
        return;
    }
    while (*in) {
        if (in[0] == '\\' && in[1]) {
            switch (in[1]) {
            case 's':  *out++ = ' ';  break;
            case 't':  *out++ = '\t'; break;
            case 'n':  *out++ = '\n'; break;
            case 'r':  *out++ = '\r'; break;
            default:   *out++ = in[1]; break;
            }
            in += 2;
        } else {
            *out++ = *in++;
        }
    }
    *out = '\0';
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s tabela.txt\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    if (!f) {
        perror(argv[1]);
        return 2;
    }

    char linha[1024], classe[64], lexema[512], texto[512];
    int  num = 0;
    while (fgets(linha, sizeof linha, f)) {
        num++;
        if (sscanf(linha, "%63s %511s", classe, lexema) != 2 || classe[0] == '#')
            continue;
        desescapa(lexema, texto);
        printf("linha %d %s\n", num, classifica(texto));
    }
    fclose(f);
    return 0;
}
