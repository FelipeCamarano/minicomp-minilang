#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

/* Tipos de token da MiniLang (seção 3 da especificação). */
typedef enum {
    /* palavras reservadas */
    TOK_PROGRAM, TOK_BEGIN, TOK_END, TOK_READ, TOK_WRITE,
    TOK_IF, TOK_THEN, TOK_ELSE, TOK_WHILE, TOK_DO, TOK_INT,

    /* identificadores e números */
    TOK_ID, TOK_NUMBER,

    /* operadores */
    TOK_ASSIGN,   /* =  */
    TOK_PLUS,     /* +  */
    TOK_MINUS,    /* -  */
    TOK_TIMES,    /* *  */
    TOK_DIVIDE,   /* /  */
    TOK_EQ,       /* == */
    TOK_LT,       /* <  */
    TOK_GT,       /* >  */

    /* pontuação */
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_SEMICOLON, TOK_COLON, TOK_COMMA, TOK_DOT,

    /* especiais */
    TOK_EOF,
    TOK_ERROR
} TokenType;

#define MAX_LEXEME 64

typedef struct {
    TokenType type;
    char      lexeme[MAX_LEXEME];
    int       value;   /* valor numérico (apenas para TOK_NUMBER) */
    int       line;    /* posição do primeiro caractere do token, base 1 */
    int       col;
} Token;

typedef struct {
    const char *src;     /* texto completo do programa */
    size_t      pos;     /* posição atual em src */
    int         line;
    int         col;
    int         errors;  /* quantidade de erros léxicos encontrados */
} Lexer;

/* Prepara o lexer para varrer 'src' (a string deve continuar válida). */
void lexer_init(Lexer *lx, const char *src);

/* Devolve o próximo token. Ao fim da entrada devolve TOK_EOF (repetidamente).
 * Em caso de erro léxico, imprime a mensagem em stderr com linha/coluna,
 * incrementa lx->errors e devolve TOK_ERROR; a varredura continua depois. */
Token lexer_next(Lexer *lx);

/* Nome legível do tipo de token (para mensagens de erro e depuração). */
const char *token_name(TokenType type);

/* Lê um arquivo inteiro para uma string alocada com malloc (quem chama dá
 * free). Devolve NULL se não conseguir abrir/ler. */
char *read_file(const char *path);

#endif /* LEXER_H */
