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
#include <errno.h>

#include "customer.h"

#define CUSTOMERS_FILE "data/customers.dat"

static int getNextCustomerId(void)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    Customer customer;
    int maxId = 0;

    if (file == NULL)
        return 1;

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        if (customer.id > maxId)
            maxId = customer.id;
    }

    fclose(file);
    return maxId + 1;
}

static void removeNewline(char *text)
{
    text[strcspn(text, "\n")] = '\0';
}

static int isCinUnique(const char *cin)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    Customer customer;

    if (file == NULL)
        return 1;

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        if (strcmp(customer.cin, cin) == 0)
        {
            fclose(file);
            return 0;
        }
    }

    fclose(file);
    return 1;
}

static int isCinUniqueForUpdate(const char *cin, int currentId)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    Customer customer;

    if (file == NULL)
        return 1;

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        if (customer.id != currentId &&
            strcmp(customer.cin, cin) == 0)
        {
            fclose(file);
            return 0;
        }
    }

    fclose(file);
    return 1;
}
void addCustomer(void)
{
    Customer customer;

    printf("\n========== ADD NEW CUSTOMER ==========\n");

    customer.id = getNextCustomerId();

    printf("Customer ID: %d\n", customer.id);

    printf("Full Name: ");
    if (fgets(customer.name, sizeof(customer.name), stdin) == NULL)
        return;
    removeNewline(customer.name);

    if (strlen(customer.name) == 0)
    {
        printf("Name cannot be empty!\n");
        return;
    }

    printf("Phone Number: ");
    if (fgets(customer.phone, sizeof(customer.phone), stdin) == NULL)
        return;
    removeNewline(customer.phone);

    if (strlen(customer.phone) == 0)
    {
        printf("Phone cannot be empty!\n");
        return;
    }

    printf("Address: ");
    if (fgets(customer.address, sizeof(customer.address), stdin) == NULL)
        return;
    removeNewline(customer.address);

    printf("CIN: ");
    if (fgets(customer.cin, sizeof(customer.cin), stdin) == NULL)
        return;
    removeNewline(customer.cin);

    if (strlen(customer.cin) == 0)
    {
        printf("CIN cannot be empty!\n");
        return;
    }

    if (!isCinUnique(customer.cin))
    {
        printf("Error: This CIN already exists!\n");
        return;
    }

    FILE *file = fopen(CUSTOMERS_FILE, "ab");

    if (file == NULL)
    {
        printf("Error opening customers file!\n");
        return;
    }

    if (fwrite(&customer, sizeof(Customer), 1, file) != 1)
    {
        printf("Error saving customer!\n");
        fclose(file);
        return;
    }

    fclose(file);

    printf("\nCustomer added successfully!\n");
    printf("Customer ID: %d\n", customer.id);
}
void displayCustomers(void)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    Customer customer;
    int count = 0;

    printf("\n========== CUSTOMER LIST ==========\n");

    if (file == NULL)
    {
        printf("No customers found.\n");
        return;
    }

    printf("%-5s %-25s %-15s %-20s %-15s\n",
           "ID", "NAME", "PHONE", "ADDRESS", "CIN");

    printf("--------------------------------------------------------------------------------\n");

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        printf("%-5d %-25s %-15s %-20s %-15s\n",
               customer.id,
               customer.name,
               customer.phone,
               customer.address,
               customer.cin);

        count++;
    }

    fclose(file);

    printf("\nTotal Customers: %d\n", count);
}
void searchCustomer(void)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    Customer customer;
    char search[50];
    int found = 0;
    int choice;

    if (file == NULL)
    {
        printf("\nNo customers found.\n");
        return;
    }

    printf("\n========== SEARCH CUSTOMER ==========\n");
    printf("1. Search by ID\n");
    printf("2. Search by Name\n");
    printf("3. Search by CIN\n");
    printf("Choice: ");

    if (scanf("%d", &choice) != 1)
    {
        while (getchar() != '\n');
        printf("Invalid choice!\n");
        fclose(file);
        return;
    }

    while (getchar() != '\n');

    printf("Enter search value: ");
    if (fgets(search, sizeof(search), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    search[strcspn(search, "\n")] = '\0';

    printf("\n========== SEARCH RESULTS ==========\n");

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        int match = 0;

        if (choice == 1 && customer.id == atoi(search))
            match = 1;
        else if (choice == 2 && strstr(customer.name, search) != NULL)
            match = 1;
        else if (choice == 3 && strcmp(customer.cin, search) == 0)
            match = 1;

        if (match)
        {
            printf("\nID: %d\n", customer.id);
            printf("Name: %s\n", customer.name);
            printf("Phone: %s\n", customer.phone);
            printf("Address: %s\n", customer.address);
            printf("CIN: %s\n", customer.cin);
            found = 1;
        }
    }

    if (!found)
        printf("Customer not found.\n");

    fclose(file);
}

