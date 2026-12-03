// Minimal single-header JSON parser for winmap.
// Parses yt-dlp --dump-single-json / --flat-playlist output and the app config.
// No external deps. Not a general-purpose library: no unicode escapes beyond
// \uXXXX BMP, no streaming, numbers stored as double + raw string.

#ifndef WINMAP_JSON_HPP
#define WINMAP_JSON_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <stdexcept>
#include <cstdint>

namespace winmap {

class Json {
public:
    enum Type { Null, Bool, Number, String, Array, Object };

    Json() : type_(Null), bool_(false), num_(0) {}
    static Json MakeBool(bool b) { Json j; j.type_ = Bool; j.bool_ = b; return j; }
    static Json MakeNum(double d) { Json j; j.type_ = Number; j.num_ = d; return j; }
    static Json MakeStr(std::string s) { Json j; j.type_ = String; j.str_ = std::move(s); return j; }
    static Json MakeArray() { Json j; j.type_ = Array; return j; }
    static Json MakeObject() { Json j; j.type_ = Object; return j; }

    Type type() const { return type_; }
    bool IsNull() const { return type_ == Null; }
    bool IsObject() const { return type_ == Object; }
    bool IsArray() const { return type_ == Array; }
    bool IsString() const { return type_ == String; }
    bool IsNumber() const { return type_ == Number; }
    bool IsBool() const { return type_ == Bool; }

    bool AsBool() const { return bool_; }
    double AsNum() const { return num_; }
    const std::string& AsStr() const { return str_; }

    // Object access. Returns nullptr when missing or wrong type.
    const Json* Find(const std::string& key) const {
        if (type_ != Object) return nullptr;
        auto it = obj_.find(key);
        return it == obj_.end() ? nullptr : &it->second;
    }
    std::string GetStr(const std::string& key, const std::string& def = "") const {
        const Json* v = Find(key);
        return (v && v->IsString()) ? v->str_ : def;
    }
    double GetNum(const std::string& key, double def = 0) const {
        const Json* v = Find(key);
        return (v && v->IsNumber()) ? v->num_ : def;
    }

    const std::vector<Json>& Items() const { return arr_; }

    void Push(Json v) { arr_.push_back(std::move(v)); }
    void Set(const std::string& key, Json v) { obj_[key] = std::move(v); }

    static Json Parse(const std::string& text);

private:
    Type type_;
    bool bool_;
    double num_;
    std::string str_;
    std::vector<Json> arr_;
    std::map<std::string, Json> obj_;

    friend class Parser;
};

namespace detail {

class Parser {
public:
    explicit Parser(const std::string& s) : s_(s), i_(0) {}

    Json ParseValue() {
        SkipWs();
        if (i_ >= s_.size()) throw std::runtime_error("json: unexpected end");
        char c = s_[i_];
        if (c == '{') return ParseObject();
        if (c == '[') return ParseArray();
        if (c == '"') return Json::MakeStr(ParseString());
        if (c == 't' || c == 'f') return ParseBool();
        if (c == 'n') { Expect("null"); return Json(); }
        return ParseNumber();
    }

    void EnsureEnd() {
        SkipWs();
        if (i_ != s_.size()) throw std::runtime_error("json: trailing data");
    }

private:
    const std::string& s_;
    size_t i_;

    void SkipWs() {
        while (i_ < s_.size()) {
            char c = s_[i_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') i_++;
            else break;
        }
    }

    void Expect(const char* lit) {
        size_t n = std::char_traits<char>::length(lit);
        if (s_.compare(i_, n, lit) != 0) throw std::runtime_error("json: bad literal");
        i_ += n;
    }

    Json ParseObject() {
        Json obj = Json::MakeObject();
        i_++; // {
        SkipWs();
        if (i_ < s_.size() && s_[i_] == '}') { i_++; return obj; }
        while (true) {
            SkipWs();
            if (i_ >= s_.size() || s_[i_] != '"') throw std::runtime_error("json: expected key");
            std::string key = ParseString();
            SkipWs();
            if (i_ >= s_.size() || s_[i_] != ':') throw std::runtime_error("json: expected :");
            i_++;
            obj.Set(key, ParseValue());
            SkipWs();
            if (i_ >= s_.size()) throw std::runtime_error("json: unterminated object");
            if (s_[i_] == ',') { i_++; continue; }
            if (s_[i_] == '}') { i_++; break; }
            throw std::runtime_error("json: expected , or }");
        }
        return obj;
    }

    Json ParseArray() {
        Json arr = Json::MakeArray();
        i_++; // [
        SkipWs();
        if (i_ < s_.size() && s_[i_] == ']') { i_++; return arr; }
        while (true) {
            arr.Push(ParseValue());
            SkipWs();
            if (i_ >= s_.size()) throw std::runtime_error("json: unterminated array");
            if (s_[i_] == ',') { i_++; continue; }
            if (s_[i_] == ']') { i_++; break; }
            throw std::runtime_error("json: expected , or ]");
        }
        return arr;
    }

    static void AppendUtf8(std::string& out, uint32_t cp) {
        if (cp <= 0x7F) {
            out += static_cast<char>(cp);
        } else if (cp <= 0x7FF) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    uint32_t ParseHex4() {
        if (i_ + 4 > s_.size()) throw std::runtime_error("json: bad \\u");
        uint32_t v = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s_[i_++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (c - '0');
            else if (c >= 'a' && c <= 'f') v |= (c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= (c - 'A' + 10);
            else throw std::runtime_error("json: bad hex");
        }
        return v;
    }

    std::string ParseString() {
        std::string out;
        i_++; // opening quote
        while (i_ < s_.size()) {
            char c = s_[i_++];
            if (c == '"') return out;
            if (c == '\\') {
                if (i_ >= s_.size()) break;
                char e = s_[i_++];
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        uint32_t cp = ParseHex4();
                        if (cp >= 0xD800 && cp <= 0xDBFF && i_ + 6 <= s_.size() &&
                            s_[i_] == '\\' && s_[i_ + 1] == 'u') {
                            i_ += 2;
                            uint32_t lo = ParseHex4();
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        }
                        AppendUtf8(out, cp);
                        break;
                    }
                    default: throw std::runtime_error("json: bad escape");
                }
            } else {
                out += c;
            }
        }
        throw std::runtime_error("json: unterminated string");
    }

    Json ParseBool() {
        if (s_[i_] == 't') { Expect("true"); return Json::MakeBool(true); }
        Expect("false");
        return Json::MakeBool(false);
    }

    Json ParseNumber() {
        size_t start = i_;
        if (i_ < s_.size() && (s_[i_] == '-' || s_[i_] == '+')) i_++;
        while (i_ < s_.size()) {
            char c = s_[i_];
            if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' || c == '-' || c == '+') i_++;
            else break;
        }
        std::string tok = s_.substr(start, i_ - start);
        return Json::MakeNum(std::stod(tok));
    }
};

} // namespace detail

inline Json Json::Parse(const std::string& text) {
    detail::Parser p(text);
    Json v = p.ParseValue();
    p.EnsureEnd();
    return v;
}

} // namespace winmap

#endif // WINMAP_JSON_HPP