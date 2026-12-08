#pragma once
// Console look & feel: ANSI colors, boxes, tables, cards, menus and validated input.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <conio.h>
#include <io.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace ui {

// ------------------------------------------------------------------ colors
inline const std::string RESET = "\033[0m", BOLD = "\033[1m", DIM = "\033[2m";
inline const std::string RED = "\033[91m", GREEN = "\033[92m", YELLOW = "\033[93m", BLUE = "\033[94m";
inline const std::string MAGENTA = "\033[95m", CYAN = "\033[96m", WHITE = "\033[97m", GRAY = "\033[90m";
inline const std::string ORANGE = "\033[38;5;208m";

constexpr int W = 76;   // content width of boxes

using Rows = std::vector<std::vector<std::string>>;

// ------------------------------------------------------------------ string helpers
inline std::string c(const std::string& color, const std::string& t) { return color + t + RESET; }

inline std::string strip(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size();) {
        if (s[i] == '\033' && i + 1 < s.size() && s[i + 1] == '[') {
            i += 2;
            while (i < s.size() && s[i] != 'm') ++i;
            ++i;
        } else out += s[i++];
    }
    return out;
}

// visible length: ANSI codes removed, UTF-8 continuation bytes not counted
inline int vlen(const std::string& s) {
    int n = 0;
    for (unsigned char ch : strip(s)) if ((ch & 0xC0) != 0x80) ++n;
    return n;
}

inline std::string rep(const std::string& s, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) out += s;
    return out;
}

inline std::string pad(const std::string& s, int width) {
    int len = vlen(s);
    return len >= width ? s : s + std::string(width - len, ' ');
}

inline std::string center(const std::string& s, int width) {
    int len = vlen(s);
    if (len >= width) return s;
    int left = (width - len) / 2;
    return std::string(left, ' ') + s + std::string(width - len - left, ' ');
}

// UTF-8 safe truncate with ellipsis
inline std::string cut(const std::string& s, int maxChars) {
    if (vlen(s) <= maxChars) return s;
    std::string out;
    int n = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) {
            if (n == maxChars - 1) break;
            ++n;
        }
        out += s[i];
    }
    return out + "…";
}

inline std::string severity(const std::string& s) {
    if (s == "Low") return c(GREEN, s);
    if (s == "Medium") return c(YELLOW, s);
    if (s == "High") return c(ORANGE, s);
    if (s == "Critical") return c(RED + BOLD, s);
    return s;
}

inline std::string status(const std::string& s) {
    if (s == "Pending" || s == "Reported") return c(YELLOW, s);
    if (s == "In Progress" || s == "Active") return c(CYAN, s);
    if (s == "Processed" || s == "Completed" || s == "Available") return c(GREEN, s);
    if (s == "Busy") return c(RED, s);
    if (s == "Off Duty") return c(GRAY, s);
    return s;
}

inline std::string typeColor(const std::string& t) {
    if (t == "Flood") return c(BLUE, t);
    if (t == "Fire") return c(RED, t);
    if (t == "Earthquake") return c(ORANGE, t);
    if (t == "Accident") return c(MAGENTA, t);
    return t;
}

// ------------------------------------------------------------------ setup / basics
inline void init() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004 /*VT processing*/ | 0x0001);
    SetConsoleTitleA("SDMS - Smart Disaster Management System");
}

inline void clear() { std::cout << "\033[2J\033[3J\033[H" << std::flush; }
inline void sleepMs(int ms) { std::cout << std::flush; Sleep((DWORD)ms); }

// ------------------------------------------------------------------ output
inline void banner() {
    const char* rows[5] = {
        R"( ____   ____   __  __  ____  )",
        R"(/ ___| |  _ \ |  \/  |/ ___| )",
        R"(\___ \ | | | || |\/| |\___ \ )",
        R"( ___) || |_| || |  | | ___) |)",
        R"(|____/ |____/ |_|  |_||____/ )"};
    int shade[5] = {196, 202, 208, 214, 220};
    std::cout << "\n";
    for (int i = 0; i < 5; ++i)
        std::cout << center("\033[38;5;" + std::to_string(shade[i]) + "m" + BOLD + rows[i] + RESET, W + 4) << "\n";
    std::cout << center(c(WHITE + BOLD, "SMART DISASTER MANAGEMENT & EMERGENCY RESPONSE SYSTEM"), W + 4) << "\n";
    std::cout << center(c(GRAY, "C++  •  MySQL  •  Queue / LinkedList / Stack"), W + 4) << "\n\n";
}

