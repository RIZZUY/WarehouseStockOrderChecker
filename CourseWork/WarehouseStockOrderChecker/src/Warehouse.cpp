#include "Warehouse.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits> 
#include <stdexcept>
#include <utility>

#include "json.hpp" //Izmanto nlohmann::json library lai ierakstitu un analizetu datus JSON formata

namespace warehouse {
namespace {

using nlohmann::json; // Saisina nlohmann::json, lai atvieglotu JSON dokumentu parsesanu un saglabasanu

bool hasText(const std::string& value) {
    return std::any_of(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) == 0;
    });
}

// Galvena validacija, lai nodrosinatu, ka katrs inventara ieraksts atbilst noteiktiem kritērijiem
void validateItem(const Item& item) {
    if (!hasText(item.sku) || !hasText(item.name))
        throw std::invalid_argument("SKU and item name cannot be empty.");
    if (item.stock < 0)
        throw std::invalid_argument("Stock cannot be negative.");
    if (item.reorderLevel <= 0)
        throw std::invalid_argument("Reorder level must be greater than zero.");
    if (!std::isfinite(item.unitPrice) || item.unitPrice <= 0.0)
        throw std::invalid_argument("Unit price must be greater than zero.");
}

const json& requiredField(const json& object, const char* key) {
    if (!object.contains(key))
        throw std::runtime_error(std::string("Inventory item is missing key '") + key + "'.");
    return object.at(key);
}

std::string readString(const json& object, const char* key) {
    const json& value = requiredField(object, key);
    if (!value.is_string())
        throw std::runtime_error(std::string("Inventory field '") + key + "' must be text.");
    return value.get<std::string>();
}

int readInteger(const json& object, const char* key, int minimum) {
    const json& value = requiredField(object, key);
    if (!value.is_number_integer())
        throw std::runtime_error(std::string("Inventory field '") + key + "' must be an integer.");
    if (value.is_number_unsigned()) {
        const auto number = value.get<std::uint64_t>();
        if (number > static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
            throw std::runtime_error(std::string("Inventory field '") + key + "' is too large.");
        if (number < static_cast<std::uint64_t>(minimum))
            throw std::runtime_error(std::string("Inventory field '") + key + "' is out of range.");
        return static_cast<int>(number);
    }
    const auto number = value.get<std::int64_t>();
    if (number < minimum || number > std::numeric_limits<int>::max())
        throw std::runtime_error(std::string("Inventory field '") + key + "' is out of range.");
    return static_cast<int>(number);
}

// serialize nlohmann::json dokumentu ar 2 atstarpēm, lai izmet exeption pie rakstisanas kļūdas
void writeJson(const std::string& path, const json& document) {
    std::ofstream output(path);
    if (!output)
        throw std::runtime_error("Cannot write JSON file: " + path);
    output << std::setw(2) << document << '\n';
    if (!output)
        throw std::runtime_error("Failed while writing JSON file: " + path);
}

} // Galvena funkcija kas nolasa un parse data/inventory.json failu, un izveido Warehouse objektu ar inventara datiem. Ja fails nav pieejams vai ir bojāts, tiek izmests izņēmums.

void Warehouse::load(const std::string& path) {
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot open inventory file: " + path);

    // izmanto stream operatoru, lai parverstu faila saturu par json dokumentu, un izmet izņēmumu, ja fails nav derīgs JSON formātā
    json document;
    try {
        input >> document;
    } catch (const json::parse_error& error) {
        throw std::runtime_error("Malformed inventory JSON: " + std::string(error.what()));
    }
    if (!document.is_object() || !document.contains("items") || !document.at("items").is_array())
        throw std::runtime_error("Inventory JSON must contain an 'items' array.");

    std::vector<Item> loaded;
    for (const json& entry : document.at("items")) {
        if (!entry.is_object())
            throw std::runtime_error("Each inventory item must be a JSON object.");
        Item item{
            readString(entry, "sku"),
            readString(entry, "name"),
            readInteger(entry, "stock", 0),
            readInteger(entry, "reorder_level", 1),
            0.0
        };
        const json& price = requiredField(entry, "unit_price");
        if (!price.is_number())
            throw std::runtime_error("Inventory field 'unit_price' must be numeric.");
        item.unitPrice = price.get<double>();
        validateItem(item);
        if (std::any_of(loaded.begin(), loaded.end(), [&](const Item& current) {
                return current.sku == item.sku;
            }))
            throw std::runtime_error("Duplicate SKU in inventory file: " + item.sku);
        loaded.push_back(std::move(item));
    }
    items_.swap(loaded);
}
// Galvena funkcija: izveido JSON objektu ar "items" array no items_ vektora, un saglaba to data/invetory.json
void Warehouse::saveInventory(const std::string& path) const {
    json document = {{"items", json::array()}};
    for (const Item& item : items_) {
        document["items"].push_back({
            {"sku", item.sku}, {"name", item.name}, {"stock", item.stock},
            {"reorder_level", item.reorderLevel}, {"unit_price", item.unitPrice}
        });
    }
    writeJson(path, document);
}

