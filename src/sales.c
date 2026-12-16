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
#include <time.h>
#include <limits.h>
#include <ctype.h>
#include <hpdf.h>
#include <windows.h>
#include <shellapi.h>

#include "product.h"
#include "sales.h"


#define SALES_FILE "data/sales.dat"
#define PRODUCTS_FILE "data/products.dat"
#define PRODUCTS_TEMP "data/sales_products_temp.dat"
#define SALES_TEMP "data/sales_temp.dat"
#define RETURNS_FILE "data/returns.dat"

#define SALES_TEMP "data/sales_temp.dat"

#define RETURNS_TEMP "data/returns_temp.dat"
#define PRODUCTS_RETURN_TEMP "data/products_return_temp.dat"
#define RETURNS_BACKUP "data/returns_return_backup.dat"
#define PRODUCTS_RETURN_BACKUP "data/products_return_backup.dat"

#define CANCEL_PRODUCTS_BACKUP "data/cancel_products_backup.dat"
#define CANCEL_SALES_BACKUP "data/cancel_sales_backup.dat"


/* Old Sale structure: used only to read existing sales.dat records. */
typedef struct
{
    int invoiceId;
    char dateTime[30];

    char customerName[50];
    char customerPhone[20];
    char customerAddress[100];

    char paymentMethod[10];
    char status[20];

    int itemCount;
    SaleItem items[MAX_SALE_ITEMS];

    float total;
} LegacySale;


static int migrateSalesFile(void)
{
    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
        return 1; /* No sales file yet. */

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return 0;
    }

    long fileSize = ftell(file);

    if (fileSize < 0)
    {
        fclose(file);
        return 0;
    }

    rewind(file);

    /* Already using the new Sale structure. */
    if (fileSize % (long)sizeof(Sale) == 0)
    {
        fclose(file);
        return 1;
    }

    /* Old file must contain complete LegacySale records. */
    if (fileSize % (long)sizeof(LegacySale) != 0)
    {
        fclose(file);
        printf("Invalid sales file size. Migration stopped.\n");
        return 0;
    }

    FILE *temp = fopen("data/sales_cin_temp.dat", "wb");

    if (temp == NULL)
    {
        fclose(file);
        printf("Cannot create migration file!\n");
        return 0;
    }

    LegacySale oldSale;
    Sale newSaleRecord;
    int success = 1;

    while (fread(&oldSale, sizeof(LegacySale), 1, file) == 1)
    {
        memset(&newSaleRecord, 0, sizeof(Sale));

        newSaleRecord.invoiceId = oldSale.invoiceId;

        strcpy(newSaleRecord.dateTime, oldSale.dateTime);
        strcpy(newSaleRecord.customerName, oldSale.customerName);
        strcpy(newSaleRecord.customerPhone, oldSale.customerPhone);
        strcpy(newSaleRecord.customerAddress, oldSale.customerAddress);

        strcpy(newSaleRecord.paymentMethod, oldSale.paymentMethod);
        strcpy(newSaleRecord.status, oldSale.status);

        newSaleRecord.itemCount = oldSale.itemCount;

        if (newSaleRecord.itemCount < 0 ||
            newSaleRecord.itemCount > MAX_SALE_ITEMS)
        {
            success = 0;
            break;
        }

        memcpy(newSaleRecord.items, oldSale.items,
               sizeof(oldSale.items));

        newSaleRecord.total = oldSale.total;

        if (fwrite(&newSaleRecord, sizeof(Sale), 1, temp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(file))
        success = 0;

    fclose(file);

    if (fclose(temp) != 0)
        success = 0;

    if (!success)
    {
        remove("data/sales_cin_temp.dat");
        printf("Sales migration failed. Original file is unchanged.\n");
        return 0;
    }

    /* Preserve the original file before installing the new one. */
    if (rename(SALES_FILE, "data/sales_pre_cin_migration.dat") != 0)
    {
        remove("data/sales_cin_temp.dat");
        printf("Cannot preserve original sales file!\n");
        return 0;
    }

    if (rename("data/sales_cin_temp.dat", SALES_FILE) != 0)
    {
        rename("data/sales_pre_cin_migration.dat", SALES_FILE);
        printf("Cannot install migrated sales file!\n");
        return 0;
    }

    printf("\nSales records successfully migrated to the new format.\n");
    printf("Original records preserved in sales_pre_cin_migration.dat\n");

    return 1;
}



static void readLine(const char *message, char *buffer, size_t size)
{
    printf("%s", message);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL)
    {
        buffer[0] = '\0';
        return;
    }

    buffer[strcspn(buffer, "\r\n")] = '\0';
}


static int readPositiveNumber(const char *message, int allowZero)
{
    char input[50];
    char *end;
    long value;

    while (1)
    {
        readLine(message, input, sizeof(input));

        value = strtol(input, &end, 10);

        while (*end == ' ' || *end == '\t')
            end++;

        if (end != input && *end == '\0' &&
            value >= (allowZero ? 0 : 1) && value <= INT_MAX)
        {
            return (int)value;
        }

        printf("Invalid number! Try again.\n");
    }
}

static int matchesProduct(Product p, const char *identifier)
{
    char *end;
    long id = strtol(identifier, &end, 10);

    if (identifier[0] != '\0' && end != identifier && *end == '\0')
    {
        if (id <= 0 || id > INT_MAX)
            return 0;

        return p.id == (int)id;
    }

    return strcmp(p.barcode, identifier) == 0;
}

static int findProduct(const char *identifier, Product *result)
{
    FILE *file = fopen(PRODUCTS_FILE, "rb");

    if (file == NULL)
    {
        printf("Error opening products file!\n");
        return 0;
    }

    Product p;
    int found = 0;

    while (fread(&p, sizeof(Product), 1, file) == 1)
    {
        if (matchesProduct(p, identifier))
        {
            *result = p;
            found = 1;
            break;
        }
    }

    fclose(file);
    return found;
}

static int readReturnInt(const char *message, int *value)
{
    char input[50];
    char *end;
    long number;

    readLine(message, input, sizeof(input));

    if (input[0] == '\0')
        return 0;

    number = strtol(input, &end, 10);

    if (end == input || *end != '\0' ||
        number <= 0 || number > INT_MAX)
        return 0;

    *value = (int)number;
    return 1;
}

static int getReturnedQuantity(int invoiceId, int productId)
{
    FILE *file = fopen(RETURNS_FILE, "rb");

    if (file == NULL)
        return 0;

    Return r;
    int total = 0;

    while (fread(&r, sizeof(Return), 1, file) == 1)
    {
        if (r.invoiceId == invoiceId &&
            r.productId == productId)
        {
            if (r.quantity > INT_MAX - total)
            {
                fclose(file);
                return -1;
            }

            total += r.quantity;
        }
    }

    if (ferror(file))
    {
        fclose(file);
        return -1;
    }

    fclose(file);
    return total;
}


static int getInvoiceReturns(int invoiceId, double *refundTotal, int *returnedQuantity)
{
    FILE *file;
    Return r;
    long long quantity = 0;
    double refund = 0.0;

    *refundTotal = 0.0;
    *returnedQuantity = 0;

    file = fopen(RETURNS_FILE, "rb");

    if (file == NULL)
    {
        /* No returns file means no returns have been recorded yet. */
        return 0;
    }

    while (fread(&r, sizeof(Return), 1, file) == 1)
    {
        if (r.invoiceId == invoiceId)
        {
            if (r.quantity < 0 || r.refundAmount < 0)
            {
                fclose(file);
                return -1;
            }

            quantity += r.quantity;
            refund += r.refundAmount;

            if (quantity > INT_MAX)
            {
                fclose(file);
                return -1;
            }
        }
    }

    if (ferror(file))
    {
        fclose(file);
        return -1;
    }

    fclose(file);

    *refundTotal = refund;
    *returnedQuantity = (int)quantity;

    return 0;
}

