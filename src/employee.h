#ifndef EMPLOYEE_H
#define EMPLOYEE_H

typedef struct
{
    int id;
    char name[50];
    char phone[20];
    char address[100];
    char cin[20];
    char position[40];
    float salary;
} Employee;

void addEmployee(void);
void displayEmployees(void);
void searchEmployee(void);
void updateEmployee(void);
void deleteEmployee(void);

#endif