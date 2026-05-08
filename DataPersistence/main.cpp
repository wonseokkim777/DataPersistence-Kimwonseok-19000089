#include <iostream>
#include <iomanip>
#include <string>
#include <fstream>
#include <sstream>
#include "json.hpp"
#include "JsonRepository.hpp"

// --- Entity Definition -------------------------------------------------------
struct Product {
    int         id    = 0;
    std::string name;
    double      price = 0.0;
    int         stock = 0;

    JsonValue toJson() const {
        JsonValue::Object o;
        o["id"]    = JsonValue(id);
        o["name"]  = JsonValue(name);
        o["price"] = JsonValue(price);
        o["stock"] = JsonValue(stock);
        return JsonValue(std::move(o));
    }

    static Product fromJson(const JsonValue& v) {
        Product p;
        p.id    = v.at("id").asInt();
        p.name  = v.at("name").asString();
        p.price = v.at("price").asDouble();
        p.stock = v.at("stock").asInt();
        return p;
    }

    void print() const {
        std::cout
            << "  " << std::setw(3) << id << " | "
            << std::left  << std::setw(14) << name << " | "
            << std::right << std::setw(10) << std::fixed << std::setprecision(0) << price << " | "
            << std::setw(4) << stock << "\n";
    }
};

// --- Print Helpers -----------------------------------------------------------
static void section(const char* title) {
    std::cout << "\n--- " << title << "\n";
}

static void printTable(JsonRepository<Product>& repo) {
    auto all = repo.readAll();
    std::cout << "  -----------------------------------------------\n"
              << "   ID | Name           |       Price | Stock\n"
              << "  -----------------------------------------------\n";
    if (all.empty()) {
        std::cout << "  (no data)\n";
    } else {
        for (auto& p : all) p.print();
        std::cout << "  Total: " << all.size() << "\n";
    }
    std::cout << "  -----------------------------------------------\n";
}

// --- Main --------------------------------------------------------------------
int main() {
    std::cout << "JSON File-Based Data Persistence -- CRUD Demo\n";
    std::cout << "Storage: products.json\n";

    JsonRepository<Product> repo("products.json");

    // CREATE
    section("CREATE -- Add Products");
    {
        Product laptop;   laptop.name   = "Laptop";        laptop.price  = 1500000; laptop.stock  = 10;
        Product mouse;    mouse.name    = "Wireless Mouse"; mouse.price   =   45000; mouse.stock   = 50;
        Product monitor;  monitor.name  = "Monitor";       monitor.price =  350000; monitor.stock =  5;
        Product keyboard; keyboard.name = "Keyboard";      keyboard.price=   89000; keyboard.stock= 30;

        auto r1 = repo.create(laptop);
        auto r2 = repo.create(mouse);
        auto r3 = repo.create(monitor);
        auto r4 = repo.create(keyboard);

        std::cout << "  Created -> ID: "
                  << r1.id << ", " << r2.id << ", " << r3.id << ", " << r4.id << "\n";
    }
    printTable(repo);

    // READ single record
    section("READ -- Single record, ID=2");
    {
        auto result = repo.read(2);
        if (result) {
            std::cout << "  Found:\n";
            result->print();
        } else {
            std::cout << "  Not found\n";
        }
    }

    // READ with filter
    section("READ -- Filter: stock >= 20");
    {
        auto found = repo.findIf([](const Product& p) { return p.stock >= 20; });
        std::cout << "  " << found.size() << " record(s) found:\n";
        for (auto& p : found) p.print();
    }

    // UPDATE
    section("UPDATE -- ID=2 (Wireless Mouse) price & stock");
    {
        auto result = repo.read(2);
        if (result) {
            result->price = 38000;
            result->stock = 120;
            bool ok = repo.update(*result);
            std::cout << "  " << (ok ? "Updated" : "Not found") << "\n";
        }
    }
    printTable(repo);

    // DELETE
    section("DELETE -- ID=1 (Laptop)");
    {
        bool ok = repo.remove(1);
        std::cout << "  " << (ok ? "Deleted" : "Not found") << "\n";
    }
    printTable(repo);

    // Edge cases
    section("Edge Cases -- Non-existent ID");
    {
        auto r = repo.read(99);
        std::cout << "  read(99)   -> " << (r ? "found" : "not found (nullopt)") << "\n";

        bool ok = repo.remove(99);
        std::cout << "  remove(99) -> " << (ok ? "deleted" : "not found (false)") << "\n";
    }

    // Show saved file
    section("Saved JSON File Contents");
    {
        std::ifstream f("products.json");
        if (f) {
            std::ostringstream ss;
            ss << f.rdbuf();
            std::cout << ss.str() << "\n";
        }
    }

    std::cout << "\nDone. products.json saved in the current directory.\n";
    return 0;
}
