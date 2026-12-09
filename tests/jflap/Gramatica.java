import java.io.File;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Deque;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.SortedSet;
import java.util.TreeSet;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import grammar.Grammar;
import grammar.Production;
import grammar.cfg.ContextFreeGrammar;
import grammar.parse.LLParseTable;
import grammar.parse.LLParseTableGenerator;
import grammar.parse.Operations;

/* gramatica_minilang.jff x tabelas_ll1.md x parser em C. FIRST, FOLLOW e a
 * tabela LL(1) vem do JFLAP (Operations, LLParseTableGenerator); os programas
 * de teste viram cadeias de uma letra e passam por uma analise preditiva com
 * pilha guiada por essa tabela. */
class Gramatica {
    /* Nome do token no lexer (token_name) -> nome do terminal no .md.
     * INT, LBRACE, RBRACE, COMMA e ERROR nao estao na gramatica. */
    static final Map<String, String> TOKEN_TERMINAL = new HashMap<>();
    static {
        String[] pares = {"PROGRAM", "program", "BEGIN", "begin", "END", "end", "READ", "read",
            "WRITE", "write", "IF", "if", "THEN", "then", "ELSE", "else", "WHILE", "while", "DO", "do",
            "ID", "ID", "NUMBER", "NUM", "ASSIGN", "=", "PLUS", "+", "MINUS", "-", "TIMES", "*",
            "DIVIDE", "/", "EQ", "==", "LT", "<", "GT", ">", "LPAREN", "(", "RPAREN", ")",
            "SEMICOLON", ";", "COLON", ":", "DOT", "."};
        for (int i = 0; i < pares.length; i += 2) TOKEN_TERMINAL.put(pares[i], pares[i + 1]);
    }

    static ContextFreeGrammar g;
    static LLParseTable tabela;
    static Md md;

    static void carrega(String dir) throws Exception {
        if (g != null) return;
        Grammar lida = (Grammar) new file.XMLCodec().decode(new File(dir, "gramatica_minilang.jff"), null);
        g = new ContextFreeGrammar();
        g.addProductions(lida.getProductions());
        g.setStartVariable("S");
        tabela = LLParseTableGenerator.generate(g);
        md = new Md(new File(dir, "tabelas_ll1.md").getPath());
    }

    static void tabelas(String dir) throws Exception {
        carrega(dir);
        Map<String, Set<String>> first = Operations.first(g);
        Map<String, Set<String>> follow = Operations.follow(g);

        TestesJflap.confere(Operations.isLL1(g), "gramatica: Operations.isLL1 = true", "o JFLAP diz que nao e LL(1)");
        int conflitos = 0;
        for (String v : g.getVariables())
            for (String t : colunas())
                if (tabela.get(v, t).size() > 1) conflitos++;
        TestesJflap.confere(conflitos == 0, "tabela LL(1) do JFLAP: nenhuma celula com mais de uma producao",
            conflitos + " celulas com conflito");

        Set<String> varsMd = new TreeSet<>(md.letraNT.values());
        Set<String> termsMd = new TreeSet<>(md.letraT.values());
        TestesJflap.confere(varsMd.size() == md.letraNT.size() && termsMd.size() == md.letraT.size()
                && varsMd.equals(new TreeSet<>(Arrays.asList(g.getVariables())))
                && termsMd.equals(new TreeSet<>(Arrays.asList(g.getTerminals()))),
            "mapeamento do .md: " + md.letraNT.size() + " nao-terminais e " + md.letraT.size()
                + " terminais, letras distintas e iguais as do .jff",
            "md: " + varsMd + " " + termsMd + ", jff: " + Arrays.toString(g.getVariables()) + " "
                + Arrays.toString(g.getTerminals()));

        Production[] prods = g.getProductions();
        TestesJflap.confere(prods.length == md.producoes.size(),
            "producoes: " + prods.length + " no .jff e " + md.producoes.size() + " no .md", "quantidades diferentes");
        for (int i = 0; i < md.producoes.size(); i++) {
            String[] p = md.producoes.get(i);
            String lhs = md.nt(p[0]), rhs = md.rhs(p[1]);
            String jff = i < prods.length ? prods[i].getLHS() + " -> " + prods[i].getRHS() : "(nao existe)";
            TestesJflap.confere(jff.equals(lhs + " -> " + rhs),
                "producao " + (i + 1) + ": " + p[0] + " -> " + p[1] + "  =  " + lhs + " -> " + rhs,
                "no .jff: " + jff);
        }

        for (String nome : md.letraNT.keySet()) {
            String v = md.nt(nome);
            Set<String> fMd = md.conjunto(md.first.get(nome));
            Set<String> fJ = new TreeSet<>(first.get(v));
            TestesJflap.confere(fMd.equals(fJ), "FIRST(" + nome + ") = " + mostra(fMd), "JFLAP: " + mostra(fJ));
        }
        for (String nome : md.letraNT.keySet()) {
            String v = md.nt(nome);
            Set<String> fMd = md.conjunto(md.follow.get(nome));
            Set<String> fJ = new TreeSet<>(follow.get(v));
            TestesJflap.confere(fMd.equals(fJ), "FOLLOW(" + nome + ") = " + mostra(fMd), "JFLAP: " + mostra(fJ));
        }

        Set<String> colMd = new TreeSet<>();
        for (String c : md.colunas) colMd.add(c.equals("$") ? "$" : md.t(c));
        TestesJflap.confere(colMd.equals(new TreeSet<>(colunas())),
            "tabela do .md: colunas = terminais do .jff + $", "md: " + colMd + ", jff: " + colunas());

        for (String nome : md.letraNT.keySet()) {
            String v = md.nt(nome);
            List<String> difs = new ArrayList<>();
            String[] linha = md.tabela.get(nome);
            for (int c = 0; c < md.colunas.size(); c++) {
                String col = md.colunas.get(c).equals("$") ? "$" : md.t(md.colunas.get(c));
                Set<String> esp = new TreeSet<>();
                String cel = linha == null || c >= linha.length ? "" : linha[c];
                if (!cel.isEmpty()) {
                    String[] p = md.producoes.get(Integer.parseInt(cel) - 1);
                    if (!md.nt(p[0]).equals(v)) difs.add(md.colunas.get(c) + ": producao " + cel + " e de " + p[0]);
                    esp.add(md.rhs(p[1]));
                }
                Set<String> jf = new TreeSet<>(tabela.get(v, col));
                if (!esp.equals(jf)) difs.add(md.colunas.get(c) + ": md " + esp + ", JFLAP " + jf);
            }
            TestesJflap.confere(difs.isEmpty(), "tabela LL(1), linha " + nome + " (" + v + ") igual a do JFLAP",
                String.join("; ", difs));
        }
    }

