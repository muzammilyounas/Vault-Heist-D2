#include "../core/Algo.h"
#include "../core/Box.h"
#include "Json.h"
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace {
struct Parser {
    const std::string& s;
    size_t i = 0;
    int line = 1;

    explicit Parser(const std::string& t) : s(t) {}

    [[noreturn]] void error(const std::string& m) {
        throw std::runtime_error("JSON error at line " + std::to_string(line) + ": " + m);
    }
    void ws() {
        while (i < s.size()) {
            char c = s[i];
            if (c == '\n') { ++line; ++i; }
            else if (c == ' ' || c == '\t' || c == '\r') ++i;
            else if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') {   // allow // comments
                while (i < s.size() && s[i] != '\n') ++i;
            } else break;
        }
    }
    char peek() { ws(); return i < s.size() ? s[i] : '\0'; }
    void expect(char c) {
        if (peek() != c) error(std::string("expected '") + c + "'");
        ++i;
    }

    Json value() {
        char c = peek();
        if (c == '{') return object();
        if (c == '[') return array();
        if (c == '"') { Json j; j.type = Json::Type::String; j.str = string(); return j; }
        if (c == '-' || (c >= '0' && c <= '9')) return number();
        if (s.compare(i, 4, "true") == 0) { i += 4; Json j; j.type = Json::Type::Bool; j.b = true; return j; }
        if (s.compare(i, 5, "false") == 0) { i += 5; Json j; j.type = Json::Type::Bool; return j; }
        if (s.compare(i, 4, "null") == 0) { i += 4; return Json(); }
        error("unexpected character");
    }
    Json object() {
        Json j;
        j.type = Json::Type::Object;
        expect('{');
        if (peek() == '}') { ++i; return j; }
        while (true) {
            if (peek() != '"') error("expected key");
            std::string k = string();
            expect(':');
            j.obj.push_back({k, value()});
            char c = peek();
            if (c == ',') { ++i; continue; }
            if (c == '}') { ++i; return j; }
            error("expected ',' or '}'");
        }
    }
    Json array() {
        Json j;
        j.type = Json::Type::Array;
        expect('[');
        if (peek() == ']') { ++i; return j; }
        while (true) {
            j.arr.push_back(value());
            char c = peek();
            if (c == ',') { ++i; continue; }
            if (c == ']') { ++i; return j; }
            error("expected ',' or ']'");
        }
    }
    std::string string() {
        expect('"');
        std::string out;
        while (i < s.size() && s[i] != '"') {
            char c = s[i++];
            if (c == '\\' && i < s.size()) {
                char e = s[i++];
                switch (e) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    default: out += e;
                }
            } else {
                if (c == '\n') ++line;
                out += c;
            }
        }
        if (i >= s.size()) error("unterminated string");
        ++i;
        return out;
    }
    Json number() {
        size_t start = i;
        if (s[i] == '-') ++i;
        while (i < s.size() && (isdigit((unsigned char)s[i]) || s[i] == '.' || s[i] == 'e' || s[i] == 'E' ||
                                s[i] == '+' || s[i] == '-'))
            ++i;
        Json j;
        j.type = Json::Type::Number;
        j.num = std::strtod(s.substr(start, i - start).c_str(), nullptr);
        return j;
    }
};
} // namespace

Json Json::parse(const std::string& text) {
    Parser p(text);
    Json j = p.value();
    if (p.peek() != '\0') p.error("trailing characters");
    return j;
}

Json Json::parseFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::string text, line;
    while (std::getline(f, line)) text += line + "\n";     // read the whole file
    try {
        return parse(text);
    } catch (const std::runtime_error& e) {
        throw std::runtime_error(path + ": " + e.what());
    }
}

bool Json::has(const std::string& key) const {
    for (auto& kv : obj) if (kv.first == key) return true;
    return false;
}

Json Json::operator[](const std::string& key) const {
    for (auto& kv : obj) if (kv.first == key) return kv.second;
    return Json();                       // missing key -> Null value (no static object)
}

List<int> Json::asIntList() const {
    List<int> v;
    for (auto& x : arr) v.push_back(x.asInt());
    return v;
}

List<std::string> Json::asStringList() const {
    List<std::string> v;
    for (auto& x : arr) v.push_back(x.asString());
    return v;
}
