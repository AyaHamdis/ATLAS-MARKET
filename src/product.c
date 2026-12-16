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
#include <ctype.h>
#include "product.h"

#define DATA_FILE "data/products.dat"

int backupProducts(void)
{
    FILE *source = fopen(DATA_FILE, "rb");

    if (source == NULL)
    {
        printf("\nError opening original product file.\n");
        return 0;
    }

    FILE *backup = fopen("data/backup.dat", "wb");

    if (backup == NULL)
    {
        printf("\nError creating backup file.\n");
        fclose(source);
        return 0;
    }

    char buffer[1024];
    size_t bytesRead;
    int success = 1;

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), source)) > 0)
    {
        if (fwrite(buffer, 1, bytesRead, backup) != bytesRead)
        {
            success = 0;
            break;
        }
    }

    if (ferror(source))
    {
        success = 0;
    }

    if (fclose(source) != 0)
    {
        success = 0;
    }

    if (fclose(backup) != 0)
    {
        success = 0;
    }

    if (!success)
    {
        remove("data/backup.dat");
        printf("\nBackup failed.\n");
        return 0;
    }

    printf("\nBackup created successfully!\n");
    return 1;
}


void restoreProducts(void)
{
    FILE *backup = fopen("data/backup.dat", "rb");

    if (backup == NULL)
    {
        printf("\nNo backup file found!\n");
        return;
    }

    char confirmation[20];

    printf("\n========== RESTORE PRODUCT BACKUP ==========\n");
    printf("Are you sure you want to restore the backup? (y/n): ");

    if (fgets(confirmation, sizeof(confirmation), stdin) == NULL)
    {
        fclose(backup);
        return;
    }

    if (confirmation[0] != 'y' && confirmation[0] != 'Y')
    {
        printf("\nRestore cancelled.\n");
        fclose(backup);
        return;
    }

    FILE *temp = fopen("data/restore_temp.dat", "wb");

    if (temp == NULL)
    {
        printf("\nError creating temporary file.\n");
        fclose(backup);
        return;
    }

    char buffer[1024];
    size_t bytesRead;
    int success = 1;

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), backup)) > 0)
    {
        if (fwrite(buffer, 1, bytesRead, temp) != bytesRead)
        {
            success = 0;
            break;
        }
    }

    if (ferror(backup))
        success = 0;

    if (fclose(backup) != 0)
        success = 0;

    if (fclose(temp) != 0)
        success = 0;

    if (!success)
    {
        printf("\nError copying backup data.\n");
        remove("data/restore_temp.dat");
        return;
    }

    if (remove("data/products_old.dat") != 0)
    {
        FILE *check = fopen("data/products_old.dat", "rb");

        if (check != NULL)
        {
            fclose(check);
            printf("\nCannot remove old temporary file.\n");
            remove("data/restore_temp.dat");
            return;
        }
    }

    if (rename(DATA_FILE, "data/products_old.dat") != 0)
    {
        printf("\nError preserving current product file.\n");
        remove("data/restore_temp.dat");
        return;
    }

    if (rename("data/restore_temp.dat", DATA_FILE) != 0)
    {
        printf("\nRestore failed. Trying to recover original file.\n");

        if (rename("data/products_old.dat", DATA_FILE) == 0)
            printf("Original product file restored.\n");
        else
            printf("WARNING: Recovery failed. Keep products_old.dat safe.\n");

        return;
    }

    remove("data/products_old.dat");

    printf("\nBackup restored successfully!\n");
}


/* Read a line from the keyboard */

void readLine(const char *message, char *buffer, int size)
{
    printf("%s", message);

    if (fgets(buffer, size, stdin) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
    else
    {
        buffer[0] = '\0';
    }
}


/* Generate the next Product ID */
int generateProductID(void)
{
    FILE *file = fopen(DATA_FILE, "rb");
    Product product;
    int maxID = 0;

    if (file == NULL)
        return 1;

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        if (product.id > maxID)
            maxID = product.id;
    }

    fclose(file);

    return maxID + 1;
}

/* Generate an internal barcode */
void generateBarcode(int id, char *barcode)
{
    sprintf(barcode, "AT-%06d", id);
}