    static List<String> colunas() {
        List<String> c = new ArrayList<>(Arrays.asList(g.getTerminals()));
        c.add("$");
        return c;
    }

    static String mostra(Set<String> s) {
        StringBuilder b = new StringBuilder("{");
        for (String x : s) b.append(' ').append(x.isEmpty() ? "&" : x);
        return b.append(" }").toString();
    }

    /* Programas: linhas "programa <arquivo> <esperado> <codigo> <erro> <codigo lextest>"
     * seguidas de "tokens l:c=TIPO ...", geradas por run_jflap.sh. */
    static void programas(String dir, String saida) throws Exception {
        carrega(dir);
        List<String> ls = TestesJflap.linhas(saida);
        for (int i = 0; i + 1 < ls.size(); i += 2) {
            String[] cab = ls.get(i).trim().split("\\s+");
            String[] tk = ls.get(i + 1).trim().split("\\s+");
            if (cab.length != 6 || !cab[0].equals("programa") || !tk[0].equals("tokens")) {
                TestesJflap.bad("programas", "linha " + (i + 1) + " mal formada: " + ls.get(i));
                return;
            }
            String arquivo = cab[1], esperado = cab[2], posC = cab[4];
            int codigo = Integer.parseInt(cab[3]), codLex = Integer.parseInt(cab[5]);

            List<String> pos = new ArrayList<>(), tipos = new ArrayList<>(), letras = new ArrayList<>();
            for (int k = 1; k < tk.length; k++) {
                int eq = tk[k].indexOf('=');
                String tipo = tk[k].substring(eq + 1);
                pos.add(tk[k].substring(0, eq));
                tipos.add(tipo);
                if (tipo.equals("EOF")) letras.add("$");
                else letras.add(TOKEN_TERMINAL.containsKey(tipo) ? md.t(TOKEN_TERMINAL.get(tipo)) : null);
            }
            if (letras.isEmpty() || !letras.get(letras.size() - 1).equals("$")) {
                TestesJflap.bad(arquivo, "saida do lextest sem EOF");
                continue;
            }

            int falha = analisa(letras);
            String vJ = falha < 0 ? "aceita" : "rejeita";
            String vC = codigo == 0 ? "aceita" : codigo == 1 ? "rejeita" : "erro (codigo " + codigo + ")";
            StringBuilder cadeia = new StringBuilder();
            for (String l : letras) cadeia.append(l == null ? "?" : l);

            String msg = String.format("%-44s %s", arquivo, esperado);
            String motivo = "JFLAP " + vJ + ", C " + vC + ", esperado " + esperado;
            boolean bate = vJ.equals(esperado) && vC.equals(esperado);
            if (bate && falha >= 0 && codLex == 0) {
                // sem erro lexico, os dois analisadores LL(1) devem parar no mesmo token
                msg += "  (1o erro em " + pos.get(falha) + " nos dois)";
                if (!pos.get(falha).equals(posC)) {
                    bate = false;
                    motivo = "JFLAP para em " + pos.get(falha) + " (" + tipos.get(falha) + "), C reporta " + posC;
                }
            }
            if (!bate) motivo += "; cadeia " + cadeia;
            TestesJflap.confere(bate, msg, motivo);
        }
    }

