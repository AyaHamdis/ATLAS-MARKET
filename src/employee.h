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