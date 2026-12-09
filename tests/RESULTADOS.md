# Resultados dos testes

Rodada de 09/12/2026. No Windows foram usados o MSYS2 (gcc 16.1.0, mingw32-make 4.4.1) e o Java 25 com o JFLAP 7.1. No Linux foi usado o WSL com Ubuntu 26.04 e gcc 15.2.0. Esse WSL não tem `make` nem Java, então os alvos do Makefile foram executados com os mesmos comandos à mão, e a parte do JFLAP rodou com o Java do Windows chamado pelo WSL, sobre os binários compilados no Linux.

## Números

| Suíte | Grupo | Testes | Linux | Windows |
|---|---|---|---|---|
| `make test` | `lexico/` | 11 | 11 | 11 |
| | `validos/` | 24 | 24 | 24 |
| | `invalidos/` (com mensagens) | 41 | 41 | 41 |
| | `ast/` | 10 | 10 | 10 |
| | `execucao/` | 28 | 28 | 28 |
| | `trace/` | 5 | 5 | 5 |
| | `erros_execucao/` (com mensagens) | 12 | 12 | 12 |
| | linha de comando | 14 | 14 | 14 |
| | **subtotal** | **145** | **145** | **145** |
| `make test-jflap` | AFDs contra o lexer (12 de estrutura, 186 lexemas, 31 de cobertura da tabela) | 229 | 229 | 229 |
| | gramática contra `tabelas_ll1.md` | 102 | 102 | 102 |
| | tabela LL(1) do JFLAP contra o parser em C | 120 | 120 | 120 |
| | **subtotal** | **451** | **451** | **451** |
| | **total** | **596** | **596** | **596** |

As saídas esperadas foram escritas a partir da especificação e do README, e não copiadas do programa. Para conferir que os testes detectam erros, as duas suítes também foram rodadas contra versões alteradas de propósito: 10 alterações no lexer, no parser, no interpretador e no `main.c`, 5 nos `.jff` e no `.md` e 2 no código em C para a suíte do JFLAP. Todas foram detectadas.

## Defeitos encontrados e correções

1. **`jflap/afd_comentario.jff` travava o simulador do JFLAP.** O JFLAP 7.1 trata todo rótulo que contém `[` como um intervalo `[x-y]` e lê dois caracteres depois do `[`. Com o rótulo `[` sozinho no laço do estado COMMENT, a simulação de qualquer comentário com texto depois de `//` terminava em `StringIndexOutOfBoundsException` (16 linhas da tabela de lexemas falhavam assim). O rótulo passou a ser `[[-[]`, o intervalo que vai de `[` até `[`. O laço também ganhou tab e `\r`, que o lexer aceita dentro do comentário; essas duas transições foram postas no fim da lista para não mudar a ordem dos rótulos no desenho. Nenhum estado mudou de posição.
2. **`jflap/afd_whitespace.jff` só reconhecia o espaço.** A especificação define `[ \t\n]+` e o lexer também ignora `\r` (5 linhas da tabela falhavam). Foram acrescentadas transições para tab, `\n` e `\r` nos dois arcos, gravadas no XML como `&#9;`, `&#10;` e `&#13;`. O desenho continua igual, porque esses rótulos não têm glifo visível, como o espaço.
3. **Ordem dos valores de entrada em `src/main.c`.** O README diz que os valores lidos por `read` vêm primeiro de `-i arquivo` e depois dos valores escritos após o `.ml`. O código seguia a ordem da linha de comando, e `minilang prog.ml 4 -i in.txt` lia o 4 antes do conteúdo do arquivo. Os valores avulsos agora vão para uma lista separada, juntada depois dos valores de `-i`.

Outras mudanças, sem defeito envolvido: em `src/lexer.c`, `skip_ignored` foi dividida em `skip_espacos` e `skip_comentario`, sem mudar o comportamento, para que o teste compare cada regra com o autômato correspondente. `make test` passou a compilar também o `lextest`, foi criado o alvo `test-jflap`, `make clean` apaga `tests/jflap/build/` e o `.gitignore` ignora essa pasta e os `.class`. O README foi atualizado.

