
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
#include "product.h"
#include "inventory.h"
#include "sales.h"
#include "customer.h"
#include "employee.h"

/* Function declarations */
void displayLogo(void);
void displayMenu(void);

int main(void)
{
    int choice;
    char input[20];

    displayLogo();

    do
    {
        displayMenu();

        printf("\nEnter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            printf("\nInput error. Exiting program.\n");
            break;
        }

        char *end;
        choice = (int)strtol(input, &end, 10);

        if (end == input)
        {
            printf("\nInvalid input! Please enter a number.\n");
            continue;
        }

        switch (choice)
        {
            
            case 1:
            {
                int productChoice;

                do
                {
                    printf("\n======= PRODUCT MANAGEMENT =======\n");
                    printf("1. Add Product\n");
                    printf("2. Display Products\n");
                    printf("3. Search Product\n");
                    printf("4. Update Product\n");
                    printf("5. Delete Product\n");
                    printf("6. Restore Product Backup\n");
                    printf("0. Back to Main Menu\n");
                    printf("==================================\n");

                    printf("Enter your choice: ");

                    if (fgets(input, sizeof(input), stdin) == NULL)
                        break;

                    char *end;
                    productChoice = (int)strtol(input, &end, 10);

                    if (end == input)
                    {
                        printf("Invalid input!\n");
                        continue;
                    }

                    switch (productChoice)
                    {
                        case 1:
                            addProduct();
                            break;

                        case 2:
                            displayProducts();
                            break;

                        case 3:
                            searchProduct();
                            break;

                        case 4:
                            updateProduct();
                            break;

                        case 5:
                            deleteProduct();
                            break;
                    
                        case 6:
                            restoreProducts();
                            break;

                        case 0:
                            printf("\nReturning to Main Menu...\n");
                            break;

                        default:
                            printf("\nInvalid choice!\n");
                    }

                } while (productChoice != 0);

                break;
            }

                        

            case 2:
            {
                int inventoryChoice;

                do
                {
                    printf("\n======= INVENTORY MANAGEMENT =======\n");
                    printf("1. View Stock\n");
                    printf("2. Stock In\n");
                    printf("3. Stock Out\n");
                    printf("4. Low Stock Alert\n");
                    printf("5. Check Product Stock\n");
                    printf("6. Adjust Stock\n");
                    printf("7. Inventory Report\n");
                    printf("0. Back to Main Menu\n");
                    printf("=====================================\n");

                    printf("Enter your choice: ");

                    if (fgets(input, sizeof(input), stdin) == NULL)
                        break;

                    char *end;
                    inventoryChoice = (int)strtol(input, &end, 10);

                    if (end == input)
                    {
                        printf("\nInvalid input!\n");
                        continue;
                    }

                    switch (inventoryChoice)
                    {
                        case 1: displayStock(); break;
                        case 2: stockIn(); break;
                        case 3: stockOut(); break;
                        case 4: lowStockAlert(); break;
                        case 5: checkProductStock(); break;
                        case 6: adjustStock(); break;
                        case 7: inventoryReport(); break;
                        case 0: printf("\nReturning to Main Menu...\n"); break;
                        default: printf("\nInvalid choice!\n");
                    }

                    /* Clear remaining input after scanf-based functions */
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF)
                    {
                    }

                } while (inventoryChoice != 0);

                break;
            }


case 3:
{
    int salesChoice = -1;

    do
    {
        printf("\n======= SALES MANAGEMENT =======\n");
        printf("1. New Sale\n");
        printf("2. Display All Sales\n");
        printf("3. Search Sale\n");
        printf("4. Sales History\n");
        printf("5. Daily Sales Report\n");
        printf("6. Sales Report by Date Range\n");
        printf("7. Return Product\n");
        printf("8. Cancel Sale\n");
        printf("9. Print Sales Receipt\n");
        printf("0. Back to Main Menu\n");
        printf("================================\n");
        printf("Enter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        if (input[0] == '\n' || input[0] == '\r')
            continue;

        char *end;
        salesChoice = (int)strtol(input, &end, 10);

        if (end == input)
        {
            printf("\nInvalid input!\n");
            continue;
        }

        switch (salesChoice)
        {
            case 1: newSale(); break;
            case 2: displayAllSales(); break;
            case 3: searchSale(); break;
            case 4: salesHistory(); break;
            case 5: dailySalesReport(); break;
            case 6: salesReportByDateRange(); break;
            case 7: returnProduct(); break;
            case 8: cancelSale(); break;
            case 9: printSalesReceipt(); break;
            case 0:
                printf("\nReturning to Main Menu...\n");
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (salesChoice != 0);

    break;
}


            case 4:
{
    int customerChoice = -1;

    do
    {
        printf("\n======= CUSTOMER MANAGEMENT =======\n");
        printf("1. Add Customer\n");
        printf("2. Display Customers\n");
        printf("3. Search Customer\n");
        printf("4. Update Customer\n");
        printf("5. Delete Customer\n");
        printf("0. Back to Main Menu\n");
        printf("===================================\n");

        printf("Enter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        if (input[0] == '\n' || input[0] == '\r')
            continue;

        char *end;
        customerChoice = (int)strtol(input, &end, 10);

        if (end == input)
        {
            printf("\nInvalid input!\n");
            continue;
        }

        switch (customerChoice)
        {
            case 1: addCustomer(); break;
            case 2: displayCustomers(); break;
            case 3: searchCustomer(); break;
            case 4: updateCustomer(); break;
            case 5: deleteCustomer(); break;
            case 0:
                printf("\nReturning to Main Menu...\n");
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (customerChoice != 0);

    break;
}

            case 5:
{
    int reportsChoice = -1;

    do
    {
        printf("\n======= REPORTS & STATISTICS =======\n");
        printf("1. Dashboard\n");
        printf("2. Daily Sales Report\n");
        printf("3. Sales Report by Date Range\n");
        printf("0. Back to Main Menu\n");
        printf("====================================\n");

        printf("Enter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        if (input[0] == '\n' || input[0] == '\r')
            continue;

        char *end;
        reportsChoice = (int)strtol(input, &end, 10);

        if (end == input)
        {
            printf("\nInvalid input!\n");
            continue;
        }

        switch (reportsChoice)
        {
            case 1:
                dashboard();
                break;

            case 2:
                dailySalesReport();
                break;

            case 3:
                salesReportByDateRange();
                break;

            case 0:
                printf("\nReturning to Main Menu...\n");
                break;

            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (reportsChoice != 0);

    break;
}

            case 6:
{
    int employeeChoice = -1;

    do
    {
        printf("\n======= EMPLOYEE MANAGEMENT =======\n");
        printf("1. Add Employee\n");
        printf("2. Display Employees\n");
        printf("3. Search Employee\n");
        printf("4. Update Employee\n");
        printf("5. Delete Employee\n");
        printf("0. Back to Main Menu\n");
        printf("===================================\n");

        printf("Enter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        if (input[0] == '\n' || input[0] == '\r')
            continue;

        char *end;
        employeeChoice = (int)strtol(input, &end, 10);

        if (end == input)
        {
            printf("\nInvalid input!\n");
            continue;
        }

        switch (employeeChoice)
        {
            case 1: addEmployee(); break;
            case 2: displayEmployees(); break;
            case 3: searchEmployee(); break;
            case 4: updateEmployee(); break;
            case 5: deleteEmployee(); break;
            case 0:
                printf("\nReturning to Main Menu...\n");
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (employeeChoice != 0);

    break;
}

            case 0:
                printf("\nThank you for using ATLAS MARKET!\n");
                break;

            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (choice != 0);

    return 0;
}

void displayLogo(void)
{
    printf("\n");
    printf("============================================\n");
    printf("       A T L A S   M A R K E T\n");
    printf("          YOUR DAILY SHOPPING\n");
    printf("============================================\n");
}

void displayMenu(void)
{
    printf("\n");
    printf("--------------- MAIN MENU -----------------\n");
    printf("  1. Product Management\n");
    printf("  2. Inventory Management\n");
    printf("  3. Sales Management\n");
    printf("  4. Customer Management\n");
    printf("  5. Reports & Statistics\n");
    printf("  6. Employee Management\n");
    printf("  0. Exit\n");
    printf("--------------------------------------------\n");
}
