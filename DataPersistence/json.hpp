#pragma once
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <cstdio>

// --- JsonValue ---------------------------------------------------------------
class JsonValue {
public:
    using Object = std::map<std::string, JsonValue>;
    using Array  = std::vector<JsonValue>;

private:
    enum class Tag { Null, Bool, Number, String, Array, Object };
    Tag tag_;
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> data_;

public:
    // Constructors
    JsonValue()                     : tag_(Tag::Null),   data_(nullptr) {}
    JsonValue(bool v)               : tag_(Tag::Bool),   data_(v) {}
    JsonValue(int v)                : tag_(Tag::Number), data_((double)v) {}
    JsonValue(long long v)          : tag_(Tag::Number), data_((double)v) {}
    JsonValue(double v)             : tag_(Tag::Number), data_(v) {}
    JsonValue(const char* v)        : tag_(Tag::String), data_(std::string(v)) {}
    JsonValue(const std::string& v) : tag_(Tag::String), data_(v) {}
    JsonValue(std::string&& v)      : tag_(Tag::String), data_(std::move(v)) {}
    JsonValue(Array v)              : tag_(Tag::Array),  data_(std::move(v)) {}
    JsonValue(Object v)             : tag_(Tag::Object), data_(std::move(v)) {}

    // Type checks
    bool isNull()   const { return tag_ == Tag::Null; }
    bool isBool()   const { return tag_ == Tag::Bool; }
    bool isNumber() const { return tag_ == Tag::Number; }
    bool isString() const { return tag_ == Tag::String; }
    bool isArray()  const { return tag_ == Tag::Array; }
    bool isObject() const { return tag_ == Tag::Object; }

    // Value accessors
    bool               asBool()   const { return std::get<bool>(data_); }
    double             asDouble() const { return std::get<double>(data_); }
    int                asInt()    const { return static_cast<int>(std::get<double>(data_)); }
    const std::string& asString() const { return std::get<std::string>(data_); }

    const Array&  asArray()  const { return std::get<Array>(data_); }
    Array&        asArray()        { return std::get<Array>(data_); }
    const Object& asObject() const { return std::get<Object>(data_); }
    Object&       asObject()       { return std::get<Object>(data_); }

    // Subscript / lookup
    JsonValue&       operator[](const std::string& key) { return std::get<Object>(data_)[key]; }
    JsonValue&       operator[](size_t i)               { return std::get<Array>(data_)[i]; }
    const JsonValue& at(const std::string& key) const   { return std::get<Object>(data_).at(key); }
    const JsonValue& at(size_t i)               const   { return std::get<Array>(data_).at(i); }

    bool   contains(const std::string& key) const {
        return isObject() && std::get<Object>(data_).count(key) > 0;
    }
    size_t size() const {
        if (isArray())  return std::get<Array>(data_).size();
        if (isObject()) return std::get<Object>(data_).size();
        return 0;
    }
    void push_back(JsonValue v) { std::get<Array>(data_).push_back(std::move(v)); }

    // Serialize / deserialize
    std::string dump(int indent = -1) const {
        std::ostringstream oss;
        serialize(oss, indent, 0);
        return oss.str();
    }
    static JsonValue parse(const std::string& str);

private:
    static std::string escapeString(const std::string& s) {
        std::string out;
        out += '"';
        for (unsigned char c : s) {
            if      (c == '"')  out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else if (c < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                out += buf;
            }
            else out += static_cast<char>(c);
        }
        out += '"';
        return out;
    }

