/*
    SHREYAS KRISHNA S

    DESCRIPTION->
    Arbitrary Precision Calculator (APC)

    The Arbitrary Precision Calculator performs arithmetic operations on large
    integer values that exceed the storage capacity of standard C data types. 
    It supports addition, subtraction, multiplication, and division of positive
    and negative numbers.

    The program accepts two operands and an arithmetic operator through command-line
    arguments. Each operand is converted into a Doubly Linked List, where every node
    stores an individual digit, allowing numbers of varying lengths to be handled dynamically.

    Based on the selected operator, the corresponding arithmetic operation is 
    performed digit by digit. Carry and borrow are handled during calculations,
    while sign management determines the correct positive or negative result.
    The final result is stored in a separate Doubly Linked List and displayed on
    the terminal. Division produces an integer quotient.
*/
#include "main.h"
#include "dll.h"

int main(int argc, char **argv)
{
    APC apc = {0};
    Status status;

    if(argc != 4)
    {
        printf("Usage: ./a.out operand1 operator operand2\n");
        return e_failure;
    }

    if(strlen(argv[2]) != 1)
    {
        printf("Invalid operation\n");
        return e_failure;
    }

    if(argv[2][0] != '+' && argv[2][0] != '-' &&
       argv[2][0] != '*' && argv[2][0] != '/')
    {
        printf("Invalid operation\n");
        return e_failure;
    }

    if(convertion(&apc, argv[1], argv[3]) == e_failure)
    {
        printf("Invalid operand\n");
        return e_failure;
    }

    switch(argv[2][0])
    {
        case '+':
            status = addition(&apc);
            break;

        case '-':
            status = subtraction(&apc);
            break;

        case '*':
            status = multiplication(&apc);
            break;

        case '/':
            status = division(&apc);
            break;
    }

    if(status == e_failure)
        return e_failure;

    printf("Result : ");
    print_list(apc.resulthead);
    printf("\n");

    return e_success;
}