inline void header(const std::string& title) {
    std::string up = title;
    for (auto& ch : up) ch = (char)std::toupper((unsigned char)ch);
    std::cout << "\n" << c(CYAN, "╔" + rep("═", W) + "╗") << "\n"
              << c(CYAN, "║") << center(c(BOLD + WHITE, up), W) << c(CYAN, "║") << "\n"
              << c(CYAN, "╚" + rep("═", W) + "╝") << "\n";
}

inline void subHeader(const std::string& title) {
    std::cout << "\n" << c(YELLOW + BOLD, " ▌" + title) << " " << c(GRAY, rep("─", std::max(2, W - vlen(title) - 2))) << "\n";
}

inline void success(const std::string& m) { std::cout << c(GREEN + BOLD, " ✔ ") << c(GREEN, m) << "\n"; }
inline void error(const std::string& m) { std::cout << c(RED + BOLD, " ✖ ") << c(RED, m) << "\n"; }
inline void warn(const std::string& m) { std::cout << c(YELLOW + BOLD, " ⚠ ") << c(YELLOW, m) << "\n"; }
inline void info(const std::string& m) { std::cout << c(CYAN + BOLD, " ℹ ") << m << "\n"; }

// key / value panel
inline void details(const std::string& title, const Rows& kv) {
    int kw = 0;
    for (auto& p : kv) kw = std::max(kw, vlen(p[0]));
    std::cout << c(MAGENTA, "  ┌─ ") << c(BOLD + WHITE, title) << c(MAGENTA, " " + rep("─", std::max(2, 50 - vlen(title)))) << "\n";
    for (auto& p : kv) std::cout << c(MAGENTA, "  │ ") << c(GRAY, pad(p[0], kw)) << "  " << p[1] << "\n";
    std::cout << c(MAGENTA, "  └" + rep("─", 54)) << "\n";
}

inline std::string tableRule(const char* l, const char* m, const char* r, const std::vector<int>& w) {
    std::string s = l;
    for (size_t i = 0; i < w.size(); ++i) s += rep("─", w[i] + 2) + (i + 1 == w.size() ? r : m);
    return c(CYAN, s);
}

inline void table(const std::vector<std::string>& headers, const Rows& rows) {
    size_t n = headers.size();
    std::vector<int> w(n);
    for (size_t i = 0; i < n; ++i) w[i] = vlen(headers[i]);
    for (auto& r : rows) for (size_t i = 0; i < n; ++i) w[i] = std::max(w[i], vlen(r[i]));

    std::cout << tableRule("┌", "┬", "┐", w) << "\n" << c(CYAN, "│");
    for (size_t i = 0; i < n; ++i) std::cout << " " << c(BOLD + WHITE, pad(headers[i], w[i])) << " " << c(CYAN, "│");
    std::cout << "\n" << tableRule("├", "┼", "┤", w) << "\n";
    if (rows.empty()) {
        int total = (int)n * 3 - 1;
        for (int x : w) total += x;
        std::cout << c(CYAN, "│") << center(c(GRAY, "(no records)"), total) << c(CYAN, "│") << "\n";
    }
    for (auto& r : rows) {
        std::cout << c(CYAN, "│");
        for (size_t i = 0; i < n; ++i) std::cout << " " << pad(r[i], w[i]) << " " << c(CYAN, "│");
        std::cout << "\n";
    }
    std::cout << tableRule("└", "┴", "┘", w) << "\n";
}

// row of statistic cards
inline void cards(const std::vector<std::string>& labels, const std::vector<std::string>& values,
                  const std::vector<std::string>& colors) {
    const int cw = 17;
    std::string top, val, lab, bot;
    for (size_t i = 0; i < labels.size(); ++i) {
        top += c(colors[i], "┏" + rep("━", cw) + "┓ ");
        val += c(colors[i], "┃") + center(c(colors[i] + BOLD, values[i]), cw) + c(colors[i], "┃ ");
        lab += c(colors[i], "┃") + center(c(WHITE, labels[i]), cw) + c(colors[i], "┃ ");
        bot += c(colors[i], "┗" + rep("━", cw) + "┛ ");
    }
    std::cout << " " << top << "\n " << val << "\n " << lab << "\n " << bot << "\n";
}