    void serialize(std::ostringstream& oss, int indent, int depth) const {
        auto nl = [&](int d) {
            if (indent < 0) return;
            oss << '\n' << std::string(static_cast<size_t>(d * indent), ' ');
        };

        switch (tag_) {
        case Tag::Null:   oss << "null"; break;
        case Tag::Bool:   oss << (std::get<bool>(data_) ? "true" : "false"); break;
        case Tag::Number: {
            double d  = std::get<double>(data_);
            auto   ll = static_cast<long long>(d);
            if (static_cast<double>(ll) == d) {
                oss << ll;
            } else {
                std::ostringstream tmp;
                tmp << std::setprecision(15) << d;
                oss << tmp.str();
            }
            break;
        }
        case Tag::String:
            oss << escapeString(std::get<std::string>(data_));
            break;
        case Tag::Array: {
            const auto& arr = std::get<Array>(data_);
            oss << '[';
            for (size_t i = 0; i < arr.size(); ++i) {
                if (i) oss << ',';
                nl(depth + 1);
                arr[i].serialize(oss, indent, depth + 1);
            }
            if (!arr.empty()) nl(depth);
            oss << ']';
            break;
        }
        case Tag::Object: {
            const auto& obj = std::get<Object>(data_);
            oss << '{';
            bool first = true;
            for (const auto& [k, v] : obj) {
                if (!first) oss << ',';
                first = false;
                nl(depth + 1);
                oss << escapeString(k) << (indent >= 0 ? ": " : ":");
                v.serialize(oss, indent, depth + 1);
            }
            if (!obj.empty()) nl(depth);
            oss << '}';
            break;
        }
        }
    }
};

// --- JSON Parser (recursive descent) ----------------------------------------
class JsonParser {
    const std::string& src_;
    size_t pos_ = 0;

    void skip() {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_])))
            ++pos_;
    }
    char peek() {
        skip();
        if (pos_ >= src_.size()) throw std::runtime_error("JSON: unexpected end of input");
        return src_[pos_];
    }
    char consume() {
        if (pos_ >= src_.size()) throw std::runtime_error("JSON: unexpected end of input");
        return src_[pos_++];
    }
    void expect(char c) {
        char got = consume();
        if (got != c)
            throw std::runtime_error(std::string("JSON: expected '") + c + "', got '" + got + "'");
    }

    JsonValue parseValue() {
        char c = peek();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return JsonValue(parseString());
        if (c == 't') { pos_ += 4; return JsonValue(true); }   // "true"
        if (c == 'f') { pos_ += 5; return JsonValue(false); }  // "false"
        if (c == 'n') { pos_ += 4; return JsonValue(); }       // "null"
        return parseNumber();
    }

    JsonValue parseNumber() {
        size_t start = pos_;
        if (pos_ < src_.size() && src_[pos_] == '-') ++pos_;
        while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        if (pos_ < src_.size() && src_[pos_] == '.') {
            ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        std::string n = src_.substr(start, pos_ - start);
        if (n.empty()) throw std::runtime_error("JSON: invalid number");
        return JsonValue(std::stod(n));
    }

    std::string parseString() {
        expect('"');
        std::string out;
        while (true) {
            char c = consume();
            if (c == '"') break;
            if (c != '\\') { out += c; continue; }
            char e = consume();
            switch (e) {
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
                for (int i = 0; i < 4; ++i) hex += consume();
                out += static_cast<char>(std::stoi(hex, nullptr, 16));
                break;
            }
            default: throw std::runtime_error(std::string("JSON: invalid escape \\") + e);
            }
        }
        return out;
    }

    JsonValue parseArray() {
        expect('[');
        JsonValue::Array arr;
        if (peek() == ']') { consume(); return JsonValue(std::move(arr)); }
        do {
            arr.push_back(parseValue());
        } while (peek() == ',' ? (consume(), true) : false);
        if (consume() != ']') throw std::runtime_error("JSON: expected ']'");
        return JsonValue(std::move(arr));
    }

    JsonValue parseObject() {
        expect('{');
        JsonValue::Object obj;
        if (peek() == '}') { consume(); return JsonValue(std::move(obj)); }
        do {
            skip();
            std::string key = parseString();
            skip();
            expect(':');
            obj[key] = parseValue();
        } while (peek() == ',' ? (consume(), true) : false);
        if (consume() != '}') throw std::runtime_error("JSON: expected '}'");
        return JsonValue(std::move(obj));
    }

public:
    explicit JsonParser(const std::string& src) : src_(src) {}

    JsonValue parse() {
        JsonValue v = parseValue();
        skip();
        if (pos_ != src_.size())
            throw std::runtime_error("JSON: trailing characters");
        return v;
    }
};

inline JsonValue JsonValue::parse(const std::string& str) {
    return JsonParser(str).parse();
}
