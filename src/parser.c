/* Parser LL(1) preditivo (descendente recursivo) da MiniLang.
 *
 * Nas regras abaixo, & é a palavra vazia.
 *
 * Cada não-terminal da gramática LL(1) vira uma função. O parser olha
 * apenas um token à frente (p->cur) e decide a produção por ele.
 *
 *   programa      -> PROGRAM ID ':' bloco '.'
 *   bloco         -> BEGIN linhas END
 *   linhas        -> comando linhas'
 *   linhas'       -> ';' comando linhas' | &
 *   comando       -> atrib | io | controle | &
 *   atrib         -> ID '=' expr
 *   io            -> READ '(' ID ')' | WRITE '(' expr ')'
 *   controle      -> condicional | loop
 *   condicional   -> IF relacional THEN corpo condicional'
 *   condicional'  -> ELSE corpo | &
 *   loop          -> WHILE relacional DO corpo
 *   corpo         -> bloco | atrib | io
 *   relacional    -> expr relop expr
 *   expr          -> expr_simples expr'
 *   expr'         -> '+' expr_simples expr' | '-' expr_simples expr' | &
 *   expr_simples  -> termo expr_simples'
 *   expr_simples' -> '*' termo expr_simples' | '/' termo expr_simples' | &
 *   termo         -> fator | '(' expr ')'
 *   fator         -> ID | NUM
 *
 * Convenção de erro (modo pânico): ao detectar um erro, a função marca
 * p->panic, libera o que já construiu e devolve NULL. Quem chamou propaga
 * o NULL até parse_linhas, que descarta tokens até um ponto de
 * sincronização (';', 'end' ou fim do arquivo) e retoma a análise.
 * Enquanto p->panic estiver ligado, novos erros não são impressos, para
 * não gerar mensagens em cascata.
 */

#include "parser.h"

#include <stdio.h>
#include <stdlib.h>

#include "lexer.h"

typedef struct {
    Lexer lx;
    Token cur;     /* token de lookahead */
    int   errors;  /* erros sintáticos */
    int   panic;   /* 1 enquanto o parser está se recuperando de um erro */
} Parser;

/* Protótipos (um por não-terminal) */
static Node *parse_programa(Parser *p);
static Node *parse_bloco(Parser *p);
static Node *parse_linhas(Parser *p);
static Node *parse_comando(Parser *p);
static Node *parse_atrib(Parser *p);
static Node *parse_io(Parser *p);
static Node *parse_condicional(Parser *p);
static Node *parse_loop(Parser *p);
static Node *parse_corpo(Parser *p);
static Node *parse_relacional(Parser *p);
static Node *parse_expr(Parser *p);
static Node *parse_expr_simples(Parser *p);
static Node *parse_termo(Parser *p);
static Node *parse_fator(Parser *p);

/* ------------------------------------------------------------------ */
/* Controle de tokens e erros                                          */
/* ------------------------------------------------------------------ */

/* Avança o lookahead. Tokens TOK_ERROR já foram reportados pelo lexer;
 * são descartados aqui, como se o caractere inválido não existisse. */
static void advance_token(Parser *p) {
    do {
        p->cur = lexer_next(&p->lx);
    } while (p->cur.type == TOK_ERROR);
}

static const char *describe_type(TokenType t) {
    switch (t) {
    case TOK_PROGRAM: return "'program'";
    case TOK_ID:      return "identificador";
    case TOK_COLON:   return "':'";
    case TOK_BEGIN:   return "'begin'";
    case TOK_END:     return "'end'";
    case TOK_THEN:    return "'then'";
    case TOK_DO:      return "'do'";
    case TOK_ASSIGN:  return "'='";
    case TOK_LPAREN:  return "'('";
    case TOK_RPAREN:  return "')'";
    case TOK_DOT:     return "'.'";
    case TOK_EOF:     return "fim do arquivo";
    default:          return token_name(t);
    }
}

static void describe_found(const Token *t, char *buf, size_t n) {
    switch (t->type) {
    case TOK_EOF:    snprintf(buf, n, "fim do arquivo");               break;
    case TOK_ID:     snprintf(buf, n, "identificador '%s'", t->lexeme); break;
    case TOK_NUMBER: snprintf(buf, n, "número '%s'", t->lexeme);        break;
    default:         snprintf(buf, n, "'%s'", t->lexeme);               break;
    }
}

