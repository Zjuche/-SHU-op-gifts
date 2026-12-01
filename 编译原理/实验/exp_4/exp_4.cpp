#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>
#include <map>
#include <sstream>
#include <iomanip>

using namespace std;

// 单词类型枚举
enum TokenType {
    IDENT,      // 标识符
    NUMBER,     // 数字
    PLUS,       // +
    MINUS,      // -
    TIMES,      // *
    DIVIDE,     // /
    LPAREN,     // (
    RPAREN,     // )
    ERROR,      // 错误
    END         // 结束
};

// 单词结构
struct Token {
    TokenType type;
    string lexeme;
    int value;  // 如果是数字，存储数值
    int line;   // 行号（用于错误报告）
    
    Token(TokenType t = ERROR, const string& l = "", int v = 0, int ln = 0)
        : type(t), lexeme(l), value(v), line(ln) {}
};

// 词法分析器
class Lexer {
private:
    string source;
    size_t pos;
    int currentLine;
    
    char peek() {
        if (pos >= source.length()) return '\0';
        return source[pos];
    }
    
    char getChar() {
        if (pos >= source.length()) return '\0';
        return source[pos++];
    }
    
    void skipWhitespace() {
        while (isspace(peek())) {
            if (peek() == '\n') currentLine++;
            getChar();
        }
    }
    
    Token readNumber() {
        string numStr;
        while (isdigit(peek())) {
            numStr += getChar();
        }
        int value = stoi(numStr);
        return Token(NUMBER, numStr, value, currentLine);
    }
    
    Token readIdentifier() {
        string idStr;
        while (isalnum(peek())) {
            idStr += tolower(getChar());  // 不区分大小写，转小写
        }
        return Token(IDENT, idStr, 0, currentLine);
    }
    
public:
    Lexer(const string& src) : source(src), pos(0), currentLine(1) {}
    
    Token getNextToken() {
        skipWhitespace();
        
        if (pos >= source.length()) {
            return Token(END, "EOF", 0, currentLine);
        }
        
        char ch = getChar();
        
        // 数字
        if (isdigit(ch)) {
            string numStr(1, ch);
            while (isdigit(peek())) {
                numStr += getChar();
            }
            return Token(NUMBER, numStr, stoi(numStr), currentLine);
        }
        
        // 标识符（字母开头）
        if (isalpha(ch)) {
            string idStr(1, tolower(ch));
            while (isalnum(peek())) {
                idStr += tolower(getChar());
            }
            return Token(IDENT, idStr, 0, currentLine);
        }
        
        // 运算符和括号
        switch (ch) {
            case '+': return Token(PLUS, "+", 0, currentLine);
            case '-': return Token(MINUS, "-", 0, currentLine);
            case '*': return Token(TIMES, "*", 0, currentLine);
            case '/': return Token(DIVIDE, "/", 0, currentLine);
            case '(': return Token(LPAREN, "(", 0, currentLine);
            case ')': return Token(RPAREN, ")", 0, currentLine);
            default:
                return Token(ERROR, string(1, ch), 0, currentLine);
        }
    }
    
    int getLine() const { return currentLine; }
};

// 语义分析器（表达式求值）
class Evaluator {
private:
    map<string, int> symbolTable;  // 存储变量值
    
public:
    Evaluator() {
        // 预设变量值用于测试
        symbolTable["a"] = 10;
        symbolTable["b"] = 5;
        symbolTable["c"] = 2;
        symbolTable["d"] = 3;
        symbolTable["x"] = 6;
        symbolTable["y"] = 4;
        symbolTable["z"] = 8;
    }
    
    int getVariable(const string& name) {
        if (symbolTable.find(name) != symbolTable.end()) {
            return symbolTable[name];
        }
        // 对于未定义的变量，假定为0
        return 0;
    }
};

// 递归下降语法分析器 + 语义计算
class Parser {
private:
    vector<Token> tokens;
    size_t currentPos;
    Evaluator& evaluator;
    bool syntaxError;
    string errorMessage;
    
    Token currentToken() {
        if (currentPos >= tokens.size()) {
            return Token(END, "EOF");
        }
        return tokens[currentPos];
    }
    
    void advance() {
        if (currentPos < tokens.size()) {
            currentPos++;
        }
    }
    
    void match(TokenType expected) {
        if (currentToken().type == expected) {
            advance();
        } else {
            syntaxError = true;
            stringstream ss;
            ss << "期望 ";
            switch (expected) {
                case PLUS: ss << "'+'"; break;
                case MINUS: ss << "'-'"; break;
                case TIMES: ss << "'*'"; break;
                case DIVIDE: ss << "'/'"; break;
                case LPAREN: ss << "'('"; break;
                case RPAREN: ss << "')'"; break;
                case NUMBER: ss << "数字"; break;
                case IDENT: ss << "标识符"; break;
                default: ss << "其他";
            }
            ss << "，但遇到 ";
            if (currentToken().type == ERROR) {
                ss << "非法字符 '" << currentToken().lexeme << "'";
            } else if (currentToken().type == END) {
                ss << "文件结束";
            } else {
                ss << "'" << currentToken().lexeme << "'";
            }
            errorMessage = ss.str();
        }
    }
    
    // 表达式 ::= [+|-] 项 { (+|-) 项 }
    int parseExpression() {
        int value = 0;
        bool first = true;
        
        // 处理开头的正负号
        if (currentToken().type == PLUS || currentToken().type == MINUS) {
            if (currentToken().type == MINUS) {
                value = -parseTerm();
            } else {
                value = parseTerm();
            }
            advance();
            first = false;
        }
        
        if (first) {
            value = parseTerm();
        }
        
        // 处理后续的加法运算符
        while (currentToken().type == PLUS || currentToken().type == MINUS) {
            Token op = currentToken();
            advance();
            int termValue = parseTerm();
            
            if (op.type == PLUS) {
                value += termValue;
            } else {
                value -= termValue;
            }
        }
        
        return value;
    }
    
