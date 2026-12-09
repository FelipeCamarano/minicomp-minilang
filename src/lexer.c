#include "lexer.h"

#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Palavras reservadas                                                 */
/* ------------------------------------------------------------------ */

static const struct {
    const char *text;
    TokenType   type;
} KEYWORDS[] = {
    {"program", TOK_PROGRAM}, {"begin", TOK_BEGIN}, {"end",   TOK_END},
    {"read",    TOK_READ},    {"write", TOK_WRITE}, {"if",    TOK_IF},
    {"then",    TOK_THEN},    {"else",  TOK_ELSE},  {"while", TOK_WHILE},
    {"do",      TOK_DO},      {"int",   TOK_INT},
};

#define NUM_KEYWORDS (sizeof(KEYWORDS) / sizeof(KEYWORDS[0]))

/* ------------------------------------------------------------------ */
/* Utilitários de leitura de caracteres                                */
/* ------------------------------------------------------------------ */

static int peek(const Lexer *lx) {
    return (unsigned char)lx->src[lx->pos];
}

static int peek2(const Lexer *lx) {
    if (lx->src[lx->pos] == '\0') return '\0';
    return (unsigned char)lx->src[lx->pos + 1];
}

/* Consome um caractere e atualiza linha/coluna. */
static int advance(Lexer *lx) {
    int c = peek(lx);
    if (c == '\0') return c;
    lx->pos++;
    if (c == '\n') {
        lx->line++;
        lx->col = 1;
    } else {
        lx->col++;
    }
    return c;
}

static int is_digit(int c)    { return c >= '0' && c <= '9'; }
static int is_lower(int c)    { return c >= 'a' && c <= 'z'; }
static int is_id_char(int c)  { return is_lower(c) || is_digit(c) || c == '_'; }

/* ------------------------------------------------------------------ */
/* Criação de tokens e erros                                           */
/* ------------------------------------------------------------------ */

static Token make_token(TokenType type, const char *lexeme, int line, int col) {
    Token t;
    t.type  = type;
    t.value = 0;
    t.line  = line;
    t.col   = col;
    strncpy(t.lexeme, lexeme, MAX_LEXEME - 1);
    t.lexeme[MAX_LEXEME - 1] = '\0';
    return t;
}

static Token lex_error(Lexer *lx, int line, int col, const char *lexeme,
                       const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "Erro léxico (linha %d, coluna %d): ", line, col);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    lx->errors++;
    return make_token(TOK_ERROR, lexeme, line, col);
}

/* ------------------------------------------------------------------ */
/* Espaços e comentários                                               */
/* ------------------------------------------------------------------ */

