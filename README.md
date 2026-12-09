# MiniLang - Analisador (léxico + LL(1)) e Interpretador

Implementação em **C (C11)** da linguagem **MiniLang**: analisador léxico,
parser LL(1) preditivo (descendente recursivo) que gera a **AST**, e
interpretador que executa a AST. Erros léxicos, sintáticos e de execução são
reportados com **linha e coluna**.

**Autores:** Felipe Camarano, Henrique de Oliveira, João Pedro Almeida, Nicoly Lima, Rafael do Nascimento
**Disciplina:** Compiladores

## Estrutura do projeto

```
minilang/
├── Makefile
├── README.md
├── src/
│   ├── lexer.h / lexer.c    analisador léxico (tokens, comentários, erros léxicos)
│   ├── ast.h / ast.c        nós da AST, liberação de memória e impressão indentada
│   ├── parser.h / parser.c  parser LL(1) com recuperação de erros em modo pânico
│   ├── interp.h / interp.c  interpretador (tabela de símbolos, execução, trace)
│   ├── main.c               programa principal (./minilang)
│   └── lex_main.c           utilitário que imprime só os tokens (./lextest)
├── tests/
│   ├── run_tests.sh         roda os testes do código (make test)
│   ├── lexico/              tokens impressos pelo lextest (.tokens) e erros léxicos (.err)
│   ├── validos/             sintaxe: programas que devem ser aceitos
│   ├── invalidos/           sintaxe: programas que devem ser rejeitados, com as mensagens (.err)
│   ├── ast/                 AST impressa por --ast (.ast)
│   ├── execucao/            execução: .ml + .in (entrada) + .out (saída esperada)
│   ├── trace/               execução com --trace
│   ├── erros_execucao/      programas que devem terminar com erro de execução (.out e .err)
│   ├── jflap/               testes dos arquivos do JFLAP contra o lexer e o parser (make test-jflap)
│   └── RESULTADOS.md        resultado da última rodada de testes e defeitos corrigidos
├── jflap/                   autômatos dos tokens, gramática e tabelas LL(1)
└── relatorio/               relatório final (Relatorio_MiniLang.pdf, enviado junto com a entrega)
```

## Como compilar

Requisitos: `gcc` e `make` (Linux, WSL ou MinGW; no MinGW o comando pode ser `mingw32-make`).

```
make            # gera o executável ./minilang
make lextest    # gera ./lextest (só o analisador léxico)
make clean      # remove executáveis e objetos
```

Sem `make`:

```
gcc -Wall -Wextra -std=c11 -o minilang src/lexer.c src/ast.c src/parser.c src/interp.c src/main.c
```

No Windows com o compilador do Visual Studio (Developer Command Prompt):

```
mkdir build
cl /nologo /utf-8 /D_CRT_SECURE_NO_WARNINGS /Fobuild\ /Febuild\minilang.exe src\lexer.c src\ast.c src\parser.c src\interp.c src\main.c
```

Não inclua `lex_main.c` nessa compilação: ele tem outro `main()`.

## Como executar

```
./minilang [opções] arquivo.ml [valores de entrada...]
```

| Opção | Efeito |
|---|---|
| (nenhuma) | analisa e **executa** o programa |
| `--trace` | executa mostrando o rastreamento passo a passo |
| `--ast` | só analisa e imprime a AST, sem executar |
| `-i arquivo` | lê os valores de entrada de um arquivo (inteiros separados por espaço ou linha) |
| `-h`, `--help` | mostra a ajuda |

**Entrada do programa.** Os valores consumidos pelos comandos `read` vêm, nesta
ordem, de `-i arquivo` e dos valores escritos depois do nome do arquivo `.ml`.
Se nenhum valor for informado, o `read` lê do teclado (stdin).
Se a fila acabar antes de um `read`, o programa termina com erro de execução.

**Saída do programa.** Cada `write(expr)` imprime um inteiro seguido de quebra
de linha em stdout.

**Códigos de saída:** `0` sucesso · `1` erro léxico/sintático · `2` erro de uso
ou de arquivo · `3` erro de execução.

