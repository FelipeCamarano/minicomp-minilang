import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeSet;

import automata.Automaton;
import automata.Configuration;
import automata.State;
import automata.Transition;
import automata.fsa.FSAConfiguration;
import automata.fsa.FSALambdaTransitionChecker;
import automata.fsa.FSANondeterminismDetector;
import automata.fsa.FSAStepWithClosureSimulator;

/* AFDs do JFLAP x lexer em C, sobre tests/jflap/lexemas.txt.
 * Aceito na classe X: no JFLAP, a simulacao termina no estado final X; no
 * lexer, o lexema inteiro vira um token X (para ID vale tambem uma reservada,
 * porque afd_id.jff aceita as reservadas e o lexer as separa pela tabela). */
class Automatos {
    static final String[] OPERADORES = {"ASSIGN", "EQ", "PLUS", "MINUS", "TIMES", "DIVIDE", "LT", "GT",
        "LPAREN", "RPAREN", "LBRACE", "RBRACE", "SEMICOLON", "COLON", "COMMA", "DOT"};
    static final String[] RESERVADAS = {"PROGRAM", "BEGIN", "END", "READ", "WRITE", "IF", "THEN", "ELSE",
        "WHILE", "DO", "INT"};

    static final Map<String, String> ARQUIVO = new LinkedHashMap<>();
    static {
        ARQUIVO.put("ID", "afd_id.jff");
        ARQUIVO.put("NUMBER", "afd_number.jff");
        ARQUIVO.put("COMMENT", "afd_comentario.jff");
        ARQUIVO.put("WHITESPACE", "afd_whitespace.jff");
        for (String s : OPERADORES) ARQUIVO.put(s, "afd_operadores.jff");
        for (String s : RESERVADAS) ARQUIVO.put(s, "afd_palavras_reservadas.jff");
    }

    static void roda(String dir, String tabela, String saidaC) throws Exception {
        Map<String, Automaton> afds = new LinkedHashMap<>();
        for (String nome : new TreeSet<>(ARQUIVO.values()))
            afds.put(nome, (Automaton) new file.XMLCodec().decode(new File(dir, nome), null));

        estrutura(afds);
        casos(afds, tabela, saidaC);
    }

    /* Cada .jff deve ser um AFD e ter como estados finais exatamente os seus tokens. */
    static void estrutura(Map<String, Automaton> afds) {
        FSALambdaTransitionChecker lambda = new FSALambdaTransitionChecker();
        for (Map.Entry<String, Automaton> e : afds.entrySet()) {
            Automaton a = e.getValue();
            int lambdas = 0;
            for (Transition t : a.getTransitions())
                if (lambda.isLambdaTransition(t)) lambdas++;
            State[] nd = new FSANondeterminismDetector().getNondeterministicStates(a);
            TestesJflap.confere(a.getInitialState() != null && lambdas == 0 && nd.length == 0,
                e.getKey() + ": deterministico (FSANondeterminismDetector), sem lambda, com estado inicial",
                "lambdas=" + lambdas + ", estados nao deterministicos=" + nd.length);

            TreeSet<String> finais = new TreeSet<>();
            for (State s : a.getFinalStates()) finais.add(s.getName());
            TreeSet<String> esperados = new TreeSet<>();
            for (Map.Entry<String, String> c : ARQUIVO.entrySet())
                if (c.getValue().equals(e.getKey())) esperados.add(c.getKey());
            TestesJflap.confere(finais.equals(esperados),
                e.getKey() + ": estados finais = tokens " + esperados,
                "estados finais " + finais);
        }
    }

