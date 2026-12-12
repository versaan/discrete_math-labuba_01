#ifndef TRUTH_TABLE_H
#define TRUTH_TABLE_H

#include <stdbool.h>
#include <stddef.h>

enum { MAX_VARIABLES = 26 };

typedef struct {
    char variables[MAX_VARIABLES + 1];
    size_t variable_count;
    size_t row_count;
    bool *values;
} TruthTable;

typedef enum {
    TABLE_OK,
    INVALID_FORMULA,
    OUT_OF_MEMORY
} TableStatus;

TableStatus build_truth_table(const char *formula, TruthTable *table);
bool variable_value(const TruthTable *table, size_t row, size_t column);
void free_truth_table(TruthTable *table);

#endif