/* Reporta "esperado X, encontrado Y" na posição do token atual. */
static void syntax_error(Parser *p, const char *expected) {
    if (p->panic) return;
    char found[MAX_LEXEME + 32];
    describe_found(&p->cur, found, sizeof found);
    fprintf(stderr,
            "Erro sintático (linha %d, coluna %d): esperado %s, encontrado %s\n",
            p->cur.line, p->cur.col, expected, found);
    p->errors++;
    p->panic = 1;
}

/* Consome o token se for do tipo esperado; senão reporta erro. */
static int expect(Parser *p, TokenType type) {
    if (p->cur.type == type) {
        advance_token(p);
        return 1;
    }
    syntax_error(p, describe_type(type));
    return 0;
}

/* Descarta tokens até ';', 'end' ou fim do arquivo. Em ';' ou 'end' a
 * análise pode continuar (limpa o pânico); no fim do arquivo não há o que
 * recuperar, então o pânico continua ligado e sobe até parse_programa. */
static void synchronize(Parser *p) {
    while (p->cur.type != TOK_SEMICOLON &&
           p->cur.type != TOK_END &&
           p->cur.type != TOK_EOF)
        advance_token(p);
    if (p->cur.type != TOK_EOF) p->panic = 0;
}

/* ------------------------------------------------------------------ */
/* Estrutura principal                                                 */
/* ------------------------------------------------------------------ */