/* Add a new product */
void addProduct(void)
{
    Product product;

    product.id = generateProductID();
    generateBarcode(product.id, product.barcode);

    printf("\n========== ADD NEW PRODUCT ==========\n");

    printf("Product ID : %d\n", product.id);
    printf("Barcode    : %s\n", product.barcode);

    readLine("Product Name: ", product.name, sizeof(product.name));

    if (strlen(product.name) == 0)
    {
        printf("Error: Product name cannot be empty.\n");
        return;
    }

    readLine("Category: ", product.category, sizeof(product.category));

    if (strlen(product.category) == 0)
    {
        printf("Error: Category cannot be empty.\n");
        return;
    }

    char priceInput[30];

    readLine("Price: ", priceInput, sizeof(priceInput));

    char *end;
    product.price = strtof(priceInput, &end);

    if (end == priceInput || *end != '\0' || product.price <= 0)
    {
        printf("Invalid price!\n");
        return;
    }

    char quantityInput[30];

    readLine("Quantity: ", quantityInput, sizeof(quantityInput));

    long quantity = strtol(quantityInput, &end, 10);

    if (end == quantityInput || *end != '\0' || quantity < 0)
    {
        printf("Invalid quantity!\n");
        return;
    }

    product.quantity = (int)quantity;

    FILE *file = fopen(DATA_FILE, "ab");

    if (file == NULL)
    {
        printf("Error opening products file!\n");
        return;
    }

    if (fwrite(&product, sizeof(Product), 1, file) != 1)
    {
        printf("Error saving product!\n");
        fclose(file);
        return;
    }

    fclose(file);

    printf("\nProduct added successfully!\n");
    printf("Generated ID: %d\n", product.id);
    printf("Generated Barcode: %s\n", product.barcode);
}

/* Display all products */


void displayProducts(void)
{
    FILE *file = fopen(DATA_FILE, "rb");
    Product product;
    int count = 0;

    if (file == NULL)
    {
        printf("\nNo products found.\n");
        return;
    }

    printf("\n================ PRODUCT LIST ================\n");

    printf("%-6s %-15s %-20s %-15s %-10s %-10s\n",
           "ID", "Barcode", "Name", "Category", "Price", "Quantity");

    printf("---------------------------------------------------------------\n");

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        printf("%-6d %-15s %-20s %-15s %-10.2f %-10d\n",
               product.id,
               product.barcode,
               product.name,
               product.category,
               product.price,
               product.quantity);

        count++;
    }

    fclose(file);

    printf("---------------------------------------------------------------\n");
    printf("Total Products: %d\n", count);
}


/* Search for a product */

