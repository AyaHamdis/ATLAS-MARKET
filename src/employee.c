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
#include <math.h>
#include <errno.h>

#include "employee.h"


#define EMPLOYEES_FILE "data/employees.dat"

static void removeNewline(char *text)
{
    text[strcspn(text, "\n")] = '\0';
}

static int getNextEmployeeId(void)
{
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    Employee employee;
    int maxId = 0;

    if (file == NULL)
        return 1;

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        if (employee.id > maxId)
            maxId = employee.id;
    }

    fclose(file);
    return maxId + 1;
}

static int isCinUnique(const char *cin)
{
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    Employee employee;

    if (file == NULL)
        return 1;

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        if (strcmp(employee.cin, cin) == 0)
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
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    Employee employee;

    if (file == NULL)
        return 1;

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        if (employee.id != currentId &&
            strcmp(employee.cin, cin) == 0)
        {
            fclose(file);
            return 0;
        }
    }

    fclose(file);
    return 1;
}

void addEmployee(void)
{
    Employee employee;

    printf("\n========== ADD NEW EMPLOYEE ==========\n");

    employee.id = getNextEmployeeId();
    printf("Employee ID: %d\n", employee.id);

    printf("Full Name: ");
    if (fgets(employee.name, sizeof(employee.name), stdin) == NULL)
        return;
    removeNewline(employee.name);

    if (strlen(employee.name) == 0)
    {
        printf("Name cannot be empty!\n");
        return;
    }

    printf("Phone Number: ");
    if (fgets(employee.phone, sizeof(employee.phone), stdin) == NULL)
        return;
    removeNewline(employee.phone);
    if (strlen(employee.phone) == 0)
{
    printf("Phone cannot be empty!\n");
    return;
}

    printf("Address: ");
    if (fgets(employee.address, sizeof(employee.address), stdin) == NULL)
        return;
    removeNewline(employee.address);
    if (strlen(employee.address) == 0)
{
    printf("Address cannot be empty!\n");
    return;
}

    printf("CIN: ");
    if (fgets(employee.cin, sizeof(employee.cin), stdin) == NULL)
        return;
    removeNewline(employee.cin);

    if (strlen(employee.cin) == 0 || !isCinUnique(employee.cin))
    {
        printf("Error: CIN is empty or already exists!\n");
        return;
    }

    printf("Position: ");
    if (fgets(employee.position, sizeof(employee.position), stdin) == NULL)
        return;
    removeNewline(employee.position);
    if (strlen(employee.position) == 0)
{
    printf("Position cannot be empty!\n");
    return;
}

    printf("Monthly Salary (MAD): ");
    if (scanf("%f", &employee.salary) != 1)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        printf("Invalid salary!\n");
        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    if (!isfinite(employee.salary) || employee.salary <= 0)
    {
        printf("Salary must be greater than zero!\n");
        return;
    }

    FILE *file = fopen(EMPLOYEES_FILE, "ab");

    if (file == NULL)
    {
        printf("Error opening employees file!\n");
        return;
    }

    if (fwrite(&employee, sizeof(Employee), 1, file) != 1)
    {
        printf("Error saving employee!\n");
        fclose(file);
        return;
    }

    fclose(file);

    printf("\nEmployee added successfully!\n");
    printf("Employee ID: %d\n", employee.id);
}

