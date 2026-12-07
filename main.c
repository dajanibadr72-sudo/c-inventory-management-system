#include "inventory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

/* checks if the argument is a valid whole number */
static int get_number(const char *text, int *number)
{
    char *end;
    long value;
    errno = 0;
    value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno || value < INT_MIN || value > INT_MAX)
        return 0;
    *number = (int)value;
    return 1;
}

/* checks arguments and runs the command */
int main(int argc, char *argv[])
{
    Inventory inv;
    const char *command;
    Part *p;
    int number = 0, loaded, old_qty, status = 0;
    if (argc < 2) {
        fprintf(stderr, "error: usage: ./inventory FILE [COMMAND]\n");
        return 1;
    }
    command = argc == 2 ? "list" : argv[2];
    if (strcmp(command, "list") == 0 || strcmp(command, "value") == 0) {
        if (argc > 3) {
            fprintf(stderr, "error: wrong number of arguments\n");
            return 1;
        }
    } else if (strcmp(command, "find") == 0) {
        if (argc != 4) {
            fprintf(stderr, "error: find needs a part number\n");
            return 1;
        }
    } else if (strcmp(command, "restock") == 0) {
        if (argc != 5 || !get_number(argv[4], &number)) {
            fprintf(stderr, "error: restock needs a part number and whole quantity\n");
            return 1;
        }
        if (number <= 0) {
            fprintf(stderr, "error: restock amount must be positive\n");
            return 1;
        }
    } else if (strcmp(command, "lowstock") == 0) {
        if (argc != 4 || !get_number(argv[3], &number) || number < 0) {
            fprintf(stderr, "error: invalid limit\n");
            return 1;
        }
    } else {
        fprintf(stderr, "error: unknown command %s\n", command);
        return 1;
    }
    loaded = load_inventory(argv[1], &inv);
    if (loaded == 0) {
        fprintf(stderr, "error: cannot open %s\n", argv[1]);
        return 1;
    }
    if (loaded == -1) {
        fprintf(stderr, "error: out of memory\n");
        return 1;
    }
    if (strcmp(command, "list") == 0) {
        print_inventory(&inv);
    } else if (strcmp(command, "find") == 0) {
        p = find_part(&inv, argv[3]);
        if (p == NULL)
            printf("No part %s.\n", argv[3]);
        else
            print_part(p);
    } else if (strcmp(command, "restock") == 0) {
        p = find_part(&inv, argv[3]);
        if (p == NULL) {
            fprintf(stderr, "error: no part %s\n", argv[3]);
            status = 1;
        } else {
            old_qty = p->qty;
            if (!restock_part(p, number)) {
                fprintf(stderr, "error: invalid restock amount\n");
                status = 1;
            } else if (!save_inventory(argv[1], &inv)) {
                fprintf(stderr, "error: cannot save %s\n", argv[1]);
                status = 1;
            } else {
                printf("Restocked %s: %d -> %d. Saved %s.\n", p->part_no, old_qty, p->qty, argv[1]);
            }
        }
    } else if (strcmp(command, "lowstock") == 0) {
        if (print_low_stock(&inv, number) == 0)
            printf("No parts below %d.\n", number);
    } else {
        printf("%d parts, total value $%.2f\n", inv.count, inventory_value(&inv));
    }
    /* free the inventory even if the command failed */
    free_inventory(&inv);
    return status;
}