    static void casos(Map<String, Automaton> afds, String tabela, String saidaC) throws Exception {
        Map<Integer, String> lexer = new HashMap<>();
        for (String l : TestesJflap.linhas(saidaC)) {
            String[] f = l.trim().split("\\s+");
            if (f.length == 3 && f[0].equals("linha")) lexer.put(Integer.parseInt(f[1]), f[2]);
        }

        Map<String, int[]> cobertura = new LinkedHashMap<>();
        for (String c : ARQUIVO.keySet()) cobertura.put(c, new int[2]);

        int num = 0;
        for (String linha : TestesJflap.linhas(tabela)) {
            num++;
            String t = linha.trim();
            if (t.isEmpty() || t.startsWith("#")) continue;
            String[] f = t.split("\\s+");
            String msg = String.format("%-11s %-26s", f[0], f.length > 1 ? f[1] : "?");
            if (f.length < 4 || !ARQUIVO.containsKey(f[0]) || !valido(f[2]) || !valido(f[3])) {
                TestesJflap.bad(msg, "linha " + num + " mal formada na tabela");
                continue;
            }
            String classe = f[0];
            String lexema = desescapa(f[1]);
            String arq = ARQUIVO.get(classe);

            String vAfd = simula(afds.get(arq), lexema, classe);
            String cls = lexer.getOrDefault(num, "?");
            boolean aceito = classe.equals("ID")
                ? cls.equals("ID") || Arrays.asList(RESERVADAS).contains(cls)
                : cls.equals(classe);
            String vLex = aceito ? "aceita" : "rejeita";

            int[] cob = cobertura.get(classe);
            if (f[2].equals("aceita")) cob[0]++;
            else cob[1]++;

            TestesJflap.confere(vAfd.equals(f[2]) && vLex.equals(f[3]),
                msg + " " + f[2] + (f[2].equals(f[3]) ? "" : "/" + f[3]) + "  [" + arq + "]",
                "JFLAP " + vAfd + ", lexer " + vLex + " (" + cls + "), esperado JFLAP " + f[2] + ", lexer " + f[3]);
        }

        for (Map.Entry<String, int[]> e : cobertura.entrySet())
            TestesJflap.confere(e.getValue()[0] > 0 && e.getValue()[1] > 0,
                "tabela: classe " + e.getKey() + " tem casos aceitos e rejeitados",
                e.getValue()[0] + " aceitos, " + e.getValue()[1] + " rejeitados");
    }

    static boolean valido(String v) {
        return v.equals("aceita") || v.equals("rejeita");
    }

    /* Passo a passo com o FSAStepWithClosureSimulator, para saber em que estado
     * final a entrada termina; o resultado e conferido com simulateInput. */
    static String simula(Automaton a, String entrada, String classe) {
        try {
            FSAStepWithClosureSimulator sim = new FSAStepWithClosureSimulator(a);
            boolean noNome = false, algum = false;
            List<Configuration> atuais = new ArrayList<>(Arrays.asList(sim.getInitialConfigurations(entrada)));
            for (int passo = 0; !atuais.isEmpty() && passo <= entrada.length() + 1; passo++) {
                List<Configuration> prox = new ArrayList<>();
                for (Configuration c : atuais) {
                    FSAConfiguration fc = (FSAConfiguration) c;
                    if (!fc.getUnprocessedInput().isEmpty()) {
                        prox.addAll(sim.stepConfiguration(c));
                    } else if (a.isFinalState(fc.getCurrentState())) {
                        algum = true;
                        if (classe.equals(fc.getCurrentState().getName())) noNome = true;
                    }
                }
                atuais = prox;
            }
            boolean jflap = new FSAStepWithClosureSimulator(a).simulateInput(entrada);
            if (jflap != algum) return "erro (simulateInput deu " + jflap + ")";
            return noNome ? "aceita" : "rejeita";
        } catch (Throwable e) {
            return "erro no simulador do JFLAP (" + e + ")";
        }
    }

    /* Escapes da tabela: \s espaco, \t, \n, \r, \\ e (vazio) = cadeia vazia. */
    static String desescapa(String s) {
        if (s.equals("(vazio)")) return "";
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\\' && i + 1 < s.length()) {
                char d = s.charAt(++i);
                switch (d) {
                    case 's': b.append(' '); break;
                    case 't': b.append('\t'); break;
                    case 'n': b.append('\n'); break;
                    case 'r': b.append('\r'); break;
                    default: b.append(d);
                }
            } else {
                b.append(c);
            }
        }
        return b.toString();
    }
}
