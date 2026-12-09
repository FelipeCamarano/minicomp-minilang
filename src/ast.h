#ifndef AST_H
#define AST_H

/* Árvore sintática abstrata da MiniLang.
 * A estrutura segue a sugerida na seção 7.1 da especificação; acrescentei
 * apenas line/col em cada nó, que o interpretador usará nas mensagens de
 * erro de execução (ex.: divisão por zero). */

typedef enum {
    NODE_PROGRAM, NODE_BLOCK, NODE_ASSIGN, NODE_READ,
    NODE_WRITE, NODE_IF, NODE_WHILE, NODE_BINOP,
    NODE_RELOP, NODE_ID, NODE_NUMBER
} NodeType;

typedef struct Node {
    NodeType type;
    union {
        struct { char *name; struct Node *body; }                          program;
        struct { struct Node *statements; }                                block;
        struct { char *id; struct Node *expr; }                            assign;
        struct { char *id; }                                               read;
        struct { struct Node *expr; }                                      write;
        struct { struct Node *cond; struct Node *then; struct Node *els; } if_stmt;
        struct { struct Node *cond; struct Node *body; }                   while_stmt;
        struct { char op; struct Node *left; struct Node *right; }         binop;   /* + - * / */
        struct { char *op; struct Node *left; struct Node *right; }        relop;   /* == < > */
        char *id;      /* NODE_ID */
        int   value;   /* NODE_NUMBER */
    } data;
    struct Node *next; /* próximo comando, nas listas de statements de um bloco */
    int line, col;     /* posição no código-fonte */
} Node;

/* Aloca um nó zerado (aborta o programa se faltar memória). */
Node *ast_new(NodeType type, int line, int col);

/* Cópia de string alocada com malloc (strdup não existe em C11 puro). */
char *ast_strdup(const char *s);

/* Libera a árvore inteira, inclusive a lista encadeada por 'next'. */
void free_ast(Node *ast);

/* Imprime a árvore indentada (2 espaços por nível), a partir de 'indent'. */
void print_ast(const Node *ast, int indent);

#endif /* AST_H */
