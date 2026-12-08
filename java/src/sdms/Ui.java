package sdms;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

// Console look & feel: ANSI colors, boxes, tables, cards, menus and validated input.
final class Ui {
    private Ui() {}

    // ------------------------------------------------------------------ colors
    static final String RESET = "\033[0m", BOLD = "\033[1m";
    static final String RED = "\033[91m", GREEN = "\033[92m", YELLOW = "\033[93m", BLUE = "\033[94m";
    static final String MAGENTA = "\033[95m", CYAN = "\033[96m", WHITE = "\033[97m", GRAY = "\033[90m";
    static final String ORANGE = "\033[38;5;208m";

    static final int W = 76;                  // content width of boxes
    static final int MAXI = 1000000000;

    static final PrintStream out = new PrintStream(new FileOutputStream(FileDescriptor.out), false, StandardCharsets.UTF_8);
    private static final BufferedReader in = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));

    static void print(String s) { out.print(s); }
    static void println(String s) { out.print(s + "\n"); }
    static void flush() { out.flush(); }

    // ------------------------------------------------------------------ string helpers
    static String c(String color, String t) { return color + t + RESET; }

    static String strip(String s) { return s.replaceAll("\u001B\\[[0-9;]*m", ""); }

    // visible length: ANSI codes removed
    static int vlen(String s) {
        String t = strip(s);
        return t.codePointCount(0, t.length());
    }

    static String rep(String s, int n) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < n; i++) sb.append(s);
        return sb.toString();
    }

    static String pad(String s, int width) {
        int len = vlen(s);
        return len >= width ? s : s + rep(" ", width - len);
    }

    static String center(String s, int width) {
        int len = vlen(s);
        if (len >= width) return s;
        int left = (width - len) / 2;
        return rep(" ", left) + s + rep(" ", width - len - left);
    }

    // truncate with ellipsis
    static String cut(String s, int maxChars) {
        if (vlen(s) <= maxChars) return s;
        int end = s.offsetByCodePoints(0, maxChars - 1);
        return s.substring(0, end) + "…";
    }

    static String severity(String s) {
        switch (s) {
            case "Low": return c(GREEN, s);
            case "Medium": return c(YELLOW, s);
            case "High": return c(ORANGE, s);
            case "Critical": return c(RED + BOLD, s);
            default: return s;
        }
    }

    static String status(String s) {
        switch (s) {
            case "Pending": case "Reported": return c(YELLOW, s);
            case "In Progress": case "Active": return c(CYAN, s);
            case "Processed": case "Completed": case "Available": return c(GREEN, s);
            case "Busy": return c(RED, s);
            case "Off Duty": return c(GRAY, s);
            default: return s;
        }
    }

    static String typeColor(String t) {
        switch (t) {
            case "Flood": return c(BLUE, t);
            case "Fire": return c(RED, t);
            case "Earthquake": return c(ORANGE, t);
            case "Accident": return c(MAGENTA, t);
            default: return t;
        }
    }

    // ------------------------------------------------------------------ setup / basics
    static void init() {
        // Running an (empty) cmd.exe child on the same console switches on ANSI/VT processing on Windows 10+.
        try {
            new ProcessBuilder("cmd", "/c", "title SDMS - Smart Disaster Management System").inheritIO().start().waitFor();
        } catch (Exception ignored) {}
    }

    static void clear() { print("\033[2J\033[3J\033[H"); flush(); }
    static void sleepMs(int ms) {
        flush();
        try { Thread.sleep(ms); } catch (InterruptedException ignored) {}
    }

    // ------------------------------------------------------------------ output
    static void banner() {
        String[] rows = {
            " ____   ____   __  __  ____  ",
            "/ ___| |  _ \\ |  \\/  |/ ___| ",
            "\\___ \\ | | | || |\\/| |\\___ \\ ",
            " ___) || |_| || |  | | ___) |",
            "|____/ |____/ |_|  |_||____/ "};
        int[] shade = {196, 202, 208, 214, 220};
        println("");
        for (int i = 0; i < 5; i++)
            println(center("\033[38;5;" + shade[i] + "m" + BOLD + rows[i] + RESET, W + 4));
        println(center(c(WHITE + BOLD, "SMART DISASTER MANAGEMENT & EMERGENCY RESPONSE SYSTEM"), W + 4));
        println(center(c(GRAY, "Java  •  MySQL  •  Queue / LinkedList / Stack"), W + 4));
        println("");
    }

    static void header(String title) {
        println("\n" + c(CYAN, "╔" + rep("═", W) + "╗"));
        println(c(CYAN, "║") + center(c(BOLD + WHITE, title.toUpperCase()), W) + c(CYAN, "║"));
        println(c(CYAN, "╚" + rep("═", W) + "╝"));
    }

    static void subHeader(String title) {
        println("\n" + c(YELLOW + BOLD, " ▌" + title) + " " + c(GRAY, rep("─", Math.max(2, W - vlen(title) - 2))));
    }

    static void success(String m) { println(c(GREEN + BOLD, " ✔ ") + c(GREEN, m)); }
    static void error(String m) { println(c(RED + BOLD, " ✖ ") + c(RED, m)); }
    static void warn(String m) { println(c(YELLOW + BOLD, " ⚠ ") + c(YELLOW, m)); }
    static void info(String m) { println(c(CYAN + BOLD, " ℹ ") + m); }

    // key / value panel
    static void details(String title, String[][] kv) {
        int kw = 0;
        for (String[] p : kv) kw = Math.max(kw, vlen(p[0]));
        println(c(MAGENTA, "  ┌─ ") + c(BOLD + WHITE, title) + c(MAGENTA, " " + rep("─", Math.max(2, 50 - vlen(title)))));
        for (String[] p : kv) println(c(MAGENTA, "  │ ") + c(GRAY, pad(p[0], kw)) + "  " + p[1]);
        println(c(MAGENTA, "  └" + rep("─", 54)));
    }

    private static String tableRule(String l, String m, String r, int[] w) {
        StringBuilder s = new StringBuilder(l);
        for (int i = 0; i < w.length; i++) s.append(rep("─", w[i] + 2)).append(i + 1 == w.length ? r : m);
        return c(CYAN, s.toString());
    }

    static void table(String[] headers, List<String[]> rows) {
        int n = headers.length;
        int[] w = new int[n];
        for (int i = 0; i < n; i++) w[i] = vlen(headers[i]);
        for (String[] r : rows) for (int i = 0; i < n; i++) w[i] = Math.max(w[i], vlen(r[i]));

        StringBuilder sb = new StringBuilder(tableRule("┌", "┬", "┐", w) + "\n" + c(CYAN, "│"));
        for (int i = 0; i < n; i++) sb.append(" ").append(c(BOLD + WHITE, pad(headers[i], w[i]))).append(" ").append(c(CYAN, "│"));
        sb.append("\n").append(tableRule("├", "┼", "┤", w)).append("\n");
        if (rows.isEmpty()) {
            int total = n * 3 - 1;
            for (int x : w) total += x;
            sb.append(c(CYAN, "│")).append(center(c(GRAY, "(no records)"), total)).append(c(CYAN, "│")).append("\n");
        }
        for (String[] r : rows) {
            sb.append(c(CYAN, "│"));
            for (int i = 0; i < n; i++) sb.append(" ").append(pad(r[i], w[i])).append(" ").append(c(CYAN, "│"));
            sb.append("\n");
        }
        sb.append(tableRule("└", "┴", "┘", w));
        println(sb.toString());
    }

    // row of statistic cards
    static void cards(String[] labels, String[] values, String[] colors) {
        final int cw = 17;
        StringBuilder top = new StringBuilder(), val = new StringBuilder(), lab = new StringBuilder(), bot = new StringBuilder();
        for (int i = 0; i < labels.length; i++) {
            top.append(c(colors[i], "┏" + rep("━", cw) + "┓ "));
            val.append(c(colors[i], "┃")).append(center(c(colors[i] + BOLD, values[i]), cw)).append(c(colors[i], "┃ "));
            lab.append(c(colors[i], "┃")).append(center(c(WHITE, labels[i]), cw)).append(c(colors[i], "┃ "));
            bot.append(c(colors[i], "┗" + rep("━", cw) + "┛ "));
        }
        println(" " + top + "\n " + val + "\n " + lab + "\n " + bot);
    }

    static String bar(int value, int maxValue, int width, String color) {
        int filled = maxValue <= 0 ? 0 : (int) ((double) value * width / maxValue + 0.5);
        if (value > 0 && filled == 0) filled = 1;
        return c(color, rep("█", filled)) + c(GRAY, rep("░", width - filled));
    }

    static void loading(String text) {
        final int width = 24;
        for (int i = 0; i <= width; i++) {
            print("\r " + c(CYAN, text) + " " + c(GREEN, rep("█", i)) + c(GRAY, rep("░", width - i)) + " "
                    + c(WHITE, (i * 100 / width) + "%"));
            sleepMs(18);
        }
        println("");
    }

    // ------------------------------------------------------------------ input
    private static String readLine() {
        try {
            String s = in.readLine();
            if (s == null) { print(RESET + "\n"); flush(); System.exit(0); }
            return s;
        } catch (IOException e) {
            System.exit(0);
            return "";
        }
    }

    static String ask(String prompt) {
        print(c(CYAN + BOLD, " ▸ ") + prompt + c(GRAY, " : ") + WHITE);
        flush();
        String s = readLine();
        print(RESET);
        return s.trim();
    }

    static String askRequired(String prompt) {
        for (;;) {
            String s = ask(prompt);
            if (!s.isEmpty()) return s;
            error("This field cannot be empty.");
        }
    }

    static int askInt(String prompt, int lo, int hi) {
        for (;;) {
            String s = ask(prompt);
            try {
                long v = Long.parseLong(s);
                if (v >= lo && v <= hi) return (int) v;
            } catch (NumberFormatException ignored) {}
            error("Please enter a number between " + lo + " and " + (hi == MAXI ? "∞" : String.valueOf(hi)) + ".");
        }
    }

    static String askPhone(String prompt) {
        for (;;) {
            String s = askRequired(prompt);
            boolean ok = s.length() >= 7 && s.length() <= 15;
            for (char ch : s.toCharArray()) if (!Character.isDigit(ch) && ch != '+' && ch != '-' && ch != ' ') ok = false;
            if (ok) return s;
            error("Enter a valid phone number (7-15 characters: digits, + and -).");
        }
    }

    // numbered choice, returns the selected option text
    static String askChoice(String prompt, String... options) {
        StringBuilder line = new StringBuilder("   ");
        for (int i = 0; i < options.length; i++) line.append(c(CYAN + BOLD, "[" + (i + 1) + "] ")).append(options[i]).append("   ");
        println(line.toString());
        return options[askInt(prompt, 1, options.length) - 1];
    }

    static boolean confirm(String prompt) {
        for (;;) {
            String s = ask(prompt + c(GRAY, " (y/n)")).toLowerCase();
            if (s.equals("y") || s.equals("yes")) return true;
            if (s.equals("n") || s.equals("no")) return false;
            error("Please answer y or n.");
        }
    }

    // password: hidden while typing when a real console is attached, plain line read when input is piped
    static String askPassword(String prompt) {
        Console console = System.console();
        if (console == null) return ask(prompt);
        print(c(CYAN + BOLD, " ▸ ") + prompt + c(GRAY, " (typing is hidden - just type and press ENTER) : "));
        flush();
        char[] pw = console.readPassword();
        int len = pw == null ? 0 : pw.length;
        println(c(GRAY, rep("*", len)));                     // confirm that the characters were received
        return pw == null ? "" : new String(pw);
    }

    static void pause() {
        println("");
        ask(c(GRAY, "Press ENTER to continue"));
    }

    // numbered menu, returns the chosen number (0 = back / exit)
    static int menu(String title, String zeroLabel, String... items) {
        header(title);
        println("");
        for (int i = 0; i < items.length; i++)
            println("    " + c(CYAN + BOLD, pad("[" + (i + 1) + "]", 5)) + c(WHITE, items[i]));
        println("    " + c(RED + BOLD, pad("[0]", 5)) + c(GRAY, zeroLabel) + "\n");
        return askInt("Enter your choice", 0, items.length);
    }

    static List<String[]> rows() { return new ArrayList<>(); }
    static String[] row(String... cells) { return cells; }
    static List<String[]> rowsOf(String[]... rs) { return new ArrayList<>(Arrays.asList(rs)); }
}
