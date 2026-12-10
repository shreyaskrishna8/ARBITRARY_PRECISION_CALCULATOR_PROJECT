
#include "main.h"
#include "dll.h"

Status insert_first(DLL **head, DLL **tail, int data)
{
    DLL *new = malloc(sizeof(DLL));

    if(new == NULL)
        return e_failure;

    new->data = data;
    new->prev = NULL;
    new->next = *head;

    if(*head != NULL)
        (*head)->prev = new;
    else
        *tail = new;

    *head = new;

    return e_success;
}

Status insert_last(DLL **head, DLL **tail, int data)
{
    DLL *new = malloc(sizeof(DLL));

    if(new == NULL)
        return e_failure;

    new->data = data;
    new->next = NULL;
    new->prev = *tail;

    if(*tail != NULL)
        (*tail)->next = new;
    else
        *head = new;

    *tail = new;

    return e_success;
}

Status delete_first(DLL **head, DLL **tail)
{
    DLL *temp;

    if(*head == NULL)
        return e_failure;

    temp = *head;
    *head = temp->next;

    if(*head != NULL)
        (*head)->prev = NULL;
    else
        *tail = NULL;

    free(temp);

    return e_success;
}

void print_list(DLL *head)
{
    if(head == NULL)
        return;

    if(head->data == '-')
    {
        printf("-");
        head = head->next;
    }

    while(head != NULL)
    {
        printf("%d", head->data);
        head = head->next;
    }
}

static void free_list(DLL **head, DLL **tail)
{
    DLL *temp;

    while(*head != NULL)
    {
        temp = *head;
        *head = (*head)->next;
        free(temp);
    }

    *tail = NULL;
}

static void normalize_digits(DLL **head, DLL **tail)
{
    while(*head != NULL && (*head)->data == 0 && *head != *tail)
        delete_first(head, tail);
}

static int is_zero(DLL *head)
{
    while(head != NULL && head->data == '-')
        head = head->next;

    while(head != NULL)
    {
        if(head->data != 0)
            return 0;

        head = head->next;
    }

    return 1;
}

static int get_sign(DLL *head)
{
    if(head != NULL && head->data == '-')
        return -1;

    return 1;
}

static Status copy_abs(DLL *head, DLL **temp, DLL **tail)
{
    while(head != NULL)
    {
        if(head->data != '-')
        {
            if(insert_last(temp, tail, head->data) == e_failure)
                return e_failure;
        }

        head = head->next;
    }

    return e_success;
}

static int compare_abs(DLL *op1temp, DLL *op2temp)
{
    DLL *temp;
    int count1 = 0;
    int count2 = 0;

    for(temp = op1temp; temp != NULL; temp = temp->next)
        count1++;

    for(temp = op2temp; temp != NULL; temp = temp->next)
        count2++;

    if(count1 > count2)
        return 1;

    if(count1 < count2)
        return -1;

    while(op1temp != NULL && op2temp != NULL)
    {
        if(op1temp->data > op2temp->data)
            return 1;

        if(op1temp->data < op2temp->data)
            return -1;

        op1temp = op1temp->next;
        op2temp = op2temp->next;
    }

    return 0;
}

static Status add_abs(DLL *op1tail, DLL *op2tail, DLL **temp, DLL **tail)
{
    int carry = 0;
    int data;

    while(op1tail != NULL || op2tail != NULL || carry != 0)
    {
        data = carry;

        if(op1tail != NULL)
        {
            data += op1tail->data;
            op1tail = op1tail->prev;
        }

        if(op2tail != NULL)
        {
            data += op2tail->data;
            op2tail = op2tail->prev;
        }

        carry = data / 10;
        data %= 10;

        if(insert_first(temp, tail, data) == e_failure)
            return e_failure;
    }

    if(*temp == NULL)
        return insert_last(temp, tail, 0);

    return e_success;
}

static Status sub_abs(DLL *op1tail, DLL *op2tail, DLL **temp, DLL **tail)
{
    int borrow = 0;
    int data;

    while(op1tail != NULL)
    {
        data = op1tail->data - borrow;

        if(op2tail != NULL)
        {
            data -= op2tail->data;
            op2tail = op2tail->prev;
        }

        borrow = 0;

        if(data < 0)
        {
            data += 10;
            borrow = 1;
        }

        if(insert_first(temp, tail, data) == e_failure)
            return e_failure;

        op1tail = op1tail->prev;
    }

    normalize_digits(temp, tail);

    if(*temp == NULL)
        return insert_last(temp, tail, 0);

    return e_success;
}

