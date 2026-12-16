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

#ifndef SALES_H
#define SALES_H

#define MAX_SALE_ITEMS 50

typedef struct
{
    int productId;
    char barcode[20];
    char productName[50];
    int quantity;
    float unitPrice;
    float subtotal;
} SaleItem;

typedef struct
{
    int invoiceId;
    char dateTime[30];

    char customerName[50];
    char customerPhone[20];
    char customerAddress[100];
    char customerCIN[20];

    char paymentMethod[10];
    char status[20];

    int itemCount;
    SaleItem items[MAX_SALE_ITEMS];

    float total;
} Sale;

typedef struct
{
    int invoiceId;
    int productId;
    char productName[50];
    int quantity;
    float refundAmount;
    char returnDate[30];
} Return;

void newSale(void);
void displayAllSales(void);
void searchSale(void);
void salesHistory(void);
void dailySalesReport(void);
void salesReportByDateRange(void);
void returnProduct(void);
void cancelSale(void);
void printSalesReceipt(void);
void dashboard(void);

#endif
