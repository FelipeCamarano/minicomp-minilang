#!/bin/sh
# Uso (na raiz do projeto): sh tests/run_tests.sh ./minilang ./lextest
BIN="${1:-./minilang}"
LEX="${2:-./lextest}"
pass=0
fail=0

ok()  { pass=$((pass + 1)); echo "OK     $1"; }
bad() { fail=$((fail + 1)); echo "FALHOU $1 ($2)"; }

ERR=$(mktemp) || exit 2
IN=$(mktemp) || exit 2
trap 'rm -f "$ERR" "$IN"' EXIT

# stderr capturado em $ERR, sem o \r que o Windows poe no fim das linhas
stderr() { tr -d '\r' < "$ERR"; }

# Se existir <base>.err, o stderr tem de ser igual a ele
err_ok() { [ ! -f "$1.err" ] || [ "$(stderr)" = "$(cat "$1.err")" ]; }

# 1) Lexico: saida do lextest igual a <nome>.tokens; com <nome>.err, codigo 1
for f in tests/lexico/*.ml; do
  base=${f%.ml}
  want=0
  [ -s "$base.err" ] && want=1
  out=$("$LEX" "$f" 2>"$ERR")
  code=$?
  out=$(printf '%s\n' "$out" | tr -d '\r')
  if [ "$code" -ne "$want" ]; then bad "$f" "codigo de saida $code, esperado $want"
  elif [ "$out" != "$(cat "$base.tokens")" ]; then bad "$f" "tokens diferentes do esperado"
  elif ! err_ok "$base"; then bad "$f" "mensagens de erro diferentes do esperado"
  else ok "$f"; fi
done

# 2) Sintaxe: validos devem ser aceitos; invalidos, rejeitados com as
#    mensagens de <nome>.err (linha e coluna de cada erro)
for f in tests/validos/*.ml; do
  if "$BIN" --ast "$f" >/dev/null 2>&1; then ok "$f"; else bad "$f" "deveria ser aceito"; fi
done
for f in tests/invalidos/*.ml; do
  "$BIN" --ast "$f" >/dev/null 2>"$ERR"
  code=$?
  if [ "$code" -ne 1 ]; then bad "$f" "codigo de saida $code, esperado 1"
  elif ! err_ok "${f%.ml}"; then bad "$f" "mensagens de erro diferentes do esperado"
  else ok "$f (rejeitado)"; fi
done

# 3) AST: saida de --ast igual a <nome>.ast
for f in tests/ast/*.ml; do
  out=$("$BIN" --ast "$f" 2>/dev/null)
  code=$?
  if [ "$code" -ne 0 ]; then bad "$f" "codigo de saida $code, esperado 0"
  elif [ "$out" != "$(cat "${f%.ml}.ast")" ]; then bad "$f" "AST diferente do esperado"
  else ok "$f"; fi
done

# 4) Execucao: compara a saida (stdout) com <nome>.out e confere o codigo de saida.
#    A entrada do programa, se houver, vem de <nome>.in; em erros de execucao
#    a mensagem tem de ser igual a <nome>.err
run_dir() {
  dir=$1; flags=$2; want=$3
  for f in "$dir"/*.ml; do
    base=${f%.ml}
    input=""
    [ -f "$base.in" ] && input="-i $base.in"
    out=$("$BIN" $flags $input "$f" 2>"$ERR" </dev/null)
    code=$?
    expected=$(cat "$base.out")
    if [ "$code" -ne "$want" ]; then
      bad "$f" "codigo de saida $code, esperado $want"
    elif [ "$out" != "$expected" ]; then
      bad "$f" "saida diferente do esperado"
    elif ! err_ok "$base"; then
      bad "$f" "mensagem de erro diferente do esperado"
    else
      ok "$f"
    fi
  done
}
run_dir tests/execucao        ""        0
run_dir tests/trace           "--trace" 0
run_dir tests/erros_execucao  ""        3

# 5) Linha de comando (README, "Como executar")
#    cli <nome> <codigo> <stdout exato> <inicio do stderr> -- comando...
#    (stdout ou stderr vazio = nao confere)
cli() {
  nome=$1; want=$2; esp_out=$3; esp_err=$4
  shift 5
  out=$("$@" 2>"$ERR" </dev/null)
  code=$?
  err1=$(stderr | head -n 1)
  if [ "$code" -ne "$want" ]; then bad "cli: $nome" "codigo de saida $code, esperado $want"
  elif [ -n "$esp_out" ] && [ "$out" != "$esp_out" ]; then bad "cli: $nome" "saida '$out', esperado '$esp_out'"
  else
    case "$err1" in
      "$esp_err"*) ok "cli: $nome" ;;
      *) bad "cli: $nome" "stderr '$err1', esperado '$esp_err...'" ;;
    esac
  fi
}
cli "sem argumentos"                2 "" "Uso: " -- "$BIN"
cli "--help"                        0 "" ""      -- "$BIN" --help
cli "arquivo inexistente"           2 "" ""      -- "$BIN" tests/nao_existe.ml
cli "valores na linha de comando"   0 "7" ""     -- "$BIN" tests/execucao/maximo.ml 7 3
cli "valor de entrada invalido"     2 "" "Erro: valor de entrada inválido 'abc'" -- "$BIN" tests/execucao/maximo.ml abc
cli "valor acima de 32 bits"        2 "" "Erro: valor de entrada inválido '2147483648'" -- "$BIN" tests/execucao/maximo.ml 2147483648
cli "-i sem arquivo"                2 "" "Erro: a opção -i precisa de um arquivo" -- "$BIN" tests/execucao/maximo.ml -i
cli "-i com arquivo inexistente"    2 "" ""      -- "$BIN" -i tests/nao_existe.in tests/execucao/maximo.ml
printf '5 x\n' > "$IN"
cli "-i com valor invalido"         2 "" "Erro: valor de entrada inválido 'x' em " -- "$BIN" -i "$IN" tests/execucao/maximo.ml
# README: os valores vem primeiro de -i e depois dos escritos apos o .ml,
# mesmo que -i apareca depois deles (igualdade.ml le a e b: 3 e 4 -> 0 1 0)
printf '3\n' > "$IN"
cli "ordem: -i antes dos avulsos"   0 "$(printf '0\n1\n0')" "" -- "$BIN" tests/execucao/igualdade.ml 4 -i "$IN"
cli "ordem: -i no inicio"           0 "$(printf '0\n1\n0')" "" -- "$BIN" -i "$IN" tests/execucao/igualdade.ml 4
cli "lextest sem argumentos"        2 "" "Uso: " -- "$LEX"
cli "lextest arquivo inexistente"   2 "" ""      -- "$LEX" tests/nao_existe.ml

# entrada pelo teclado (stdin) quando nenhum valor e informado
out=$(printf '5\n' | "$BIN" tests/execucao/fatorial.ml 2>/dev/null)
if [ "$?" -eq 0 ] && [ "$out" = "120" ]; then ok "cli: entrada pelo stdin"
else bad "cli: entrada pelo stdin" "saida '$out', esperado '120'"; fi

echo
echo "$pass passaram, $fail falharam"
[ "$fail" -eq 0 ]
