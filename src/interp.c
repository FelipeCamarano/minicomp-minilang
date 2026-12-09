/* Interpretador da MiniLang: percorre a AST e executa o programa.
 *
 * Semântica operacional (seção 4 da especificação):
 *   - estado σ  : tabela de símbolos global (nome -> inteiro), com valor
 *                 padrão 0 para variáveis ainda não atribuídas;
 *   - entrada   : fila de inteiros consumida pelos comandos read;
 *   - saída     : cada write imprime um inteiro e uma quebra de linha.
 * Erros de execução (divisão por zero, entrada esgotada, estouro de
 * inteiro, limite de passos) interrompem o programa com uma mensagem que
 * traz linha e coluna do comando ou operador responsável.
 */

#include "interp.h"

#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Estado do interpretador                                             */
/* ------------------------------------------------------------------ */

typedef struct {
    char *name;
    int   value;
} Var;

typedef struct {
    Var       *vars;        /* tabela de símbolos global */
    size_t     count, cap;
    const int *input;       /* fila de entrada */
    int        input_size, input_pos;
    FILE      *fallback;    /* fonte alternativa de entrada (stdin) ou NULL */
    int        trace;
    int        error;       /* 1 depois de um erro de execução */
    long       steps;
} Interp;

static void out_of_memory(void) {
    fprintf(stderr, "Erro fatal: memória insuficiente\n");
    exit(1);
}

/* ------------------------------------------------------------------ */
/* Mensagens                                                           */
/* ------------------------------------------------------------------ */

static void runtime_error(Interp *it, const Node *n, const char *fmt, ...) {
    if (it->error) return;
    va_list ap;
    fflush(stdout);   /* mantém a ordem entre a saída do programa e o erro */
    fprintf(stderr, "Erro de execução (linha %d, coluna %d): ", n->line, n->col);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    it->error = 1;
}

static void trace_at(const Interp *it, const Node *n, const char *fmt, ...) {
    if (!it->trace) return;
    va_list ap;
    printf("[trace] %d:%d  ", n->line, n->col);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
}

/* Buffer pequeno para escrever expressões no rastreamento. */
typedef struct {
    char   buf[256];
    size_t len;
} Str;

static void str_init(Str *s) {
    s->buf[0] = '\0';
    s->len = 0;
}

static void str_add(Str *s, const char *fmt, ...) {
    if (s->len >= sizeof s->buf - 1) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(s->buf + s->len, sizeof s->buf - s->len, fmt, ap);
    va_end(ap);
    if (n > 0) {
        s->len += (size_t)n;
        if (s->len > sizeof s->buf - 1) s->len = sizeof s->buf - 1;
    }
}

static int prec(const Node *n) {
    if (n->type == NODE_BINOP)
        return (n->data.binop.op == '+' || n->data.binop.op == '-') ? 1 : 2;
    return 3;
}

/* Reconstrói o texto da expressão, só com os parênteses necessários. */
static void expr_str(Str *s, const Node *n, int min_prec) {
    switch (n->type) {
    case NODE_NUMBER:
        str_add(s, "%d", n->data.value);
        break;
    case NODE_ID:
        str_add(s, "%s", n->data.id);
        break;
    case NODE_BINOP: {
        int p = prec(n);
        int paren = p < min_prec;
        if (paren) str_add(s, "(");
        expr_str(s, n->data.binop.left, p);
        str_add(s, " %c ", n->data.binop.op);
        expr_str(s, n->data.binop.right, p + 1);   /* associa à esquerda */
        if (paren) str_add(s, ")");
        break;
    }
    default:
        str_add(s, "?");
    }
}

static void rel_str(Str *s, const Node *n) {
    expr_str(s, n->data.relop.left, 0);
    str_add(s, " %s ", n->data.relop.op);
    expr_str(s, n->data.relop.right, 0);
}

/* ------------------------------------------------------------------ */
/* Tabela de símbolos                                                  */
/* ------------------------------------------------------------------ */

static long var_find(const Interp *it, const char *name) {
    for (size_t i = 0; i < it->count; i++)
        if (strcmp(it->vars[i].name, name) == 0) return (long)i;
    return -1;
}

