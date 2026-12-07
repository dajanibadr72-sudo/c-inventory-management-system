#include "inventory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <math.h>
#include <ctype.h>

/* reads a line and checks all 4 fields */
static int read_part(char *line, Part *p)
{
    char qty[64], cost[64], *end;
    long number;
    int used = 0;
    if (sscanf(line, "%15[^,],%31[^,],%63[^,],%63[^,\r\n]%n",
               p->part_no, p->name, qty, cost, &used) != 4)
        return 0;
    if (line[used] != '\0' && line[used] != '\n' && line[used] != '\r')
        return 0;
    errno = 0;
    number = strtol(qty, &end, 10);
    if (end == qty || *end != '\0' || errno || number < 0 || number > INT_MAX)
        return 0;
    p->qty = (int)number;
    errno = 0;
    p->unit_cost = strtod(cost, &end);
    if (end == cost || *end != '\0' || errno || !isfinite(p->unit_cost) || p->unit_cost < 0)
        return 0;
    return 1;
}

/* loads parts from the csv file */
int load_inventory(const char *filename, Inventory *inv)
{
    FILE *file;
    char line[256];
    int line_no = 0;
    Part p;
    inv->parts = NULL;
    inv->count = 0;
    inv->capacity = 0;
    file = fopen(filename, "r");
    if (file == NULL)
        return 0;
    inv->parts = malloc(START_CAPACITY * sizeof *inv->parts);
    if (inv->parts == NULL) {
        fclose(file);
        return -1;
    }
    inv->capacity = START_CAPACITY;
    while (fgets(line, sizeof line, file) != NULL) {
        line_no++;
        if (strchr(line, '\n') == NULL && !feof(file)) {
            int ch = fgetc(file);
            if (ch != EOF && ch != '\n') {
                while (ch != EOF && ch != '\n')
                    ch = fgetc(file);
                fprintf(stderr, "warning: skipping line %d\n", line_no);
                continue;
            }
        }
        if (!read_part(line, &p)) {
            fprintf(stderr, "warning: skipping line %d\n", line_no);
            continue;
        }
        if (inv->count == inv->capacity) {
            int new_cap;
            Part *bigger;
            if (inv->capacity > INT_MAX / 2) {
                free_inventory(inv);
                fclose(file);
                return -1;
            }
            new_cap = inv->capacity * 2;
            /* keep old pointer in case realloc fails */
            bigger = realloc(inv->parts, new_cap * sizeof *bigger);
            if (bigger == NULL) {
                free_inventory(inv);
                fclose(file);
                return -1;
            }
            inv->parts = bigger;
            inv->capacity = new_cap;
        }
        inv->parts[inv->count] = p;
        inv->count++;
    }
    if (ferror(file)) {
        free_inventory(inv);
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
}

/* frees the array and resets the inventory */
void free_inventory(Inventory *inv)
{
    free(inv->parts);
    inv->parts = NULL;
    inv->count = 0;
    inv->capacity = 0;
}

/* saves all parts back to the csv file */
int save_inventory(const char *filename, const Inventory *inv)
{
    FILE *file = fopen(filename, "w");
    int i, success = 1;
    if (file == NULL)
        return 0;
    for (i = 0; i < inv->count; i++) {
        const Part *p = &inv->parts[i];
        /* keep enough digits so the cost stays the same */
        if (fprintf(file, "%s,%s,%d,%.17g\n", p->part_no, p->name,
                    p->qty, p->unit_cost) < 0)
            success = 0;
    }
    if (fclose(file) != 0)
        success = 0;
    return success;
}

/* prints one part */
void print_part(const Part *p)
{
    printf("%-15s %-31s qty %5d @ $%.2f\n", p->part_no, p->name, p->qty, p->unit_cost);
}

/* prints all parts in file order */
void print_inventory(const Inventory *inv)
{
    int i;
    if (inv->count == 0)
        printf("No parts in inventory.\n");
    for (i = 0; i < inv->count; i++)
        print_part(&inv->parts[i]);
}

/* finds the part and returns its pointer */
Part *find_part(Inventory *inv, const char *part_no)
{
    int i;
    for (i = 0; i < inv->count; i++) {
        if (strcmp(inv->parts[i].part_no, part_no) == 0)
            return &inv->parts[i];
    }
    return NULL;
}

/* adds to the qty if amount is positive */
int restock_part(Part *p, int amount)
{
    if (amount <= 0 || p->qty > INT_MAX - amount)
        return 0;
    p->qty += amount;
    return 1;
}

/* prints parts below the limit */
int print_low_stock(const Inventory *inv, int limit)
{
    int i, printed = 0;
    for (i = 0; i < inv->count; i++) {
        if (inv->parts[i].qty < limit) {
            print_part(&inv->parts[i]);
            printed++;
        }
    }
    return printed;
}

/* adds up the total inventory value */
double inventory_value(const Inventory *inv)
{
    int i;
    double total = 0;
    for (i = 0; i < inv->count; i++)
        total += inv->parts[i].qty * inv->parts[i].unit_cost;
    return total;
}