    /* Analise preditiva com pilha usando a tabela do JFLAP. Devolve -1 se a
     * cadeia for aceita ou o indice do token onde a analise para. */
    static int analisa(List<String> entrada) {
        Deque<String> pilha = new ArrayDeque<>();
        pilha.push("$");
        pilha.push(g.getStartVariable());
        int i = 0;
        for (int passo = 0; passo < 1000000; passo++) {
            String topo = pilha.peek(), a = entrada.get(i);
            if (a == null) return i;
            if (topo.equals("$")) return a.equals("$") ? -1 : i;
            if (g.isVariable(topo)) {
                if (!a.equals("$") && !g.isTerminal(a)) return i;
                SortedSet<String> cel = tabela.get(topo, a);
                if (cel.size() != 1) return i;
                pilha.pop();
                String rhs = cel.first();
                for (int k = rhs.length() - 1; k >= 0; k--) pilha.push(String.valueOf(rhs.charAt(k)));
            } else {
                if (!topo.equals(a)) return i;
                pilha.pop();
                i++;
            }
        }
        return i;
    }

    /* Leitura do tabelas_ll1.md: producoes numeradas, FIRST/FOLLOW, tabela e mapeamento. */
    static class Md {
        List<String[]> producoes = new ArrayList<>();
        Map<String, String> first = new LinkedHashMap<>(), follow = new LinkedHashMap<>();
        List<String> colunas = new ArrayList<>();
        Map<String, String[]> tabela = new LinkedHashMap<>();
        Map<String, String> letraNT = new LinkedHashMap<>(), letraT = new LinkedHashMap<>();

        Md(String caminho) throws Exception {
            Pattern prod = Pattern.compile("^(\\d+)\\. `(.+?) -> (.*)`$");
            String secao = "";
            for (String l : TestesJflap.linhas(caminho)) {
                if (l.startsWith("## ")) {
                    secao = l.substring(3);
                    continue;
                }
                Matcher m = prod.matcher(l);
                if (secao.startsWith("Produ") && m.matches()) {
                    if (Integer.parseInt(m.group(1)) != producoes.size() + 1)
                        throw new Exception("numeracao fora de ordem no .md: " + l);
                    producoes.add(new String[] {m.group(2), m.group(3)});
                    continue;
                }
                if (!l.startsWith("|") || l.startsWith("|---")) continue;
                String[] c = l.split("\\|", -1);
                for (int k = 0; k < c.length; k++) c[k] = c[k].trim();
                if (secao.startsWith("FIRST") && c[1].startsWith("`")) {
                    first.put(tira(c[1]), c[2]);
                    follow.put(tira(c[1]), c[3]);
                } else if (secao.startsWith("Tabela")) {
                    if (c[1].isEmpty()) {
                        for (int k = 2; k < c.length - 1; k++) colunas.add(tira(c[k]));
                    } else {
                        tabela.put(tira(c[1]), Arrays.copyOfRange(c, 2, c.length - 1));
                    }
                } else if (secao.startsWith("Mapeamento") && c.length >= 6) {
                    if (c[1].startsWith("`")) letraNT.put(tira(c[1]), tira(c[2]));
                    if (c[4].startsWith("`")) letraT.put(tira(c[4]), tira(c[5]));
                }
            }
        }

        static String tira(String s) {
            return s.startsWith("`") && s.endsWith("`") ? s.substring(1, s.length() - 1) : s;
        }

        String nt(String nome) {
            String l = letraNT.get(nome);
            if (l == null) throw new IllegalArgumentException("nao-terminal sem letra no .md: " + nome);
            return l;
        }

        String t(String nome) {
            String l = letraT.get(nome);
            if (l == null) throw new IllegalArgumentException("terminal sem letra no .md: " + nome);
            return l;
        }

        /* Lado direito do .md ("ID = expr", "&") em letras ("a=E", ""). */
        String rhs(String s) {
            StringBuilder b = new StringBuilder();
            for (String x : s.trim().split("\\s+")) {
                if (x.equals("&") || x.isEmpty()) continue;
                b.append(letraNT.containsKey(x) ? letraNT.get(x) : t(x));
            }
            return b.toString();
        }

        /* Celula de FIRST/FOLLOW ("`ID` `(` &") em conjunto de letras; & vira "". */
        Set<String> conjunto(String cel) {
            Set<String> s = new TreeSet<>();
            Matcher m = Pattern.compile("`([^`]+)`|&").matcher(cel == null ? "" : cel);
            while (m.find()) {
                if (m.group(1) == null) s.add("");
                else s.add(m.group(1).equals("$") ? "$" : t(m.group(1)));
            }
            return s;
        }
    }
}