inline std::string bar(int value, int maxValue, int width, const std::string& color) {
    int filled = maxValue <= 0 ? 0 : (int)((double)value * width / maxValue + 0.5);
    if (value > 0 && filled == 0) filled = 1;
    return c(color, rep("█", filled)) + c(GRAY, rep("░", width - filled));
}

inline void loading(const std::string& text) {
    const int width = 24;
    for (int i = 0; i <= width; ++i) {
        std::cout << "\r " << c(CYAN, text) << " " << c(GREEN, rep("█", i)) << c(GRAY, rep("░", width - i)) << " "
                  << c(WHITE, std::to_string(i * 100 / width) + "%") << std::flush;
        sleepMs(18);
    }
    std::cout << "\n";
}

// ------------------------------------------------------------------ input
inline std::string ask(const std::string& prompt) {
    std::cout << c(CYAN + BOLD, " ▸ ") << prompt << c(GRAY, " : ") << WHITE << std::flush;
    std::string s;
    if (!std::getline(std::cin, s)) {
        std::cout << RESET << "\n";
        std::exit(0);
    }
    std::cout << RESET;
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

inline std::string askRequired(const std::string& prompt) {
    for (;;) {
        std::string s = ask(prompt);
        if (!s.empty()) return s;
        error("This field cannot be empty.");
    }
}

constexpr int MAXI = 1000000000;

inline int askInt(const std::string& prompt, int lo, int hi) {
    for (;;) {
        std::string s = ask(prompt);
        try {
            size_t pos = 0;
            long long v = std::stoll(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return (int)v;
        } catch (...) {}
        error("Please enter a number between " + std::to_string(lo) + " and " + (hi == MAXI ? "∞" : std::to_string(hi)) + ".");
    }
}

inline std::string askPhone(const std::string& prompt) {
    for (;;) {
        std::string s = askRequired(prompt);
        bool ok = s.size() >= 7 && s.size() <= 15;
        for (char ch : s) if (!std::isdigit((unsigned char)ch) && ch != '+' && ch != '-' && ch != ' ') ok = false;
        if (ok) return s;
        error("Enter a valid phone number (7-15 characters: digits, + and -).");
    }
}

// numbered choice, returns the selected option text
inline std::string askChoice(const std::string& prompt, const std::vector<std::string>& options) {
    std::string line = "   ";
    for (size_t i = 0; i < options.size(); ++i) line += c(CYAN + BOLD, "[" + std::to_string(i + 1) + "] ") + options[i] + "   ";
    std::cout << line << "\n";
    return options[askInt(prompt, 1, (int)options.size()) - 1];
}

inline bool confirm(const std::string& prompt) {
    for (;;) {
        std::string s = ask(prompt + c(GRAY, " (y/n)"));
        for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch);
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        error("Please answer y or n.");
    }
}

// password typed as ****
inline std::string askPassword(const std::string& prompt) {
    if (!_isatty(_fileno(stdin))) return ask(prompt);          // piped input: plain line read
    std::cout << c(CYAN + BOLD, " ▸ ") << prompt << c(GRAY, " : ") << WHITE << std::flush;
    std::string pw;
    for (;;) {
        int ch = _getch();
        if (ch == '\r' || ch == '\n') break;
        if (ch == 3) { std::cout << RESET << "\n"; std::exit(0); }
        if (ch == 8 || ch == 127) {
            if (!pw.empty()) { pw.pop_back(); std::cout << "\b \b" << std::flush; }
        } else if (ch >= 32) {
            pw += (char)ch;
            std::cout << '*' << std::flush;
        }
    }
    std::cout << RESET << "\n";
    return pw;
}

inline void pause() {
    std::cout << "\n";
    ask(c(GRAY, "Press ENTER to continue"));
}

// numbered menu, returns the chosen number (0 = back / exit)
inline int menu(const std::string& title, const std::string& zeroLabel, const std::vector<std::string>& items) {
    header(title);
    std::cout << "\n";
    for (size_t i = 0; i < items.size(); ++i)
        std::cout << "    " << c(CYAN + BOLD, pad("[" + std::to_string(i + 1) + "]", 5)) << c(WHITE, items[i]) << "\n";
    std::cout << "    " << c(RED + BOLD, pad("[0]", 5)) << c(GRAY, zeroLabel) << "\n\n";
    return askInt("Enter your choice", 0, (int)items.size());
}

}  // namespace ui