### Exemplos

```
./minilang tests/validos/fatorial.ml 5            # imprime 120
./minilang tests/validos/maximo.ml 7 3            # imprime 7
./minilang tests/validos/soma_ate_zero.ml 5 3 2 0 # imprime 10
./minilang --trace tests/validos/fatorial.ml 3
./minilang --ast tests/validos/fatorial.ml
```

Trecho do rastreamento (`--trace`) do fatorial de 3:

```
[trace] 3:3  read(n)  =>  n := 3
[trace] 4:3  fat = 1  =>  fat := 1
[trace] 5:3  while n > 0  =>  verdadeiro (3 > 0)  ->  executa o corpo
[trace] 7:5  fat = fat * n  =>  fat := 3
[trace] 8:5  n = n - 1  =>  n := 2
...
[trace] 5:3  while n > 0  =>  falso (0 > 0)  ->  sai do laço
[trace] 10:3  write(fat)  =>  imprime 6
6
[trace] fim da execução
[trace] variáveis: n=0 fat=6
```

Cada linha `[trace]` mostra a posição (linha:coluna) do comando, o comando, e o
efeito (valor atribuído, resultado da condição, valor impresso). Linhas sem
prefixo são a saída do próprio programa.

## Semântica de execução e decisões

- **Tabela de símbolos global**, por nome, criada dinamicamente. Variável lida
  antes de qualquer atribuição vale **0** (seção 6.2.1 da especificação). A
  limitação de 26 variáveis da seção 6.3 não foi adotada, porque os exemplos
  usam nomes como `fat` e `soma`.
- **Inteiros de 32 bits com sinal.** A especificação fala em inteiros não
  negativos, mas não define o que acontece quando uma subtração passa de zero.
  Resultados negativos são aceitos (`3 - 5` vale `-2`). Um resultado fora do
  intervalo de 32 bits gera o erro de execução *estouro de inteiro*.
- **Divisão inteira** (trunca para zero). **Divisão por zero** é erro de
  execução e aponta a posição do operador `/`.
- **Associatividade à esquerda** em `+ - * /`.
- **Limite de passos:** 10 000 000 comandos/condições avaliados. Passou disso, o
  programa é interrompido como possível laço infinito.
- Em erro de execução, o que o programa já imprimiu antes é mantido.

Mensagens de erro de execução:

```
Erro de execução (linha 5, coluna 11): divisão por zero
Erro de execução (linha 4, coluna 3): entrada esgotada em read(b)
Erro de execução (linha 7, coluna 15): estouro de inteiro (resultado 3113510400 não cabe em 32 bits)
Erro de execução (linha 3, coluna 3): limite de 10000000 passos excedido (possível laço infinito)
```

## Testes automatizados

```
make test                                        # código: lexer, parser, AST, interpretador e linha de comando
make test-jflap JFLAP_JAR=/caminho/JFLAP7.1.jar  # arquivos do JFLAP (precisa de javac e java)
```

`make test` roda `tests/run_tests.sh ./minilang ./lextest`, que termina com
`145 passaram, 0 falharam`. As saídas esperadas foram escritas a partir da
especificação e deste README.

| Grupo | Qtde | O que verifica |
|---|---|---|
| `lexico/` | 11 | a saída do `lextest` (tipo, lexema, linha e coluna de cada token) e as mensagens de erro léxico |
| `validos/` | 24 | o parser aceita os exemplos da especificação e casos de borda (bloco vazio, `;` sobrando, comentários, CRLF, tab, `_` em nomes, prefixos de palavras reservadas) |
| `invalidos/` | 41 | o parser rejeita erros léxicos e sintáticos, e cada mensagem (texto, linha e coluna) é igual à do `.err`; inclui o exemplo 5.4 da especificação |
| `ast/` | 10 | a árvore impressa por `--ast`: precedência, associatividade à esquerda, parênteses, `if`/`while` |
| `execucao/` | 28 | a saída bate com o `.out` para uma entrada dada (exemplos da especificação, divisão com negativos, limites de 32 bits, MDC, Fibonacci...) |
| `trace/` | 5 | o rastreamento bate com o esperado (`if` sem `else`, variável sem valor, parênteses na expressão) |
| `erros_execucao/` | 12 | código de saída 3, saída parcial e mensagem de erro igual à do `.err` |
| linha de comando | 14 | opções, código de saída 2, ordem dos valores de entrada e leitura pelo stdin |

