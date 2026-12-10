
#ifndef DLL_H
#define DLL_H

#include "main.h"

typedef struct Node
{
    int data;
    struct Node *next;
    struct Node *prev;
}DLL;

typedef struct
{
    DLL *op1head;
    DLL *op1tail;
    DLL *op2head;
    DLL *op2tail;
    DLL *resulthead;
    DLL *resulttail;

    int op1len;
    int op2len;
}APC;

Status insert_first(DLL **head, DLL **tail, int data);
Status insert_last(DLL **head, DLL **tail, int data);
Status delete_first(DLL **head, DLL **tail);
void print_list(DLL *head);

Status addition(APC *apc);
Status subtraction(APC *apc);
Status multiplication(APC *apc);
Status division(APC *apc);
Status convertion(APC *apc, char *op1, char *op2);

#endif
