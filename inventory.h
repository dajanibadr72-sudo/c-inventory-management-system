#ifndef INVENTORY_H
#define INVENTORY_H

#define PARTNO_LEN     16   /* room for a part number, including the '\0' */
#define NAME_LEN       32   /* room for a part name, including the '\0' */
#define START_CAPACITY 4    /* parts allocated at first; doubled when full */

/* One line of the inventory file. */
typedef struct {
    char   part_no[PARTNO_LEN];
    char   name[NAME_LEN];
    int    qty;
    double unit_cost;
} Part;

/* The whole inventory: a heap array of parts and its sizes. */
typedef struct {
    Part *parts;      /* array from malloc/realloc, or NULL when nothing is allocated */
    int   count;      /* parts in use */
    int   capacity;   /* parts the array has room for */
} Inventory;

/* Read the inventory file into inv. Allocates room for START_CAPACITY parts,
   then doubles the capacity with realloc each time the array is full.
   Skips a malformed line with a warning on stderr that gives its line number.
   Returns 1 on success, 0 if the file cannot be opened, or -1 if memory runs out.
   On 0 or -1, inv holds no memory: parts is NULL, count and capacity are 0. */
int load_inventory(const char *filename, Inventory *inv);

/* Free the parts array and set parts to NULL and count and capacity to 0.
   Safe to call on an inventory that holds no memory. */
void free_inventory(Inventory *inv);

/* Write every part to the file, one per line, in the same format
   load_inventory reads. Returns 1 on success, 0 if the file cannot be
   opened for writing. */
int save_inventory(const char *filename, const Inventory *inv);

/* Print one part on a single line. p must not be NULL. */
void print_part(const Part *p);

/* Print every part, one per line, in file order. */
void print_inventory(const Inventory *inv);

/* Return a pointer to the part whose part_no matches, or NULL if none does.
   The pointer points into inv->parts, so a change through it changes the array. */
Part *find_part(Inventory *inv, const char *part_no);

/* Add amount to the part's quantity. Returns 1 on success, or 0 and leaves
   the part unchanged if amount is not positive. p must not be NULL. */
int restock_part(Part *p, int amount);

/* Print every part whose quantity is below limit.
   Returns the number of parts printed. */
int print_low_stock(const Inventory *inv, int limit);

/* Return the total value of the inventory: the sum of qty * unit_cost. */
double inventory_value(const Inventory *inv);

#endif
