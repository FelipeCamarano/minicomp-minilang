import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.List;

/* Testes dos arquivos do JFLAP contra o lexer e o parser em C.
 * Chamado por tests/jflap/run_jflap.sh, que gera antes as saidas do lado C. */
public class TestesJflap {
    static int pass = 0, fail = 0;

    static void ok(String msg) {
        pass++;
        System.out.println("OK     " + msg);
    }

    static void bad(String msg, String motivo) {
        fail++;
        System.out.println("FALHOU " + msg + " (" + motivo + ")");
    }

    static void confere(boolean cond, String msg, String motivo) {
        if (cond) ok(msg);
        else bad(msg, motivo);
    }

    static List<String> linhas(String caminho) throws IOException {
        return Files.readAllLines(Paths.get(caminho), StandardCharsets.UTF_8);
    }

    static void secao(String titulo, int p0, int f0) {
        System.out.println("-- " + titulo + ": " + (pass - p0) + " passaram, " + (fail - f0) + " falharam");
        System.out.println();
    }

    public static void main(String[] args) throws Exception {
        if (args.length != 4) {
            System.err.println("Uso: TestesJflap <pasta jflap> <lexemas.txt> <saida classe_lexema> <saida programas>");
            System.exit(2);
        }
        int p0 = pass, f0 = fail;
        Automatos.roda(args[0], args[1], args[2]);
        secao("AFDs x lexer", p0, f0);

        p0 = pass;
        f0 = fail;
        Gramatica.tabelas(args[0]);
        secao("Gramatica x tabelas_ll1.md", p0, f0);

        p0 = pass;
        f0 = fail;
        Gramatica.programas(args[0], args[3]);
        secao("Tabela LL(1) do JFLAP x parser em C", p0, f0);

        System.out.println(pass + " passaram, " + fail + " falharam");
        System.exit(fail == 0 ? 0 : 1);
    }
}