static int saveReturnAndUpdateStock(Return newReturn)
{
    FILE *products = fopen(PRODUCTS_FILE, "rb");

    if (products == NULL)
    {
        printf("Cannot open products file!\n");
        return 0;
    }

    FILE *productsTemp = fopen(PRODUCTS_RETURN_TEMP, "wb");

    if (productsTemp == NULL)
    {
        fclose(products);
        printf("Cannot create temporary products file!\n");
        return 0;
    }

    Product p;
    int found = 0;
    int success = 1;

    while (fread(&p, sizeof(Product), 1, products) == 1)
    {
        if (p.id == newReturn.productId)
        {
            found = 1;

            if (newReturn.quantity > INT_MAX - p.quantity)
            {
                success = 0;
                break;
            }

            p.quantity += newReturn.quantity;
        }

        if (fwrite(&p, sizeof(Product), 1, productsTemp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(products))
        success = 0;

    fclose(products);

    if (fclose(productsTemp) != 0)
        success = 0;

    if (!success || !found)
    {
        remove(PRODUCTS_RETURN_TEMP);

        if (!found)
            printf("Product not found in inventory!\n");
        else
            printf("Error preparing inventory update!\n");

        return 0;
    }

    FILE *oldReturns = fopen(RETURNS_FILE, "rb");
    FILE *newReturns = fopen(RETURNS_TEMP, "wb");

    if (newReturns == NULL)
    {
        if (oldReturns != NULL)
            fclose(oldReturns);

        remove(PRODUCTS_RETURN_TEMP);
        printf("Cannot create temporary returns file!\n");
        return 0;
    }

    if (oldReturns != NULL)
    {
        char buffer[4096];
        size_t bytes;

        while ((bytes = fread(buffer, 1, sizeof(buffer), oldReturns)) > 0)
        {
            if (fwrite(buffer, 1, bytes, newReturns) != bytes)
            {
                success = 0;
                break;
            }
        }

        if (ferror(oldReturns))
            success = 0;

        fclose(oldReturns);
    }

    if (success &&
        fwrite(&newReturn, sizeof(Return), 1, newReturns) != 1)
        success = 0;

    if (fclose(newReturns) != 0)
        success = 0;

    if (!success)
    {
        remove(PRODUCTS_RETURN_TEMP);
        remove(RETURNS_TEMP);
        printf("Error preparing return data!\n");
        return 0;
    }

    remove(PRODUCTS_RETURN_BACKUP);
    remove(RETURNS_BACKUP);

    if (rename(PRODUCTS_FILE, PRODUCTS_RETURN_BACKUP) != 0)
    {
        remove(PRODUCTS_RETURN_TEMP);
        remove(RETURNS_TEMP);
        printf("Cannot preserve original products file!\n");
        return 0;
    }

    int hadReturns = (rename(RETURNS_FILE, RETURNS_BACKUP) == 0);

    if (rename(PRODUCTS_RETURN_TEMP, PRODUCTS_FILE) != 0)
    {
        rename(PRODUCTS_RETURN_BACKUP, PRODUCTS_FILE);

        if (hadReturns)
            rename(RETURNS_BACKUP, RETURNS_FILE);

        remove(RETURNS_TEMP);
        printf("Could not update inventory. Original files restored.\n");
        return 0;
    }

    if (rename(RETURNS_TEMP, RETURNS_FILE) != 0)
    {
        remove(PRODUCTS_FILE);
        rename(PRODUCTS_RETURN_BACKUP, PRODUCTS_FILE);

        if (hadReturns)
            rename(RETURNS_BACKUP, RETURNS_FILE);

        printf("Could not save return. Original files restored.\n");
        return 0;
    }

    remove(PRODUCTS_RETURN_BACKUP);
    remove(RETURNS_BACKUP);

    return 1;
}

static int getNextInvoiceId(void)
{
    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
        return 1;

    Sale sale;
    int highestId = 0;

    while (fread(&sale, sizeof(Sale), 1, file) == 1)
    {
        if (sale.invoiceId > highestId)
            highestId = sale.invoiceId;
    }

    fclose(file);

    if (highestId == INT_MAX)
        return 0;

    return highestId + 1;
}

static int saveSaleAndUpdateStock(Sale sale)
{
    FILE *products = fopen(PRODUCTS_FILE, "rb");

    if (products == NULL)
    {
        printf("Cannot open products file!\n");
        return 0;
    }

    FILE *productsTemp = fopen(PRODUCTS_TEMP, "wb");

    if (productsTemp == NULL)
    {
        fclose(products);
        printf("Cannot create temporary products file!\n");
        return 0;
    }

    Product p;
    int success = 1;

    while (fread(&p, sizeof(Product), 1, products) == 1)
    {
        for (int i = 0; i < sale.itemCount; i++)
        {
            if (p.id == sale.items[i].productId)
            {
                if (p.quantity < sale.items[i].quantity)
                {
                    success = 0;
                    break;
                }

                p.quantity -= sale.items[i].quantity;
            }
        }

        if (!success || fwrite(&p, sizeof(Product), 1, productsTemp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(products))
        success = 0;

    fclose(products);

    if (fclose(productsTemp) != 0)
        success = 0;

    if (!success)
    {
        remove(PRODUCTS_TEMP);
        printf("Error preparing stock update. Sale was not saved.\n");
        return 0;
    }

    /* Prepare a temporary sales file containing old and new sales. */
    FILE *oldSales = fopen(SALES_FILE, "rb");
    FILE *newSales = fopen(SALES_TEMP, "wb");

    if (newSales == NULL)
    {
        if (oldSales != NULL)
            fclose(oldSales);

        remove(PRODUCTS_TEMP);
        printf("Cannot create temporary sales file!\n");
        return 0;
    }

    if (oldSales != NULL)
    {
        char buffer[4096];
        size_t bytes;

        while ((bytes = fread(buffer, 1, sizeof(buffer), oldSales)) > 0)
        {
            if (fwrite(buffer, 1, bytes, newSales) != bytes)
            {
                success = 0;
                break;
            }
        }

        if (ferror(oldSales))
            success = 0;

        fclose(oldSales);
    }

    if (success && fwrite(&sale, sizeof(Sale), 1, newSales) != 1)
        success = 0;

    if (fclose(newSales) != 0)
        success = 0;

    if (!success)
    {
        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);
        printf("Error preparing sales data!\n");
        return 0;
    }

    /*
       Install the prepared files.
       Keep temporary copies of the original files for rollback.
    */
    remove("data/sales_products_backup.dat");
    remove("data/sales_old.dat");

    if (rename(PRODUCTS_FILE, "data/sales_products_backup.dat") != 0)
    {
        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);
        printf("Cannot preserve original products file!\n");
        return 0;
    }

    int hadSalesFile = (rename(SALES_FILE, "data/sales_old.dat") == 0);

    if (rename(PRODUCTS_TEMP, PRODUCTS_FILE) != 0)
    {
        rename("data/sales_products_backup.dat", PRODUCTS_FILE);

        if (hadSalesFile)
            rename("data/sales_old.dat", SALES_FILE);

        remove(SALES_TEMP);
        printf("Could not update products file. Original files restored.\n");
        return 0;
    }

    if (rename(SALES_TEMP, SALES_FILE) != 0)
    {
        remove(PRODUCTS_FILE);
        rename("data/sales_products_backup.dat", PRODUCTS_FILE);

        if (hadSalesFile)
            rename("data/sales_old.dat", SALES_FILE);

        printf("Could not save sale. Original files restored.\n");
        return 0;
    }

    remove("data/sales_products_backup.dat");
    remove("data/sales_old.dat");

    return 1;
}
/* Check whether an invoice has any previous product returns.
   Returns: 1 = has returns, 0 = no returns, -1 = read error. */
static int hasReturnsForInvoice(int invoiceId)
{
    FILE *file = fopen(RETURNS_FILE, "rb");

    if (file == NULL)
        return 0;

    Return r;
    int found = 0;

    while (fread(&r, sizeof(Return), 1, file) == 1)
    {
        if (r.invoiceId == invoiceId)
        {
            found = 1;
            break;
        }
    }

    if (ferror(file))
    {
        fclose(file);
        return -1;
    }

    fclose(file);
    return found;
}


/* Restore stock and update the invoice status safely. */
static int saveCancelledSaleAndRestoreStock(Sale cancelledSale)
{
    FILE *products = fopen(PRODUCTS_FILE, "rb");

    if (products == NULL)
    {
        printf("Cannot open products file!\n");
        return 0;
    }

    FILE *productsTemp = fopen(PRODUCTS_TEMP, "wb");

    if (productsTemp == NULL)
    {
        fclose(products);
        printf("Cannot create temporary products file!\n");
        return 0;
    }

    int found[MAX_SALE_ITEMS] = {0};
    int success = 1;
    Product p;

    /* Prepare products file with restored quantities. */
    while (fread(&p, sizeof(Product), 1, products) == 1)
    {
        int quantityToRestore = 0;

        for (int i = 0; i < cancelledSale.itemCount; i++)
        {
            if (p.id == cancelledSale.items[i].productId)
            {
                found[i] = 1;

                if (cancelledSale.items[i].quantity <= 0 ||
                    cancelledSale.items[i].quantity >
                        INT_MAX - quantityToRestore)
                {
                    success = 0;
                    break;
                }

                quantityToRestore += cancelledSale.items[i].quantity;
            }
        }

        if (!success)
            break;

        if (p.quantity < 0 ||
            quantityToRestore > INT_MAX - p.quantity)
        {
            success = 0;
            break;
        }

        p.quantity += quantityToRestore;

        if (fwrite(&p, sizeof(Product), 1, productsTemp) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(products))
        success = 0;

    fclose(products);

    if (fclose(productsTemp) != 0)
        success = 0;

    for (int i = 0; i < cancelledSale.itemCount; i++)
    {
        if (!found[i])
            success = 0;
    }

    if (!success)
    {
        remove(PRODUCTS_TEMP);
        printf("Cannot prepare inventory restoration!\n");
        return 0;
    }

    /* Prepare sales file with the updated invoice status. */
    FILE *oldSales = fopen(SALES_FILE, "rb");
    FILE *newSales = fopen(SALES_TEMP, "wb");

    if (oldSales == NULL || newSales == NULL)
    {
        if (oldSales != NULL)
            fclose(oldSales);

        if (newSales != NULL)
            fclose(newSales);

        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);

        printf("Cannot prepare sales file!\n");
        return 0;
    }

    Sale currentSale;
    int updatedCount = 0;

    while (fread(&currentSale, sizeof(Sale), 1, oldSales) == 1)
    {
        if (currentSale.invoiceId == cancelledSale.invoiceId)
        {
            currentSale = cancelledSale;
            updatedCount++;
        }

        if (fwrite(&currentSale, sizeof(Sale), 1, newSales) != 1)
        {
            success = 0;
            break;
        }
    }

    if (ferror(oldSales))
        success = 0;

    if (updatedCount != 1)
        success = 0;

    fclose(oldSales);

    if (fclose(newSales) != 0)
        success = 0;

    if (!success)
    {
        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);
        printf("Cannot prepare cancelled invoice!\n");
        return 0;
    }

    /* Preserve original files before replacing them. */
    remove(CANCEL_PRODUCTS_BACKUP);
    remove(CANCEL_SALES_BACKUP);

    if (rename(PRODUCTS_FILE, CANCEL_PRODUCTS_BACKUP) != 0)
    {
        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);
        printf("Cannot backup original products file!\n");
        return 0;
    }

    if (rename(SALES_FILE, CANCEL_SALES_BACKUP) != 0)
    {
        rename(CANCEL_PRODUCTS_BACKUP, PRODUCTS_FILE);

        remove(PRODUCTS_TEMP);
        remove(SALES_TEMP);

        printf("Cannot backup original sales file!\n");
        return 0;
    }

    /* Install updated products file. */
    if (rename(PRODUCTS_TEMP, PRODUCTS_FILE) != 0)
    {
        rename(CANCEL_PRODUCTS_BACKUP, PRODUCTS_FILE);
        rename(CANCEL_SALES_BACKUP, SALES_FILE);

        remove(SALES_TEMP);

        printf("Inventory update failed. Original files restored.\n");
        return 0;
    }

    /* Install updated sales file. */
    if (rename(SALES_TEMP, SALES_FILE) != 0)
    {
        remove(PRODUCTS_FILE);

        rename(CANCEL_PRODUCTS_BACKUP, PRODUCTS_FILE);
        rename(CANCEL_SALES_BACKUP, SALES_FILE);

        printf("Sale cancellation failed. Original files restored.\n");
        return 0;
    }

    remove(CANCEL_PRODUCTS_BACKUP);
    remove(CANCEL_SALES_BACKUP);

    return 1;
}