void searchProduct(void)
{
    FILE *file = fopen(DATA_FILE, "rb");
    Product product;

    char searchInput[50];
    int found = 0;

    if (file == NULL)
    {
        printf("\nNo products available.\n");
        return;
    }

    printf("\n========== SEARCH PRODUCT ==========\n");
    printf("Enter Product ID, Barcode or Name: ");

    if (fgets(searchInput, sizeof(searchInput), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    searchInput[strcspn(searchInput, "\n")] = '\0';

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        char idString[20];

        sprintf(idString, "%d", product.id);

        if (strcmp(searchInput, idString) == 0 ||
            strcmp(searchInput, product.barcode) == 0 ||
            _stricmp(searchInput, product.name) == 0)
        {
            printf("\n========== PRODUCT FOUND ==========\n");
            printf("Product ID : %d\n", product.id);
            printf("Barcode    : %s\n", product.barcode);
            printf("Name       : %s\n", product.name);
            printf("Category   : %s\n", product.category);
            printf("Price      : %.2f\n", product.price);
            printf("Quantity   : %d\n", product.quantity);

            found = 1;
            break;
        }
    }

    if (!found)
    {
        printf("\nProduct not found!\n");
    }

    fclose(file);
}


/* Update a product */

void updateProduct(void)
{
    FILE *file = fopen(DATA_FILE, "rb+");
    Product product;
    int searchID;
    int found = 0;

    if (file == NULL)
    {
        printf("\nNo products available.\n");
        return;
    }

    printf("\n========== UPDATE PRODUCT ==========\n");
    printf("Enter Product ID: ");

    char input[30];
    char *end;

    if (fgets(input, sizeof(input), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    long id = strtol(input, &end, 10);

    if (end == input || (*end != '\n' && *end != '\0') || id <= 0 || id > 2147483647)
    {
        printf("\nInvalid Product ID!\n");
        fclose(file);
        return;
    }

    searchID = (int)id;

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        if (product.id == searchID)
        {
            found = 1;

            printf("\nProduct Found!\n");
            printf("Current Name: %s\n", product.name);
            printf("Current Category: %s\n", product.category);
            printf("Current Price: %.2f\n", product.price);
            printf("Current Quantity: %d\n", product.quantity);

            printf("\nEnter New Name: ");
            if (fgets(product.name, sizeof(product.name), stdin) == NULL)
                break;
            product.name[strcspn(product.name, "\n")] = '\0';

            if (strlen(product.name) == 0)
            {
                printf("Name cannot be empty!\n");
                fclose(file);
                return;
            }

            printf("Enter New Category: ");
            if (fgets(product.category, sizeof(product.category), stdin) == NULL)
                break;
            product.category[strcspn(product.category, "\n")] = '\0';

            if (strlen(product.category) == 0)
            {
                printf("Category cannot be empty!\n");
                fclose(file);
                return;
            }

            char priceInput[30];

            printf("Enter New Price: ");
            if (fgets(priceInput, sizeof(priceInput), stdin) == NULL)
                break;

            product.price = strtof(priceInput, &end);

            if (end == priceInput || (*end != '\n' && *end != '\0') || product.price <= 0)
            {
                printf("Invalid price!\n");
                fclose(file);
                return;
            }

            char quantityInput[30];

            printf("Enter New Quantity: ");
            if (fgets(quantityInput, sizeof(quantityInput), stdin) == NULL)
                break;

            long quantity = strtol(quantityInput, &end, 10);

            if (end == quantityInput || (*end != '\n' && *end != '\0') || quantity < 0 || quantity > 2147483647)
            {
                printf("Invalid quantity!\n");
                fclose(file);
                return;
            }

            product.quantity = (int)quantity;

            fseek(file, -(long)sizeof(Product), SEEK_CUR);

            if (fwrite(&product, sizeof(Product), 1, file) != 1)
            {
                printf("Error updating product!\n");
                fclose(file);
                return;
            }

            printf("\nProduct updated successfully!\n");
            break;
        }
    }

    if (!found)
    {
        printf("\nProduct not found!\n");
    }

    fclose(file);
}


/* Delete a product */



void deleteProduct(void)
{
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo products found.\n");
        return;
    }

    char input[30];
    char confirmation;
    char *end;

    printf("\n========== DELETE PRODUCT ==========\n");
    printf("Enter Product ID to delete: ");

    if (fgets(input, sizeof(input), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    long id = strtol(input, &end, 10);

    if (end == input || (*end != '\n' && *end != '\0') ||
        id <= 0 || id > 2147483647)
    {
        printf("\nInvalid Product ID!\n");
        fclose(file);
        return;
    }

    Product product;
    int found = 0;

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        if (product.id == (int)id)
        {
            found = 1;
            printf("\nProduct found: %s\n", product.name);
            break;
        }
    }

    if (ferror(file))
    {
        printf("\nError reading products file.\n");
        fclose(file);
        return;
    }

    if (!found)
    {
        printf("\nProduct ID not found.\n");
        fclose(file);
        return;
    }

    printf("Are you sure you want to delete this product? (y/n): ");

    if (fgets(input, sizeof(input), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    confirmation = input[0];

    if (confirmation != 'y' && confirmation != 'Y')
    {
        printf("\nDeletion cancelled.\n");
        fclose(file);
        return;
    }

    /* Step 1: Create backup */
    if (!backupProducts())
    {
        printf("\nDeletion stopped. Backup was not created.\n");
        fclose(file);
        return;
    }

    /* Step 2: Create temporary file */
    FILE *temp = fopen("data/temp.dat", "wb");

    if (temp == NULL)
    {
        printf("\nError creating temporary file.\n");
        fclose(file);
        return;
    }

    /* Step 3: Copy all products except the selected one */
    rewind(file);

    int success = 1;

    while (fread(&product, sizeof(Product), 1, file) == 1)
    {
        if (product.id != (int)id)
        {
            if (fwrite(&product, sizeof(Product), 1, temp) != 1)
            {
                success = 0;
                break;
            }
        }
    }

    if (ferror(file))
    {
        success = 0;
    }

    if (fclose(file) != 0)
    {
        success = 0;
    }

    if (fclose(temp) != 0)
    {
        success = 0;
    }

    if (!success)
    {
        printf("\nError preparing updated product file.\n");
        remove("data/temp.dat");
        return;
    }

    /* Step 4: Keep the original file until temp is ready */
    if (remove("data/products_old.dat") != 0)
    {
        FILE *check = fopen("data/products_old.dat", "rb");

        if (check != NULL)
        {
            fclose(check);
            printf("\nCannot remove old temporary backup file.\n");
            remove("data/temp.dat");
            return;
        }
    }

    if (rename(DATA_FILE, "data/products_old.dat") != 0)
    {
        printf("\nCould not preserve original product file.\n");
        remove("data/temp.dat");
        return;
    }

    /* Step 5: Install the updated file */
    if (rename("data/temp.dat", DATA_FILE) != 0)
    {
        printf("\nError replacing product file.\n");

        if (rename("data/products_old.dat", DATA_FILE) == 0)
        {
            printf("Original product file restored.\n");
        }
        else
        {
            printf("WARNING: Restore failed! Your backup is in backup.dat.\n");
        }

        return;
    }

    remove("data/products_old.dat");

    printf("\nProduct deleted successfully!\n");
    printf("Product list updated successfully!\n");
    printf("Backup saved in data/backup.dat\n");
}
