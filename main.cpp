#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <regex>
#include <windows.h>

using namespace std;

// STRUCTS & CLASSES
class RegexAndColor {
public:
    regex lexemeRegex;
    string hexColor;
    WORD ansiColor;
    string lexemeName;

    RegexAndColor(const string& regexPattern, const string& hexColor, WORD ansiColor, const string& name)
        : lexemeRegex(regexPattern), hexColor(hexColor), ansiColor(ansiColor), lexemeName(name) {
    }
};

struct ColoredWord {
    RegexAndColor col;
    int start;
    int end;
};

// PATTERNS
vector<RegexAndColor> getPatterns() {
    return {
        // 1. Коментарі та рядки (мають найвищий пріоритет)
        RegexAndColor(R"(\/\*[\s\S]*?\*\/)", "#0000FF", 9, "Multiline Comment"),
        RegexAndColor(R"(\/\/.*)", "#0000FF", 9, "Single Line Comment"),
        RegexAndColor(R"("((\\")|[^"])*")", "#FF0000", 12, "String"),
        RegexAndColor(R"('([^'\\]|\\.)')", "#FF0000", 12, "Char"),
        RegexAndColor(R"(\\\([^\)]*\))", "#FFFFFF", 15, "String Interpolation"),

        // 2. Ключові слова, типи та спеціальні функції
        RegexAndColor(R"(\b(Int|Float|String|Char|Bool|Double|Void|Any|Optional)\b)", "#FFFF00", 14, "Data Type"),
        RegexAndColor(R"(\b(let|var|func|if|else|for|while|return|switch|case|break|continue|default|do|try|catch|class|struct|enum|protocol|extension|self|super|nil|true|false)\b)", "#AA00FF", 13, "Keyword"),
        RegexAndColor(R"(\bprint\b)", "#FFFFFF", 15, "Print"),
        RegexAndColor(R"(\breadLine\b)", "#FFFFFF", 15, "ReadLine"),

        // 3. Числа
        RegexAndColor(R"(\b\d*\.\d+([eE][-+]?\d+)?\b)", "#00FF00", 10, "Float"),
        RegexAndColor(R"(0x[0-9A-Fa-f]+)", "#00FF00", 10, "Hex Number"),
        RegexAndColor(R"(0b[01]+)", "#00FF00", 10, "Binary Number"),
        RegexAndColor(R"(\b\d+\b)", "#00FF00", 10, "Integer"),

        // 4. Оператори та роздільники
        RegexAndColor(R"([+\-*/=<>!%]+|(\+\+|--|==|!=|<=|>=|&&|\|\|))", "#FF8000", 12, "Operator"),
        RegexAndColor(R"([\(\)\{\}\;\[\]\.,:])", "#FF8000", 12, "Delimiter"),
        RegexAndColor(R"(\?|:)", "#FF8000", 12, "Ternary Operator"),

        // 5. Ідентифікатори (загальне правило, йде після специфічних)
        RegexAndColor(R"(\b[a-zA-Z_][a-zA-Z0-9_]*\b)", "#FF69B4", 13, "Identifier"),

        // 6. Пробіли
        RegexAndColor(R"([\t\n\r]+)", "#808080", 8, "Whitespace"),

        // 7. Помилки (завжди в самому кінці)
        RegexAndColor(R"(.)", "#FF0000", 12, "Error")
    };
}

// FILE OPERATIONS
string readFile(const string& fileName) {
    ifstream file(fileName);
    if (file.is_open()) {
        string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        return content;
    }
    cerr << " Failed to open file: " << fileName << endl;
    return "";
}

// LEXICAL ANALYSIS
vector<int> analyzeText(const string& source) {
    vector<int> tokenIndex(source.length(), -1);
    auto patterns = getPatterns();
    for (int p = 0; p < patterns.size(); p++) {
        sregex_iterator it(source.begin(), source.end(), patterns[p].lexemeRegex);
        sregex_iterator end;
        while (it != end) {
            for (size_t i = it->position(); i < it->position() + it->length(); i++) {
                if (tokenIndex[i] == -1)
                    tokenIndex[i] = p;
            }
            ++it;
        }
    }
    return tokenIndex;
}

vector<ColoredWord> segmentText(const string& source) {
    auto tokenIndex = analyzeText(source);
    auto patterns = getPatterns();
    vector<ColoredWord> segments;
    if (tokenIndex.empty()) return segments;

    int start = 0;
    while (start < tokenIndex.size()) {
        int currentIndex = tokenIndex[start] == -1 ? patterns.size() - 1 : tokenIndex[start];
        int end = start;
        while (end < tokenIndex.size() && (tokenIndex[end] == -1 ? patterns.size() - 1 : tokenIndex[end]) == currentIndex) {
            end++;
        }
        segments.push_back(ColoredWord{ patterns[currentIndex], start, end - 1 });
        start = end;
    }
    return segments;
}

// OUTPUT
void printColored(const string& source) {
    auto segments = segmentText(source);
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    for (auto& seg : segments) {
        SetConsoleTextAttribute(hConsole, seg.col.ansiColor);
        cout << source.substr(seg.start, seg.end - seg.start + 1);
    }
    SetConsoleTextAttribute(hConsole, 7); // Повертаємо стандартний колір
}

void exportHTML(const string& source, const string& fileName) {
    auto segments = segmentText(source);
    ofstream out(fileName);
    out << "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Lexical Highlighting</title>"
        "<style>body{background:#282923;color:white;font-family:monospace;white-space:pre-wrap;}</style>"
        "</head><body>";
    for (auto& seg : segments) {
        string text = source.substr(seg.start, seg.end - seg.start + 1);
        // Проста заміна спецсимволів HTML для коректного відображення
        string safeText;
        for (char c : text) {
            switch (c) {
            case '&': safeText += "&amp;"; break;
            case '<': safeText += "&lt;"; break;
            case '>': safeText += "&gt;"; break;
            default: safeText += c; break;
            }
        }
        out << "<span style='color:" << seg.col.hexColor << ";'>" << safeText << "</span>";
    }
    out << "</body></html>";
    out.close();
}

void printLegend() {
    auto patterns = getPatterns();
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    cout << "--- Lexeme Types Legend ---" << endl;
    for (auto& p : patterns) {
        SetConsoleTextAttribute(hConsole, p.ansiColor);
        cout << p.lexemeName << " (" << p.hexColor << ")" << endl;
    }
    SetConsoleTextAttribute(hConsole, 7);
}

// MAIN
int main() {
    SetConsoleOutputCP(CP_UTF8);
    string inputFile = "C:\\Users\\misha\\OneDrive\\Робочий стіл\\lab2sp\\input.txt";
    string outputFile = "C:\\Users\\misha\\OneDrive\\Робочий стіл\\lab2sp\\output.html";

    printLegend();
    cout << "\n--- ANALYSIS RESULT ---\n\n";

    string code = readFile(inputFile);
    if (!code.empty()) {
        exportHTML(code, outputFile);
        printColored(code);
    }

    return 0;
}