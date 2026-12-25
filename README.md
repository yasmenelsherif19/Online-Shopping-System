# Online Shopping System

An academic/practice desktop shopping application built with **C++17** and **Qt 6 Widgets**. It demonstrates four manually implemented data structures in a graphical application.

## Features

- Browse a sample catalog of 10 products.
- Search products by name and filter by category.
- Add products to a cart, remove them, and change quantities.
- Calculate cart totals.
- Validate customer details and available stock during checkout.
- Place orders and process pending orders in arrival order.
- Undo the latest cart action.

## Data structures

| Data structure | Use in the project |
|---|---|
| Array | Fixed product catalog and order items |
| Singly linked list | Shopping cart |
| Stack | Undo cart actions |
| Queue | Pending orders and completed-order history |

## Technologies

- C++17
- Qt 6 Widgets
- CMake

## Project structure

```text
OnlineShoppingSystem/
├── main.cpp
├── CMakeLists.txt
├── README.md
└── images/
    └── README.md
```

## Build requirements

- A C++17 compiler
- Qt 6 with the Widgets module
- CMake 3.16 or newer

## Build instructions

From the project folder, run:

```bash
cmake -S . -B build
cmake --build build
```

Then run the generated `OnlineShoppingSystem` executable from the build output directory.

> Qt 6 must be installed and discoverable by CMake. The exact run path depends on your operating system and generator.

## Product images

The app refers to optional image files under `images/`. If an image is missing, the application draws a built-in emoji placeholder instead. The `images/README.md` file explains the expected filenames.

## Important scope notes

- This is a **desktop demonstration project**, not a deployed online store.
- Product, cart, and order data are kept in memory and reset when the app closes.
- No database, server-side backend, real payment processing, or live delivery integration is included.
- The source code currently contains placeholder team-member names in the About page. Replace them with the correct names (with the team's permission) before presenting the project publicly.

## Academic use

Describe this repository as an **academic/practice project**. Update this README if the implementation changes.
