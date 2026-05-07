#include "Json.h"
#include <fstream>
#include <sstream>
#include <cctype>
#include <iomanip>
#include <cstdio>

// ─── Constructors ────────────────────────────────────────────────────────────

JsonValue::JsonValue()                        : m_type(Type::Null)   {}
JsonValue::JsonValue(bool v)                  : m_type(Type::Bool),   m_val(v) {}
JsonValue::JsonValue(int v)                   : m_type(Type::Number), m_val(static_cast<double>(v)) {}
JsonValue::JsonValue(double v)                : m_type(Type::Number), m_val(v) {}
JsonValue::JsonValue(const std::string& v)    : m_type(Type::String), m_val(v) {}
JsonValue::JsonValue(const char* v)           : m_type(Type::String), m_val(std::string(v)) {}
JsonValue::JsonValue(Array v)                 : m_type(Type::Array),  m_val(std::move(v)) {}
JsonValue::JsonValue(Object v)                : m_type(Type::Object), m_val(std::move(v)) {}

// ─── Type checks ─────────────────────────────────────────────────────────────

JsonValue::Type JsonValue::type()     const { return m_type; }
bool JsonValue::isNull()   const { return m_type == Type::Null;   }
bool JsonValue::isBool()   const { return m_type == Type::Bool;   }
bool JsonValue::isNumber() const { return m_type == Type::Number; }
bool JsonValue::isString() const { return m_type == Type::String; }
bool JsonValue::isArray()  const { return m_type == Type::Array;  }
bool JsonValue::isObject() const { return m_type == Type::Object; }

// ─── Value getters ────────────────────────────────────────────────────────────

bool JsonValue::asBool() const {
    if (m_type != Type::Bool) throw std::runtime_error("JsonValue is not a bool");
    return std::get<bool>(m_val);
}
double JsonValue::asNumber() const {
    if (m_type != Type::Number) throw std::runtime_error("JsonValue is not a number");
    return std::get<double>(m_val);
}
const std::string& JsonValue::asString() const {
    if (m_type != Type::String) throw std::runtime_error("JsonValue is not a string");
    return std::get<std::string>(m_val);
}
const JsonValue::Array& JsonValue::asArray() const {
    if (m_type != Type::Array) throw std::runtime_error("JsonValue is not an array");
    return std::get<Array>(m_val);
}
const JsonValue::Object& JsonValue::asObject() const {
    if (m_type != Type::Object) throw std::runtime_error("JsonValue is not an object");
    return std::get<Object>(m_val);
}

// ─── Object operations ────────────────────────────────────────────────────────

JsonValue& JsonValue::operator[](const std::string& key) {
    if (m_type != Type::Object) throw std::runtime_error("JsonValue is not an object");
    return std::get<Object>(m_val)[key];
}
const JsonValue& JsonValue::operator[](const std::string& key) const {
    if (m_type != Type::Object) throw std::runtime_error("JsonValue is not an object");
    const auto& obj = std::get<Object>(m_val);
    auto it = obj.find(key);
    if (it == obj.end()) throw std::runtime_error("Key not found: " + key);
    return it->second;
}
void JsonValue::set(const std::string& key, JsonValue val) {
    if (m_type != Type::Object) throw std::runtime_error("JsonValue is not an object");
    std::get<Object>(m_val)[key] = std::move(val);
}
bool JsonValue::has(const std::string& key) const {
    if (m_type != Type::Object) return false;
    const auto& obj = std::get<Object>(m_val);
    return obj.find(key) != obj.end();
}

// ─── Array operations ─────────────────────────────────────────────────────────

JsonValue& JsonValue::operator[](size_t i) {
    if (m_type != Type::Array) throw std::runtime_error("JsonValue is not an array");
    return std::get<Array>(m_val)[i];
}
const JsonValue& JsonValue::operator[](size_t i) const {
    if (m_type != Type::Array) throw std::runtime_error("JsonValue is not an array");
    return std::get<Array>(m_val)[i];
}
void JsonValue::push(JsonValue val) {
    if (m_type != Type::Array) throw std::runtime_error("JsonValue is not an array");
    std::get<Array>(m_val).push_back(std::move(val));
}
size_t JsonValue::size() const {
    if (m_type == Type::Array)  return std::get<Array>(m_val).size();
    if (m_type == Type::Object) return std::get<Object>(m_val).size();
    return 0;
}

