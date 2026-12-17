
#include <stdio.h>

#include "semantic.h"

int main() {

    /* Create our symbol table. */
    SymbolTable table;

    /* Initialize it. */
    symbol_table_init(&table);

    printf("===== SYMBOL TABLE TEST =====\n\n");

    /* Add three variables. */
    printf("Adding variables...\n");

    symbol_table_add(&table, "age", TOKEN_INT);

    symbol_table_add(&table, "salary", TOKEN_FLOAT);

    symbol_table_add(&table, "marks", TOKEN_INT);


    /* Display the number of stored variables. */
    printf("\nTotal variables: %d\n", table.count);


    /* Test variable lookup. */
    printf("\n===== LOOKUP TEST =====\n");

    int result1 = symbol_table_lookup(&table, "salary");

    int result2 = symbol_table_lookup(&table, "marks");

    int result3 = symbol_table_lookup(&table, "height");


    printf("salary position: %d\n", result1);

    printf("marks position: %d\n", result2);

    printf("height position: %d\n", result3);


    /* Test duplicate declaration. */
    printf("\n===== DUPLICATE TEST =====\n");

    symbol_table_add(&table, "age", TOKEN_INT);


    /* Display the final symbol table. */
    printf("\n===== FINAL SYMBOL TABLE =====\n");

    for (int i = 0; i < table.count; i++) {

        printf("%d. Name: %s | Type: %s\n",
               i,
               table.symbols[i].name,
               token_type_name(table.symbols[i].type));
    }

    return 0;
}
