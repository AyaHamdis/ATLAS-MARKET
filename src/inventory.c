/*
 * ============================================================
 * ATLAS MARKET - Supermarket Management System
 *
 * Copyright (c) 2026 AYA HAMDIS
 * Author: AYA HAMDIS
 * Email: hamdisaya2001@gmail.com
 *
 * All Rights Reserved.
 *
 * This source code is the intellectual property of AYA HAMDIS.
 * No permission is granted to copy, modify, distribute,
 * publish, or commercially use this software without
 * prior written permission from the copyright owner,
 * except where permitted by applicable law.
 * 
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "product.h"
#include "inventory.h"

#define DATA_FILE "data/products.dat"
#define TEMP_FILE "data/inventory_temp.dat"
#define OLD_FILE "data/products_old.dat"

#define LOW_STOCK_LIMIT 10


/* =========================================
   HELPER 1: Search by Product ID or Barcode
   ========================================= */

static int matchesProduct(Product p, const char *identifier)
{
    char *end;
    long id = strtol(identifier, &end, 10);

    /* If input contains only digits, search by ID */
    if (identifier[0] != '\0' && end != identifier && *end == '\0')
    {
        if (id <= 0 || id > INT_MAX)
            return 0;

        return p.id == (int)id;
    }

    /* Otherwise, search by Barcode */
    return strcmp(p.barcode, identifier) == 0;
}


/* =========================================
   HELPER 2: Update Product Quantity
   mode 1 = Stock In
   mode 2 = Stock Out
   mode 3 = Adjust Stock
   ========================================= */

static int updateQuantity(const char *identifier, int quantity, int mode)
{
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nError opening products file!\n");
        return 0;
    }

    FILE *temp = fopen(TEMP_FILE, "wb");

    if (temp == NULL)
    {
        fclose(file);
        printf("\nError creating temporary file!\n");
        return 0;
    }

    Product p;
    int found = 0;
    int success = 1;
    int insufficientStock = 0;
    int overflow = 0;

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        if (matchesProduct(p, identifier))
        {
            found = 1;

            if (mode == 1)
            {
                if (quantity > INT_MAX - p.quantity)
                    overflow = 1;
                else
                    p.quantity += quantity;
            }
            else if (mode == 2)
            {
                if (quantity > p.quantity)
                    insufficientStock = 1;
                else
                    p.quantity -= quantity;
            }
            else if (mode == 3)
            {
                p.quantity = quantity;
            }
        }

        if (fwrite(&p, sizeof(Product), 1, temp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(file))
        success = 0;

    if (fclose(file) != 0)
        success = 0;

    if (fclose(temp) != 0)
        success = 0;

    if (!success || !found || insufficientStock || overflow)
    {
        remove(TEMP_FILE);

        if (!found)
            printf("\nProduct not found!\n");
        else if (insufficientStock)
            printf("\nNot enough stock available!\n");
        else if (overflow)
            printf("\nQuantity is too large!\n");
        else
            printf("\nError writing inventory data!\n");

        return 0;
    }

    /* Remove an old temporary file if it exists */
    if (remove(OLD_FILE) != 0)
    {
        FILE *check = fopen(OLD_FILE, "rb");

        if (check != NULL)
        {
            fclose(check);
            remove(TEMP_FILE);
            printf("\nCannot remove old temporary file!\n");
            return 0;
        }
    }

    /* Preserve original product file */
    if (rename(DATA_FILE, OLD_FILE) != 0)
    {
        remove(TEMP_FILE);
        printf("\nError preserving original product file!\n");
        return 0;
    }

    /* Replace original file with updated file */
    if (rename(TEMP_FILE, DATA_FILE) != 0)
    {
        printf("\nError updating inventory file!\n");

        if (rename(OLD_FILE, DATA_FILE) == 0)
            printf("Original file recovered successfully.\n");
        else
            printf("WARNING: Keep products_old.dat safe!\n");

        return 0;
    }

    remove(OLD_FILE);

    return 1;
}


/* =========================================
   1. VIEW STOCK
   ========================================= */

void displayStock(void)
{
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nError opening products file!\n");
        return;
    }

    Product p;
    int totalProducts = 0;
    int totalQuantity = 0;

    printf("\n============== INVENTORY STOCK ==============\n");

    printf("%-6s %-16s %-20s %-15s %-10s\n",
           "ID", "Barcode", "Product Name", "Category", "Quantity");

    printf("--------------------------------------------------------------------------\n");

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        printf("%-6d %-16s %-20s %-15s %-10d\n",
               p.id, p.barcode, p.name, p.category, p.quantity);

        totalProducts++;
        totalQuantity += p.quantity;
    }

    if (ferror(file))
        printf("\nError reading product data!\n");

    printf("--------------------------------------------------------------------------\n");
    printf("Total Products: %d\n", totalProducts);
    printf("Total Items in Stock: %d\n", totalQuantity);

    fclose(file);
}