// ─── Serialization ────────────────────────────────────────────────────────────

std::string JsonValue::escapeString(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    out += '"';
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    out += '"';
    return out;
}

std::string JsonValue::serializeImpl(int indent, int depth) const {
    const bool pretty = (indent >= 0);
    auto newline  = [&]() -> std::string { return pretty ? "\n" : ""; };
    auto pad      = [&](int d) -> std::string { return pretty ? std::string(indent * d, ' ') : ""; };
    auto colon    = [&]() -> std::string { return pretty ? ": " : ":"; };

    switch (m_type) {
    case Type::Null:   return "null";
    case Type::Bool:   return std::get<bool>(m_val) ? "true" : "false";
    case Type::Number: {
        double d = std::get<double>(m_val);
        if (d == static_cast<long long>(d)) {
            return std::to_string(static_cast<long long>(d));
        }
        std::ostringstream oss;
        oss << std::setprecision(15) << d;
        return oss.str();
    }
    case Type::String:
        return escapeString(std::get<std::string>(m_val));

    case Type::Array: {
        const auto& arr = std::get<Array>(m_val);
        if (arr.empty()) return "[]";
        std::string out = "[";
        out += newline();
        for (size_t i = 0; i < arr.size(); ++i) {
            out += pad(depth + 1);
            out += arr[i].serializeImpl(indent, depth + 1);
            if (i + 1 < arr.size()) out += ",";
            out += newline();
        }
        out += pad(depth);
        out += "]";
        return out;
    }
    case Type::Object: {
        const auto& obj = std::get<Object>(m_val);
        if (obj.empty()) return "{}";
        std::string out = "{";
        out += newline();
        size_t i = 0;
        for (const auto& [k, v] : obj) {
            out += pad(depth + 1);
            out += escapeString(k);
            out += colon();
            out += v.serializeImpl(indent, depth + 1);
            if (i + 1 < obj.size()) out += ",";
            out += newline();
            ++i;
        }
        out += pad(depth);
        out += "}";
        return out;
    }
    }
    return "null";
}

std::string JsonValue::serialize(int indent) const {
    return serializeImpl(indent, 0);
}

// ─── Parser ───────────────────────────────────────────────────────────────────

class JsonParser {
public:
    explicit JsonParser(const std::string& json) : m_json(json), m_pos(0) {}

    JsonValue parse() {
        skipWs();
        JsonValue v = parseValue();
        skipWs();
        if (m_pos != m_json.size())
            throw std::runtime_error("Unexpected trailing characters at position " + std::to_string(m_pos));
        return v;
    }

private:
    const std::string& m_json;
    size_t             m_pos;

    char peek() const {
        return m_pos < m_json.size() ? m_json[m_pos] : '\0';
    }
    char advance() {
        if (m_pos >= m_json.size()) throw std::runtime_error("Unexpected end of JSON input");
        return m_json[m_pos++];
    }
    void expect(char c) {
        char got = advance();
        if (got != c)
            throw std::runtime_error(std::string("Expected '") + c + "' but got '" + got + "' at position " + std::to_string(m_pos - 1));
    }
    void skipWs() {
        while (m_pos < m_json.size() && std::isspace((unsigned char)m_json[m_pos]))
            ++m_pos;
    }

    JsonValue parseValue() {
        skipWs();
        char c = peek();
        if (c == 'n') return parseNull();
        if (c == 't' || c == 'f') return parseBool();
        if (c == '"') return parseString();
        if (c == '[') return parseArray();
        if (c == '{') return parseObject();
        if (c == '-' || std::isdigit((unsigned char)c)) return parseNumber();
        throw std::runtime_error(std::string("Unexpected character '") + c + "' at position " + std::to_string(m_pos));
    }

    JsonValue parseNull() {
        if (m_json.substr(m_pos, 4) != "null")
            throw std::runtime_error("Invalid literal at position " + std::to_string(m_pos));
        m_pos += 4;
        return JsonValue();
    }

    JsonValue parseBool() {
        if (m_json.substr(m_pos, 4) == "true")  { m_pos += 4; return JsonValue(true);  }
        if (m_json.substr(m_pos, 5) == "false") { m_pos += 5; return JsonValue(false); }
        throw std::runtime_error("Invalid literal at position " + std::to_string(m_pos));
    }

