# JSON File-Based Data Persistence — CRUD

A header-only C++17 library for JSON-backed CRUD operations with no external dependencies.

## Project Structure

```
DataPersistence/
├── DataPersistence.sln
└── DataPersistence/
    ├── json.hpp              # JSON parser and serializer (header-only)
    ├── JsonRepository.hpp    # Template CRUD repository (header-only)
    └── main.cpp              # Demo: Product entity CRUD
```

## Requirements

- Visual Studio 2022 (v143 toolset)
- C++17 or later
- Windows 10 SDK

## Build & Run

Open `DataPersistence.sln` in Visual Studio and press **Ctrl+F5**, or build from the command line:

```bat
MSBuild DataPersistence.sln /p:Configuration=Debug /p:Platform=x64
x64\Debug\DataPersistence.exe
```

The executable writes `products.json` to its working directory and reads it back on subsequent runs (IDs auto-increment across runs).

---

## json.hpp

A single-header JSON library with no dependencies.

### Supported types

| JSON type | C++ type                              |
|-----------|---------------------------------------|
| null      | `std::nullptr_t`                      |
| boolean   | `bool`                                |
| number    | `double` (integers stored losslessly) |
| string    | `std::string`                         |
| array     | `std::vector<JsonValue>`              |
| object    | `std::map<std::string, JsonValue>`    |

### API

```cpp
// Parse
JsonValue v = JsonValue::parse(R"({"id":1,"name":"Laptop"})");

// Read values
v.at("id").asInt();        // 1
v.at("name").asString();   // "Laptop"
v.isObject();              // true

// Build
JsonValue::Object obj;
obj["id"]   = JsonValue(42);
obj["name"] = JsonValue("Monitor");
JsonValue doc(std::move(obj));

// Serialize
doc.dump();     // compact: {"id":42,"name":"Monitor"}
doc.dump(2);    // pretty-printed with 2-space indent
```

---

## JsonRepository\<T\>

A file-backed CRUD store. Each call loads the JSON file, applies the operation, and saves it back.

### T Requirements

```cpp
struct MyEntity {
    int id = 0;                                  // must be named 'id'
    JsonValue toJson() const { ... }             // serialize
    static MyEntity fromJson(const JsonValue&);  // deserialize
};
```

### API

```cpp
JsonRepository<Product> repo("products.json");

// CREATE — auto-assigns id, returns saved entity
Product saved = repo.create(product);

// READ — returns std::optional<T>
auto result = repo.read(2);
if (result) result->print();

// READ ALL
std::vector<Product> all = repo.readAll();

// READ with predicate
auto cheap = repo.findIf([](const Product& p) { return p.price < 50000; });

// UPDATE — matches by entity.id, returns false if not found
bool ok = repo.update(product);

// DELETE — returns false if not found
bool ok = repo.remove(1);

// Utilities
size_t n  = repo.count();
bool   ex = repo.exists(3);
```

### Storage format (`products.json`)

```json
{
  "nextId": 5,
  "records": [
    { "id": 2, "name": "Wireless Mouse", "price": 38000, "stock": 120 },
    { "id": 3, "name": "Monitor",        "price": 350000, "stock": 5  }
  ]
}
```

`nextId` is persisted across runs so IDs never repeat even after deletions.

---

## Demo Output

```
JSON File-Based Data Persistence -- CRUD Demo
Storage: products.json

--- CREATE -- Add Products
  Created -> ID: 1, 2, 3, 4
  -----------------------------------------------
   ID | Name           |       Price | Stock
  -----------------------------------------------
    1 | Laptop         |     1500000 |   10
    2 | Wireless Mouse |       45000 |   50
    3 | Monitor        |      350000 |    5
    4 | Keyboard       |       89000 |   30
  Total: 4
  -----------------------------------------------

--- UPDATE -- ID=2 (Wireless Mouse) price & stock
  Updated

--- DELETE -- ID=1 (Laptop)
  Deleted

--- Edge Cases -- Non-existent ID
  read(99)   -> not found (nullopt)
  remove(99) -> not found (false)
```

---

## Adding a New Entity

1. Define the struct with an `int id` field and the two serialization methods:

```cpp
struct User {
    int         id   = 0;
    std::string name;
    std::string email;

    JsonValue toJson() const {
        JsonValue::Object o;
        o["id"]    = JsonValue(id);
        o["name"]  = JsonValue(name);
        o["email"] = JsonValue(email);
        return JsonValue(std::move(o));
    }

    static User fromJson(const JsonValue& v) {
        User u;
        u.id    = v.at("id").asInt();
        u.name  = v.at("name").asString();
        u.email = v.at("email").asString();
        return u;
    }
};
```

2. Instantiate the repository:

```cpp
JsonRepository<User> users("users.json");
User u; u.name = "Alice"; u.email = "alice@example.com";
auto saved = users.create(u);
```
