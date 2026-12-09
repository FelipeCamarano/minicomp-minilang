#ifndef INTERP_H
#define INTERP_H

#include <stdio.h>

#include "ast.h"

/* Códigos de retorno do interpretador. */
#define INTERP_OK    0
#define INTERP_ERROR 1   /* erro de execução (já impresso em stderr) */

/* Limite de comandos/condições avaliados, para interromper laços infinitos. */
#define INTERP_MAX_STEPS 10000000L

/* Interpretador completo.
 *  ast        : árvore devolvida por parse()/parse_source() (NODE_PROGRAM)
 *  input      : fila de valores para os comandos read (pode ser NULL)
 *  input_size : tamanho da fila
 *  fallback   : se não for NULL, os read leem daqui (ex.: stdin) quando a
 *               fila acaba; se for NULL, fila vazia gera erro de execução
 *  trace      : 1 = imprime o rastreamento da execução em stdout
 * A saída do programa (comandos write) vai para stdout, um inteiro por linha. */
int interpret_ex(const Node *ast, const int *input, int input_size,
                 FILE *fallback, int trace);

/* Interface da seção 7.2 da especificação. */
int interpret(Node *ast, int *input, int input_size);
int interpret_debug(Node *ast, int *input, int input_size);   /* com trace */

#endif /* INTERP_H */