void newSale(void)
{
    if (!migrateSalesFile())
        {
            printf("Cannot continue because sales data migration failed.\n");
            return;
        }
    Sale sale = {0};
    Product product;
    char identifier[50];
    char answer[10];

    printf("\n========== NEW SALE ==========\n");

    sale.invoiceId = getNextInvoiceId();

    if (sale.invoiceId == 0)
    {
        printf("Cannot generate invoice number!\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *currentTime = localtime(&now);

    if (currentTime == NULL)
    {
        printf("Cannot get current date and time!\n");
        return;
    }

    strftime(sale.dateTime, sizeof(sale.dateTime),
             "%Y-%m-%d %H:%M:%S", currentTime);

    strcpy(sale.status, "Completed");

    printf("Invoice Number: INV-%06d\n", sale.invoiceId);
    printf("Date: %s\n", sale.dateTime);

    printf("\n--- ADD PRODUCTS ---\n");

    while (sale.itemCount < MAX_SALE_ITEMS)
    {
        readLine("\nScan Barcode or Enter Product ID (0 to finish): ",
                 identifier, sizeof(identifier));

        if (strcmp(identifier, "0") == 0)
            break;

        if (identifier[0] == '\0')
        {
            printf("Please enter a valid ID or barcode.\n");
            continue;
        }

        if (!findProduct(identifier, &product))
        {
            printf("Product not found!\n");
            continue;
        }

        printf("\nProduct: %s\n", product.name);
        printf("Price: %.2f MAD\n", product.price);
        printf("Available Quantity: %d\n", product.quantity);

        int existingIndex = -1;

        for (int i = 0; i < sale.itemCount; i++)
        {
            if (sale.items[i].productId == product.id)
            {
                existingIndex = i;
                break;
            }
        }

        int alreadyAdded = 0;

        if (existingIndex >= 0)
            alreadyAdded = sale.items[existingIndex].quantity;

        int available = product.quantity - alreadyAdded;

        if (available <= 0)
        {
            printf("No more available quantity for this product!\n");
            continue;
        }

        printf("Available for this sale: %d\n", available);

        int quantity = readPositiveNumber("Enter Quantity: ", 0);

        if (quantity == 0)
            continue;

        if (quantity > available)
        {
            printf("Not enough stock! Available: %d\n", available);
            continue;
        }

        if (existingIndex >= 0)
        {
            SaleItem *item = &sale.items[existingIndex];

            item->quantity += quantity;
            item->subtotal = item->quantity * item->unitPrice;
        }
        else
        {
            SaleItem *item = &sale.items[sale.itemCount];

            item->productId = product.id;
            strcpy(item->barcode, product.barcode);
            strcpy(item->productName, product.name);
            item->quantity = quantity;
            item->unitPrice = product.price;
            item->subtotal = quantity * product.price;

            sale.itemCount++;
        }

        printf("Product added to sale successfully!\n");
    }

    if (sale.itemCount == 0)
    {
        printf("\nNo products added. Sale cancelled.\n");
        return;
    }

    sale.total = 0.0f;

    printf("\n========== SALE SUMMARY ==========\n");
    printf("%-20s %-8s %-12s %-12s\n",
           "Product", "Qty", "Unit Price", "Subtotal");

    for (int i = 0; i < sale.itemCount; i++)
    {
        printf("%-20s %-8d %-12.2f %-12.2f\n",
               sale.items[i].productName,
               sale.items[i].quantity,
               sale.items[i].unitPrice,
               sale.items[i].subtotal);

        sale.total += sale.items[i].subtotal;
    }

    printf("----------------------------------------------\n");
    printf("TOTAL: %.2f MAD\n", sale.total);

    readLine("\nCustomer Name (Enter to skip): ",
             sale.customerName, sizeof(sale.customerName));

    if (sale.customerName[0] != '\0')
    {
        readLine("Customer Phone: ",
                 sale.customerPhone, sizeof(sale.customerPhone));

        readLine("Customer Address: ",
                 sale.customerAddress, sizeof(sale.customerAddress));
        readLine("Customer CIN (Enter to skip): ",
                sale.customerCIN, sizeof(sale.customerCIN));
    }

    while (1)
    {
        readLine("\nPayment Method (Cash/Card): ",
                 sale.paymentMethod, sizeof(sale.paymentMethod));

        if (strcmp(sale.paymentMethod, "Cash") == 0 ||
            strcmp(sale.paymentMethod, "cash") == 0)
        {
            strcpy(sale.paymentMethod, "Cash");
            break;
        }

        if (strcmp(sale.paymentMethod, "Card") == 0 ||
            strcmp(sale.paymentMethod, "card") == 0)
        {
            strcpy(sale.paymentMethod, "Card");
            break;
        }

        printf("Invalid payment method! Enter Cash or Card.\n");
    }

    readLine("\nConfirm Sale? (Y/N): ", answer, sizeof(answer));

    if (strcmp(answer, "Y") != 0 && strcmp(answer, "y") != 0)
    {
        printf("\nSale cancelled. No changes made.\n");
        return;
    }

    if (saveSaleAndUpdateStock(sale))
    {
        printf("\n====================================\n");
        printf("       SALE COMPLETED!\n");
        printf("Invoice Number: INV-%06d\n", sale.invoiceId);
        printf("Total: %.2f MAD\n", sale.total);
        printf("Payment: %s\n", sale.paymentMethod);
        printf("Stock updated successfully!\n");
        printf("====================================\n");
    }
}

/* These functions will be implemented in the next stages. */


void displayAllSales(void)
{
    if (!migrateSalesFile())
    {
        printf("Cannot display sales because migration failed.\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo sales records found!\n");
        return;
    }

    Sale sale;
    int count = 0;

    printf("\n");
    printf("================================================================================\n");
    printf("                              ALL SALES RECORDS\n");
    printf("================================================================================\n");

    printf("%-12s %-20s %-20s %-8s %-12s %-10s %-12s\n",
           "Invoice",
           "Date",
           "Customer",
           "Items",
           "Total",
           "Payment",
           "Status");

    printf("--------------------------------------------------------------------------------\n");

    while (fread(&sale, sizeof(Sale), 1, file) == 1)
    {
        char invoice[20];

        sprintf(invoice, "INV-%06d", sale.invoiceId);

        printf("%-12s %-20s %-20s %-8d %-12.2f %-10s %-12s\n",
               invoice,
               sale.dateTime,
               sale.customerName[0] != '\0' ? sale.customerName : "Walk-in",
               sale.itemCount,
               sale.total,
               sale.paymentMethod,
               sale.status);

        count++;
    }

    if (ferror(file))
    {
        printf("\nError reading sales records!\n");
    }

    printf("--------------------------------------------------------------------------------\n");
    printf("Total Sales Records: %d\n", count);
    printf("================================================================================\n");

    fclose(file);
}


static int containsIgnoreCase(const char *text, const char *search)
{
    if (search[0] == '\0')
        return 0;

    size_t searchLength = strlen(search);

    for (size_t i = 0; text[i] != '\0'; i++)
    {
        size_t j = 0;

        while (j < searchLength &&
               text[i + j] != '\0' &&
               tolower((unsigned char)text[i + j]) ==
               tolower((unsigned char)search[j]))
        {
            j++;
        }

        if (j == searchLength)
            return 1;
    }

    return 0;
}

static void printSaleDetails(const Sale *sale)
{
    printf("\n========================================\n");
    printf("              SALE DETAILS\n");
    printf("========================================\n");

    printf("Invoice Number : INV-%06d\n", sale->invoiceId);
    printf("Date           : %s\n", sale->dateTime);
    printf("Customer       : %s\n",
           sale->customerName[0] ? sale->customerName : "Walk-in");
    printf("Phone          : %s\n",
           sale->customerPhone[0] ? sale->customerPhone : "Not provided");
    printf("Address        : %s\n",
           sale->customerAddress[0] ? sale->customerAddress : "Not provided");
    printf("CIN            : %s\n",
           sale->customerCIN[0] ? sale->customerCIN : "Not provided");
    printf("Payment        : %s\n", sale->paymentMethod);
    printf("Status         : %s\n", sale->status);

    printf("----------------------------------------\n");
    printf("%-20s %-6s %-12s %-12s\n",
           "Product", "Qty", "Unit Price", "Subtotal");
    printf("----------------------------------------\n");

    for (int i = 0; i < sale->itemCount; i++)
    {
        printf("%-20s %-6d %-12.2f %-12.2f\n",
               sale->items[i].productName,
               sale->items[i].quantity,
               sale->items[i].unitPrice,
               sale->items[i].subtotal);
    }

    printf("----------------------------------------\n");
    printf("TOTAL: %.2f MAD\n", sale->total);
    printf("========================================\n");
}


void searchSale(void)
{
    if (!migrateSalesFile())
    {
        printf("Cannot search sales because migration failed.\n");
        return;
    }

    int choice;
    char search[100];

    printf("\n========== SEARCH SALE ==========\n");
    printf("1. Search by Invoice Number\n");
    printf("2. Search by Customer Name\n");
    printf("3. Search by Customer CIN\n");
    printf("0. Back\n");

    choice = readPositiveNumber("Enter your choice: ", 1);

    if (choice == 0)
        return;

    if (choice < 1 || choice > 3)
    {
        printf("Invalid choice!\n");
        return;
    }

    readLine("Enter search value: ", search, sizeof(search));

    if (search[0] == '\0')
    {
        printf("Search value cannot be empty!\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("No sales records found!\n");
        return;
    }

    Sale sale;
    int found = 0;
    int invoiceNumber = 0;

    if (choice == 1)
    {
        char *value = search;

        if (strncmp(value, "INV-", 4) == 0 ||
            strncmp(value, "inv-", 4) == 0)
        {
            value += 4;
        }

        char *end;
        long number = strtol(value, &end, 10);

        while (*end == ' ' || *end == '\t')
            end++;

        if (end == value || *end != '\0' ||
            number <= 0 || number > INT_MAX)
        {
            printf("Invalid invoice number!\n");
            fclose(file);
            return;
        }

        invoiceNumber = (int)number;
    }

    while (fread(&sale, sizeof(Sale), 1, file) == 1)
    {
        int match = 0;

        if (choice == 1)
        {
            match = (sale.invoiceId == invoiceNumber);
        }
        else if (choice == 2)
        {
            match = containsIgnoreCase(sale.customerName, search);
        }
        else if (choice == 3)
        {
            match = (strcmp(sale.customerCIN, search) == 0);
        }

        if (match)
        {
            printSaleDetails(&sale);
            found++;
        }

        if (choice == 1 && found > 0)
            break;
    }

    if (ferror(file))
        printf("\nError reading sales file!\n");
    else if (found == 0)
        printf("\nSale not found!\n");
    else
        printf("\nTotal matching records: %d\n", found);

    fclose(file);
}




void salesHistory(void)
{
    if (!migrateSalesFile())
    {
        printf("Cannot display sales history because migration failed.\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo sales history found!\n");
        return;
    }

    Sale *sales = malloc(1000 * sizeof(Sale));

    if (sales == NULL)
    {
        printf("\nMemory allocation failed!\n");
        fclose(file);
        return;
    }

    int count = 0;

    while (count < 1000 &&
           fread(&sales[count], sizeof(Sale), 1, file) == 1)
    {
        count++;
    }

    if (ferror(file))
    {
        printf("\nError reading sales history!\n");
        fclose(file);
        free(sales);
        return;
    }

    fclose(file);

    if (count == 0)
    {
        printf("\nNo sales records found!\n");
        free(sales);
        return;
    }

    /* Sort sales from newest to oldest. */
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = i + 1; j < count; j++)
        {
            if (strcmp(sales[i].dateTime,
                       sales[j].dateTime) < 0)
            {
                Sale temp = sales[i];
                sales[i] = sales[j];
                sales[j] = temp;
            }
        }
    }

    printf("\n");
    printf("====================================================================================================\n");
    printf("                                      SALES HISTORY\n");
    printf("====================================================================================================\n");

    printf("%-12s %-20s %-16s %-12s %12s %12s %12s\n",
           "Invoice",
           "Date",
           "Customer",
           "Status",
           "Gross",
           "Refund",
           "Net");

    printf("----------------------------------------------------------------------------------------------------\n");

    double grossTotal = 0.0;
    double refundTotal = 0.0;
    double netTotal = 0.0;

    long long netUnitsSold = 0;

    int completedCount = 0;
    int cancelledCount = 0;

    for (int i = 0; i < count; i++)
    {
        char invoice[20];

        sprintf(invoice, "INV-%06d", sales[i].invoiceId);

        double invoiceRefund = 0.0;
        int returnedQuantity = 0;

        double invoiceNet = 0.0;

        if (strcmp(sales[i].status, "Completed") == 0)
        {
            if (getInvoiceReturns(sales[i].invoiceId,
                                  &invoiceRefund,
                                  &returnedQuantity) != 0)
            {
                printf("\nError reading returns for invoice %s!\n",
                       invoice);

                free(sales);
                return;
            }

            long long soldQuantity = 0;

            for (int j = 0; j < sales[i].itemCount; j++)
            {
                soldQuantity += sales[i].items[j].quantity;
            }

            if (returnedQuantity > soldQuantity)
            {
                printf("\nInvalid return quantity for invoice %s!\n",
                       invoice);

                free(sales);
                return;
            }

            invoiceNet = sales[i].total - invoiceRefund;

            grossTotal += sales[i].total;
            refundTotal += invoiceRefund;
            netTotal += invoiceNet;

            netUnitsSold += soldQuantity - returnedQuantity;

            completedCount++;
        }
        else if (strcmp(sales[i].status, "Cancelled") == 0)
        {
            cancelledCount++;
        }

        printf("%-12s %-20s %-16.16s %-12s",
               invoice,
               sales[i].dateTime,
               sales[i].customerName[0] != '\0'
                   ? sales[i].customerName
                   : "Walk-in",
               sales[i].status);

        if (strcmp(sales[i].status, "Completed") == 0)
        {
            printf(" %12.2f %12.2f %12.2f\n",
                   sales[i].total,
                   invoiceRefund,
                   invoiceNet);
        }
        else
        {
            printf(" %12.2f %12.2f %12.2f\n",
                   0.0,
                   0.0,
                   0.0);
        }
    }

    printf("----------------------------------------------------------------------------------------------------\n");

    printf("Total Sales Records : %d\n", count);
    printf("Completed Invoices : %d\n", completedCount);
    printf("Cancelled Invoices : %d\n", cancelledCount);

    printf("\nGross Sales         : %.2f MAD\n", grossTotal);
    printf("Total Refunds       : %.2f MAD\n", refundTotal);
    printf("NET SALES           : %.2f MAD\n", netTotal);

    printf("Net Units Sold      : %lld\n", netUnitsSold);

    printf("====================================================================================================\n");

    /* Allow user to view one sale in detail. */
    char answer[10];

    readLine("\nDo you want to view a sale's details? (Y/N): ",
             answer, sizeof(answer));

    if (strcmp(answer, "Y") == 0 ||
        strcmp(answer, "y") == 0)
    {
        int invoiceId = readPositiveNumber(
            "Enter Invoice ID (example: 2): ", 0);

        int found = 0;

        for (int i = 0; i < count; i++)
        {
            if (sales[i].invoiceId == invoiceId)
            {
                printSaleDetails(&sales[i]);
                found = 1;
                break;
            }
        }

        if (!found)
        {
            printf("\nInvoice not found in sales history!\n");
        }
    }

    free(sales);
}


void dailySalesReport(void)
{
    if (!migrateSalesFile())
    {
        printf("\nCannot generate daily sales report because migration failed.\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo sales records found!\n");
        return;
    }

    Sale *sales = malloc(1000 * sizeof(Sale));

    if (sales == NULL)
    {
        printf("\nMemory allocation failed!\n");
        fclose(file);
        return;
    }

    int count = 0;

    while (count < 1000 &&
           fread(&sales[count], sizeof(Sale), 1, file) == 1)
    {
        count++;
    }

    if (ferror(file))
    {
        printf("\nError reading sales file!\n");
        fclose(file);
        free(sales);
        return;
    }

    fclose(file);

    /* Get today's date. */
    time_t now = time(NULL);
    struct tm *currentTime = localtime(&now);

    if (currentTime == NULL)
    {
        printf("\nUnable to get current date!\n");
        free(sales);
        return;
    }

    char today[11];

    strftime(today, sizeof(today), "%Y-%m-%d", currentTime);

    int invoiceCount = 0;
    long long grossProducts = 0;
    long long returnedProducts = 0;

    double grossTotal = 0.0;
    double refundTotal = 0.0;
    double netTotal = 0.0;

    printf("\n");
    printf("====================================================================================================\n");
    printf("                                      DAILY SALES REPORT\n");
    printf("====================================================================================================");

    printf("\nReport Date: %s\n", today);

    printf("----------------------------------------------------------------------------------------------------\n");

    printf("%-12s %-12s %-16s %12s %12s %12s\n",
           "Invoice",
           "Time",
           "Customer",
           "Gross",
           "Refund",
           "Net");

    printf("----------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++)
    {
        if (strncmp(sales[i].dateTime, today, 10) == 0 &&
            strcmp(sales[i].status, "Completed") == 0)
        {
            char invoice[20];
            char saleTime[20];

            sprintf(invoice, "INV-%06d", sales[i].invoiceId);

            strncpy(saleTime, sales[i].dateTime + 11,
                    sizeof(saleTime) - 1);
            saleTime[sizeof(saleTime) - 1] = '\0';

            double invoiceRefund = 0.0;
            int invoiceReturned = 0;

            if (getInvoiceReturns(sales[i].invoiceId,
                                  &invoiceRefund,
                                  &invoiceReturned) != 0)
            {
                printf("\nError reading returns for invoice %s!\n",
                       invoice);

                free(sales);
                return;
            }

            long long invoiceSold = 0;

            for (int j = 0; j < sales[i].itemCount; j++)
            {
                invoiceSold += sales[i].items[j].quantity;
            }

            if (invoiceReturned > invoiceSold)
            {
                printf("\nInvalid return quantity for invoice %s!\n",
                       invoice);

                free(sales);
                return;
            }

            double invoiceNet = sales[i].total - invoiceRefund;

            printf("%-12s %-12s %-16.16s %12.2f %12.2f %12.2f\n",
                   invoice,
                   saleTime,
                   sales[i].customerName[0] != '\0'
                       ? sales[i].customerName
                       : "Walk-in",
                   sales[i].total,
                   invoiceRefund,
                   invoiceNet);

            invoiceCount++;

            grossTotal += sales[i].total;
            refundTotal += invoiceRefund;
            netTotal += invoiceNet;

            grossProducts += invoiceSold;
            returnedProducts += invoiceReturned;
        }
    }

    printf("----------------------------------------------------------------------------------------------------\n");

    if (invoiceCount == 0)
    {
        printf("No completed sales found for today.\n");
    }

    printf("Total Completed Invoices : %d\n", invoiceCount);
    printf("Gross Products Sold      : %lld\n", grossProducts);
    printf("Returned Products        : %lld\n",
           returnedProducts);

    printf("Net Products Sold        : %lld\n",
           grossProducts - returnedProducts);

    printf("\nGross Sales              : %.2f MAD\n", grossTotal);
    printf("Total Refunds            : %.2f MAD\n", refundTotal);
    printf("NET DAILY SALES          : %.2f MAD\n", netTotal);

    printf("====================================================================================================\n");

    free(sales);
}


void salesReportByDateRange(void)
{
    if (!migrateSalesFile())
    {
        printf("\nCannot generate report because migration failed.\n");
        return;
    }

    char startDate[20];
    char endDate[20];

    printf("\n========== SALES REPORT BY DATE RANGE ==========\n");

    readLine("Enter Start Date (YYYY-MM-DD): ",
             startDate, sizeof(startDate));

    readLine("Enter End Date (YYYY-MM-DD): ",
             endDate, sizeof(endDate));

    if (startDate[0] == '\0' || endDate[0] == '\0')
    {
        printf("\nDate cannot be empty!\n");
        return;
    }

    struct tm start = {0};
    struct tm end = {0};

    int sy, sm, sd;
    int ey, em, ed;

    if (strlen(startDate) != 10 ||
        strlen(endDate) != 10 ||
        sscanf(startDate, "%4d-%2d-%2d", &sy, &sm, &sd) != 3 ||
        sscanf(endDate, "%4d-%2d-%2d", &ey, &em, &ed) != 3)
    {
        printf("\nInvalid date format! Use YYYY-MM-DD.\n");
        return;
    }

    start.tm_year = sy - 1900;
    start.tm_mon = sm - 1;
    start.tm_mday = sd;

    end.tm_year = ey - 1900;
    end.tm_mon = em - 1;
    end.tm_mday = ed;

    start.tm_isdst = -1;
    end.tm_isdst = -1;

    time_t startTime = mktime(&start);
    time_t endTime = mktime(&end);

    if (startTime == (time_t)-1 ||
        endTime == (time_t)-1 ||
        start.tm_year != sy - 1900 ||
        start.tm_mon != sm - 1 ||
        start.tm_mday != sd ||
        end.tm_year != ey - 1900 ||
        end.tm_mon != em - 1 ||
        end.tm_mday != ed ||
        startTime > endTime)
    {
        printf("\nInvalid date range!\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo sales records found!\n");
        return;
    }

    Sale *sales = malloc(1000 * sizeof(Sale));

    if (sales == NULL)
    {
        printf("\nMemory allocation failed!\n");
        fclose(file);
        return;
    }

    int count = 0;

    while (count < 1000 &&
           fread(&sales[count], sizeof(Sale), 1, file) == 1)
    {
        count++;
    }

    if (ferror(file))
    {
        printf("\nError reading sales file!\n");
        fclose(file);
        free(sales);
        return;
    }

    fclose(file);

    int invoiceCount = 0;

    long long grossProducts = 0;
    long long returnedProducts = 0;

    double grossTotal = 0.0;
    double refundTotal = 0.0;
    double netTotal = 0.0;

    printf("\n");
    printf("====================================================================================================\n");
    printf("                                SALES REPORT BY DATE RANGE\n");
    printf("====================================================================================================\n");

    printf("Start Date: %s\n", startDate);
    printf("End Date  : %s\n", endDate);

    printf("----------------------------------------------------------------------------------------------------\n");

    printf("%-12s %-20s %-16s %12s %12s %12s\n",
           "Invoice",
           "Date",
           "Customer",
           "Gross",
           "Refund",
           "Net");

    printf("----------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++)
    {
        if (strcmp(sales[i].status, "Completed") != 0)
        {
            continue;
        }

        struct tm saleDate = {0};
        int y, m, d;

        if (sscanf(sales[i].dateTime, "%4d-%2d-%2d",
                   &y, &m, &d) != 3)
        {
            continue;
        }

        saleDate.tm_year = y - 1900;
        saleDate.tm_mon = m - 1;
        saleDate.tm_mday = d;
        saleDate.tm_isdst = -1;

        time_t saleTime = mktime(&saleDate);

        if (saleTime == (time_t)-1)
        {
            continue;
        }

        if (saleTime < startTime || saleTime > endTime)
        {
            continue;
        }

        char invoice[20];

        sprintf(invoice, "INV-%06d", sales[i].invoiceId);

        double invoiceRefund = 0.0;
        int invoiceReturned = 0;

        if (getInvoiceReturns(sales[i].invoiceId,
                              &invoiceRefund,
                              &invoiceReturned) != 0)
        {
            printf("\nError reading returns for invoice %s!\n",
                   invoice);

            free(sales);
            return;
        }

        long long invoiceSold = 0;

        for (int j = 0; j < sales[i].itemCount; j++)
        {
            invoiceSold += sales[i].items[j].quantity;
        }

        if (invoiceReturned > invoiceSold)
        {
            printf("\nInvalid return quantity for invoice %s!\n",
                   invoice);

            free(sales);
            return;
        }

        double invoiceNet = sales[i].total - invoiceRefund;

        printf("%-12s %-20s %-16.16s %12.2f %12.2f %12.2f\n",
               invoice,
               sales[i].dateTime,
               sales[i].customerName[0] != '\0'
                   ? sales[i].customerName
                   : "Walk-in",
               sales[i].total,
               invoiceRefund,
               invoiceNet);

        invoiceCount++;

        grossTotal += sales[i].total;
        refundTotal += invoiceRefund;
        netTotal += invoiceNet;

        grossProducts += invoiceSold;
        returnedProducts += invoiceReturned;
    }

    printf("----------------------------------------------------------------------------------------------------\n");

    if (invoiceCount == 0)
    {
        printf("No completed sales found in this date range.\n");
    }

    printf("Total Completed Invoices : %d\n", invoiceCount);

    printf("Gross Products Sold      : %lld\n", grossProducts);
    printf("Returned Products        : %lld\n", returnedProducts);
    printf("Net Products Sold        : %lld\n",
           grossProducts - returnedProducts);

    printf("\nGross Sales              : %.2f MAD\n", grossTotal);
    printf("Total Refunds            : %.2f MAD\n", refundTotal);
    printf("NET SALES                : %.2f MAD\n", netTotal);

    printf("====================================================================================================\n");

    free(sales);
}

void returnProduct(void)
{
    char input[50];
    char *end;
    long invoiceNumber;
    int itemChoice;
    int returnQuantity;

    Sale sale;
    int found = 0;

    printf("\n========== RETURN PRODUCT ==========\n");

    readLine("Enter Invoice ID (e.g. INV-000001): ",
             input, sizeof(input));

    if (strncmp(input, "INV-", 4) == 0)
        invoiceNumber = strtol(input + 4, &end, 10);
    else
        invoiceNumber = strtol(input, &end, 10);

    if (input[0] == '\0' || end == input ||
        *end != '\0' || invoiceNumber <= 0 ||
        invoiceNumber > INT_MAX)
    {
        printf("\nInvalid invoice ID!\n");
        return;
    }

    if (!migrateSalesFile())
        return;

    FILE *salesFile = fopen(SALES_FILE, "rb");

    if (salesFile == NULL)
    {
        printf("\nCannot open sales file!\n");
        return;
    }

    while (fread(&sale, sizeof(Sale), 1, salesFile) == 1)
    {
        if (sale.invoiceId == (int)invoiceNumber)
        {
            found = 1;
            break;
        }
    }

    if (ferror(salesFile))
    {
        fclose(salesFile);
        printf("\nError reading sales file!\n");
        return;
    }

    fclose(salesFile);

    if (!found)
    {
        printf("\nInvoice not found!\n");
        return;
    }

    if (strcmp(sale.status, "Completed") != 0)
    {
        printf("\nThis invoice is not eligible for return!\n");
        return;
    }

    printf("\nInvoice: INV-%06d\n", sale.invoiceId);
    printf("Customer: %s\n", sale.customerName);

    printf("\n------------- PRODUCTS -------------\n");

    for (int i = 0; i < sale.itemCount; i++)
    {
        int alreadyReturned =
            getReturnedQuantity(sale.invoiceId,
                                sale.items[i].productId);

        if (alreadyReturned < 0)
        {
            printf("\nError reading previous returns!\n");
            return;
        }

        int remaining = sale.items[i].quantity - alreadyReturned;

        printf("%d. %-20s Purchased: %d  Returned: %d  Available: %d\n",
               i + 1,
               sale.items[i].productName,
               sale.items[i].quantity,
               alreadyReturned,
               remaining);
    }

    printf("------------------------------------\n");

    if (!readReturnInt("Choose product number: ", &itemChoice))
    {
        printf("\nInvalid product choice!\n");
        return;
    }

    if (itemChoice > sale.itemCount)
    {
        printf("\nInvalid product choice!\n");
        return;
    }

    SaleItem selected = sale.items[itemChoice - 1];

    int alreadyReturned =
        getReturnedQuantity(sale.invoiceId, selected.productId);

    if (alreadyReturned < 0)
    {
        printf("\nError reading previous returns!\n");
        return;
    }

    int remaining = selected.quantity - alreadyReturned;

    if (remaining <= 0)
    {
        printf("\nThis product has already been fully returned!\n");
        return;
    }

    printf("\nProduct: %s\n", selected.productName);
    printf("Maximum return quantity: %d\n", remaining);

    if (!readReturnInt("Enter quantity to return: ", &returnQuantity))
    {
        printf("\nInvalid quantity!\n");
        return;
    }

    if (returnQuantity > remaining)
    {
        printf("\nReturn quantity exceeds available quantity!\n");
        return;
    }

    Return newReturn = {0};

    newReturn.invoiceId = sale.invoiceId;
    newReturn.productId = selected.productId;
    strcpy(newReturn.productName, selected.productName);
    newReturn.quantity = returnQuantity;
    newReturn.refundAmount = returnQuantity * selected.unitPrice;

    time_t now = time(NULL);
    struct tm *currentTime = localtime(&now);

    if (currentTime == NULL)
    {
        printf("\nCannot get current date and time!\n");
        return;
    }

    strftime(newReturn.returnDate,
             sizeof(newReturn.returnDate),
             "%Y-%m-%d %H:%M:%S",
             currentTime);

    printf("\n========== RETURN SUMMARY ==========\n");
    printf("Invoice       : INV-%06d\n", newReturn.invoiceId);
    printf("Product       : %s\n", newReturn.productName);
    printf("Quantity      : %d\n", newReturn.quantity);
    printf("Refund Amount : %.2f MAD\n", newReturn.refundAmount);
    printf("====================================\n");

    readLine("Confirm return? (Y/N): ", input, sizeof(input));

    if (strcmp(input, "Y") != 0 && strcmp(input, "y") != 0)
    {
        printf("\nReturn cancelled.\n");
        return;
    }

    if (saveReturnAndUpdateStock(newReturn))
    {
        printf("\nProduct returned successfully!\n");
        printf("Inventory updated successfully!\n");
        printf("Refund Amount: %.2f MAD\n",
               newReturn.refundAmount);
    }
    else
    {
        printf("\nReturn operation failed!\n");
    }
}


void cancelSale(void)
{
    char input[50];
    char answer[10];
    char *end;
    long invoiceNumber;

    Sale sale;
    int found = 0;

    printf("\n========== CANCEL SALE ==========\n");

    readLine("Enter Invoice ID (e.g. INV-000001): ",
             input, sizeof(input));

    if (strncmp(input, "INV-", 4) == 0 ||
        strncmp(input, "inv-", 4) == 0)
    {
        invoiceNumber = strtol(input + 4, &end, 10);
    }
    else
    {
        invoiceNumber = strtol(input, &end, 10);
    }

    while (*end == ' ' || *end == '\t')
        end++;

    if (input[0] == '\0' ||
        end == input || *end != '\0' ||
        invoiceNumber <= 0 || invoiceNumber > INT_MAX)
    {
        printf("\nInvalid invoice ID!\n");
        return;
    }

    if (!migrateSalesFile())
    {
        printf("\nCannot continue because sales migration failed.\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nCannot open sales file!\n");
        return;
    }

    while (fread(&sale, sizeof(Sale), 1, file) == 1)
    {
        if (sale.invoiceId == (int)invoiceNumber)
        {
            found = 1;
            break;
        }
    }

    if (ferror(file))
    {
        fclose(file);
        printf("\nError reading sales file!\n");
        return;
    }

    fclose(file);

    if (!found)
    {
        printf("\nInvoice not found!\n");
        return;
    }

    if (strcmp(sale.status, "Completed") != 0)
    {
        printf("\nThis invoice is not eligible for cancellation.\n");
        printf("Current status: %s\n", sale.status);
        return;
    }

    if (sale.itemCount <= 0 || sale.itemCount > MAX_SALE_ITEMS)
    {
        printf("\nInvalid invoice data. Cancellation stopped.\n");
        return;
    }

    /* Do not cancel invoices that already have product returns. */
    int returnsFound = hasReturnsForInvoice(sale.invoiceId);

    if (returnsFound == -1)
    {
        printf("\nError reading return records. Cancellation stopped.\n");
        return;
    }

    if (returnsFound == 1)
    {
        printf("\nThis invoice has previous product returns.\n");
        printf("Cancellation is not allowed to prevent duplicate stock restoration.\n");
        return;
    }

    printf("\n========== INVOICE DETAILS ==========\n");
    printf("Invoice  : INV-%06d\n", sale.invoiceId);
    printf("Date     : %s\n", sale.dateTime);
    printf("Customer : %s\n",
           sale.customerName[0] != '\0'
               ? sale.customerName : "Walk-in");
    printf("Payment  : %s\n", sale.paymentMethod);
    printf("Status   : %s\n", sale.status);

    printf("\n------------- PRODUCTS -------------\n");

    for (int i = 0; i < sale.itemCount; i++)
    {
        printf("%-20s Quantity: %d\n",
               sale.items[i].productName,
               sale.items[i].quantity);
    }

    printf("------------------------------------\n");
    printf("Total Refund: %.2f MAD\n", sale.total);
    printf("====================================\n");

    readLine("\nAre you sure you want to cancel this sale? (Y/N): ",
             answer, sizeof(answer));

    if (strcmp(answer, "Y") != 0 &&
        strcmp(answer, "y") != 0)
    {
        printf("\nCancellation aborted. No changes made.\n");
        return;
    }

    strcpy(sale.status, "Cancelled");

    if (saveCancelledSaleAndRestoreStock(sale))
    {
        printf("\n====================================\n");
        printf("       SALE CANCELLED!\n");
        printf("Invoice Number: INV-%06d\n", sale.invoiceId);
        printf("Status: Cancelled\n");
        printf("Total: %.2f MAD\n", sale.total);
        printf("Inventory restored successfully!\n");
        printf("====================================\n");
    }
    else
    {
        printf("\nSale cancellation failed!\n");
        printf("Please check your data files.\n");
    }
}


static void writeSalesReceipt(FILE *output,
                              const Sale *sale,
                              double refundTotal,
                              int returnedQuantity,
                              long long soldQuantity)
{
    fprintf(output, "\n");
    fprintf(output, "============================================================\n");
    fprintf(output, "                      ATLAS MARKET\n");
    fprintf(output, "                 YOUR DAILY SHOPPING\n");
    fprintf(output, "============================================================\n");

    fprintf(output, "Invoice Number : INV-%06d\n", sale->invoiceId);
    fprintf(output, "Date           : %s\n", sale->dateTime);

    fprintf(output, "------------------------------------------------------------\n");

    fprintf(output, "Customer       : %s\n",
            sale->customerName[0] != '\0'
                ? sale->customerName : "Walk-in");

    fprintf(output, "Phone          : %s\n",
            sale->customerPhone[0] != '\0'
                ? sale->customerPhone : "N/A");

    fprintf(output, "Address        : %s\n",
            sale->customerAddress[0] != '\0'
                ? sale->customerAddress : "N/A");

    fprintf(output, "CIN            : %s\n",
            sale->customerCIN[0] != '\0'
                ? sale->customerCIN : "N/A");

    fprintf(output, "Payment Method : %s\n", sale->paymentMethod);
    fprintf(output, "Status         : %s\n", sale->status);

    fprintf(output, "------------------------------------------------------------\n");

    fprintf(output, "%-5s %-20s %8s %10s %10s\n",
            "No.", "Product", "Qty", "Price", "Subtotal");

    fprintf(output, "------------------------------------------------------------\n");

    for (int i = 0; i < sale->itemCount; i++)
    {
        fprintf(output, "%-5d %-20.20s %8d %10.2f %10.2f\n",
                i + 1,
                sale->items[i].productName,
                sale->items[i].quantity,
                sale->items[i].unitPrice,
                sale->items[i].subtotal);
    }

    fprintf(output, "------------------------------------------------------------\n");

    fprintf(output, "Gross Total       : %10.2f MAD\n", sale->total);
    fprintf(output, "Total Refunded    : %10.2f MAD\n", refundTotal);

    if (strcmp(sale->status, "Cancelled") == 0)
    {
        fprintf(output, "Net Total         : %10.2f MAD\n", 0.0);
        fprintf(output, "\n*** THIS INVOICE HAS BEEN CANCELLED ***\n");
    }
    else
    {
        fprintf(output, "Net Total         : %10.2f MAD\n",
                sale->total - refundTotal);

        fprintf(output, "Returned Products : %10d\n", returnedQuantity);

        fprintf(output, "Net Products      : %10lld\n",
                soldQuantity - returnedQuantity);
    }

    fprintf(output, "============================================================\n");
    fprintf(output, "             THANK YOU FOR SHOPPING WITH US!\n");
    fprintf(output, "============================================================\n");
}


static void pdfDrawText(HPDF_Page page,
                        HPDF_Font font,
                        const char *text,
                        HPDF_REAL x,
                        HPDF_REAL y,
                        HPDF_REAL size,
                        int alignment)
{
    HPDF_Page_BeginText(page);
    HPDF_Page_SetFontAndSize(page, font, size);

    HPDF_REAL width = HPDF_Page_TextWidth(page, text);

    if (alignment == 1)
        x -= width / 2.0;
    else if (alignment == 2)
        x -= width;

    HPDF_Page_TextOut(page, x, y, text);
    HPDF_Page_EndText(page);
}

static void pdfDrawLine(HPDF_Page page,
                        HPDF_REAL x1,
                        HPDF_REAL y1,
                        HPDF_REAL x2,
                        HPDF_REAL y2)
{
    HPDF_Page_MoveTo(page, x1, y1);
    HPDF_Page_LineTo(page, x2, y2);
    HPDF_Page_Stroke(page);
}


static void pdfDrawBasketLogo(HPDF_Page page,
                              HPDF_REAL x,
                              HPDF_REAL y)
{
    HPDF_Page_SetRGBStroke(page, 0.25, 0.58, 0.38);
    HPDF_Page_SetLineWidth(page, 2.5);

    /* Basket handle */
    HPDF_Page_MoveTo(page, x + 5, y + 27);
    HPDF_Page_LineTo(page, x - 2, y + 42);
    HPDF_Page_Stroke(page);

    /* Basket shape */
    HPDF_Page_MoveTo(page, x + 5, y + 27);
    HPDF_Page_LineTo(page, x + 49, y + 27);
    HPDF_Page_LineTo(page, x + 42, y + 4);
    HPDF_Page_LineTo(page, x + 13, y + 4);
    HPDF_Page_LineTo(page, x + 5, y + 27);
    HPDF_Page_Stroke(page);

    /* Basket lines */
    HPDF_Page_SetLineWidth(page, 1.2);

    HPDF_Page_MoveTo(page, x + 19, y + 25);
    HPDF_Page_LineTo(page, x + 21, y + 7);
    HPDF_Page_Stroke(page);

    HPDF_Page_MoveTo(page, x + 34, y + 25);
    HPDF_Page_LineTo(page, x + 34, y + 7);
    HPDF_Page_Stroke(page);

    /* Wheels */
    HPDF_Page_SetRGBFill(page, 0.25, 0.58, 0.38);

    HPDF_Page_Circle(page, x + 19, y - 1, 3);
    HPDF_Page_Circle(page, x + 37, y - 1, 3);
    HPDF_Page_Fill(page);
}
static int createSalesReceiptPDF(const Sale *sale,
                                 double refundTotal,
                                 int returnedQuantity,
                                 long long soldQuantity,
                                 const char *filename)
{
    HPDF_Doc pdf = HPDF_New(NULL, NULL);

    if (pdf == NULL)
        return 0;

    HPDF_Page page = HPDF_AddPage(pdf);

    if (page == NULL)
    {
        HPDF_Free(pdf);
        return 0;
    }

    HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4,
                      HPDF_PAGE_PORTRAIT);

    HPDF_Font regular = HPDF_GetFont(pdf, "Helvetica", NULL);
    HPDF_Font bold = HPDF_GetFont(pdf, "Helvetica-Bold", NULL);

    if (regular == NULL || bold == NULL)
    {
        HPDF_Free(pdf);
        return 0;
    }

    const HPDF_REAL pageWidth = 595;
    const HPDF_REAL left = 40;
    const HPDF_REAL right = 555;

    HPDF_REAL y = 790;

    char line[200];

    /* ================= HEADER ================= */

    /* Light green header */
    HPDF_Page_SetRGBFill(page, 0.91, 0.96, 0.92);
    HPDF_Page_Rectangle(page, 0, 700, pageWidth, 110);
    HPDF_Page_Fill(page);

    /* Shopping basket logo */
    pdfDrawBasketLogo(page, 60, 750);

    /* Market name */
    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold, "ATLAS MARKET",
                135, 770, 23, 0);

    HPDF_Page_SetRGBFill(page, 0.40, 0.48, 0.42);

    pdfDrawText(page, regular, "YOUR DAILY SHOPPING",
                137, 750, 9, 0);

    HPDF_Page_SetRGBFill(page, 0.25, 0.58, 0.38);

    pdfDrawText(page, bold, "SALES INVOICE",
                137, 724, 12, 0);

    /* Small decorative line */
    HPDF_Page_SetRGBStroke(page, 0.55, 0.75, 0.60);
    HPDF_Page_SetLineWidth(page, 1);

    pdfDrawLine(page, left, 690, right, 690);

    /* ================= INVOICE INFORMATION ================= */

    y = 665;

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold, "INVOICE INFORMATION",
                left, y, 11, 0);

    y -= 22;

    HPDF_Page_SetRGBFill(page, 0.25, 0.25, 0.25);

    snprintf(line, sizeof(line),
             "Invoice: INV-%06d", sale->invoiceId);

    pdfDrawText(page, bold, line, left, y, 9, 0);

    snprintf(line, sizeof(line),
             "Date: %.29s", sale->dateTime);

    pdfDrawText(page, regular, line, right, y, 9, 2);

    y -= 28;

    /* ================= CUSTOMER SECTION ================= */

    HPDF_Page_SetRGBFill(page, 0.96, 0.98, 0.96);

    HPDF_Page_Rectangle(page, left, y - 75,
                        right - left, 90);
    HPDF_Page_Fill(page);

    HPDF_Page_SetRGBStroke(page, 0.85, 0.91, 0.85);
    HPDF_Page_Rectangle(page, left, y - 75,
                        right - left, 90);
    HPDF_Page_Stroke(page);

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold, "CUSTOMER DETAILS",
                left + 12, y - 5, 10, 0);

    HPDF_Page_SetRGBFill(page, 0.25, 0.25, 0.25);

    snprintf(line, sizeof(line), "Name: %.45s",
             sale->customerName[0]
                 ? sale->customerName : "Walk-in");

    pdfDrawText(page, regular, line,
                left + 12, y - 25, 9, 0);

    snprintf(line, sizeof(line), "Phone: %.35s",
             sale->customerPhone[0]
                 ? sale->customerPhone : "N/A");

    pdfDrawText(page, regular, line, 310, y - 25, 9, 0);

    snprintf(line, sizeof(line), "Address: %.45s",
             sale->customerAddress[0]
                 ? sale->customerAddress : "N/A");

    pdfDrawText(page, regular, line,
                left + 12, y - 43, 9, 0);

    snprintf(line, sizeof(line), "CIN: %.25s",
             sale->customerCIN[0]
                 ? sale->customerCIN : "N/A");

    pdfDrawText(page, regular, line, 310, y - 43, 9, 0);

    snprintf(line, sizeof(line), "Payment: %.15s",
             sale->paymentMethod);

    pdfDrawText(page, regular, line,
                left + 12, y - 62, 9, 0);

    snprintf(line, sizeof(line), "Status: %.15s",
             sale->status);

    pdfDrawText(page, bold, line, 310, y - 62, 9, 0);

    y -= 110;

    /* ================= PRODUCTS TABLE TITLE ================= */

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold, "PURCHASED PRODUCTS",
                left, y, 11, 0);

    y -= 22;

    /* Table header */
    HPDF_Page_SetRGBFill(page, 0.87, 0.94, 0.88);

    HPDF_Page_Rectangle(page, left, y - 5,
                        right - left, 23);
    HPDF_Page_Fill(page);

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold, "NO.", 50, y + 3, 8, 0);
    pdfDrawText(page, bold, "PRODUCT", 85, y + 3, 8, 0);
    pdfDrawText(page, bold, "QTY", 355, y + 3, 8, 2);
    pdfDrawText(page, bold, "PRICE", 435, y + 3, 8, 2);
    pdfDrawText(page, bold, "TOTAL", 540, y + 3, 8, 2);

    y -= 25;

    /* ================= PRODUCTS ROWS ================= */

    for (int i = 0; i < sale->itemCount; i++)
    {
        if (y < 90)
        {
            page = HPDF_AddPage(pdf);

            if (page == NULL)
            {
                HPDF_Free(pdf);
                return 0;
            }

            HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4,
                              HPDF_PAGE_PORTRAIT);

            y = 790;

            HPDF_Page_SetRGBFill(page, 0.91, 0.96, 0.92);

            HPDF_Page_Rectangle(page, 0, 750,
                                pageWidth, 60);
            HPDF_Page_Fill(page);

            HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

            pdfDrawText(page, bold,
                        "ATLAS MARKET - INVOICE CONTINUED",
                        pageWidth / 2, 775, 13, 1);

            y = 720;

            HPDF_Page_SetRGBFill(page, 0.87, 0.94, 0.88);

            HPDF_Page_Rectangle(page, left, y - 5,
                                right - left, 23);
            HPDF_Page_Fill(page);

            HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

            pdfDrawText(page, bold, "NO.", 50, y + 3, 8, 0);
            pdfDrawText(page, bold, "PRODUCT", 85, y + 3, 8, 0);
            pdfDrawText(page, bold, "QTY", 355, y + 3, 8, 2);
            pdfDrawText(page, bold, "PRICE", 435, y + 3, 8, 2);
            pdfDrawText(page, bold, "TOTAL", 540, y + 3, 8, 2);

            y -= 25;
        }

        snprintf(line, sizeof(line), "%d", i + 1);

        HPDF_Page_SetRGBFill(page, 0.25, 0.25, 0.25);

        pdfDrawText(page, regular, line, 50, y, 8, 0);

        /* Limit product name to avoid overlapping columns */
        char productName[55];

        snprintf(productName, sizeof(productName),
                 "%.42s", sale->items[i].productName);

        pdfDrawText(page, regular, productName,
                    85, y, 8, 0);

        snprintf(line, sizeof(line), "%d",
                 sale->items[i].quantity);

        pdfDrawText(page, regular, line, 355, y, 8, 2);

        snprintf(line, sizeof(line), "%.2f",
                 sale->items[i].unitPrice);

        pdfDrawText(page, regular, line, 435, y, 8, 2);

        snprintf(line, sizeof(line), "%.2f",
                 sale->items[i].subtotal);

        pdfDrawText(page, regular, line, 540, y, 8, 2);

        HPDF_Page_SetRGBStroke(page, 0.88, 0.91, 0.88);
        HPDF_Page_SetLineWidth(page, 0.5);

        pdfDrawLine(page, left, y - 8, right, y - 8);

        y -= 22;
    }

    /* ================= TOTALS ================= */

    if (y < 160)
    {
        page = HPDF_AddPage(pdf);

        if (page == NULL)
        {
            HPDF_Free(pdf);
            return 0;
        }

        HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4,
                          HPDF_PAGE_PORTRAIT);

        y = 790;
    }

    y -= 15;

    /* Totals box */
    HPDF_Page_SetRGBFill(page, 0.96, 0.98, 0.96);

    HPDF_Page_Rectangle(page, 285, y - 90, 270, 110);
    HPDF_Page_Fill(page);

    HPDF_Page_SetRGBStroke(page, 0.82, 0.90, 0.83);
    HPDF_Page_Rectangle(page, 285, y - 90, 270, 110);
    HPDF_Page_Stroke(page);

    HPDF_Page_SetRGBFill(page, 0.25, 0.25, 0.25);

    snprintf(line, sizeof(line), "Gross Total: %.2f MAD",
             sale->total);

    pdfDrawText(page, regular, line, 300, y, 9, 0);

    snprintf(line, sizeof(line), "Total Refunded: %.2f MAD",
             refundTotal);

    pdfDrawText(page, regular, line, 300, y - 20, 9, 0);

    double netTotal = strcmp(sale->status, "Cancelled") == 0
                      ? 0.0 : sale->total - refundTotal;

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    snprintf(line, sizeof(line), "NET TOTAL: %.2f MAD",
             netTotal);

    pdfDrawText(page, bold, line, 300, y - 45, 12, 0);

    HPDF_Page_SetRGBFill(page, 0.25, 0.25, 0.25);

    if (strcmp(sale->status, "Completed") == 0)
    {
        snprintf(line, sizeof(line),
                 "Returned Products: %d", returnedQuantity);

        pdfDrawText(page, regular, line, 300, y - 65, 9, 0);

        snprintf(line, sizeof(line),
                 "Net Products: %lld",
                 soldQuantity - returnedQuantity);

        pdfDrawText(page, regular, line, 300, y - 80, 9, 0);
    }
    else
    {
        pdfDrawText(page, bold,
                    "THIS INVOICE HAS BEEN CANCELLED",
                    300, y - 70, 9, 0);
    }

    /* ================= FOOTER ================= */

    HPDF_Page_SetRGBStroke(page, 0.82, 0.90, 0.83);

    pdfDrawLine(page, left, 65, right, 65);

    HPDF_Page_SetRGBFill(page, 0.20, 0.48, 0.31);

    pdfDrawText(page, bold,
                "THANK YOU FOR SHOPPING WITH ATLAS MARKET!",
                pageWidth / 2, 45, 10, 1);

    HPDF_Page_SetRGBFill(page, 0.50, 0.55, 0.50);

    pdfDrawText(page, regular,
                "We appreciate your trust.",
                pageWidth / 2, 29, 8, 1);

    /* ================= SAVE PDF ================= */

    HPDF_STATUS status = HPDF_SaveToFile(pdf, filename);

    HPDF_Free(pdf);

    return status == HPDF_OK;
}


