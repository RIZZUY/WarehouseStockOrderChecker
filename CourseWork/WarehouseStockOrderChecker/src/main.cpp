#include "Warehouse.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace {

template <typename T>
// Input paligfunckija: nolasa skaitlisku vertibu un noraida liekus simbolus vai nepareizu datu tipus
bool readNumber(const std::string& prompt, T& value) {
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::string remainder;
            std::getline(std::cin, remainder);
            if (remainder.find_first_not_of(" \t\r") == std::string::npos)
                return true;
            std::cout << "Enter one valid number only.\n";
            continue;
        }
        if (std::cin.eof())
            return false;
        std::cout << "Invalid input type. Please try again.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

bool readLine(const std::string& prompt, std::string& value) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, value));
}
// Paligfunkcija, kas saglaba gan aktualo inventory, gan transactions atskaiti JSON faila
void saveFiles(const warehouse::Warehouse& stock) {
    stock.saveInventory("data/inventory.json");
    stock.saveReport("data/order_report.json");
}
// Izvada uz ekrana galveno izvelni un instrukcijas lietotajam
void printMenu() {
    std::cout << "\nWarehouse Stock & Order Checker\n"
              << "1. Display inventory\n"
              << "2. Add a new item\n"
              << "3. Restock an item\n"
              << "4. Process a customer order\n"
              << "5. Remove an item from inventory\n"
              << "6. Save and exit\n";
}

} 
// Izvada konsoles izvelni 1-6 darbam ar noliktavas atlikumiem un order apstradi
int main() {
    warehouse::Warehouse stock;
    try {
        stock.load("data/inventory.json"); // Ielādē sākotnējos datus ar nlohmann/json; ja neizdodas, iziet ar kļūdas kodu 1
    } catch (const std::exception& error) {
        std::cerr << "Could not load inventory: " << error.what() << '\n';
        return 1;
    }

    bool running = true;
    while (running) {
        printMenu();
        int choice = 0;
        if (!readNumber("Choose an option: ", choice))
            break;

        try {
            if (choice == 1) {
                stock.display(std::cout);
            } else if (choice == 2) { // 2. izvēle: nolasa jauna item laukus, pievieno to inventory un saglabā JSON failus
                warehouse::Item item{};
                if (!readLine("SKU: ", item.sku) || !readLine("Name: ", item.name) ||
                    !readNumber("Starting stock (0 or more): ", item.stock) ||
                    !readNumber("Reorder level (greater than 0): ", item.reorderLevel) ||
                    !readNumber("Unit price (greater than 0): ", item.unitPrice)) {
                    running = false;
                    continue;
                }
                stock.addItem(std::move(item));
                saveFiles(stock);
                std::cout << "Item added and data saved.\n";
            } else if (choice == 3) { // 3. izvēle: nolasa SKU un restock daudzumu, atjauno atlikumu un saglabā datus
                std::string sku;
                int quantity = 0;
                if (!readLine("SKU to restock: ", sku) ||
                    !readNumber("Quantity to add (greater than 0): ", quantity)) {
                    running = false;
                    continue;
                }
                stock.restock(sku, quantity);
                saveFiles(stock);
                std::cout << "Restock recorded and data saved.\n";
            } else if (choice == 4) { // 4. izvēle: pārbauda un izpilda customer order, izvada kopējo summu un atjauno JSON failus
                std::string sku;
                int quantity = 0;
                if (!readLine("SKU to order: ", sku) ||
                    !readNumber("Order quantity (greater than 0): ", quantity)) {
                    running = false;
                    continue;
                }
                const double total = stock.processOrder(sku, quantity);
                saveFiles(stock);
                std::cout << "Order accepted. Total: $" << std::fixed << std::setprecision(2)
                          << total << "\nReceipt saved to data/order_report.json.\n";
            } else if (choice == 5) { // 5. izvēle: dzēš item pēc SKU no inventory un saglabā atjaunotos datus
                std::string sku;
                if (!readLine("SKU to remove: ", sku)) {
                    running = false;
                    continue;
                }
                stock.removeItem(sku);
                saveFiles(stock);
                std::cout << "Item removed from inventory and data saved.\n";
            } else if (choice == 6) { // 6. izvēle: saglabā inventory un report failus un korekti beidz programmas darbu.
                saveFiles(stock);
                std::cout << "Inventory and transaction report saved. Goodbye.\n";
                return 0;
            } else {
                std::cout << "Choose a menu option from 1 to 6.\n";
            }
        } catch (const std::exception& error) { // Noķer validation, neeksistējoša SKU, nepietiekama stock un JSON kļūdas, lai cikls turpinātos.
            std::cerr << "Error: " << error.what() << '\n';
        }
    }

    try {
        saveFiles(stock); // Drošības saglabāšana, ja ievades plūsma (EOF) pārtrūkst negaidīti.
        std::cout << "\nInput ended. Current data was saved.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Could not save data: " << error.what() << '\n';
        return 1;
    }
}