void displayEmployees(void)
{
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    Employee employee;
    int count = 0;

    printf("\n========== EMPLOYEE LIST ==========\n");

    if (file == NULL)
    {
        printf("No employees found.\n");
        return;
    }

    printf("%-5s %-22s %-15s %-20s %-12s %-15s %-10s\n",
           "ID", "NAME", "PHONE", "ADDRESS",
           "CIN", "POSITION", "SALARY");

    printf("-------------------------------------------------------------------------------------------------------------\n");

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        printf("%-5d %-22s %-15s %-20s %-12s %-15s %-10.2f\n",
               employee.id,
               employee.name,
               employee.phone,
               employee.address,
               employee.cin,
               employee.position,
               employee.salary);

        count++;
    }

    fclose(file);

    printf("\nTotal Employees: %d\n", count);
}
void searchEmployee(void)
{
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    Employee employee;
    char search[50];
    int choice;
    int found = 0;

    if (file == NULL)
    {
        printf("\nNo employees found.\n");
        return;
    }

    printf("\n========== SEARCH EMPLOYEE ==========\n");
    printf("1. Search by ID\n");
    printf("2. Search by Name\n");
    printf("3. Search by CIN\n");
    printf("Choice: ");

    if (scanf("%d", &choice) != 1)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        printf("Invalid choice!\n");
        fclose(file);
        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    if (choice < 1 || choice > 3)
    {
        printf("Invalid choice!\n");
        fclose(file);
        return;
    }

    printf("Enter search value: ");

    if (fgets(search, sizeof(search), stdin) == NULL)
    {
        fclose(file);
        return;
    }

    removeNewline(search);

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        int match = 0;

        if (choice == 1 && employee.id == atoi(search))
            match = 1;
        else if (choice == 2 && strstr(employee.name, search) != NULL)
            match = 1;
        else if (choice == 3 && strcmp(employee.cin, search) == 0)
            match = 1;

        if (match)
        {
            printf("\nID: %d\n", employee.id);
            printf("Name: %s\n", employee.name);
            printf("Phone: %s\n", employee.phone);
            printf("Address: %s\n", employee.address);
            printf("CIN: %s\n", employee.cin);
            printf("Position: %s\n", employee.position);
            printf("Monthly Salary: %.2f MAD\n", employee.salary);

            found = 1;
        }
    }

    if (!found)
        printf("\nEmployee not found.\n");

    fclose(file);
}



