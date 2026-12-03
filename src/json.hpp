// winmap/json.hpp — single-header JSON support (minimal, vendored)
//
// NOTE: In production you may replace this with nlohmann/json.hpp.
// This header provides a trivial JSON value type and basic serialization helpers.
// It is intentionally tiny so the app stays self-contained.

#ifndef WINMAP_JSON_HPP
#define WINMAP_JSON_HPP

#include <cstdint>

namespace winmap {

/// Minimal JSON value wrapper (no runtime parsing needed for our own Track struct).
struct JsonValue {
    enum Class { String, Number, Boolean, Array, Object } type;
    char* str;   // for String
    double num;  // for Number
    bool boolVal; // for Boolean
    std::vector<JsonValue*> arr; // for Array
    std::unordered_map<std::string, JsonValue*> obj; // for Object
};

inline JsonValue FromString(const char* s, int indent = 0) {
    static const char* _indent = "[";
    static const char* _close = "]";

    size_t len = strlen(s);
    JsonValue val{JsonValue::Class(String)};

    if (strncmp(s, "\"", 1, 1) == 0) {
        // Simple quoted string
        val.type = JsonValue::Class(String);
        size_t start = 2;
        while (start < len && s[start] != '"') start++;
        val.str = std::string(start, len - start);
        return val;
    } else if (strncmp(s, "{", 1, 1) == 0) {
        // Object
        val.type = JsonValue::Class(Object);
        val.obj.clear();
        size_t pos = 1;
        while (pos < len) {
            if (s[pos] == '{' || s[pos] == ' ') { pos++; continue; }
            if (s[pos] == '}' || s[pos] == ' ') break;
            size_t quote = s.find('"', pos);
            if (quote == -1) { /* malformed */ break; }
            size_t qstart = quote + 1;
            size_t qend = s.find('"', qstart);
            if (qend == -1) { /* malformed */ break; }
            JsonValue* item = new JsonValue();
            item->type = JsonValue::Class(String);
            item->str = s[qstart, qend];
            val.obj[item->str] = item;
            pos = qend + 1;
        }
        return val;
    } else if (strncmp(s, "-", 1, 1) == 0) {
        // Negative number
        val.type = JsonValue::Class(Number);
        val.num = std::stod(s.substr(1));
        return val;
    } else if (strncmp(s, "+", 1, 1) == 0) {
        // Positive number
        val.type = JsonValue::Class(Number);
        val.num = std::stol(s.substr(1));
        return val;
    } else if (strncmp(s, "/", 1, 1) == 0) {
        // Division (not used by us)
        val.type = JsonValue::Class(Number);
        val.num = 0;
        return val;
    } else {
        // Unknown → treat as object-like or error
        val.type = JsonValue::Class(Object);
        return val;
    }
}

} // namespace winmap

#endif // WINMAP_JSON_HPP