`make test-jflap` compila os testes de `tests/jflap/` (Java, usando as classes
do próprio JFLAP) e roda 451 verificações:

- **AFDs x lexer (229):** cada `afd_*.jff` é um AFD e seus estados finais são
  os tokens; cada linha de `tests/jflap/lexemas.txt` (lexema e veredito
  esperado) passa pelo simulador do JFLAP e pelo lexer em C
  (`tests/jflap/classe_lexema.c`), e os dois têm de dar o veredito esperado.
- **Gramática x `tabelas_ll1.md` (102):** produções, FIRST, FOLLOW e tabela
  LL(1) calculados pelo JFLAP são comparados com o `.md`, depois de aplicar o
  mapeamento de letras; a tabela não tem conflitos.
- **Tabela LL(1) do JFLAP x parser em C (120):** todos os programas de
  `tests/` viram cadeias no alfabeto de uma letra e passam por uma análise
  preditiva com pilha guiada pela tabela do JFLAP; o veredito tem de ser igual
  ao de `./minilang --ast` e, sem erro léxico, os dois param no mesmo token.

Para criar um teste novo de execução, coloque `nome.ml`, `nome.out` e, se
precisar de entrada, `nome.in` em `tests/execucao/`.

## Gramática e decisões em relação à especificação

O parser implementa a gramática LL(1) abaixo. `ID` e `NUM` são tokens do lexer e `&` é a palavra vazia.

```
programa      -> PROGRAM ID ':' bloco '.'
bloco         -> BEGIN linhas END
linhas        -> comando linhas'
linhas'       -> ';' comando linhas' | &
comando       -> atrib | io | controle | &
atrib         -> ID '=' expr
io            -> READ '(' ID ')' | WRITE '(' expr ')'
controle      -> condicional | loop
condicional   -> IF relacional THEN corpo condicional'
condicional'  -> ELSE corpo | &
loop          -> WHILE relacional DO corpo
corpo         -> bloco | atrib | io
relacional    -> expr relop expr
relop         -> '==' | '<' | '>'
expr          -> expr_simples expr'
expr'         -> '+' expr_simples expr' | '-' expr_simples expr' | &
expr_simples  -> termo expr_simples'
expr_simples' -> '*' termo expr_simples' | '/' termo expr_simples' | &
termo         -> fator | '(' expr ')'
fator         -> ID | NUM
```

A especificação tem pontos em que a gramática, as restrições e os exemplos se
contradizem. Foram adotadas estas correções, para que os programas de exemplo
sejam aceitos:

1. **`;` como separador.** A gramática diz `linha -> comando ';'`, mas a regra 6.1.3
   e os exemplos deixam o último comando do bloco sem `;`. O comando vazio (&)
   permite um `;` sobrando antes do `end`.
2. **Corpo sem `begin/end`.** A regra 6.1.4 exige bloco após `then`/`else`/`do`,
   mas o exemplo "máximo" usa `then write(a) else write(b)`. O corpo pode ser um
   bloco, uma atribuição ou um `read`/`write`. Comandos de controle (`if`,
   `while`) sem bloco ficam de fora para evitar o *else* pendente, que geraria
   conflito LL(1).
3. **Underscore em identificadores.** O padrão `[a-z][a-z0-9]*` não aceita o
   nome `soma_ate_zero`, usado no exemplo 5.3. O lexer aceita `[a-z][a-z0-9_]*`.
4. **Associatividade à esquerda.** As produções recursivas à direita da
   especificação fariam `10 - 3 - 2` valer 9. O parser monta a AST associando à
   esquerda (`(10 - 3) - 2 = 5`), sem alterar a linguagem aceita nem os
   conjuntos FIRST/FOLLOW.

