#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// Tiny from-scratch JSON reader for level files. Objects are stored as a
// List of (key, value) Pairs (no map container), lookups are linear - level
// objects only have a handful of keys.
// ---------------------------------------------------------------------------
class Json {
public:
    struct Type { static constexpr int Null = 0, Bool = 1, Number = 2, String = 3, Array = 4, Object = 5; };

    int type = Type::Null;
    bool b = false;
    double num = 0;
    std::string str;
    List<Json> arr;
    List<Pair<std::string, Json>> obj;

    static Json parse(const std::string& text);         // throws std::runtime_error
    static Json parseFile(const std::string& path);     // throws std::runtime_error

    bool isNull() const { return type == Type::Null; }
    bool has(const std::string& key) const;
    Json operator[](const std::string& key) const;          // a copy; Null json if missing
    const Json& operator[](size_t i) const { return arr[i]; }
    size_t size() const { return type == Type::Array ? arr.size() : obj.size(); }

    int asInt(int def = 0) const { return type == Type::Number ? (int)num : def; }
    double asDouble(double def = 0) const { return type == Type::Number ? num : def; }
    bool asBool(bool def = false) const { return type == Type::Bool ? b : def; }
    std::string asString(const std::string& def = "") const { return type == Type::String ? str : def; }
    List<int> asIntList() const;
    List<std::string> asStringList() const;

    // convenience with defaults
    int getInt(const std::string& k, int def) const { return (*this)[k].asInt(def); }
    double getDouble(const std::string& k, double def) const { return (*this)[k].asDouble(def); }
    bool getBool(const std::string& k, bool def) const { return (*this)[k].asBool(def); }
    std::string getString(const std::string& k, const std::string& def) const { return (*this)[k].asString(def); }
};
