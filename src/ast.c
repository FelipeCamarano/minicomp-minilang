#include "ast.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Criação                                                             */
/* ------------------------------------------------------------------ */

static void out_of_memory(void) {
    fprintf(stderr, "Erro fatal: memória insuficiente\n");
    exit(1);
}

Node *ast_new(NodeType type, int line, int col) {
    Node *n = calloc(1, sizeof(Node));
    if (!n) out_of_memory();
    n->type = type;
    n->line = line;
    n->col  = col;
    return n;
}

char *ast_strdup(const char *s) {
    size_t len  = strlen(s) + 1;
    char  *copy = malloc(len);
    if (!copy) out_of_memory();
    memcpy(copy, s, len);
    return copy;
}

/* ------------------------------------------------------------------ */
/* Liberação                                                           */
/* ------------------------------------------------------------------ */

static void free_children(Node *n) {
    switch (n->type) {
    case NODE_PROGRAM:
        free(n->data.program.name);
        free_ast(n->data.program.body);
        break;
    case NODE_BLOCK:
        free_ast(n->data.block.statements);
        break;
    case NODE_ASSIGN:
        free(n->data.assign.id);
        free_ast(n->data.assign.expr);
        break;
    case NODE_READ:
        free(n->data.read.id);
        break;
    case NODE_WRITE:
        free_ast(n->data.write.expr);
        break;
    case NODE_IF:
        free_ast(n->data.if_stmt.cond);
        free_ast(n->data.if_stmt.then);
        free_ast(n->data.if_stmt.els);
        break;
    case NODE_WHILE:
        free_ast(n->data.while_stmt.cond);
        free_ast(n->data.while_stmt.body);
        break;
    case NODE_BINOP:
        free_ast(n->data.binop.left);
        free_ast(n->data.binop.right);
        break;
    case NODE_RELOP:
        free(n->data.relop.op);
        free_ast(n->data.relop.left);
        free_ast(n->data.relop.right);
        break;
    case NODE_ID:
        free(n->data.id);
        break;
    case NODE_NUMBER:
        break;
    }
}

/* Itera sobre 'next' em vez de recursar, para listas longas de comandos. */
void free_ast(Node *ast) {
    while (ast) {
        Node *next = ast->next;
        free_children(ast);
        free(ast);
        ast = next;
    }
}

/* ------------------------------------------------------------------ */
/* Impressão                                                           */
/* ------------------------------------------------------------------ */

static void print_node(const Node *n, int depth);

static void indent_line(int depth) {
    for (int i = 0; i < depth * 2; i++) putchar(' ');
}

static void print_list(const Node *n, int depth) {
    for (; n; n = n->next) print_node(n, depth);
}

static void print_labeled(const char *label, const Node *n, int depth) {
    indent_line(depth);
    printf("%s:\n", label);
    print_node(n, depth + 1);
}

static void print_node(const Node *n, int depth) {
    indent_line(depth);
    switch (n->type) {
    case NODE_PROGRAM:
        printf("Program '%s'\n", n->data.program.name);
        print_node(n->data.program.body, depth + 1);
        break;
    case NODE_BLOCK:
        printf("Block\n");
        print_list(n->data.block.statements, depth + 1);
        break;
    case NODE_ASSIGN:
        printf("Assign '%s'\n", n->data.assign.id);
        print_node(n->data.assign.expr, depth + 1);
        break;
    case NODE_READ:
        printf("Read '%s'\n", n->data.read.id);
        break;
    case NODE_WRITE:
        printf("Write\n");
        print_node(n->data.write.expr, depth + 1);
        break;
    case NODE_IF:
        printf("If\n");
        print_labeled("cond", n->data.if_stmt.cond, depth + 1);
        print_labeled("then", n->data.if_stmt.then, depth + 1);
        if (n->data.if_stmt.els)
            print_labeled("else", n->data.if_stmt.els, depth + 1);
        break;
    case NODE_WHILE:
        printf("While\n");
        print_labeled("cond", n->data.while_stmt.cond, depth + 1);
        print_labeled("body", n->data.while_stmt.body, depth + 1);
        break;
    case NODE_BINOP:
        printf("BinOp '%c'\n", n->data.binop.op);
        print_node(n->data.binop.left,  depth + 1);
        print_node(n->data.binop.right, depth + 1);
        break;
    case NODE_RELOP:
        printf("RelOp '%s'\n", n->data.relop.op);
        print_node(n->data.relop.left,  depth + 1);
        print_node(n->data.relop.right, depth + 1);
        break;
    case NODE_ID:
        printf("Id '%s'\n", n->data.id);
        break;
    case NODE_NUMBER:
        printf("Number %d\n", n->data.value);
        break;
    }
}

void print_ast(const Node *ast, int indent) {
    if (ast) print_node(ast, indent);
}
