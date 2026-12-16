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

#ifndef PRODUCT_H
#define PRODUCT_H

typedef struct
{
    int id;
    char barcode[20];
    char name[50];
    char category[30];
    float price;
    int quantity;
} Product;

void addProduct(void);
void displayProducts(void);
void searchProduct(void);
void updateProduct(void);
void deleteProduct(void);
void restoreProducts(void);

#endif
