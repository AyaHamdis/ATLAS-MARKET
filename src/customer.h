
#ifndef CUSTOMER_H
#define CUSTOMER_H

typedef struct
{
    int id;
    char name[50];
    char phone[20];
    char address[100];
    char cin[20];
} Customer;

void addCustomer(void);
void displayCustomers(void);
void searchCustomer(void);
void updateCustomer(void);
void deleteCustomer(void);

#endif