static size_t var_create(Interp *it, const char *name) {
    if (it->count == it->cap) {
        size_t ncap = it->cap ? it->cap * 2 : 8;
        Var *nv = realloc(it->vars, ncap * sizeof(Var));
        if (!nv) out_of_memory();
        it->vars = nv;
        it->cap  = ncap;
    }
    size_t len = strlen(name) + 1;
    char *copy = malloc(len);
    if (!copy) out_of_memory();
    memcpy(copy, name, len);
    it->vars[it->count].name  = copy;
    it->vars[it->count].value = 0;          /* valor padrão */
    return it->count++;
}

/* Lê uma variável; se ainda não existe, cria com valor 0 (seção 6.2.1). */
static int var_get(Interp *it, const Node *at, const char *name) {
    long i = var_find(it, name);
    if (i < 0) {
        i = (long)var_create(it, name);
        trace_at(it, at, "aviso: '%s' lida sem valor atribuído; assumindo 0", name);
    }
    return it->vars[i].value;
}

static void var_set(Interp *it, const char *name, int value) {
    long i = var_find(it, name);
    if (i < 0) i = (long)var_create(it, name);
    it->vars[i].value = value;
}

/* ------------------------------------------------------------------ */
/* Avaliação de expressões                                             */
/* ------------------------------------------------------------------ */

static int eval(Interp *it, const Node *n) {
    switch (n->type) {
    case NODE_NUMBER:
        return n->data.value;

    case NODE_ID:
        return var_get(it, n, n->data.id);

    case NODE_BINOP: {
        int l = eval(it, n->data.binop.left);
        if (it->error) return 0;
        int r = eval(it, n->data.binop.right);
        if (it->error) return 0;

        long long res = 0;
        switch (n->data.binop.op) {
        case '+': res = (long long)l + r; break;
        case '-': res = (long long)l - r; break;
        case '*': res = (long long)l * r; break;
        case '/':
            if (r == 0) {
                runtime_error(it, n, "divisão por zero");
                return 0;
            }
            res = (long long)l / r;       /* divisão inteira */
            break;
        }
        if (res > INT_MAX || res < INT_MIN) {
            runtime_error(it, n, "estouro de inteiro (resultado %lld não cabe em 32 bits)", res);
            return 0;
        }
        return (int)res;
    }

    default:
        runtime_error(it, n, "expressão inválida na AST");
        return 0;
    }
}

/* Avalia uma relação; devolve 1 (verdadeiro) ou 0 e entrega os dois lados. */
static int eval_rel(Interp *it, const Node *n, int *l, int *r) {
    *l = eval(it, n->data.relop.left);
    if (it->error) return 0;
    *r = eval(it, n->data.relop.right);
    if (it->error) return 0;

    const char *op = n->data.relop.op;
    if (strcmp(op, "==") == 0) return *l == *r;
    if (strcmp(op, "<")  == 0) return *l <  *r;
    return *l > *r;
}

/* ------------------------------------------------------------------ */
/* Execução de comandos                                                */
/* ------------------------------------------------------------------ */

static void exec(Interp *it, const Node *n);

static void exec_list(Interp *it, const Node *n) {
    for (; n && !it->error; n = n->next)
        exec(it, n);
}

static int tick(Interp *it, const Node *n) {
    if (++it->steps > INTERP_MAX_STEPS) {
        runtime_error(it, n, "limite de %ld passos excedido (possível laço infinito)",
                      INTERP_MAX_STEPS);
        return 0;
    }
    return 1;
}

/* Próximo valor de entrada: fila primeiro, depois a fonte alternativa. */
static int read_value(Interp *it, const Node *n, int *out) {
    if (it->input_pos < it->input_size) {
        *out = it->input[it->input_pos++];
        return 1;
    }
    if (it->fallback) {
        fprintf(stderr, "read(%s)> ", n->data.read.id);
        fflush(stderr);
        if (fscanf(it->fallback, "%d", out) == 1) return 1;
    }
    runtime_error(it, n, "entrada esgotada em read(%s)", n->data.read.id);
    return 0;
}

