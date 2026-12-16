# ATLAS MARKET
### Supermarket Management System

**ATLAS MARKET** is a C-based supermarket management system designed to help manage daily supermarket operations, including products, inventory, sales, customers, employees, and business reports.

---

## Features

- **Product Management:** Add, update, search, delete, and restore products.
- **Inventory Management:** Track stock movements, adjust inventory, and monitor low-stock products.
- **Sales Management:** Create invoices, process payments, manage returns, and cancel sales.
- **Customer Management:** Maintain customer records and validate unique identification numbers.
- **Employee Management:** Manage employee information and salaries.
- **Reports & Statistics:** View sales reports, revenue, refunds, net revenue, and top-selling products.
- **PDF Receipts:** Generate and print PDF sales receipts.
- **Data Protection:** Use backup and temporary files to help protect important records during updates.

## Technologies Used

- C Programming Language
- GCC Compiler
- File-based data storage
- libHaru (PDF generation)
- Windows API (ShellExecute)

## Project Structure

```text
ATLAS-MARKET/
├── src/
│   ├── main.c
│   ├── product.c
│   ├── product.h
│   ├── inventory.c
│   ├── inventory.h
│   ├── sales.c
│   ├── sales.h
│   ├── customer.c
│   ├── customer.h
│   ├── employee.c
│   └── employee.h
├── docs/
│   └── screenshots/
├── .gitignore
├── LICENSE
└── README.md
```

## Requirements

- Windows operating system
- GCC compiler
- libHaru PDF library
- Required Windows and GCC runtime libraries

## Build

Compile the project from the root directory using:

```bash
gcc -Wall -Wextra src/main.c src/product.c src/inventory.c src/sales.c src/customer.c src/employee.c -o supermarket.exe -lhpdf -lshell32 -lm
```

## Run

```powershell
.\supermarket.exe
```

## Screenshots

Screenshots of the application will be added here.

## Author

**AYA HAMDIS**

Email: hamdisaya2001@gmail.com

## Copyright

Copyright (c) 2026 AYA HAMDIS. All Rights Reserved.

See the [LICENSE](LICENSE) file for details.