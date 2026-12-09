# Tabelas FIRST / FOLLOW / LL(1) da MiniLang

Gramática LL(1) usada no parser (`src/parser.c`). `ID` e `NUM` são tokens fornecidos pelo analisador léxico. Conflitos encontrados na tabela: **0**.

## Produções numeradas

1. `programa -> program ID : bloco .`
2. `bloco -> begin linhas end`
3. `linhas -> comando linhas'`
4. `linhas' -> ; comando linhas'`
5. `linhas' -> &`
6. `comando -> atrib`
7. `comando -> io`
8. `comando -> controle`
9. `comando -> &`
10. `atrib -> ID = expr`
11. `io -> read ( ID )`
12. `io -> write ( expr )`
13. `controle -> condicional`
14. `controle -> loop`
15. `condicional -> if relacional then corpo condicional'`
16. `condicional' -> else corpo`
17. `condicional' -> &`
18. `loop -> while relacional do corpo`
19. `corpo -> bloco`
20. `corpo -> atrib`
21. `corpo -> io`
22. `relacional -> expr relop expr`
23. `relop -> ==`
24. `relop -> <`
25. `relop -> >`
26. `expr -> expr_simples expr'`
27. `expr' -> + expr_simples expr'`
28. `expr' -> - expr_simples expr'`
29. `expr' -> &`
30. `expr_simples -> termo expr_simples'`
31. `expr_simples' -> * termo expr_simples'`
32. `expr_simples' -> / termo expr_simples'`
33. `expr_simples' -> &`
34. `termo -> fator`
35. `termo -> ( expr )`
36. `fator -> ID`
37. `fator -> NUM`

## FIRST e FOLLOW

| Não-terminal | FIRST | FOLLOW |
|---|---|---|
| `programa` | `program` | `$` |
| `bloco` | `begin` | `.` `end` `;` `else` |
| `linhas` | `ID` `;` `read` `write` `if` `while` & | `end` |
| `linhas'` | `;` & | `end` |
| `comando` | `ID` `read` `write` `if` `while` & | `end` `;` |
| `atrib` | `ID` | `end` `;` `else` |
| `io` | `read` `write` | `end` `;` `else` |
| `controle` | `if` `while` | `end` `;` |
| `condicional` | `if` | `end` `;` |
| `condicional'` | `else` & | `end` `;` |
| `loop` | `while` | `end` `;` |
| `corpo` | `ID` `begin` `read` `write` | `end` `;` `else` |
| `relacional` | `ID` `(` `NUM` | `then` `do` |
| `relop` | `==` `<` `>` | `ID` `(` `NUM` |
| `expr` | `ID` `(` `NUM` | `end` `;` `)` `then` `else` `do` `==` `<` `>` |
| `expr'` | `+` `-` & | `end` `;` `)` `then` `else` `do` `==` `<` `>` |
| `expr_simples` | `ID` `(` `NUM` | `end` `;` `)` `then` `else` `do` `==` `<` `>` `+` `-` |
| `expr_simples'` | `*` `/` & | `end` `;` `)` `then` `else` `do` `==` `<` `>` `+` `-` |
| `termo` | `ID` `(` `NUM` | `end` `;` `)` `then` `else` `do` `==` `<` `>` `+` `-` `*` `/` |
| `fator` | `ID` `NUM` | `end` `;` `)` `then` `else` `do` `==` `<` `>` `+` `-` `*` `/` |

## Tabela de análise LL(1)

Cada célula M[A, t] contém o número da produção (lista acima) a aplicar quando o lookahead é `t`. Células vazias indicam erro sintático.

| | `program` | `ID` | `:` | `.` | `begin` | `end` | `;` | `=` | `read` | `(` | `)` | `write` | `if` | `then` | `else` | `while` | `do` | `==` | `<` | `>` | `+` | `-` | `*` | `/` | `NUM` | `$` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `programa` | 1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `bloco` |  |  |  |  | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `linhas` |  | 3 |  |  |  | 3 | 3 |  | 3 |  |  | 3 | 3 |  |  | 3 |  |  |  |  |  |  |  |  |  |  |
| `linhas'` |  |  |  |  |  | 5 | 4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `comando` |  | 6 |  |  |  | 9 | 9 |  | 7 |  |  | 7 | 8 |  |  | 8 |  |  |  |  |  |  |  |  |  |  |
| `atrib` |  | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `io` |  |  |  |  |  |  |  |  | 11 |  |  | 12 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `controle` |  |  |  |  |  |  |  |  |  |  |  |  | 13 |  |  | 14 |  |  |  |  |  |  |  |  |  |  |
| `condicional` |  |  |  |  |  |  |  |  |  |  |  |  | 15 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `condicional'` |  |  |  |  |  | 17 | 17 |  |  |  |  |  |  |  | 16 |  |  |  |  |  |  |  |  |  |  |  |
| `loop` |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 18 |  |  |  |  |  |  |  |  |  |  |
| `corpo` |  | 20 |  |  | 19 |  |  |  | 21 |  |  | 21 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| `relacional` |  | 22 |  |  |  |  |  |  |  | 22 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 22 |  |
| `relop` |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 23 | 24 | 25 |  |  |  |  |  |  |
| `expr` |  | 26 |  |  |  |  |  |  |  | 26 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 26 |  |
| `expr'` |  |  |  |  |  | 29 | 29 |  |  |  | 29 |  |  | 29 | 29 |  | 29 | 29 | 29 | 29 | 27 | 28 |  |  |  |  |
| `expr_simples` |  | 30 |  |  |  |  |  |  |  | 30 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 30 |  |
| `expr_simples'` |  |  |  |  |  | 33 | 33 |  |  |  | 33 |  |  | 33 | 33 |  | 33 | 33 | 33 | 33 | 33 | 33 | 31 | 32 |  |  |
| `termo` |  | 34 |  |  |  |  |  |  |  | 35 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 34 |  |
| `fator` |  | 36 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 37 |  |

## Mapeamento para o JFLAP

O JFLAP só aceita símbolos de um caractere (variáveis em maiúsculas, terminais em minúsculas ou símbolos). Por isso `gramatica_minilang.jff` usa estes nomes:

| Não-terminal | JFLAP | | Terminal | JFLAP |
|---|---|---|---|---|
| `programa` | `S` | | `program` | `p` |
| `bloco` | `B` | | `begin` | `b` |
| `linhas` | `L` | | `end` | `e` |
| `linhas'` | `M` | | `read` | `r` |
| `comando` | `C` | | `write` | `w` |
| `atrib` | `A` | | `if` | `i` |
| `io` | `O` | | `then` | `t` |
| `controle` | `K` | | `else` | `l` |
| `condicional` | `D` | | `while` | `h` |
| `condicional'` | `F` | | `do` | `d` |
| `loop` | `W` | | `ID` | `a` |
| `corpo` | `Y` | | `NUM` | `n` |
| `relacional` | `R` | | `==` | `q` |
| `relop` | `Q` | | `:` | `:` |
| `expr` | `E` | | `.` | `.` |
| `expr'` | `G` | | `;` | `;` |
| `expr_simples` | `H` | | `=` | `=` |
| `expr_simples'` | `J` | | `<` | `<` |
| `termo` | `T` | | `>` | `>` |
| `fator` | `V` | | `+` | `+` |
|  |  | | `-` | `-` |
|  |  | | `*` | `*` |
|  |  | | `/` | `/` |
|  |  | | `(` | `(` |
|  |  | | `)` | `)` |

A produção vazia (&) é escrita sem lado direito. `S` (programa) é o símbolo inicial.
