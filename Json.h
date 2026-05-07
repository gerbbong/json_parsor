#pragma once
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <stdexcept>

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    using Array  = std::vector<JsonValue>;
    using Object = std::map<std::string, JsonValue>;

    JsonValue();
    JsonValue(bool v);
    JsonValue(int v);
    JsonValue(double v);
    JsonValue(const std::string& v);
    JsonValue(const char* v);
    JsonValue(Array v);
    JsonValue(Object v);

    Type type()     const;
    bool isNull()   const;
    bool isBool()   const;
    bool isNumber() const;
    bool isString() const;
    bool isArray()  const;
    bool isObject() const;

    bool               asBool()   const;
    double             asNumber() const;
    const std::string& asString() const;
    const Array&       asArray()  const;
    const Object&      asObject() const;

    // Object access
    JsonValue&       operator[](const std::string& key);
    const JsonValue& operator[](const std::string& key) const;
    void             set(const std::string& key, JsonValue val);
    bool             has(const std::string& key) const;

    // Array access
    JsonValue&       operator[](size_t i);
    const JsonValue& operator[](size_t i) const;
    void             push(JsonValue val);
    size_t           size() const;

    // indent < 0 → compact, indent >= 0 → pretty-print with that many spaces per level
    std::string serialize(int indent = -1) const;

private:
    Type m_type;
    std::variant<std::monostate, bool, double, std::string, Array, Object> m_val;

    std::string serializeImpl(int indent, int depth) const;
    static std::string escapeString(const std::string& s);
};

// Parse JSON from a string
JsonValue parseJson(const std::string& json);

// Save JSON to a file (pretty-printed by default)
void saveJson(const JsonValue& json, const std::string& path, int indent = 4);

// Load and parse JSON from a file
JsonValue loadJson(const std::string& path);
