#pragma once

// Self-contained minimal JSON library used by sos::model persistence code.
// Interface intentionally mirrors the PoC `DataPersistence-jyp-5383` JSON
// library contract (json::Value, MakeObject/Set/Get/AsInt/AsString/AsNumber),
// but the implementation here is written from scratch for this project.

#include <string>
#include <utility>
#include <vector>

namespace json {

enum class Type {
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
};

class Value {
public:
    Value();
    Value(std::nullptr_t);
    Value(bool value);
    Value(int value);
    Value(double value);
    Value(const char* value);
    Value(const std::string& value);

    static Value MakeNull();
    static Value MakeObject();
    static Value MakeArray();

    Type GetType() const { return type_; }
    bool IsNull() const { return type_ == Type::Null; }
    bool IsObject() const { return type_ == Type::Object; }
    bool IsArray() const { return type_ == Type::Array; }

    // Object-style access. Set() returns *this to allow chaining.
    Value& Set(const std::string& key, const Value& value);
    const Value* Get(const std::string& key) const;
    bool Has(const std::string& key) const;

    // Array-style access.
    Value& Append(const Value& value);
    size_t Size() const;
    const Value& At(size_t index) const;
    const std::vector<Value>& Items() const;

    // Scalar accessors. Return a safe default (0 / "" / false) when the
    // value is not of the requested type, rather than throwing.
    int AsInt() const;
    double AsNumber() const;
    const std::string& AsString() const;
    bool AsBool() const;

    // Serialization.
    std::string Stringify() const;
    static Value Parse(const std::string& text);

private:
    Type type_ = Type::Null;
    bool boolValue_ = false;
    double numberValue_ = 0.0;
    std::string stringValue_;
    std::vector<Value> arrayValue_;
    std::vector<std::pair<std::string, Value>> objectValue_;

    void StringifyTo(std::string& out) const;
};

// Small file helpers used by DataStore. Creates parent directories on save
// if they do not already exist.
bool SaveTextFile(const std::string& filePath, const std::string& content);
bool LoadTextFile(const std::string& filePath, std::string& outContent);

} // namespace json