/* programa -> PROGRAM ID ':' bloco '.' */
static Node *parse_programa(Parser *p) {
    Node *n = ast_new(NODE_PROGRAM, p->cur.line, p->cur.col);

    if (!expect(p, TOK_PROGRAM)) goto fail;
    if (p->cur.type != TOK_ID) {
        syntax_error(p, "identificador");
        goto fail;
    }
    n->data.program.name = ast_strdup(p->cur.lexeme);
    advance_token(p);
    if (!expect(p, TOK_COLON)) goto fail;

    n->data.program.body = parse_bloco(p);
    if (p->panic) goto fail;

    if (!expect(p, TOK_DOT)) goto fail;
    if (p->cur.type != TOK_EOF) {
        syntax_error(p, "fim do arquivo");
        goto fail;
    }
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* bloco -> BEGIN linhas END */
static Node *parse_bloco(Parser *p) {
    Node *n = ast_new(NODE_BLOCK, p->cur.line, p->cur.col);

    if (!expect(p, TOK_BEGIN)) goto fail;
    n->data.block.statements = parse_linhas(p);
    if (p->panic) goto fail;
    if (!expect(p, TOK_END)) goto fail;
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* linhas -> comando linhas' ; linhas' -> ';' comando linhas' | &
 * Implementada como laço. O ';' é separador: o último comando do bloco
 * não precisa dele, e um comando vazio (&) é permitido. Devolve a lista
 * de comandos encadeada por 'next' (NULL se o bloco estiver vazio). */
static Node *parse_linhas(Parser *p) {
    Node  *head = NULL;
    Node **tail = &head;

    for (;;) {
        Node *cmd = parse_comando(p);

        if (!p->panic) {
            if (cmd) {
                *tail = cmd;
                tail  = &cmd->next;
            }
            if (p->cur.type != TOK_SEMICOLON && p->cur.type != TOK_END)
                syntax_error(p, "';' ou 'end'");
        } else {
            free_ast(cmd);
        }

        if (p->panic) synchronize(p);   /* recuperação de erro */
        if (p->panic) break;            /* fim do arquivo: sem recuperação */

        if (p->cur.type != TOK_SEMICOLON) break;
        advance_token(p);               /* consome ';' */
    }
    return head;
}

/* ------------------------------------------------------------------ */
/* Comandos                                                            */
/* ------------------------------------------------------------------ */

/* comando -> atrib | io | controle | &
 * Devolve NULL sem erro (p->panic == 0) para o comando vazio. */
static Node *parse_comando(Parser *p) {
    switch (p->cur.type) {
    case TOK_ID:
        return parse_atrib(p);
    case TOK_READ:
    case TOK_WRITE:
        return parse_io(p);
    case TOK_IF:
        return parse_condicional(p);
    case TOK_WHILE:
        return parse_loop(p);
    case TOK_SEMICOLON:   /* FOLLOW(comando): produção & */
    case TOK_END:
        return NULL;
    default:
        syntax_error(p, "comando, ';' ou 'end'");
        return NULL;
    }
}

/* atrib -> ID '=' expr */
static Node *parse_atrib(Parser *p) {
    Node *n = ast_new(NODE_ASSIGN, p->cur.line, p->cur.col);

    n->data.assign.id = ast_strdup(p->cur.lexeme);
    advance_token(p);                           /* ID */
    if (!expect(p, TOK_ASSIGN)) goto fail;
    n->data.assign.expr = parse_expr(p);
    if (p->panic) goto fail;
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* io -> READ '(' ID ')' | WRITE '(' expr ')' */
static Node *parse_io(Parser *p) {
    Node *n;

    if (p->cur.type == TOK_READ) {
        n = ast_new(NODE_READ, p->cur.line, p->cur.col);
        advance_token(p);
        if (!expect(p, TOK_LPAREN)) goto fail;
        if (p->cur.type != TOK_ID) {
            syntax_error(p, "identificador");
            goto fail;
        }
        n->data.read.id = ast_strdup(p->cur.lexeme);
        advance_token(p);
        if (!expect(p, TOK_RPAREN)) goto fail;
        return n;
    }

    n = ast_new(NODE_WRITE, p->cur.line, p->cur.col);
    advance_token(p);                           /* WRITE */
    if (!expect(p, TOK_LPAREN)) goto fail;
    n->data.write.expr = parse_expr(p);
    if (p->panic) goto fail;
    if (!expect(p, TOK_RPAREN)) goto fail;
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* condicional -> IF relacional THEN corpo condicional'
 * condicional' -> ELSE corpo | &
 * O 'else' pode ser decidido só pelo lookahead porque ELSE não pertence a
 * FOLLOW(condicional'): não há ambiguidade de "else pendente". */
static Node *parse_condicional(Parser *p) {
    Node *n = ast_new(NODE_IF, p->cur.line, p->cur.col);

    advance_token(p);                           /* IF */
    n->data.if_stmt.cond = parse_relacional(p);
    if (p->panic) goto fail;
    if (!expect(p, TOK_THEN)) goto fail;
    n->data.if_stmt.then = parse_corpo(p);
    if (p->panic) goto fail;

    if (p->cur.type == TOK_ELSE) {
        advance_token(p);
        n->data.if_stmt.els = parse_corpo(p);
        if (p->panic) goto fail;
    }
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* loop -> WHILE relacional DO corpo */
static Node *parse_loop(Parser *p) {
    Node *n = ast_new(NODE_WHILE, p->cur.line, p->cur.col);

    advance_token(p);                           /* WHILE */
    n->data.while_stmt.cond = parse_relacional(p);
    if (p->panic) goto fail;
    if (!expect(p, TOK_DO)) goto fail;
    n->data.while_stmt.body = parse_corpo(p);
    if (p->panic) goto fail;
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* corpo -> bloco | atrib | io
 * Extensão em relação à spec: o exemplo "máximo" usa then/else sem
 * begin..end. 'controle' fica de fora para evitar o else pendente. */
static Node *parse_corpo(Parser *p) {
    switch (p->cur.type) {
    case TOK_BEGIN:
        return parse_bloco(p);
    case TOK_ID:
        return parse_atrib(p);
    case TOK_READ:
    case TOK_WRITE:
        return parse_io(p);
    default:
        syntax_error(p, "'begin', atribuição, 'read' ou 'write'");
        return NULL;
    }
}

/* ------------------------------------------------------------------ */
/* Expressões                                                          */
/* ------------------------------------------------------------------ */

/* relacional -> expr relop expr ; relop -> '==' | '<' | '>' */
static Node *parse_relacional(Parser *p) {
    Node       *n = ast_new(NODE_RELOP, p->cur.line, p->cur.col);
    const char *op;

    n->data.relop.left = parse_expr(p);
    if (p->panic) goto fail;

    switch (p->cur.type) {
    case TOK_EQ: op = "=="; break;
    case TOK_LT: op = "<";  break;
    case TOK_GT: op = ">";  break;
    default:
        syntax_error(p, "'==', '<' ou '>'");
        goto fail;
    }
    n->data.relop.op = ast_strdup(op);
    advance_token(p);

    n->data.relop.right = parse_expr(p);
    if (p->panic) goto fail;
    return n;

fail:
    free_ast(n);
    return NULL;
}

/* expr -> expr_simples expr' ; expr' -> ('+'|'-') expr_simples expr' | &
 * O laço while é a versão iterativa de expr': monta a árvore associando à
 * ESQUERDA, de modo que 10 - 3 - 2 vira (10 - 3) - 2 = 5. */
static Node *parse_expr(Parser *p) {
    Node *left = parse_expr_simples(p);
    if (p->panic) return NULL;

    while (p->cur.type == TOK_PLUS || p->cur.type == TOK_MINUS) {
        Node *n = ast_new(NODE_BINOP, p->cur.line, p->cur.col);
        n->data.binop.op   = (p->cur.type == TOK_PLUS) ? '+' : '-';
        n->data.binop.left = left;
        advance_token(p);
        n->data.binop.right = parse_expr_simples(p);
        if (p->panic) {
            free_ast(n);        /* libera também 'left' */
            return NULL;
        }
        left = n;
    }
    return left;
}

/* expr_simples -> termo expr_simples'
 * expr_simples' -> ('*'|'/') termo expr_simples' | &   (também à esquerda) */
static Node *parse_expr_simples(Parser *p) {
    Node *left = parse_termo(p);
    if (p->panic) return NULL;

    while (p->cur.type == TOK_TIMES || p->cur.type == TOK_DIVIDE) {
        Node *n = ast_new(NODE_BINOP, p->cur.line, p->cur.col);
        n->data.binop.op   = (p->cur.type == TOK_TIMES) ? '*' : '/';
        n->data.binop.left = left;
        advance_token(p);
        n->data.binop.right = parse_termo(p);
        if (p->panic) {
            free_ast(n);
            return NULL;
        }
        left = n;
    }
    return left;
}

/* termo -> fator | '(' expr ')'   (os parênteses não geram nó na AST) */
static Node *parse_termo(Parser *p) {
    if (p->cur.type == TOK_LPAREN) {
        advance_token(p);
        Node *e = parse_expr(p);
        if (p->panic) return NULL;
        if (!expect(p, TOK_RPAREN)) {
            free_ast(e);
            return NULL;
        }
        return e;
    }
    return parse_fator(p);
}

/* fator -> ID | NUM */
static Node *parse_fator(Parser *p) {
    Node *n;

    switch (p->cur.type) {
    case TOK_ID:
        n = ast_new(NODE_ID, p->cur.line, p->cur.col);
        n->data.id = ast_strdup(p->cur.lexeme);
        break;
    case TOK_NUMBER:
        n = ast_new(NODE_NUMBER, p->cur.line, p->cur.col);
        n->data.value = p->cur.value;
        break;
    default:
        syntax_error(p, "expressão (identificador, número ou '(')");
        return NULL;
    }
    advance_token(p);
    return n;
}

/* ------------------------------------------------------------------ */
/* API pública                                                         */
/* ------------------------------------------------------------------ */

Node *parse_source(const char *src, int *errors) {
    Parser p;

    lexer_init(&p.lx, src);
    p.errors = 0;
    p.panic  = 0;
    advance_token(&p);

    Node *ast   = parse_programa(&p);
    int   total = p.errors + p.lx.errors;

    if (errors) *errors = total;
    if (total > 0) {
        free_ast(ast);
        return NULL;
    }
    return ast;
}

Node *parse(const char *filename) {
    char *src = read_file(filename);
    if (!src) {
        perror(filename);
        return NULL;
    }
    int   errors;
    Node *ast = parse_source(src, &errors);
    free(src);
    return ast;
}