/* =========================================
   2. STOCK IN
   ========================================= */

void stockIn(void)
{
    char identifier[50];
    int quantity;

    printf("\n========== STOCK IN ==========\n");

    printf("Scan Barcode or Enter Product ID: ");

    if (scanf("%49s", identifier) != 1)
    {
        printf("\nInvalid input!\n");
        return;
    }

    printf("Enter Quantity to Add: ");

    if (scanf("%d", &quantity) != 1 || quantity <= 0)
    {
        printf("\nInvalid quantity!\n");
        return;
    }

    if (updateQuantity(identifier, quantity, 1))
        printf("\nStock added successfully!\n");
}


/* =========================================
   3. STOCK OUT
   ========================================= */

void stockOut(void)
{
    char identifier[50];
    int quantity;

    printf("\n========== STOCK OUT ==========\n");

    printf("Scan Barcode or Enter Product ID: ");

    if (scanf("%49s", identifier) != 1)
    {
        printf("\nInvalid input!\n");
        return;
    }

    printf("Enter Quantity to Remove: ");

    if (scanf("%d", &quantity) != 1 || quantity <= 0)
    {
        printf("\nInvalid quantity!\n");
        return;
    }

    if (updateQuantity(identifier, quantity, 2))
        printf("\nStock removed successfully!\n");
}


/* =========================================
   4. LOW STOCK ALERT
   ========================================= */

void lowStockAlert(void)
{
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nError opening products file!\n");
        return;
    }

    Product p;
    int found = 0;

    printf("\n========== LOW STOCK ALERT ==========\n");
    printf("Products with quantity <= %d\n", LOW_STOCK_LIMIT);
    printf("------------------------------------------------\n");

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        if (p.quantity <= LOW_STOCK_LIMIT)
        {
            printf("ID: %d | Barcode: %s | Name: %s | Quantity: %d\n",
                   p.id, p.barcode, p.name, p.quantity);

            found = 1;
        }
    }

    if (ferror(file))
        printf("\nError reading product data!\n");
    else if (!found)
        printf("No low stock products found.\n");

    fclose(file);
}


/* =========================================
   5. CHECK PRODUCT STOCK
   ========================================= */

void checkProductStock(void)
{
    char identifier[50];
    int found = 0;

    Product p;

    printf("\n========== CHECK PRODUCT STOCK ==========\n");

    printf("Scan Barcode or Enter Product ID: ");

    if (scanf("%49s", identifier) != 1)
    {
        printf("\nInvalid input!\n");
        return;
    }

    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nError opening products file!\n");
        return;
    }

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        if (matchesProduct(p, identifier))
        {
            printf("\nProduct Found!\n");
            printf("ID: %d\n", p.id);
            printf("Barcode: %s\n", p.barcode);
            printf("Name: %s\n", p.name);
            printf("Category: %s\n", p.category);
            printf("Price: %.2f\n", p.price);
            printf("Available Quantity: %d\n", p.quantity);

            found = 1;
            break;
        }
    }

    if (ferror(file))
        printf("\nError reading product data!\n");
    else if (!found)
        printf("\nProduct not found!\n");

    fclose(file);
}


/* =========================================
   6. ADJUST STOCK
   ========================================= */

void adjustStock(void)
{
    char identifier[50];
    int quantity;

    printf("\n========== ADJUST STOCK ==========\n");

    printf("Scan Barcode or Enter Product ID: ");

    if (scanf("%49s", identifier) != 1)
    {
        printf("\nInvalid input!\n");
        return;
    }

    printf("Enter Correct Quantity: ");

    if (scanf("%d", &quantity) != 1 || quantity < 0)
    {
        printf("\nInvalid quantity!\n");
        return;
    }

    if (updateQuantity(identifier, quantity, 3))
        printf("\nStock adjusted successfully!\n");
}


/* =========================================
   7. INVENTORY REPORT
   ========================================= */

void inventoryReport(void)
{
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nError opening products file!\n");
        return;
    }

    Product p;

    int totalProducts = 0;
    int totalQuantity = 0;
    float totalValue = 0.0f;

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        totalProducts++;
        totalQuantity += p.quantity;
        totalValue += p.price * p.quantity;
    }

    if (ferror(file))
    {
        printf("\nError reading inventory data!\n");
        fclose(file);
        return;
    }

    fclose(file);

    printf("\n========== INVENTORY REPORT ==========\n");
    printf("Total Products: %d\n", totalProducts);
    printf("Total Items: %d\n", totalQuantity);
    printf("Total Inventory Value: %.2f\n", totalValue);
    printf("======================================\n");
}
