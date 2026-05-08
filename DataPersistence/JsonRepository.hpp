#pragma once
#include "json.hpp"
#include <string>
#include <vector>
#include <optional>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>

// --- JSON File-Based CRUD Repository -----------------------------------------
//
// T requirements:
//   int  id;                                  -- auto-assigned on create
//   JsonValue    toJson()        const;        -- serialize to JSON
//   static T     fromJson(const JsonValue&);   -- deserialize from JSON
//
// File format:
//   { "nextId": <int>, "records": [ {...}, ... ] }
//
template<typename T>
class JsonRepository {
    std::string path_;

    // Internal: file -> JsonValue
    JsonValue load() const {
        std::ifstream f(path_);
        if (!f) return makeEmptyDb();
        std::ostringstream ss;
        ss << f.rdbuf();
        return JsonValue::parse(ss.str());
    }

    // Internal: JsonValue -> file
    void save(const JsonValue& db) const {
        std::ofstream f(path_);
        if (!f) throw std::runtime_error("Cannot write file: " + path_);
        f << db.dump(2);
    }

    static JsonValue makeEmptyDb() {
        JsonValue::Object db;
        db["nextId"]  = JsonValue(1);
        db["records"] = JsonValue(JsonValue::Array{});
        return JsonValue(std::move(db));
    }

public:
    explicit JsonRepository(std::string path) : path_(std::move(path)) {
        std::ifstream f(path_);
        if (!f) save(makeEmptyDb());
    }

    // CREATE -- assigns a new ID, persists, returns the saved entity
    T create(T entity) {
        auto db  = load();
        int  id  = db.at("nextId").asInt();
        entity.id = id;
        db["nextId"] = JsonValue(id + 1);
        db["records"].asArray().push_back(entity.toJson());
        save(db);
        return entity;
    }

    // READ -- returns the record matching id, or nullopt if not found
    std::optional<T> read(int id) const {
        auto db = load();
        for (const auto& item : db.at("records").asArray())
            if (item.at("id").asInt() == id)
                return T::fromJson(item);
        return std::nullopt;
    }

    // READ ALL -- returns every record
    std::vector<T> readAll() const {
        auto db = load();
        std::vector<T> out;
        for (const auto& item : db.at("records").asArray())
            out.push_back(T::fromJson(item));
        return out;
    }

    // UPDATE -- replaces the record matching entity.id; returns false if not found
    bool update(const T& entity) {
        auto db    = load();
        bool found = false;
        for (auto& item : db["records"].asArray()) {
            if (item.at("id").asInt() == entity.id) {
                item  = entity.toJson();
                found = true;
                break;
            }
        }
        if (found) save(db);
        return found;
    }

    // DELETE -- removes the record with the given id; returns false if not found
    bool remove(int id) {
        auto db   = load();
        auto& arr = db["records"].asArray();
        auto  it  = std::remove_if(arr.begin(), arr.end(),
            [id](const JsonValue& v) { return v.at("id").asInt() == id; });
        if (it == arr.end()) return false;
        arr.erase(it, arr.end());
        save(db);
        return true;
    }

    // Utilities
    size_t count() const { return load().at("records").asArray().size(); }
    bool   exists(int id) const { return read(id).has_value(); }

    // Filtered search
    template<typename Pred>
    std::vector<T> findIf(Pred pred) const {
        std::vector<T> out;
        for (auto& item : readAll())
            if (pred(item)) out.push_back(item);
        return out;
    }
};