void updateCustomer(void)
{
    FILE *file = NULL;
    FILE *temp = NULL;

    Customer customer;
    Customer updatedCustomer;

    int id, found = 0;
    int writeError = 0;
    int ch;

    const char *tempFile = "data/customers_update_temp.dat";
    const char *backupFile = "data/customers_update_backup.dat";

    file = fopen(CUSTOMERS_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo customers found.\n");
        return;
    }

    printf("\n========== UPDATE CUSTOMER ==========\n");
    printf("Enter Customer ID: ");

    if (scanf("%d", &id) != 1)
    {
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        printf("Invalid ID!\n");
        fclose(file);
        return;
    }

    while ((ch = getchar()) != '\n' && ch != EOF) {}

    temp = fopen(tempFile, "wb");

    if (temp == NULL)
    {
        printf("\nError creating temporary file!\n");
        fclose(file);
        return;
    }

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        if (customer.id == id)
        {
            found = 1;
            updatedCustomer = customer;

            printf("\nCurrent Name: %s\n", customer.name);
            printf("New Name: ");

            if (fgets(updatedCustomer.name,
                      sizeof(updatedCustomer.name), stdin) == NULL)
            {
                writeError = 1;
                break;
            }
            removeNewline(updatedCustomer.name);

            if (strlen(updatedCustomer.name) == 0)
            {
                printf("Name cannot be empty!\n");
                writeError = 1;
                break;
            }

            printf("Current Phone: %s\n", customer.phone);
            printf("New Phone: ");

            if (fgets(updatedCustomer.phone,
                      sizeof(updatedCustomer.phone), stdin) == NULL)
            {
                writeError = 1;
                break;
            }
            removeNewline(updatedCustomer.phone);

            if (strlen(updatedCustomer.phone) == 0)
            {
                printf("Phone cannot be empty!\n");
                writeError = 1;
                break;
            }

            printf("Current Address: %s\n", customer.address);
            printf("New Address: ");

            if (fgets(updatedCustomer.address,
                      sizeof(updatedCustomer.address), stdin) == NULL)
            {
                writeError = 1;
                break;
            }
            removeNewline(updatedCustomer.address);

            printf("Current CIN: %s\n", customer.cin);
            printf("New CIN: ");

            if (fgets(updatedCustomer.cin,
                      sizeof(updatedCustomer.cin), stdin) == NULL)
            {
                writeError = 1;
                break;
            }
            removeNewline(updatedCustomer.cin);

            if (strlen(updatedCustomer.cin) == 0)
            {
                printf("CIN cannot be empty!\n");
                writeError = 1;
                break;
            }

            if (!isCinUniqueForUpdate(updatedCustomer.cin, id))
            {
                printf("Error: This CIN already belongs to another customer!\n");
                writeError = 1;
                break;
            }

            if (fwrite(&updatedCustomer,
                       sizeof(Customer), 1, temp) != 1)
            {
                writeError = 1;
                break;
            }

            printf("\nCustomer information prepared successfully.\n");
        }
        else
        {
            if (fwrite(&customer, sizeof(Customer), 1, temp) != 1)
            {
                writeError = 1;
                break;
            }
        }
    }

    if (ferror(file))
        writeError = 1;

    if (fclose(file) != 0)
        writeError = 1;

    if (fclose(temp) != 0)
        writeError = 1;

    if (writeError)
    {
        printf("\nUpdate failed. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (!found)
    {
        printf("\nCustomer ID not found!\n");
        remove(tempFile);
        return;
    }

    if (remove(backupFile) != 0 && errno != ENOENT)
{
    printf("\nError removing old backup. Update cancelled.\n");
    remove(tempFile);
    return;
}

if (rename(CUSTOMERS_FILE, backupFile) != 0)
{
    printf("\nError creating backup. Original data preserved.\n");
    remove(tempFile);
    return;
}

    if (rename(tempFile, CUSTOMERS_FILE) != 0)
    {
        printf("\nError saving updated customer. Restoring backup...\n");

        if (rename(backupFile, CUSTOMERS_FILE) == 0)
            printf("Original data restored successfully.\n");
        else
            printf("CRITICAL: Original data remains in %s\n", backupFile);

        return;
    }

    printf("\nCustomer updated successfully!\n");
    printf("Backup saved: %s\n", backupFile);
}

void deleteCustomer(void)
{
    FILE *file = fopen(CUSTOMERS_FILE, "rb");
    FILE *temp = NULL;

    Customer customer;
    int id, found = 0;
    char confirm = 'N';

    const char *tempFile = "data/customers_temp.dat";
    const char *backupFile = "data/customers_backup.dat";

    if (file == NULL)
    {
        printf("\nNo customers found.\n");
        return;
    }

    printf("\n========== DELETE CUSTOMER ==========\n");
    printf("Enter Customer ID: ");

    if (scanf("%d", &id) != 1)
    {
        while (getchar() != '\n');
        printf("Invalid ID!\n");
        fclose(file);
        return;
    }

    while (getchar() != '\n');

    temp = fopen(tempFile, "wb");

    if (temp == NULL)
    {
        printf("\nError creating temporary file!\n");
        fclose(file);
        return;
    }

    while (fread(&customer, sizeof(Customer), 1, file) == 1)
    {
        if (customer.id == id)
        {
            found = 1;

            printf("\nCustomer: %s\n", customer.name);
            printf("Are you sure you want to delete? (Y/N): ");
            scanf(" %c", &confirm);
            while (getchar() != '\n');

            if (confirm != 'Y' && confirm != 'y')
            {
                if (fwrite(&customer, sizeof(Customer), 1, temp) != 1)
                    found = -1;
                printf("\nDeletion cancelled.\n");
            }
        }
        else
        {
            if (fwrite(&customer, sizeof(Customer), 1, temp) != 1)
                found = -1;
        }
    }

    if (ferror(file))
        found = -1;

    fclose(file);

    if (fclose(temp) != 0)
        found = -1;

    if (found == -1)
    {
        printf("\nError writing temporary file. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (!found)
    {
        printf("\nCustomer ID not found!\n");
        remove(tempFile);
        return;
    }

    if (confirm != 'Y' && confirm != 'y')
    {
        remove(tempFile);
        return;
    }

    remove(backupFile);

    if (rename(CUSTOMERS_FILE, backupFile) != 0)
    {
        printf("\nError creating backup. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (rename(tempFile, CUSTOMERS_FILE) != 0)
    {
        printf("\nError replacing customer file. Restoring backup...\n");

        if (rename(backupFile, CUSTOMERS_FILE) == 0)
            printf("Original data restored successfully.\n");
        else
            printf("CRITICAL: Backup remains at %s\n", backupFile);

        return;
    }

    printf("\nCustomer deleted successfully!\n");
    printf("Backup saved: %s\n", backupFile);
}
