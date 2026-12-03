# Warehouse Stock & Order Checker

## Program

This C++17 console program loads warehouse items from `data/inventory.json`.
Its menu displays low-stock items, adds new SKUs, restocks existing items, and
processes customer orders. It can also remove an entire SKU from inventory.
Each successful change is saved to the inventory file; order and restock
transactions are summarized in
`data/order_report.json`.

The implementation uses an encapsulated `Warehouse` class, a contiguous
`std::vector<Item>` inventory, references for lookups, and RAII-managed
standard-library streams and containers. Numeric input recovers from invalid
types using `cin.clear()` and `cin.ignore()`. The JSON parser validates the
document shape, required fields, value types, and item rules before accepting
inventory data.

## Build and run

From this project directory, compile with:

```text
g++ -std=c++17 -Wall -Wextra -pedantic -static -Iinclude src/main.cpp src/Warehouse.cpp -o warehouse_checker
```

Then run `warehouse_checker` from the project directory so its relative
`data/` paths resolve correctly. Alternatively:

```text
cmake -S . -B build
cmake --build build
```

## JSON library

The external library is **nlohmann/json**, a single-header JSON library not
covered in the course lectures. The application uses it to parse inventory
objects and serialize the updated inventory and transaction report. The
integration example in `src/Warehouse.cpp` reads with `input >> document` and
checks required keys and value types before creating `Item` objects; saving
uses `std::setw(2) << document` to write readable JSON.

Library documentation and source: <https://github.com/nlohmann/json>
(version 3.12.0; header at `include/json.hpp`).

## Self-check test cases

| Input/action | Expected result |
| --- | --- |
| Display the sample inventory | WH-1002 and WH-1004 are marked low stock |
| Order 2 units of WH-1001 | Accepted; total is $2.50 and stock becomes 118 |
| Restock WH-1002 by 3 | Accepted; stock becomes 11 |
| Remove WH-1002 from inventory | SKU disappears from the saved inventory |
| Remove a missing SKU | Rejected with a clear not-found message |
| Add a SKU already in inventory | Rejected with a duplicate-SKU message |
| Enter text for a numeric menu value | Error message; prompt recovers without looping |
| Enter zero/negative order or restock quantity | Rejected; stock is unchanged |
| Order a missing SKU or more than available stock | Rejected with a relevant message |
| Load malformed JSON, missing keys, or an unreadable file | Clear load error; program exits without crashing |

## Demonstration

Starting with the sample file, choose `4`, enter `WH-1001`, and enter `2`.
The program reports a $2.50 total, updates inventory to 118 units, and writes
the order transaction to `data/order_report.json`. Choose `1` to see the
low-stock markers, then `6` to save and exit.

## Bibliography and project

- Course lecture slides supplied for this coursework: Lectures 1-9, 11, and 12
  (C++ input handling, functions, classes, standard-library containers, and
  modern C++ practices).
- nlohmann/json documentation and source:
  <https://github.com/nlohmann/json>
- Project location: `CourseWork/WarehouseStockOrderChecker`.

The source files contain brief comments on the lecture-based design choices,
JSON handling, validation, and stock/order logic.