Ficaram sem correção, registradas no README: um caractere acentuado fora de comentário gera um erro léxico por byte do UTF-8 e desloca a coluna dos tokens seguintes na mesma linha; e, quando nenhum valor de entrada é informado, o aviso `read(x)> ` sai no stderr mesmo que a entrada não seja um terminal, de modo que o erro de entrada esgotada aparece na mesma linha do aviso.

## Ambiguidades da especificação

1. A gramática exige `;` depois de todo comando, mas a regra 6.1.3 e os exemplos dispensam o último. Valeu a decisão do README (`;` como separador e comando vazio), e por isso `begin end` e `begin ; ; end` são aceitos.
2. A regra 6.1.4 exige bloco depois de `then`, `else` e `do`, mas o exemplo 5.2 usa `then write(a)`. O corpo aceita bloco, atribuição, `read` ou `write`; um `if` ou `while` direto no corpo é rejeitado.
3. O padrão `[a-z][a-z0-9]*` não aceita `soma_ate_zero`, do exemplo 5.3. Foi usado `[a-z][a-z0-9_]*`; `_` no início e letras maiúsculas são erro léxico.
4. O padrão de espaços é `[ \t\n]+`. O `\r` também foi aceito, no lexer e no autômato, para que arquivos com quebra de linha do Windows funcionem.
5. O comentário é `//[^\n]*`. O autômato cobre os caracteres ASCII visíveis, tab e `\r`; comentários com acento são testados só no lexer.
6. Os limites de número (2147483647, seção 6.2) e de identificador (63 caracteres) não cabem num autômato de padrão. Na tabela de lexemas esses casos têm veredito separado: o AFD aceita e o lexer rejeita.
7. A seção 1.1 fala em inteiros não negativos, mas não diz o que acontece quando uma subtração passa de zero. Valeu o README: resultados negativos são aceitos, a divisão trunca para zero (`(0 - 7) / 2` vale -3) e um resultado fora de 32 bits é erro de execução. Não há menos unário, então `x = -1` é erro sintático.
8. `int`, `{`, `}` e `,` são tokens na seção 3, mas não aparecem na gramática. O lexer os reconhece e o parser os rejeita.
9. `if (x > 1) then` é rejeitado, porque `termo -> ( expr )` não admite relação entre parênteses. Um `begin ... end` solto dentro de um bloco também, porque `comando` não inclui `bloco`.
10. No exemplo 5.4, a recuperação em modo pânico gera três mensagens (expressão incompleta, `then` ausente e `.` esperado), e não as quatro comentadas na especificação. O teste confere as três.

## Como rodar

Windows, no Git Bash com o MSYS2 (com `javac` e `java` no PATH):

```
export PATH=/c/msys64/mingw64/bin:/usr/bin:$PATH
mingw32-make test
mingw32-make test-jflap JFLAP_JAR=C:/caminho/JFLAP7.1.jar
```

Linux com `make`:

```
make test
make test-jflap JFLAP_JAR=/caminho/JFLAP7.1.jar
```

Sem `make`, na raiz do projeto:

```
gcc -Wall -Wextra -std=c11 -o minilang src/lexer.c src/ast.c src/parser.c src/interp.c src/main.c
gcc -Wall -Wextra -std=c11 -o lextest src/lexer.c src/lex_main.c
mkdir -p tests/jflap/build
gcc -Wall -Wextra -std=c11 -o tests/jflap/build/classe_lexema tests/jflap/classe_lexema.c
sh tests/run_tests.sh ./minilang ./lextest
sh tests/jflap/run_jflap.sh /caminho/JFLAP7.1.jar ./minilang ./lextest tests/jflap/build/classe_lexema
```

No WSL sem Java, a última linha pode usar o Java do Windows (o caminho do JFLAP vai no formato do Windows):

```
J="/mnt/c/Program Files/Microsoft/jdk-25.0.2.10-hotspot/bin"
JAVA="$J/java.exe" JAVAC="$J/javac.exe" sh tests/jflap/run_jflap.sh C:/caminho/JFLAP7.1.jar \
  ./minilang ./lextest tests/jflap/build/classe_lexema
```