static void exec(Interp *it, const Node *n) {
    Str a, b;
    int v, l, r, cond;

    if (it->error) return;

    switch (n->type) {
    case NODE_BLOCK:
        exec_list(it, n->data.block.statements);
        break;

    case NODE_ASSIGN:
        if (!tick(it, n)) return;
        v = eval(it, n->data.assign.expr);
        if (it->error) return;
        var_set(it, n->data.assign.id, v);
        if (it->trace) {
            str_init(&a);
            expr_str(&a, n->data.assign.expr, 0);
            trace_at(it, n, "%s = %s  =>  %s := %d",
                     n->data.assign.id, a.buf, n->data.assign.id, v);
        }
        break;

    case NODE_READ:
        if (!tick(it, n)) return;
        if (!read_value(it, n, &v)) return;
        var_set(it, n->data.read.id, v);
        trace_at(it, n, "read(%s)  =>  %s := %d",
                 n->data.read.id, n->data.read.id, v);
        break;

    case NODE_WRITE:
        if (!tick(it, n)) return;
        v = eval(it, n->data.write.expr);
        if (it->error) return;
        if (it->trace) {
            str_init(&a);
            expr_str(&a, n->data.write.expr, 0);
            trace_at(it, n, "write(%s)  =>  imprime %d", a.buf, v);
        }
        printf("%d\n", v);
        break;

    case NODE_IF:
        if (!tick(it, n)) return;
        cond = eval_rel(it, n->data.if_stmt.cond, &l, &r);
        if (it->error) return;
        if (it->trace) {
            str_init(&a);
            rel_str(&a, n->data.if_stmt.cond);
            trace_at(it, n, "if %s  =>  %s (%d %s %d)  ->  %s", a.buf,
                     cond ? "verdadeiro" : "falso", l,
                     n->data.if_stmt.cond->data.relop.op, r,
                     cond ? "executa o then"
                          : (n->data.if_stmt.els ? "executa o else" : "sem else, segue adiante"));
        }
        if (cond)
            exec(it, n->data.if_stmt.then);
        else if (n->data.if_stmt.els)
            exec(it, n->data.if_stmt.els);
        break;

    case NODE_WHILE:
        for (;;) {
            if (!tick(it, n)) return;
            cond = eval_rel(it, n->data.while_stmt.cond, &l, &r);
            if (it->error) return;
            if (it->trace) {
                str_init(&b);
                rel_str(&b, n->data.while_stmt.cond);
                trace_at(it, n, "while %s  =>  %s (%d %s %d)  ->  %s", b.buf,
                         cond ? "verdadeiro" : "falso", l,
                         n->data.while_stmt.cond->data.relop.op, r,
                         cond ? "executa o corpo" : "sai do laço");
            }
            if (!cond) break;
            exec(it, n->data.while_stmt.body);
            if (it->error) return;
        }
        break;

    default:
        runtime_error(it, n, "comando inválido na AST");
    }
}

/* ------------------------------------------------------------------ */
/* API pública                                                         */
/* ------------------------------------------------------------------ */

static void print_state(const Interp *it) {
    printf("[trace] variáveis:");
    if (it->count == 0) printf(" (nenhuma)");
    for (size_t i = 0; i < it->count; i++)
        printf(" %s=%d", it->vars[i].name, it->vars[i].value);
    putchar('\n');
}

int interpret_ex(const Node *ast, const int *input, int input_size,
                 FILE *fallback, int trace) {
    if (!ast || ast->type != NODE_PROGRAM) {
        fprintf(stderr, "Erro: AST inválida (esperado NODE_PROGRAM)\n");
        return INTERP_ERROR;
    }

    Interp it;
    memset(&it, 0, sizeof it);
    it.input      = input;
    it.input_size = input_size;
    it.fallback   = fallback;
    it.trace      = trace;

    if (trace) printf("[trace] iniciando o programa '%s'\n", ast->data.program.name);
    exec(&it, ast->data.program.body);
    if (trace) {
        printf("[trace] %s\n", it.error ? "execução interrompida por erro"
                                        : "fim da execução");
        print_state(&it);
    }

    int rc = it.error ? INTERP_ERROR : INTERP_OK;
    for (size_t i = 0; i < it.count; i++) free(it.vars[i].name);
    free(it.vars);
    return rc;
}

int interpret(Node *ast, int *input, int input_size) {
    return interpret_ex(ast, input, input_size, NULL, 0);
}

int interpret_debug(Node *ast, int *input, int input_size) {
    return interpret_ex(ast, input, input_size, NULL, 1);
}