A transformação aplicada às expressões e a `linhas` é **fatoração à esquerda**
(as produções originais têm prefixo comum). A recursão à esquerda aparece
apenas em `<id>` e `<num>`, resolvidas pelo analisador léxico.

## Tratamento de erros de análise

- **Léxicos**: caractere inesperado, letra maiúscula, identificador iniciado por
  `_`, identificador longo demais (mais de 63 caracteres) e número acima de
  2³¹−1. O lexer reporta, ignora o caractere e continua.
- **Sintáticos**: mensagem do tipo `esperado X, encontrado Y`. A recuperação é em
  **modo pânico**: o parser descarta tokens até `;`, `end` ou o fim do arquivo e
  retoma a análise, podendo reportar vários erros por execução. Enquanto se
  recupera, não imprime novas mensagens, para evitar cascata.
- Um programa com qualquer erro léxico ou sintático **não é executado**.

## Arquivos JFLAP

Abra os arquivos `.jff` em `jflap/` com o JFLAP (`File -> Open`).

- `gramatica_minilang.jff`: no menu *Input*, a opção **LL(1) Parse** mostra
  FIRST, FOLLOW e a tabela de análise. O JFLAP só aceita símbolos de um
  caractere, por isso os não-terminais viram letras maiúsculas e os terminais
  letras minúsculas ou símbolos (`a` = `ID`, `n` = `NUM`, `q` = `==`). O
  mapeamento completo está em `jflap/tabelas_ll1.md`.
- Autômatos (`afd_*.jff`, incluindo `afd_whitespace.jff`): permitem simular o reconhecimento, por exemplo
  `soma_ate_zero` em `afd_id.jff`. Como o JFLAP não tem classes de caracteres,
  há uma transição por caractere. O autômato de identificadores também aceita as
  palavras reservadas; o lexer as separa depois, consultando uma tabela.
- `afd_whitespace.jff` reconhece espaço, tab, `\n` e `\r`, como o lexer. Os três
  últimos estão gravados no XML como `&#9;`, `&#10;` e `&#13;` e, como o espaço,
  aparecem sem rótulo visível no desenho.
- Em `afd_comentario.jff`, o `[` está escrito como o rótulo `[[-[]`. O simulador
  do JFLAP 7.1 lê todo rótulo que contém `[` como um intervalo `[x-y]`; com o
  rótulo `[` sozinho, a simulação de qualquer comentário com texto depois de
  `//` parava com erro. `[[-[]` é o intervalo que vai de `[` até `[`. O laço do
  comentário também aceita tab e `\r`.
- `tabelas_ll1.md`: produções numeradas, FIRST, FOLLOW e tabela LL(1) completa
  (sem conflitos).

## Limitações

- O parser é descendente recursivo; a tabela LL(1) está na documentação e no
  JFLAP, mas o código não a consulta.
- Em programas com vários erros, a mensagem do último pode ser consequência da
  recuperação. No exemplo 5.4 da especificação o parser aponta a expressão
  incompleta, o `then` ausente e um `.` esperado, e não a mensagem
  "`end` sem `begin`".
- O autômato de comentário cobre os caracteres ASCII visíveis, tab e `\r`. O
  lexer aceita qualquer caractere no comentário (inclusive acentos), menos a
  quebra de linha.
- Fora de comentários, um caractere acentuado (UTF-8) é contado como dois bytes:
  gera dois erros léxicos e desloca a coluna dos tokens seguintes na mesma linha.
- O número máximo (2147483647) e o tamanho máximo de identificador (63
  caracteres) são verificados pelo lexer; os autômatos do JFLAP reconhecem só o
  padrão, sem esses limites.
- Os tokens `{`, `}`, `,` e `int` são reconhecidos pelo lexer, mas não aparecem
  na gramática; se usados, geram erro sintático.
- O interpretador não faz análise semântica prévia: erros como divisão por zero
  só aparecem quando o comando é executado.
- Os valores são `int` de 32 bits; o limite de 10 milhões de passos pode
  interromper programas legítimos muito longos.
