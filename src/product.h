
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