    // 项 ::= 因子 { (*|/) 因子 }
    int parseTerm() {
        int value = parseFactor();
        
        while (currentToken().type == TIMES || currentToken().type == DIVIDE) {
            Token op = currentToken();
            advance();
            int factorValue = parseFactor();
            
            if (op.type == TIMES) {
                value *= factorValue;
            } else {
                if (factorValue == 0) {
                    syntaxError = true;
                    errorMessage = "错误：除数为零";
                    return 0;
                }
                value /= factorValue;
            }
        }
        
        return value;
    }
    
    // 因子 ::= 标识符 | 数字 | '(' 表达式 ')'
    int parseFactor() {
        int value = 0;
        
        if (currentToken().type == IDENT) {
            string varName = currentToken().lexeme;
            value = evaluator.getVariable(varName);
            advance();
        } else if (currentToken().type == NUMBER) {
            value = currentToken().value;
            advance();
        } else if (currentToken().type == LPAREN) {
            advance();  // 跳过 '('
            value = parseExpression();
            match(RPAREN);
            if (syntaxError) return 0;
        } else {
            syntaxError = true;
            stringstream ss;
            ss << "期望标识符、数字或 '('，但遇到 ";
            if (currentToken().type == ERROR) {
                ss << "非法字符 '" << currentToken().lexeme << "'";
            } else if (currentToken().type == END) {
                ss << "文件结束";
            } else {
                ss << "'" << currentToken().lexeme << "'";
            }
            errorMessage = ss.str();
            return 0;
        }
        
        return value;
    }
    
public:
    Parser(const vector<Token>& tok, Evaluator& eval) 
        : tokens(tok), currentPos(0), evaluator(eval), syntaxError(false) {}
    
    // 开始解析并计算
    int parse() {
        syntaxError = false;
        
        int result = parseExpression();
        
        // 检查是否还有未处理的token
        if (!syntaxError && currentToken().type != END) {
            syntaxError = true;
            stringstream ss;
            ss << "表达式结束后的多余内容 '" << currentToken().lexeme << "'";
            errorMessage = ss.str();
        }
        
        if (syntaxError) {
            return 0;
        }
        
        return result;
    }
    
    bool hasError() const { return syntaxError; }
    string getErrorMessage() const { return errorMessage; }
};

// 从文件读取表达式字符串
string readExpressionFromFile(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        return "";
    }
    
    string line, expression;
    while (getline(file, line)) {
        expression += line;
    }
    
    file.close();
    return expression;
}

// 将表达式转换为单词序列
vector<Token> tokenizeExpression(const string& expression) {
    vector<Token> tokens;
    Lexer lexer(expression);
    
    Token tok;
    do {
        tok = lexer.getNextToken();
        if (tok.type != END && tok.type != ERROR) {
            tokens.push_back(tok);
        } else if (tok.type == ERROR) {
            // 如果遇到错误字符，仍然添加到单词序列中
            tokens.push_back(tok);
        }
    } while (tok.type != END);
    
    return tokens;
}

// 输出单词序列
void printTokenSequence(const vector<Token>& tokens) {
    for (const auto& tok : tokens) {
        switch (tok.type) {
            case LPAREN: cout << "(lparen,() "; break;
            case RPAREN: cout << "(rparen,)) "; break;
            case IDENT: cout << "(ident," << tok.lexeme << ") "; break;
            case NUMBER: cout << "(number," << tok.value << ") "; break;
            case PLUS: cout << "(plus,+) "; break;
            case MINUS: cout << "(minus,-) "; break;
            case TIMES: cout << "(times,*) "; break;
            case DIVIDE: cout << "(divide,/) "; break;
            case ERROR: cout << "(error," << tok.lexeme << ") "; break;
            default: break;
        }
    }
    cout << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "    编译原理实验三+四：语法+语义分析" << endl;
    cout << "========================================" << endl;
    cout << endl;
    
    // 测试文件列表
    for (int i = 1; i <= 10; i++) {
        string filename = "input" + to_string(i) + ".txt";
        
        cout << "【测试 " << i << "】" << endl;
        cout << "输入文件: " << filename << endl;
        
        // 读取表达式
        string expression = readExpressionFromFile(filename);
        
        if (expression.empty()) {
            cout << "错误: 无法打开文件 " << filename << " 或文件为空！" << endl;
            cout << "========================================" << endl;
            cout << endl;
            continue;
        }
        
        cout << "表达式: " << expression << endl;
        cout << "----------------------------------------" << endl;
        
        // 词法分析：转换为单词序列
        vector<Token> tokens = tokenizeExpression(expression);
        
        cout << "单词序列: ";
        printTokenSequence(tokens);
        
        // 检查是否有非法字符
        bool hasInvalidChar = false;
        for (const auto& tok : tokens) {
            if (tok.type == ERROR) {
                hasInvalidChar = true;
                break;
            }
        }
        
        if (hasInvalidChar) {
            cout << endl;
            cout << "✗ 语法错误: 表达式中包含非法字符！" << endl;
            cout << "========================================" << endl;
            cout << endl;
            continue;
        }
        
        // 语法分析 + 语义计算
        Evaluator evaluator;
        Parser parser(tokens, evaluator);
        int result = parser.parse();
        
        cout << endl;
        if (!parser.hasError()) {
            cout << "✓ 语法正确！" << endl;
            cout << "语义计算结果: " << result << endl;
        } else {
            cout << "✗ 语法错误: " << parser.getErrorMessage() << endl;
        }
        
        cout << "========================================" << endl;
        cout << endl;
    }
    
    return 0;
}