void updateEmployee(void)
{
    FILE *file = NULL;
    FILE *temp = NULL;

    Employee employee;
    int id, found = 0;
    int ch;
    int error = 0;

    const char *tempFile = "data/employees_update_temp.dat";
    const char *backupFile = "data/employees_update_backup.dat";

    file = fopen(EMPLOYEES_FILE, "rb");

    if (file == NULL)
    {
        printf("\nNo employees found.\n");
        return;
    }

    printf("\n========== UPDATE EMPLOYEE ==========\n");
    printf("Enter Employee ID: ");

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

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        if (employee.id == id)
        {
            found = 1;

            printf("\nCurrent Name: %s\n", employee.name);
            printf("New Name: ");

            if (fgets(employee.name, sizeof(employee.name), stdin) == NULL)
            {
                error = 1;
                break;
            }
            removeNewline(employee.name);

            if (strlen(employee.name) == 0)
            {
                printf("Name cannot be empty!\n");
                error = 1;
                break;
            }

            printf("Current Phone: %s\n", employee.phone);
            printf("New Phone: ");

            if (fgets(employee.phone, sizeof(employee.phone), stdin) == NULL)
            {
                error = 1;
                break;
            }
            removeNewline(employee.phone);

            if (strlen(employee.phone) == 0)
            {
                printf("Phone cannot be empty!\n");
                error = 1;
                break;
            }

            printf("Current Address: %s\n", employee.address);
            printf("New Address: ");

            if (fgets(employee.address, sizeof(employee.address), stdin) == NULL)
            {
                error = 1;
                break;
            }
            removeNewline(employee.address);

            if (strlen(employee.address) == 0)
            {
                printf("Address cannot be empty!\n");
                error = 1;
                break;
            }

            printf("Current CIN: %s\n", employee.cin);
            printf("New CIN: ");

            if (fgets(employee.cin, sizeof(employee.cin), stdin) == NULL)
            {
                error = 1;
                break;
            }
            removeNewline(employee.cin);

            if (strlen(employee.cin) == 0)
            {
                printf("CIN cannot be empty!\n");
                error = 1;
                break;
            }

            if (!isCinUniqueForUpdate(employee.cin, id))
            {
                printf("Error: This CIN already belongs to another employee!\n");
                error = 1;
                break;
            }

            printf("Current Position: %s\n", employee.position);
            printf("New Position: ");

            if (fgets(employee.position, sizeof(employee.position), stdin) == NULL)
            {
                error = 1;
                break;
            }
            removeNewline(employee.position);

            if (strlen(employee.position) == 0)
            {
                printf("Position cannot be empty!\n");
                error = 1;
                break;
            }

            printf("Current Salary: %.2f MAD\n", employee.salary);
            printf("New Monthly Salary: ");

            if (scanf("%f", &employee.salary) != 1)
            {
                while ((ch = getchar()) != '\n' && ch != EOF) {}
                printf("Invalid salary!\n");
                error = 1;
                break;
            }

            while ((ch = getchar()) != '\n' && ch != EOF) {}

            if (!isfinite(employee.salary) || employee.salary <= 0)
            {
                printf("Invalid salary! Salary must be greater than zero.\n");
                error = 1;
                break;
            }
        }

        if (fwrite(&employee, sizeof(Employee), 1, temp) != 1)
        {
            error = 1;
            break;
        }
    }

    if (ferror(file))
        error = 1;

    if (fclose(file) != 0)
        error = 1;

    if (fclose(temp) != 0)
        error = 1;

    if (error)
    {
        printf("\nUpdate failed. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (!found)
    {
        printf("\nEmployee ID not found!\n");
        remove(tempFile);
        return;
    }

    if (remove(backupFile) != 0 && errno != ENOENT)
    {
        printf("\nError removing old backup. Update cancelled.\n");
        remove(tempFile);
        return;
    }

    if (rename(EMPLOYEES_FILE, backupFile) != 0)
    {
        printf("\nError creating backup. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (rename(tempFile, EMPLOYEES_FILE) != 0)
    {
        printf("\nError replacing employee file. Restoring backup...\n");

        if (rename(backupFile, EMPLOYEES_FILE) == 0)
            printf("Original data restored successfully.\n");
        else
            printf("CRITICAL: Backup remains at %s\n", backupFile);

        remove(tempFile);
        return;
    }

    printf("\nEmployee updated successfully!\n");
    printf("Backup saved: %s\n", backupFile);
}

void deleteEmployee(void)
{
    FILE *file = fopen(EMPLOYEES_FILE, "rb");
    FILE *temp = NULL;

    Employee employee;
    int id, found = 0;
    char confirm = 'N';
    int ch;

    const char *tempFile = "data/employees_temp.dat";
    const char *backupFile = "data/employees_backup.dat";

    if (file == NULL)
    {
        printf("\nNo employees found.\n");
        return;
    }

    printf("\n========== DELETE EMPLOYEE ==========\n");
    printf("Enter Employee ID: ");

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

    while (fread(&employee, sizeof(Employee), 1, file) == 1)
    {
        if (employee.id == id)
        {
            found = 1;

            printf("\nEmployee: %s\n", employee.name);
            printf("Are you sure you want to delete? (Y/N): ");

            if (scanf(" %c", &confirm) != 1)
                confirm = 'N';

            while ((ch = getchar()) != '\n' && ch != EOF) {}

            if (confirm != 'Y' && confirm != 'y')
            {
                if (fwrite(&employee, sizeof(Employee), 1, temp) != 1)
                    found = -1;
            }
        }
        else
        {
            if (fwrite(&employee, sizeof(Employee), 1, temp) != 1)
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
        printf("\nEmployee ID not found!\n");
        remove(tempFile);
        return;
    }

    if (confirm != 'Y' && confirm != 'y')
    {
        remove(tempFile);
        printf("\nDeletion cancelled.\n");
        return;
    }

    remove(backupFile);

    if (rename(EMPLOYEES_FILE, backupFile) != 0)
    {
        printf("\nError creating backup. Original data preserved.\n");
        remove(tempFile);
        return;
    }

    if (rename(tempFile, EMPLOYEES_FILE) != 0)
    {
        printf("\nError replacing employee file. Restoring backup...\n");

        if (rename(backupFile, EMPLOYEES_FILE) == 0)
            printf("Original data restored successfully.\n");
        else
            printf("CRITICAL: Backup remains at %s\n", backupFile);

        return;
    }

    printf("\nEmployee deleted successfully!\n");
    printf("Backup saved: %s\n", backupFile);
}