    JsonValue parseNumber() {
        size_t start = m_pos;
        if (peek() == '-') ++m_pos;
        if (!std::isdigit((unsigned char)peek()))
            throw std::runtime_error("Invalid number at position " + std::to_string(m_pos));
        while (std::isdigit((unsigned char)peek())) ++m_pos;
        if (peek() == '.') {
            ++m_pos;
            if (!std::isdigit((unsigned char)peek()))
                throw std::runtime_error("Invalid decimal at position " + std::to_string(m_pos));
            while (std::isdigit((unsigned char)peek())) ++m_pos;
        }
        if (peek() == 'e' || peek() == 'E') {
            ++m_pos;
            if (peek() == '+' || peek() == '-') ++m_pos;
            if (!std::isdigit((unsigned char)peek()))
                throw std::runtime_error("Invalid exponent at position " + std::to_string(m_pos));
            while (std::isdigit((unsigned char)peek())) ++m_pos;
        }
        return JsonValue(std::stod(m_json.substr(start, m_pos - start)));
    }

    std::string parseStringLiteral() {
        expect('"');
        std::string out;
        while (true) {
            char c = advance();
            if (c == '"') break;
            if (c != '\\') { out += c; continue; }

            char esc = advance();
            switch (esc) {
            case '"':  out += '"';  break;
            case '\\': out += '\\'; break;
            case '/':  out += '/';  break;
            case 'n':  out += '\n'; break;
            case 'r':  out += '\r'; break;
            case 't':  out += '\t'; break;
            case 'b':  out += '\b'; break;
            case 'f':  out += '\f'; break;
            case 'u': {
                std::string hex;
                for (int i = 0; i < 4; ++i) {
                    char h = advance();
                    if (!std::isxdigit((unsigned char)h))
                        throw std::runtime_error("Invalid unicode escape sequence");
                    hex += h;
                }
                unsigned cp = std::stoul(hex, nullptr, 16);
                if (cp < 0x80) {
                    out += static_cast<char>(cp);
                } else if (cp < 0x800) {
                    out += static_cast<char>(0xC0 | (cp >> 6));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                } else {
                    out += static_cast<char>(0xE0 | (cp >> 12));
                    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                }
                break;
            }
            default:
                throw std::runtime_error(std::string("Invalid escape character: \\") + esc);
            }
        }
        return out;
    }

    JsonValue parseString() {
        return JsonValue(parseStringLiteral());
    }

    JsonValue parseArray() {
        expect('[');
        skipWs();
        JsonValue::Array arr;
        if (peek() == ']') { ++m_pos; return JsonValue(std::move(arr)); }
        while (true) {
            arr.push_back(parseValue());
            skipWs();
            char c = peek();
            if (c == ']') { ++m_pos; break; }
            if (c != ',') throw std::runtime_error("Expected ',' or ']' in array at position " + std::to_string(m_pos));
            ++m_pos;
            skipWs();
        }
        return JsonValue(std::move(arr));
    }

    JsonValue parseObject() {
        expect('{');
        skipWs();
        JsonValue::Object obj;
        if (peek() == '}') { ++m_pos; return JsonValue(std::move(obj)); }
        while (true) {
            skipWs();
            std::string key = parseStringLiteral();
            skipWs();
            expect(':');
            obj[key] = parseValue();
            skipWs();
            char c = peek();
            if (c == '}') { ++m_pos; break; }
            if (c != ',') throw std::runtime_error("Expected ',' or '}' in object at position " + std::to_string(m_pos));
            ++m_pos;
        }
        return JsonValue(std::move(obj));
    }
};

// ─── Public API ───────────────────────────────────────────────────────────────

JsonValue parseJson(const std::string& json) {
    return JsonParser(json).parse();
}

void saveJson(const JsonValue& json, const std::string& path, int indent) {
    std::ofstream f(path);
    if (!f.is_open()) throw std::runtime_error("Cannot open file for writing: " + path);
    f << json.serialize(indent);
    if (!f) throw std::runtime_error("Write failed: " + path);
}

JsonValue loadJson(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) throw std::runtime_error("Cannot open file for reading: " + path);
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    return parseJson(content);
}