void printSalesReceipt(void)
{
    if (!migrateSalesFile())
    {
        printf("\nCannot print receipt because migration failed.\n");
        return;
    }

    FILE *file = fopen(SALES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo sales records found!\n");
        return;
    }

    char input[30];

    printf("\n========== SALES RECEIPT ==========\n");

    readLine("Enter Invoice ID (example: 2 or INV-000002): ",
             input, sizeof(input));

    if (input[0] == '\0')
    {
        printf("\nInvoice ID cannot be empty!\n");
        fclose(file);
        return;
    }

    char *idText = input;

    if (_strnicmp(input, "INV-", 4) == 0)
        idText = input + 4;

    char *endPtr;
    long invoiceNumber = strtol(idText, &endPtr, 10);

    if (*endPtr != '\0' ||
        invoiceNumber <= 0 ||
        invoiceNumber > INT_MAX)
    {
        printf("\nInvalid Invoice ID!\n");
        fclose(file);
        return;
    }

    Sale sale;
    int found = 0;

    while (fread(&sale, sizeof(Sale), 1, file) == 1)
    {
        if (sale.invoiceId == (int)invoiceNumber)
        {
            found = 1;
            break;
        }
    }

    if (ferror(file))
    {
        printf("\nError reading sales file!\n");
        fclose(file);
        return;
    }

    fclose(file);

    if (!found)
    {
        printf("\nInvoice not found!\n");
        return;
    }

    if (sale.itemCount < 1 || sale.itemCount > MAX_SALE_ITEMS)
    {
        printf("\nInvalid invoice data!\n");
        return;
    }

    double refundTotal = 0.0;
    int returnedQuantity = 0;

    if (strcmp(sale.status, "Completed") == 0)
    {
        if (getInvoiceReturns(sale.invoiceId,
                              &refundTotal,
                              &returnedQuantity) != 0)
        {
            printf("\nError reading return records!\n");
            return;
        }
    }

    long long soldQuantity = 0;

    for (int i = 0; i < sale.itemCount; i++)
    {
        if (sale.items[i].quantity < 0 ||
            sale.items[i].subtotal < 0)
        {
            printf("\nInvalid invoice item data!\n");
            return;
        }

        soldQuantity += sale.items[i].quantity;
    }

    if (returnedQuantity > soldQuantity ||
        refundTotal > sale.total + 0.01)
    {
        printf("\nInvalid return information for this invoice!\n");
        return;
    }

    /* Display receipt in console. */
    writeSalesReceipt(stdout, &sale, refundTotal,
                      returnedQuantity, soldQuantity);

    printf("\n========== RECEIPT OPTIONS ==========\n");
    printf("1. Display Receipt Only\n");
    printf("2. Save as TXT\n");
    printf("3. Save as PDF\n");
    printf("4. Print Receipt\n");
    printf("0. Back\n");
    printf("=====================================\n");

    char choice[10];

    readLine("Enter your choice: ", choice, sizeof(choice));

    char filename[100];

    switch (choice[0])
    {
        case '1':
            printf("\nReceipt displayed successfully.\n");
            break;

        case '2':
        {
            snprintf(filename, sizeof(filename),
                     "data/receipts/INV-%06d.txt",
                     sale.invoiceId);

            FILE *receiptFile = fopen(filename, "w");

            if (receiptFile == NULL)
            {
                printf("\nCannot create TXT receipt!\n");
                printf("Make sure data/receipts folder exists.\n");
                break;
            }

            writeSalesReceipt(receiptFile, &sale, refundTotal,
                              returnedQuantity, soldQuantity);

            if (fclose(receiptFile) != 0)
            {
                printf("\nError saving TXT receipt!\n");
                break;
            }

            printf("\nTXT receipt saved successfully!\n");
            printf("File: %s\n", filename);
            break;
        }

        case '3':
        case '4':
        {
            snprintf(filename, sizeof(filename),
                     "data/receipts/INV-%06d.pdf",
                     sale.invoiceId);

            if (!createSalesReceiptPDF(&sale, refundTotal,
                                       returnedQuantity,
                                       soldQuantity, filename))
            {
                printf("\nPDF creation failed!\n");
                printf("Make sure data/receipts folder exists.\n");
                break;
            }

            printf("\nPDF created successfully!\n");
            printf("File: %s\n", filename);

            if (choice[0] == '4')
            {
                HINSTANCE result = ShellExecuteA(
                    NULL,
                    "print",
                    filename,
                    NULL,
                    NULL,
                    SW_HIDE
                );

                if ((INT_PTR)result <= 32)
                {
                    printf("\nCould not send receipt to printer.\n");
                    printf("Open the PDF and print it manually.\n");
                }
                else
                {
                    printf("\nPrint request sent successfully!\n");
                }
            }

            break;
        }

        case '0':
            printf("\nReturning...\n");
            break;

        default:
            printf("\nInvalid choice!\n");
            break;
    }
}
typedef struct
{
    char date[11];
    long long invoices;
    double netRevenue;
} SalesDay;
void dashboard(void)
{
    if (!migrateSalesFile())
    {
        printf("\nCannot open Dashboard because sales migration failed.\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *todayInfo = localtime(&now);

    if (todayInfo == NULL)
    {
        printf("\nCannot get current date!\n");
        return;
    }

    char today[11];
char yesterday[11];


strftime(today, sizeof(today), "%Y-%m-%d", todayInfo);

/* Calculate yesterday's date */
time_t yesterdayTime = now - (24 * 60 * 60);

struct tm *yesterdayInfo = localtime(&yesterdayTime);

if (yesterdayInfo == NULL)
{
    printf("\nCannot calculate yesterday's date!\n");
    return;
}

strftime(yesterday, sizeof(yesterday), "%Y-%m-%d",
         yesterdayInfo);

    FILE *salesFile = fopen(SALES_FILE, "rb");

    if (salesFile == NULL)
    {
        printf("\nNo sales records found!\n");
        return;
    }

    Sale *sales = malloc(1000 * sizeof(Sale));

    if (sales == NULL)
    {
        printf("\nMemory allocation failed!\n");
        fclose(salesFile);
        return;
    }

    int saleCount = 0;
    SalesDay salesDays[1000];
int salesDayCount = 0;

    while (saleCount < 1000 &&
           fread(&sales[saleCount], sizeof(Sale), 1, salesFile) == 1)
    {
        saleCount++;
    }

    if (ferror(salesFile))
    {
        printf("\nError reading sales file!\n");
        fclose(salesFile);
        free(sales);
        return;
    }

    fclose(salesFile);

    long long completedToday = 0;
    long long cancelledToday = 0;
    long long productsSoldToday = 0;

    double grossToday = 0.0;
    double refundsToday = 0.0;
    double netToday = 0.0;

    /* Yesterday's statistics */
long long completedYesterday = 0;
long long productsSoldYesterday = 0;

double grossYesterday = 0.0;
double refundsYesterday = 0.0;
double netYesterday = 0.0;
double averageInvoiceToday = 0.0;
double averageInvoiceYesterday = 0.0;

    typedef struct
    {
        int productId;
        char name[50];
        int quantity;
        double revenue;
    } TopProduct;

    TopProduct *topProducts =
        calloc(50000, sizeof(TopProduct));

    if (topProducts == NULL)
    {
        printf("\nMemory allocation failed!\n");
        free(sales);
        return;
    }

    int topCount = 0;

    /* Process sales records */
    for (int i = 0; i < saleCount; i++)
    {
        Sale *sale = &sales[i];

        int isToday = strncmp(sale->dateTime, today, 10) == 0;

        if (strcmp(sale->status, "Cancelled") == 0)
        {
            if (isToday)
                cancelledToday++;

            continue;
        }

        if (strcmp(sale->status, "Completed") != 0)
            continue;

        double invoiceRefund = 0.0;
        int invoiceReturned = 0;

        if (getInvoiceReturns(sale->invoiceId,
                              &invoiceRefund,
                              &invoiceReturned) != 0)
        {
            printf("\nError reading returns for invoice %d!\n",
                   sale->invoiceId);

            free(topProducts);
            free(sales);
            return;
        }

        int isYesterday =
    strncmp(sale->dateTime, yesterday, 10) == 0;

if (isToday)
{
    completedToday++;

    grossToday += sale->total;
    refundsToday += invoiceRefund;
    netToday += sale->total - invoiceRefund;
}
else if (isYesterday)
{
    completedYesterday++;

    grossYesterday += sale->total;
    refundsYesterday += invoiceRefund;
    netYesterday += sale->total - invoiceRefund;
}

/* Add invoice to its sales day */
int dayIndex = -1;

for (int d = 0; d < salesDayCount; d++)
{
    if (strncmp(salesDays[d].date, sale->dateTime, 10) == 0)
    {
        dayIndex = d;
        break;
    }
}

/* Create a new day if it does not exist */
if (dayIndex == -1 && salesDayCount < 1000)
{
    dayIndex = salesDayCount;

    strncpy(salesDays[dayIndex].date,
            sale->dateTime,
            sizeof(salesDays[dayIndex].date) - 1);

    salesDays[dayIndex].date[10] = '\0';
    salesDays[dayIndex].invoices = 0;
    salesDays[dayIndex].netRevenue = 0.0;

    salesDayCount++;
}

if (dayIndex >= 0)
{
    salesDays[dayIndex].invoices++;
    salesDays[dayIndex].netRevenue += sale->total - invoiceRefund;
}

        for (int j = 0; j < sale->itemCount; j++)
        {
            SaleItem *item = &sale->items[j];

            int returned = getReturnedQuantity(
                sale->invoiceId,
                item->productId
            );

            if (returned < 0 || returned > item->quantity)
            {
                printf("\nInvalid return data for invoice %d!\n",
                       sale->invoiceId);

                free(topProducts);
                free(sales);
                return;
            }

            long long netQuantity = item->quantity - returned;

            if (isToday)
{
    productsSoldToday += netQuantity;
}
else if (isYesterday)
{
    productsSoldYesterday += netQuantity;
}

            /* Add product to Top Selling Products */
            int found = -1;

            for (int k = 0; k < topCount; k++)
            {
                if (topProducts[k].productId == item->productId)
                {
                    found = k;
                    break;
                }
            }

            if (found >= 0)
            {
                topProducts[found].quantity += netQuantity;
            }
            else if (topCount < 50000)
            {
                topProducts[topCount].productId = item->productId;

                strncpy(topProducts[topCount].name,
                        item->productName,
                        sizeof(topProducts[topCount].name) - 1);

                topProducts[topCount].quantity = netQuantity;
                topProducts[topCount].revenue +=
    (double)netQuantity * item->unitPrice;
                topCount++;
            }
        }
    }
    /* Calculate Average Invoice Value */

if (completedToday > 0)
{
    averageInvoiceToday = netToday / completedToday;
}

if (completedYesterday > 0)
{
    averageInvoiceYesterday = netYesterday / completedYesterday;
}
char salesGrowthText[50];

if (netYesterday > 0)
{
    double salesGrowth =
        ((netToday - netYesterday) / netYesterday) * 100.0;

    snprintf(salesGrowthText, sizeof(salesGrowthText),
             "%.2f%%", salesGrowth);
}
else
{
    snprintf(salesGrowthText, sizeof(salesGrowthText),
             "N/A (No sales yesterday)");
}
/* Sort sales days by net revenue (descending) */
for (int i = 0; i < salesDayCount - 1; i++)
{
    for (int j = i + 1; j < salesDayCount; j++)
    {
        if (salesDays[j].netRevenue > salesDays[i].netRevenue)
        {
            SalesDay temp = salesDays[i];
            salesDays[i] = salesDays[j];
            salesDays[j] = temp;
        }
    }
}

    /* Sort top products by quantity, descending */
    for (int i = 0; i < topCount - 1; i++)
    {
        for (int j = i + 1; j < topCount; j++)
        {
            if (topProducts[j].quantity > topProducts[i].quantity)
            {
                TopProduct temp = topProducts[i];
                topProducts[i] = topProducts[j];
                topProducts[j] = temp;
            }
        }
    }

    /* Display Dashboard */
printf("\n");
printf("================================================================\n");
printf("                    ATLAS MARKET DASHBOARD\n");
printf("================================================================\n");
printf("Date: %s\n", today);
printf("----------------------------------------------------------------\n");

if (salesDayCount > 0)
{
    int bestDayIndex = 0;

    for (int i = 1; i < salesDayCount; i++)
    {
        if (salesDays[i].netRevenue >
            salesDays[bestDayIndex].netRevenue)
        {
            bestDayIndex = i;
        }
    }

    printf("\n                 BEST SALES DAY\n");
    printf("----------------------------------------------\n");
    printf("Date        : %s\n", salesDays[bestDayIndex].date);
    printf("Invoices    : %lld\n", salesDays[bestDayIndex].invoices);
    printf("Net Revenue : %.2f MAD\n",
           salesDays[bestDayIndex].netRevenue);
}

/* TOP 5 SALES DAYS */
printf("\n                 TOP 5 SALES DAYS\n");
printf("----------------------------------------------------------------\n");

printf("%-6s %-12s %12s %18s\n",
       "Rank", "Date", "Invoices", "Net Revenue");

printf("----------------------------------------------------------------\n");

int daysDisplayed = 0;

for (int i = 0; i < salesDayCount && daysDisplayed < 5; i++)
{
    if (salesDays[i].netRevenue <= 0)
        continue;

    printf("%-6d %-12s %12lld %15.2f MAD\n",
           daysDisplayed + 1,
           salesDays[i].date,
           salesDays[i].invoices,
           salesDays[i].netRevenue);

    daysDisplayed++;
}

if (daysDisplayed == 0)
{
    printf("No sales data available.\n");
}

/* TODAY'S SALES OVERVIEW */
printf("\n                 TODAY'S SALES OVERVIEW\n");
printf("----------------------------------------------------------------\n");

printf("Completed Invoices       : %lld\n", completedToday);
printf("Cancelled Invoices       : %lld\n", cancelledToday);
printf("Products Sold (Net)      : %lld\n", productsSoldToday);

printf("\n                 REVENUE SUMMARY\n");
printf("----------------------------------------------------------------\n");

printf("Gross Revenue             : %.2f MAD\n", grossToday);
printf("Total Refunds             : %.2f MAD\n", refundsToday);
printf("NET REVENUE               : %.2f MAD\n", netToday);

printf("\n                 SALES PERFORMANCE ANALYSIS\n");
printf("----------------------------------------------------------------\n");

printf("%-25s %15s %15s\n",
       "Metric", "Today", "Yesterday");

printf("----------------------------------------------------------------\n");

printf("%-25s %15lld %15lld\n",
       "Completed Invoices",
       completedToday,
       completedYesterday);

printf("%-25s %15lld %15lld\n",
       "Products Sold (Net)",
       productsSoldToday,
       productsSoldYesterday);

printf("%-25s %15.2f %15.2f\n",
       "Gross Revenue",
       grossToday,
       grossYesterday);

printf("%-25s %15.2f %15.2f\n",
       "Total Refunds",
       refundsToday,
       refundsYesterday);

printf("%-25s %15.2f %15.2f\n",
       "NET REVENUE",
       netToday,
       netYesterday);

printf("%-25s %15.2f %15.2f\n",
       "Average Invoice Value",
       averageInvoiceToday,
       averageInvoiceYesterday);
printf("%-30s %15s %15s\n",
       "Sales Growth",
       salesGrowthText,
       "N/A");

printf("----------------------------------------------------------------\n");
if (topCount > 0)
{
    int bestIndex = 0;

    for (int i = 1; i < topCount; i++)
    {
        if (topProducts[i].quantity >
            topProducts[bestIndex].quantity)
        {
            bestIndex = i;
        }
    }

    printf("\n              BEST SELLING PRODUCT\n");
    printf("----------------------------------------------\n");
    printf("Product Name : %s\n", topProducts[bestIndex].name);
    printf("Quantity Sold: %d\n", topProducts[bestIndex].quantity);
    printf("Net Revenue  : %.2f MAD\n",
           topProducts[bestIndex].revenue);
}
    printf("\n                 TOP 5 SELLING PRODUCTS\n");
    printf("----------------------------------------------------------------\n");

    double totalTopProductsRevenue = 0.0;

for (int i = 0; i < topCount; i++)
{
    totalTopProductsRevenue += topProducts[i].revenue;
}

    printf("%-6s %-12s %-30s %10s %15s %12s\n",
       "Rank", "Product ID", "Product Name",
       "Net Sold", "Net Revenue", "Share (%)");
           

    printf("----------------------------------------------------------------\n");

    int displayed = 0;

for (int i = 0; i < topCount && displayed < 5; i++)
{
    if (topProducts[i].quantity <= 0)
        continue;

    double contribution = 0.0;

    if (totalTopProductsRevenue > 0.0)
    {
        contribution = (topProducts[i].revenue /
                        totalTopProductsRevenue) * 100.0;
    }

    printf("%-6d %-12d %-30.30s %10d %15.2f MAD %10.2f%%\n",
           i + 1,
           topProducts[i].productId,
           topProducts[i].name,
           topProducts[i].quantity,
           topProducts[i].revenue,
           contribution);

    displayed++;
}

    if (displayed == 0)
        printf("No product sales found.\n");

            /* Inventory Statistics */
    printf("\n                 INVENTORY OVERVIEW\n");
    printf("----------------------------------------------------------------\n");

    FILE *inventoryFile = fopen(PRODUCTS_FILE, "rb");

    if (inventoryFile == NULL)
    {
        printf("Cannot open products file.\n");
    }
    else
    {
        Product product;

        int totalProducts = 0;
        long long totalStockQuantity = 0;
        double totalInventoryValue = 0.0;

        while (fread(&product, sizeof(Product), 1, inventoryFile) == 1)
        {
            totalProducts++;

            totalStockQuantity += product.quantity;

            totalInventoryValue +=
                (double)product.price * product.quantity;
        }

        if (ferror(inventoryFile))
        {
            printf("Error reading inventory file.\n");
        }
        else
        {
            printf("Total Products          : %d\n", totalProducts);

            printf("Total Stock Quantity    : %lld\n",
                   totalStockQuantity);

            printf("Total Inventory Value   : %.2f MAD\n",
                   totalInventoryValue);
        }

        fclose(inventoryFile);
    }
    /* Low stock products */
    printf("\n                 LOW STOCK ALERT\n");
    printf("----------------------------------------------------------------\n");

    FILE *productsFile = fopen(PRODUCTS_FILE, "rb");

    if (productsFile == NULL)
    {
        printf("Cannot open products file.\n");
    }
    else
    {
        Product product;
        int lowStockCount = 0;

        printf("%-8s %-30s %10s\n",
               "ID", "Product Name", "Quantity");

        printf("----------------------------------------------------------------\n");

        while (fread(&product, sizeof(Product), 1, productsFile) == 1)
        {
            if (product.quantity <= 10)
            {
                printf("%-8d %-30.30s %10d\n",
                       product.id,
                       product.name,
                       product.quantity);

                lowStockCount++;
            }
        }

        if (ferror(productsFile))
            printf("Error reading products file.\n");
        else if (lowStockCount == 0)
            printf("No low stock products. Stock is healthy!\n");

        fclose(productsFile);
    }

    printf("\n================================================================\n");
    printf("                  END OF DASHBOARD\n");
    printf("================================================================\n");

    free(topProducts);
    free(sales);
}