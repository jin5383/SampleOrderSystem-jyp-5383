#include "Json.h"

#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace json {

namespace {

void SkipWhitespace(const std::string& text, size_t& pos) {
    while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) {
        ++pos;
    }
}

void ExpectChar(const std::string& text, size_t& pos, char expected) {
    if (pos >= text.size() || text[pos] != expected) {
        throw std::runtime_error("json::Parse: expected '" + std::string(1, expected) + "'");
    }
    ++pos;
}

Value ParseValue(const std::string& text, size_t& pos);

std::string ParseRawString(const std::string& text, size_t& pos) {
    ExpectChar(text, pos, '"');
    std::string result;
    while (pos < text.size() && text[pos] != '"') {
        char current = text[pos];
        if (current == '\\') {
            ++pos;
            if (pos >= text.size()) {
                throw std::runtime_error("json::Parse: unterminated escape sequence");
            }
            char escaped = text[pos];
            switch (escaped) {
                case '"': result += '"'; break;
                case '\\': result += '\\'; break;
                case '/': result += '/'; break;
                case 'n': result += '\n'; break;
                case 't': result += '\t'; break;
                case 'r': result += '\r'; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                default: result += escaped; break;
            }
            ++pos;
        } else {
            result += current;
            ++pos;
        }
    }
    ExpectChar(text, pos, '"');
    return result;
}

Value ParseObject(const std::string& text, size_t& pos) {
    Value object = Value::MakeObject();
    ExpectChar(text, pos, '{');
    SkipWhitespace(text, pos);
    if (pos < text.size() && text[pos] == '}') {
        ++pos;
        return object;
    }
    while (true) {
        SkipWhitespace(text, pos);
        std::string key = ParseRawString(text, pos);
        SkipWhitespace(text, pos);
        ExpectChar(text, pos, ':');
        SkipWhitespace(text, pos);
        Value value = ParseValue(text, pos);
        object.Set(key, value);
        SkipWhitespace(text, pos);
        if (pos < text.size() && text[pos] == ',') {
            ++pos;
            continue;
        }
        break;
    }
    SkipWhitespace(text, pos);
    ExpectChar(text, pos, '}');
    return object;
}

Value ParseArray(const std::string& text, size_t& pos) {
    Value array = Value::MakeArray();
    ExpectChar(text, pos, '[');
    SkipWhitespace(text, pos);
    if (pos < text.size() && text[pos] == ']') {
        ++pos;
        return array;
    }
    while (true) {
        SkipWhitespace(text, pos);
        array.Append(ParseValue(text, pos));
        SkipWhitespace(text, pos);
        if (pos < text.size() && text[pos] == ',') {
            ++pos;
            continue;
        }
        break;
    }
    SkipWhitespace(text, pos);
    ExpectChar(text, pos, ']');
    return array;
}

Value ParseNumber(const std::string& text, size_t& pos) {
    size_t start = pos;
    if (pos < text.size() && (text[pos] == '-' || text[pos] == '+')) {
        ++pos;
    }
    while (pos < text.size() &&
           (std::isdigit(static_cast<unsigned char>(text[pos])) || text[pos] == '.' ||
            text[pos] == 'e' || text[pos] == 'E' || text[pos] == '+' || text[pos] == '-')) {
        ++pos;
    }
    double number = std::stod(text.substr(start, pos - start));
    return Value(number);
}

Value ParseValue(const std::string& text, size_t& pos) {
    SkipWhitespace(text, pos);
    if (pos >= text.size()) {
        throw std::runtime_error("json::Parse: unexpected end of input");
    }
    char current = text[pos];
    if (current == '{') {
        return ParseObject(text, pos);
    }
    if (current == '[') {
        return ParseArray(text, pos);
    }
    if (current == '"') {
        return Value(ParseRawString(text, pos));
    }
    if (text.compare(pos, 4, "true") == 0) {
        pos += 4;
        return Value(true);
    }
    if (text.compare(pos, 5, "false") == 0) {
        pos += 5;
        return Value(false);
    }
    if (text.compare(pos, 4, "null") == 0) {
        pos += 4;
        return Value::MakeNull();
    }
    return ParseNumber(text, pos);
}

void AppendEscapedString(const std::string& value, std::string& out) {
    out += '"';
    for (char current : value) {
        switch (current) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            case '\r': out += "\\r"; break;
            default: out += current; break;
        }
    }
    out += '"';
}

} // namespace