static Status add_lists(DLL *op1head, DLL *op2head, DLL **temp, DLL **tail)
{
    while(op1head != NULL && op1head->next != NULL)
        op1head = op1head->next;

    while(op2head != NULL && op2head->next != NULL)
        op2head = op2head->next;

    return add_abs(op1head, op2head, temp, tail);
}

static Status set_result(APC *apc, DLL **temp, DLL **tail, int sign)
{
    normalize_digits(temp, tail);

    if(*temp == NULL)
    {
        if(insert_last(temp, tail, 0) == e_failure)
            return e_failure;
    }

    if(is_zero(*temp))
        sign = 1;

    if(sign < 0 && insert_first(temp, tail, '-') == e_failure)
        return e_failure;

    free_list(&apc->resulthead, &apc->resulttail);

    apc->resulthead = *temp;
    apc->resulttail = *tail;

    *temp = NULL;
    *tail = NULL;

    return e_success;
}

static Status multiply_abs(DLL *op1head, DLL *op2head, DLL **temp, DLL **tail)
{
    DLL *op1tail = op1head;
    DLL *op2tail = op2head;
    DLL *partial = NULL;
    DLL *partialtail = NULL;
    DLL *result = NULL;
    DLL *resulttail = NULL;
    DLL *newresult = NULL;
    DLL *newresulttail = NULL;
    DLL *op1temp;
    int carry;
    int data;
    int count = 0;

    while(op1tail != NULL && op1tail->next != NULL)
        op1tail = op1tail->next;

    while(op2tail != NULL && op2tail->next != NULL)
        op2tail = op2tail->next;

    if(insert_last(&result, &resulttail, 0) == e_failure)
        goto failure;

    while(op2tail != NULL)
    {
        carry = 0;
        op1temp = op1tail;

        free_list(&partial, &partialtail);

        while(op1temp != NULL)
        {
            data = op1temp->data * op2tail->data + carry;
            carry = data / 10;
            data %= 10;

            if(insert_first(&partial, &partialtail, data) == e_failure)
                goto failure;

            op1temp = op1temp->prev;
        }

        if(carry != 0 && insert_first(&partial, &partialtail, carry) == e_failure)
            goto failure;

        for(int i = 0; i < count; i++)
        {
            if(insert_last(&partial, &partialtail, 0) == e_failure)
                goto failure;
        }

        if(add_lists(result, partial, &newresult, &newresulttail) == e_failure)
            goto failure;

        free_list(&result, &resulttail);

        result = newresult;
        resulttail = newresulttail;

        newresult = NULL;
        newresulttail = NULL;

        op2tail = op2tail->prev;
        count++;
    }

    free_list(&partial, &partialtail);

    *temp = result;
    *tail = resulttail;

    return e_success;

failure:
    free_list(&partial, &partialtail);
    free_list(&result, &resulttail);
    free_list(&newresult, &newresulttail);

    return e_failure;
}

static Status division_abs(DLL *op1head, DLL *op2head, DLL **temp, DLL **tail)
{
    DLL *remainder = NULL;
    DLL *remaindertail = NULL;
    DLL *subresult = NULL;
    DLL *subresulttail = NULL;
    DLL *op1temp = op1head;
    DLL *op2tail = op2head;
    int count;

    while(op2tail != NULL && op2tail->next != NULL)
        op2tail = op2tail->next;

    while(op1temp != NULL)
    {
        if(insert_last(&remainder, &remaindertail, op1temp->data) == e_failure)
            goto failure;

        normalize_digits(&remainder, &remaindertail);

        count = 0;

        while(compare_abs(remainder, op2head) >= 0)
        {
            free_list(&subresult, &subresulttail);

            if(sub_abs(remaindertail, op2tail, &subresult, &subresulttail) == e_failure)
                goto failure;

            free_list(&remainder, &remaindertail);

            remainder = subresult;
            remaindertail = subresulttail;

            subresult = NULL;
            subresulttail = NULL;

            count++;
        }

        if(insert_last(temp, tail, count) == e_failure)
            goto failure;

        op1temp = op1temp->next;
    }

    normalize_digits(temp, tail);

    if(*temp == NULL && insert_last(temp, tail, 0) == e_failure)
        goto failure;

    free_list(&remainder, &remaindertail);

    return e_success;

failure:
    free_list(&remainder, &remaindertail);
    free_list(&subresult, &subresulttail);
    free_list(temp, tail);

    return e_failure;
}

