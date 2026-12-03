#pragma once // Nodrošina, ka šis header fails tiek iekļauts tikai vienu reizi vienas kompilācijas laikā

#include <iosfwd>
#include <string>
#include <vector>

namespace warehouse {

struct Item { // Struktūra vienai noliktavas precei (SKU, nosaukums, atlikums, reorderLevel un cena)
    std::string sku;
    std::string name;
    int stock;
    int reorderLevel;
    double unitPrice;
};

struct Transaction { // Struktūra vienai reģistrētai darbībai ("order" vai "restock") un tās kopējai summai
    std::string type;
    std::string sku;
    std::string name;
    int quantity;
    double unitPrice;
    double total;
};

class Warehouse { // Galvenā klase noliktavas inventory pārvaldībai, JSON ielādei/saglabāšanai un order apstrādei
public:
    void load(const std::string& path); // Ielādē un validē inventory datus no JSON faila
    void saveInventory(const std::string& path) const; // Saglabā pašreizējo inventory JSON failā.
    void saveReport(const std::string& path) const; // Saglabā sesijas transaction atskaiti un kopsummas JSON failā
    void display(std::ostream& output) const;  // Izvada inventory tabulu un atzīmē LOW STOCK pozīcijas

    void addItem(Item item); // Pievieno jaunu item, ja tas ir korekts un SKU vēl neeksistē
    void removeItem(const std::string& sku); // Dzēš item pēc SKU no inventory
    void restock(const std::string& sku, int quantity); // Palielina preces stock un pieraksta restock transaction
    double processOrder(const std::string& sku, int quantity); // Pārbauda pieejamo stock, izpilda order, samazina atlikumu un atgriež summu

private:
    Item& findItem(const std::string& sku); // Iekšēja palīgfunkcija item atrašanai pēc SKU

    // Vektors kas satur visus noliktavas item objektus un vektors, kas satur visus sesijas transaction objektus
    std::vector<Item> items_;
    std::vector<Transaction> transactions_;
};

}