Value::Value() : type_(Type::Null) {}
Value::Value(std::nullptr_t) : type_(Type::Null) {}
Value::Value(bool value) : type_(Type::Bool), boolValue_(value) {}
Value::Value(int value) : type_(Type::Number), numberValue_(static_cast<double>(value)) {}
Value::Value(double value) : type_(Type::Number), numberValue_(value) {}
Value::Value(const char* value) : type_(Type::String), stringValue_(value) {}
Value::Value(const std::string& value) : type_(Type::String), stringValue_(value) {}

Value Value::MakeNull() { return Value(); }

Value Value::MakeObject() {
    Value value;
    value.type_ = Type::Object;
    return value;
}

Value Value::MakeArray() {
    Value value;
    value.type_ = Type::Array;
    return value;
}

Value& Value::Set(const std::string& key, const Value& value) {
    type_ = Type::Object;
    for (auto& entry : objectValue_) {
        if (entry.first == key) {
            entry.second = value;
            return *this;
        }
    }
    objectValue_.emplace_back(key, value);
    return *this;
}

const Value* Value::Get(const std::string& key) const {
    if (type_ != Type::Object) {
        return nullptr;
    }
    for (const auto& entry : objectValue_) {
        if (entry.first == key) {
            return &entry.second;
        }
    }
    return nullptr;
}

bool Value::Has(const std::string& key) const {
    return Get(key) != nullptr;
}

Value& Value::Append(const Value& value) {
    type_ = Type::Array;
    arrayValue_.push_back(value);
    return *this;
}

size_t Value::Size() const {
    return type_ == Type::Array ? arrayValue_.size() : 0;
}

const Value& Value::At(size_t index) const {
    static const Value kNullValue;
    if (type_ != Type::Array || index >= arrayValue_.size()) {
        return kNullValue;
    }
    return arrayValue_[index];
}

const std::vector<Value>& Value::Items() const {
    return arrayValue_;
}

int Value::AsInt() const {
    return type_ == Type::Number ? static_cast<int>(numberValue_) : 0;
}

double Value::AsNumber() const {
    return type_ == Type::Number ? numberValue_ : 0.0;
}

const std::string& Value::AsString() const {
    static const std::string kEmpty;
    return type_ == Type::String ? stringValue_ : kEmpty;
}

bool Value::AsBool() const {
    return type_ == Type::Bool ? boolValue_ : false;
}

void Value::StringifyTo(std::string& out) const {
    switch (type_) {
        case Type::Null:
            out += "null";
            break;
        case Type::Bool:
            out += boolValue_ ? "true" : "false";
            break;
        case Type::Number: {
            std::ostringstream stream;
            if (numberValue_ == std::floor(numberValue_) &&
                std::abs(numberValue_) < 1e15) {
                stream << static_cast<long long>(numberValue_);
            } else {
                stream << numberValue_;
            }
            out += stream.str();
            break;
        }
        case Type::String:
            AppendEscapedString(stringValue_, out);
            break;
        case Type::Array: {
            out += '[';
            for (size_t i = 0; i < arrayValue_.size(); ++i) {
                if (i > 0) {
                    out += ',';
                }
                arrayValue_[i].StringifyTo(out);
            }
            out += ']';
            break;
        }
        case Type::Object: {
            out += '{';
            for (size_t i = 0; i < objectValue_.size(); ++i) {
                if (i > 0) {
                    out += ',';
                }
                AppendEscapedString(objectValue_[i].first, out);
                out += ':';
                objectValue_[i].second.StringifyTo(out);
            }
            out += '}';
            break;
        }
    }
}

std::string Value::Stringify() const {
    std::string out;
    StringifyTo(out);
    return out;
}

Value Value::Parse(const std::string& text) {
    size_t pos = 0;
    return ParseValue(text, pos);
}

bool SaveTextFile(const std::string& filePath, const std::string& content) {
    std::filesystem::path path(filePath);
    if (path.has_parent_path()) {
        std::error_code errorCode;
        std::filesystem::create_directories(path.parent_path(), errorCode);
    }
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file << content;
    return true;
}

bool LoadTextFile(const std::string& filePath, std::string& outContent) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    outContent = buffer.str();
    return true;
}

} // namespace json