static Status calculate(APC *apc, int operation)
{
    DLL *op1temp = NULL;
    DLL *op2temp = NULL;
    DLL *temp = NULL;
    DLL *tail = NULL;
    int sign1 = get_sign(apc->op1head);
    int sign2 = get_sign(apc->op2head);
    int sign;
    int data;
    Status status = e_failure;

    if(copy_abs(apc->op1head, &op1temp, &tail) == e_failure)
        goto done;

    tail = NULL;

    if(copy_abs(apc->op2head, &op2temp, &tail) == e_failure)
        goto done;

    tail = NULL;

    if(operation == '+' || operation == '-')
    {
        if(operation == '-')
            sign2 = -sign2;

        if(sign1 == sign2)
        {
            if(add_lists(op1temp, op2temp, &temp, &tail) == e_failure)
                goto done;

            sign = sign1;
        }
        else
        {
            data = compare_abs(op1temp, op2temp);

            if(data >= 0)
            {
                DLL *op1tail = op1temp;
                DLL *op2tail = op2temp;

                while(op1tail->next != NULL)
                    op1tail = op1tail->next;

                while(op2tail->next != NULL)
                    op2tail = op2tail->next;

                if(sub_abs(op1tail, op2tail, &temp, &tail) == e_failure)
                    goto done;

                sign = sign1;
            }
            else
            {
                DLL *op1tail = op1temp;
                DLL *op2tail = op2temp;

                while(op1tail->next != NULL)
                    op1tail = op1tail->next;

                while(op2tail->next != NULL)
                    op2tail = op2tail->next;

                if(sub_abs(op2tail, op1tail, &temp, &tail) == e_failure)
                    goto done;

                sign = sign2;
            }
        }
    }
    else if(operation == '*')
    {
        if(multiply_abs(op1temp, op2temp, &temp, &tail) == e_failure)
            goto done;

        sign = sign1 * sign2;
    }
    else
    {
        if(is_zero(apc->op2head))
        {
            printf("Division by zero is not allowed\n");
            goto done;
        }

        if(division_abs(op1temp, op2temp, &temp, &tail) == e_failure)
            goto done;

        sign = sign1 * sign2;
    }

    status = set_result(apc, &temp, &tail, sign);

done:
    free_list(&op1temp, &op1temp);
    free_list(&op2temp, &op2temp);
    free_list(&temp, &tail);

    return status;
}

Status addition(APC *apc)
{
    return calculate(apc, '+');
}

Status subtraction(APC *apc)
{
    return calculate(apc, '-');
}

Status multiplication(APC *apc)
{
    return calculate(apc, '*');
}

Status division(APC *apc)
{
    return calculate(apc, '/');
}

static Status validate_operand(char *op)
{
    int i = 0;

    if(op == NULL || op[0] == '\0')
        return e_failure;

    if(op[0] == '-')
        i++;

    if(op[i] == '\0')
        return e_failure;

    for(; op[i] != '\0'; i++)
    {
        if(op[i] < '0' || op[i] > '9')
            return e_failure;
    }

    return e_success;
}

static Status normalize_operand(APC *apc, DLL **head, DLL **tail)
{
    DLL *temp = *head;
    int sign = 1;

    if(temp != NULL && temp->data == '-')
    {
        sign = -1;
        delete_first(head, tail);
    }

    normalize_digits(head, tail);

    if(is_zero(*head))
        sign = 1;

    if(sign < 0 && insert_first(head, tail, '-') == e_failure)
        return e_failure;

    if(head == &apc->op1head)
        apc->op1len = 0;
    else
        apc->op2len = 0;

    temp = *head;

    if(temp != NULL && temp->data == '-')
        temp = temp->next;

    while(temp != NULL)
    {
        if(head == &apc->op1head)
            apc->op1len++;
        else
            apc->op2len++;

        temp = temp->next;
    }

    return e_success;
}

Status convertion(APC *apc, char *op1, char *op2)
{
    int i;

    if(validate_operand(op1) == e_failure || validate_operand(op2) == e_failure)
        return e_failure;

    free_list(&apc->op1head, &apc->op1tail);
    free_list(&apc->op2head, &apc->op2tail);
    free_list(&apc->resulthead, &apc->resulttail);

    apc->op1len = 0;
    apc->op2len = 0;

    for(i = 0; op1[i] != '\0'; i++)
    {
        if(insert_last(&apc->op1head, &apc->op1tail, op1[i] == '-' ? '-' : op1[i] - '0') == e_failure)
            goto failure;
    }

    for(i = 0; op2[i] != '\0'; i++)
    {
        if(insert_last(&apc->op2head, &apc->op2tail, op2[i] == '-' ? '-' : op2[i] - '0') == e_failure)
            goto failure;
    }

    if(normalize_operand(apc, &apc->op1head, &apc->op1tail) == e_failure)
        goto failure;

    if(normalize_operand(apc, &apc->op2head, &apc->op2tail) == e_failure)
        goto failure;

    return e_success;

failure:
    free_list(&apc->op1head, &apc->op1tail);
    free_list(&apc->op2head, &apc->op2tail);

    return e_failure;
}