static int is_space(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

/* WHITESPACE: [ \t\n\r]+ (o \r vem de arquivos salvos no Windows).
 * Devolve 1 se consumiu algum caractere. */
static int skip_espacos(Lexer *lx) {
    int achou = 0;
    while (is_space(peek(lx))) {
        advance(lx);
        achou = 1;
    }
    return achou;
}

/* COMMENT: //[^\n]* (a quebra de linha fica para skip_espacos). */
static int skip_comentario(Lexer *lx) {
    if (peek(lx) != '/' || peek2(lx) != '/') return 0;
    while (peek(lx) != '\n' && peek(lx) != '\0')
        advance(lx);
    return 1;
}

/* Ignora espacos e comentarios, em qualquer ordem. */
static void skip_ignored(Lexer *lx) {
    while (skip_espacos(lx) || skip_comentario(lx))
        ;
}

/* ------------------------------------------------------------------ */
/* Identificadores, palavras reservadas e números                      */
/* ------------------------------------------------------------------ */

/* ID: [a-z][a-z0-9_]*  (o '_' é extensão: o exemplo soma_ate_zero usa) */
static Token scan_word(Lexer *lx, int line, int col) {
    char   buf[MAX_LEXEME];
    size_t n = 0;
    int    too_long = 0;

    while (is_id_char(peek(lx))) {
        int c = advance(lx);
        if (n < MAX_LEXEME - 1) buf[n++] = (char)c;
        else too_long = 1;
    }
    buf[n] = '\0';

    if (too_long)
        return lex_error(lx, line, col, buf,
                         "identificador muito longo (máximo %d caracteres)",
                         MAX_LEXEME - 1);

    for (size_t i = 0; i < NUM_KEYWORDS; i++)
        if (strcmp(buf, KEYWORDS[i].text) == 0)
            return make_token(KEYWORDS[i].type, buf, line, col);

    return make_token(TOK_ID, buf, line, col);
}

/* NUMBER: [0-9]+ , limitado a 0..2^31-1 (seção 6.2 da especificação). */
static Token scan_number(Lexer *lx, int line, int col) {
    char      buf[MAX_LEXEME];
    size_t    n = 0;
    long long v = 0;
    int       overflow = 0;

    while (is_digit(peek(lx))) {
        int c = advance(lx);
        if (n < MAX_LEXEME - 1) buf[n++] = (char)c;
        if (!overflow) {
            v = v * 10 + (c - '0');
            if (v > INT_MAX) overflow = 1;
        }
    }
    buf[n] = '\0';

    if (overflow)
        return lex_error(lx, line, col, buf,
                         "número fora do limite (máximo %d)", INT_MAX);

    Token t = make_token(TOK_NUMBER, buf, line, col);
    t.value = (int)v;
    return t;
}

/* ------------------------------------------------------------------ */
/* API pública                                                         */
/* ------------------------------------------------------------------ */

void lexer_init(Lexer *lx, const char *src) {
    lx->src    = src;
    lx->pos    = 0;
    lx->line   = 1;
    lx->col    = 1;
    lx->errors = 0;
}

Token lexer_next(Lexer *lx) {
    skip_ignored(lx);

    int line = lx->line;
    int col  = lx->col;
    int c    = peek(lx);

    if (c == '\0')  return make_token(TOK_EOF, "EOF", line, col);
    if (is_lower(c)) return scan_word(lx, line, col);
    if (is_digit(c)) return scan_number(lx, line, col);

    advance(lx);
    switch (c) {
    case '=':
        if (peek(lx) == '=') {
            advance(lx);
            return make_token(TOK_EQ, "==", line, col);
        }
        return make_token(TOK_ASSIGN, "=", line, col);
    case '+': return make_token(TOK_PLUS,      "+", line, col);
    case '-': return make_token(TOK_MINUS,     "-", line, col);
    case '*': return make_token(TOK_TIMES,     "*", line, col);
    case '/': return make_token(TOK_DIVIDE,    "/", line, col);
    case '<': return make_token(TOK_LT,        "<", line, col);
    case '>': return make_token(TOK_GT,        ">", line, col);
    case '(': return make_token(TOK_LPAREN,    "(", line, col);
    case ')': return make_token(TOK_RPAREN,    ")", line, col);
    case '{': return make_token(TOK_LBRACE,    "{", line, col);
    case '}': return make_token(TOK_RBRACE,    "}", line, col);
    case ';': return make_token(TOK_SEMICOLON, ";", line, col);
    case ':': return make_token(TOK_COLON,     ":", line, col);
    case ',': return make_token(TOK_COMMA,     ",", line, col);
    case '.': return make_token(TOK_DOT,       ".", line, col);
    default: {
        char buf[2] = {(char)c, '\0'};
        if (c >= 'A' && c <= 'Z')
            return lex_error(lx, line, col, buf,
                "letra maiúscula '%c' (identificadores usam apenas a-z)", c);
        if (c == '_')
            return lex_error(lx, line, col, buf,
                "identificador não pode começar com '_'");
        if (c >= 32 && c < 127)
            return lex_error(lx, line, col, buf,
                "caractere inesperado '%c'", c);
        return lex_error(lx, line, col, buf,
                "caractere inesperado (código %d)", c);
    }
    }
}

const char *token_name(TokenType type) {
    switch (type) {
    case TOK_PROGRAM:   return "PROGRAM";
    case TOK_BEGIN:     return "BEGIN";
    case TOK_END:       return "END";
    case TOK_READ:      return "READ";
    case TOK_WRITE:     return "WRITE";
    case TOK_IF:        return "IF";
    case TOK_THEN:      return "THEN";
    case TOK_ELSE:      return "ELSE";
    case TOK_WHILE:     return "WHILE";
    case TOK_DO:        return "DO";
    case TOK_INT:       return "INT";
    case TOK_ID:        return "ID";
    case TOK_NUMBER:    return "NUMBER";
    case TOK_ASSIGN:    return "ASSIGN";
    case TOK_PLUS:      return "PLUS";
    case TOK_MINUS:     return "MINUS";
    case TOK_TIMES:     return "TIMES";
    case TOK_DIVIDE:    return "DIVIDE";
    case TOK_EQ:        return "EQ";
    case TOK_LT:        return "LT";
    case TOK_GT:        return "GT";
    case TOK_LPAREN:    return "LPAREN";
    case TOK_RPAREN:    return "RPAREN";
    case TOK_LBRACE:    return "LBRACE";
    case TOK_RBRACE:    return "RBRACE";
    case TOK_SEMICOLON: return "SEMICOLON";
    case TOK_COLON:     return "COLON";
    case TOK_COMMA:     return "COMMA";
    case TOK_DOT:       return "DOT";
    case TOK_EOF:       return "EOF";
    case TOK_ERROR:     return "ERROR";
    }
    return "?";
}

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    if (size < 0) { fclose(f); return NULL; }
    rewind(f);

    char *buf = malloc((size_t)size + 1);
    if (!buf) { fclose(f); return NULL; }

    size_t n = fread(buf, 1, (size_t)size, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}
