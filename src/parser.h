#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

/* Analisa o texto 'src' e devolve a AST do programa.
 * Erros léxicos e sintáticos são impressos em stderr com linha e coluna.
 * Se houver qualquer erro, devolve NULL (a AST parcial é liberada).
 * Se 'errors' não for NULL, recebe o total de erros encontrados. */
Node *parse_source(const char *src, int *errors);

/* Interface da seção 7.2 da especificação: lê o arquivo e chama parse_source.
 * Devolve NULL se não conseguir abrir o arquivo ou se houver erros. */
Node *parse(const char *filename);

#endif /* PARSER_H */
