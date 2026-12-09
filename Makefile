CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
SRC    = src
OBJS   = $(SRC)/lexer.o $(SRC)/ast.o $(SRC)/parser.o $(SRC)/interp.o $(SRC)/main.o

# Testes do JFLAP: make test-jflap JFLAP_JAR=/caminho/JFLAP7.1.jar
JFLAP_JAR =
JAVA      = java
JAVAC     = javac
JBUILD    = tests/jflap/build

all: minilang

minilang: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Utilitario que imprime apenas os tokens de um arquivo
lextest: $(SRC)/lexer.o $(SRC)/lex_main.o
	$(CC) $(CFLAGS) -o $@ $^

$(SRC)/%.o: $(SRC)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJS) $(SRC)/lex_main.o: $(wildcard $(SRC)/*.h)

# Testes automatizados: lexico, sintaxe, AST, execucao, trace, erros e linha de comando
test: minilang lextest
	@sh tests/run_tests.sh ./minilang ./lextest

# Classificador de lexemas usado nos testes do JFLAP (inclui src/lexer.c)
$(JBUILD)/classe_lexema: tests/jflap/classe_lexema.c $(SRC)/lexer.c $(SRC)/lexer.h
	@mkdir -p $(JBUILD)
	$(CC) $(CFLAGS) -o $@ tests/jflap/classe_lexema.c

# AFDs e gramatica do JFLAP x lexer e parser em C (precisa de Java)
test-jflap: minilang lextest $(JBUILD)/classe_lexema
	@JAVA="$(JAVA)" JAVAC="$(JAVAC)" sh tests/jflap/run_jflap.sh "$(JFLAP_JAR)" ./minilang ./lextest $(JBUILD)/classe_lexema

clean:
	rm -f minilang lextest $(SRC)/*.o
	rm -rf $(JBUILD)

.PHONY: all test test-jflap clean
