#!/bin/sh
# Uso (na raiz do projeto): sh tests/run_tests.sh ./minilang
BIN="${1:-./minilang}"
pass=0
fail=0

ok()  { pass=$((pass + 1)); echo "OK     $1"; }
bad() { fail=$((fail + 1)); echo "FALHOU $1 ($2)"; }

# 1) Sintaxe: validos devem ser aceitos; invalidos, rejeitados
for f in tests/validos/*.ml; do
  if "$BIN" --ast "$f" >/dev/null 2>&1; then ok "$f"; else bad "$f" "deveria ser aceito"; fi
done
for f in tests/invalidos/*.ml; do
  if "$BIN" --ast "$f" >/dev/null 2>&1; then bad "$f" "deveria ser rejeitado"; else ok "$f (rejeitado)"; fi
done

# 2) Execucao: compara a saida (stdout) com <nome>.out e confere o codigo de saida.
#    A entrada do programa, se houver, vem de <nome>.in
run_dir() {
  dir=$1; flags=$2; want=$3
  for f in "$dir"/*.ml; do
    base=${f%.ml}
    input=""
    [ -f "$base.in" ] && input="-i $base.in"
    out=$("$BIN" $flags $input "$f" 2>/dev/null </dev/null)
    code=$?
    expected=$(cat "$base.out")
    if [ "$code" -ne "$want" ]; then
      bad "$f" "codigo de saida $code, esperado $want"
    elif [ "$out" != "$expected" ]; then
      bad "$f" "saida diferente do esperado"
    else
      ok "$f"
    fi
  done
}
run_dir tests/execucao        ""        0
run_dir tests/trace           "--trace" 0
run_dir tests/erros_execucao  ""        3

echo
echo "$pass passaram, $fail falharam"
[ "$fail" -eq 0 ]