// Aprekina order_count, restock_count, order_value, restock_value un izveido JSON dokumentu ar "transactions" array no transactions_ vektora, un saglaba to data/order_report.json
void Warehouse::saveReport(const std::string& path) const {
    json report = {
        {"transactions", json::array()}, {"order_count", 0}, {"restock_count", 0},
        {"order_value", 0.0}, {"restock_value", 0.0}
    };
    for (const Transaction& transaction : transactions_) {
        report["transactions"].push_back({
            {"type", transaction.type}, {"sku", transaction.sku},
            {"name", transaction.name}, {"quantity", transaction.quantity},
            {"unit_price", transaction.unitPrice}, {"total", transaction.total}
        });
        const bool order = transaction.type == "order";
        const char* countKey = order ? "order_count" : "restock_count";
        const char* valueKey = order ? "order_value" : "restock_value";
        report[countKey] = report[countKey].get<int>() + 1;
        report[valueKey] = report[valueKey].get<double>() + transaction.total;
    }
    writeJson(path, report);
}
// Galvena funkcija: izvada inventara sarakstu uz output stream, ar kolonu nosaukumiem un atbilstošu formatējumu. Ja prece ir zemāka par reorder level, tiek pievienots "LOW STOCK" statuss
void Warehouse::display(std::ostream& output) const {
    const auto flags = output.flags();
    const auto precision = output.precision();
    output << std::left << std::setw(12) << "SKU" << std::setw(24) << "Name"
           << std::right << std::setw(8) << "Stock" << std::setw(12) << "Reorder"
           << std::setw(12) << "Price" << "  Status\n";
    for (const Item& item : items_) {
        output << std::left << std::setw(12) << item.sku << std::setw(24) << item.name
               << std::right << std::setw(8) << item.stock << std::setw(12) << item.reorderLevel
               << std::fixed << std::setprecision(2) << std::setw(12) << item.unitPrice
               << (item.stock <= item.reorderLevel ? "  LOW STOCK" : "") << '\n';
    }
    output.flags(flags);
    output.precision(precision);
}
// Valide jaunu item. parbauda, vai SKU jau neeksiste un pieviento to inventory
void Warehouse::addItem(Item item) {
    validateItem(item);
    if (std::any_of(items_.begin(), items_.end(), [&](const Item& current) {
            return current.sku == item.sku;
        }))
        throw std::invalid_argument("That SKU already exists. Use restock instead.");
    items_.push_back(std::move(item));
}
// Atrod item pēc SKU un dzes no inventory, vai izmet std::invalid_argument izņēmumu, ja SKU nav atrasts
void Warehouse::removeItem(const std::string& sku) {
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const Item& item) {
        return item.sku == sku;
    });
    if (found == items_.end())
        throw std::invalid_argument("SKU not found: " + sku);
    items_.erase(found);
}
// Meklesanas paligs: atrod item pec SKU atlikumu atjaunosanau vai izmet std::invalid_argument izņēmumu, ja SKU nav atrasts
Item& Warehouse::findItem(const std::string& sku) {
    const auto found = std::find_if(items_.begin(), items_.end(), [&](const Item& item) {
        return item.sku == sku;
    });
    if (found == items_.end())
        throw std::invalid_argument("SKU not found: " + sku);
    return *found;
}
// Parbauda quantity > 0 un int/double overflow riskus, pieraksta restock transaction un palielina stock
void Warehouse::restock(const std::string& sku, int quantity) {
    if (quantity <= 0)
        throw std::invalid_argument("Restock quantity must be greater than zero.");
    Item& item = findItem(sku);
    if (item.stock > std::numeric_limits<int>::max() - quantity)
        throw std::overflow_error("Restock would exceed the supported stock limit.");
    const double total = item.unitPrice * quantity;
    if (!std::isfinite(total))
        throw std::overflow_error("Restock value is too large to report.");
    // Abus transaction un item.stock atjaunošana tiek veikta tikai pēc tam, kad ir veikta validācija
    transactions_.push_back({"restock", item.sku, item.name, quantity, item.unitPrice, total});
    item.stock += quantity;
}
// parbauda quantity un pieejamo stock, pieraksta order transaction un samazina stock un atgriez kopejo summu
double Warehouse::processOrder(const std::string& sku, int quantity) {
    if (quantity <= 0)
        throw std::invalid_argument("Order quantity must be greater than zero.");
    Item& item = findItem(sku);
    if (quantity > item.stock)
        throw std::invalid_argument("Insufficient stock for SKU: " + sku);
    const double total = item.unitPrice * quantity;
    if (!std::isfinite(total))
        throw std::overflow_error("Order total is too large to report.");
    transactions_.push_back({"order", item.sku, item.name, quantity, item.unitPrice, total});
    item.stock -= quantity;
    return total;
}

}
