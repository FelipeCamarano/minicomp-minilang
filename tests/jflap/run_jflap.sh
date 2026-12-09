#!/bin/sh
# Testes dos arquivos do JFLAP contra o lexer e o parser em C.
# Uso (na raiz do projeto):
#   sh tests/jflap/run_jflap.sh JFLAP_JAR [./minilang] [./lextest] [classe_lexema]
# Variaveis opcionais: JAVA e JAVAC (padrao: java e javac do PATH).
JAR=$1
BIN="${2:-./minilang}"
LEX="${3:-./lextest}"
CLS="${4:-tests/jflap/build/classe_lexema}"
JAVA="${JAVA:-java}"
JAVAC="${JAVAC:-javac}"
B=tests/jflap/build

if [ -z "$JAR" ]; then
  echo "Informe o caminho do JFLAP: make test-jflap JFLAP_JAR=/caminho/JFLAP7.1.jar"
  exit 2
fi

# Separador de classpath: ';' para o Java do Windows (inclusive chamado pelo WSL)
SEP=:
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) SEP=';' ;; esac
case "$JAVA" in *.exe) SEP=';' ;; esac

mkdir -p "$B"
"$JAVAC" -nowarn -encoding UTF-8 -cp "$JAR" -d "$B" tests/jflap/*.java || exit 2

# 1) Lado C dos lexemas: a classe que o lexer da a cada lexema da tabela
"$CLS" tests/jflap/lexemas.txt > "$B/lexemas_c.txt" 2>/dev/null || exit 2

# 2) Lado C dos programas: codigo de saida de --ast, posicao do primeiro erro
#    sintatico e a sequencia de tokens do lextest. Programas de invalidos/
#    devem ser rejeitados; os demais, aceitos.
: > "$B/programas_c.txt"
for f in tests/validos/*.ml tests/execucao/*.ml tests/trace/*.ml tests/erros_execucao/*.ml \
         tests/ast/*.ml tests/invalidos/*.ml; do
  [ -f "$f" ] || continue
  case $f in tests/invalidos/*) esp=rejeita ;; *) esp=aceita ;; esac
  "$BIN" --ast "$f" >/dev/null 2>"$B/erro.txt" </dev/null
  code=$?
  pos=$(tr -d '\r' < "$B/erro.txt" | sed -n 's/^Erro sint[^(]*(linha \([0-9]*\), coluna \([0-9]*\)).*/\1:\2/p' | head -n 1)
  "$LEX" "$f" > "$B/tokens.txt" 2>/dev/null
  lcode=$?
  toks=$(tr -d '\r' < "$B/tokens.txt" | awk '{ printf " %s=%s", $1, $2 }')
  echo "programa $f $esp $code ${pos:--} $lcode" >> "$B/programas_c.txt"
  echo "tokens$toks" >> "$B/programas_c.txt"
done

# 3) Lado JFLAP e comparacao
"$JAVA" -Djava.awt.headless=true -cp "$JAR$SEP$B" TestesJflap jflap tests/jflap/lexemas.txt \
  "$B/lexemas_c.txt" "$B/programas_c.txt"
