CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
SRC    = src
OBJS   = $(SRC)/lexer.o $(SRC)/ast.o $(SRC)/parser.o $(SRC)/interp.o $(SRC)/main.o

all: minilang

minilang: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Utilitario que imprime apenas os tokens de um arquivo
lextest: $(SRC)/lexer.o $(SRC)/lex_main.o
	$(CC) $(CFLAGS) -o $@ $^

$(SRC)/%.o: $(SRC)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJS) $(SRC)/lex_main.o: $(wildcard $(SRC)/*.h)

# Testes automatizados: sintaxe (validos/invalidos) e execucao
test: minilang
	@sh tests/run_tests.sh ./minilang

clean:
	rm -f minilang lextest $(SRC)/*.o

.PHONY: all test clean
