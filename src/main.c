#include "truth_table.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_formula(FILE *file)
{
    size_t capacity = 256;
    size_t length = 0;
    char *text = malloc(capacity);
    if (!text) {
        return NULL;
    }

    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (length == capacity - 1) {
            if (capacity > SIZE_MAX / 2) {
                free(text);
                return NULL;
            }
            capacity *= 2;
            char *buffer = realloc(text, capacity);
            if (!buffer) {
                free(text);
                return NULL;
            }
            text = buffer;
        }
        text[length++] = (char)ch;
    }
    if (ferror(file)) {
        free(text);
        return NULL;
    }
    text[length] = '\0';
    return text;
}

static void print_truth_table(const TruthTable *table)
{
    if (table->variable_count == 0) {
        printf("F\n-\n%d\n", table->values[0]);
        return;
    }

    for (size_t col = 0; col < table->variable_count; ++col) {
        printf("%c ", table->variables[col]);
    }
    puts("| F");
    for (size_t col = 0; col < table->variable_count; ++col) {
        printf("--");
    }
    puts("+--");

    for (size_t row = 0; row < table->row_count; ++row) {
        for (size_t col = 0; col < table->variable_count; ++col) {
            printf("%d ", variable_value(table, row, col));
        }
        printf("| %d\n", table->values[row]);
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <файл с формулой>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    char *text = read_formula(file);
    fclose(file);
    if (!text) {
        fprintf(stderr, "Не удалось прочитать формулу.\n");
        return EXIT_FAILURE;
    }

    // В начале файла может быть метка UTF-8 (BOM).
    const char *formula = strncmp(text, "\xEF\xBB\xBF", 3) == 0 ? text + 3 : text;
    TruthTable table;
    TableStatus status = build_truth_table(formula, &table);
    free(text);
    if (status != TABLE_OK) {
        fprintf(stderr, "%s\n", status == OUT_OF_MEMORY
                ? "Недостаточно памяти." : "Пустая или некорректная формула.");
        return EXIT_FAILURE;
    }

    print_truth_table(&table);
    free_truth_table(&table);
    if (fflush(stdout) == EOF || ferror(stdout)) {
        fprintf(stderr, "Ошибка вывода таблицы.\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
