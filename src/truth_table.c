#include "truth_table.h"

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    OPERAND, OPEN_PAREN, NEGATION,
    EQUIVALENCE, IMPLICATION, COIMPLICATION, OR, NOR, XOR, AND, NAND,
    OPERATION_COUNT
} Operation;

typedef struct {
    Operation operation;
    char operand;
} Token;

static const struct {
    const char *symbol;
    int priority;
    bool right_associative;
} operators[OPERATION_COUNT] = {
    [OPEN_PAREN]    = {"(",   0, false},
    [EQUIVALENCE]   = {"=",   1, false},
    [IMPLICATION]   = {"->",  2, true},
    [COIMPLICATION] = {"!->", 2, true},
    [OR]            = {"|",   3, false},
    [NOR]           = {"!|",  3, false},
    [XOR]           = {"^",   4, false},
    [AND]           = {"&",   5, false},
    [NAND]          = {"!&",  5, false},
    [NEGATION]      = {"!",   6, true}
};

static Operation read_binary_operator(const char **text)
{
    for (Operation op = EQUIVALENCE; op < OPERATION_COUNT; ++op) {
        size_t length = strlen(operators[op].symbol);
        if (strncmp(*text, operators[op].symbol, length) == 0) {
            *text += length;
            return op;
        }
    }
    return OPERATION_COUNT;
}

static bool should_pop(Operation top, Operation current)
{
    if (operators[top].priority == operators[current].priority) {
        return !operators[current].right_associative;
    }
    return operators[top].priority > operators[current].priority;
}

// Переводим формулу в обратную польскую запись один раз для всех наборов.
static size_t to_postfix(const char *text, Token *output, Operation *stack)
{
    size_t length = 0;
    size_t top = 0;
    bool need_operand = true;

    while (*text) {
        int ch = tolower((unsigned char)*text);
        if (isspace(ch)) {
            ++text;
        } else if (need_operand) {
            if (ch == '(' || ch == '!') {
                stack[top++] = ch == '(' ? OPEN_PAREN : NEGATION;
            } else if ((ch >= 'a' && ch <= 'z') || ch == '0' || ch == '1') {
                output[length++] = (Token){OPERAND, (char)ch};
                need_operand = false;
            } else {
                return 0;
            }
            ++text;
        } else if (ch == ')') {
            while (top > 0 && stack[top - 1] != OPEN_PAREN) {
                output[length++] = (Token){stack[--top], 0};
            }
            if (top == 0) {
                return 0;
            }
            --top;
            ++text;
        } else {
            Operation op = read_binary_operator(&text);
            if (op == OPERATION_COUNT) {
                return 0;
            }
            while (top > 0 && should_pop(stack[top - 1], op)) {
                output[length++] = (Token){stack[--top], 0};
            }
            stack[top++] = op;
            need_operand = true;
        }
    }

    if (need_operand) {
        return 0;
    }
    while (top > 0) {
        Operation op = stack[--top];
        if (op == OPEN_PAREN) {
            return 0;
        }
        output[length++] = (Token){op, 0};
    }
    return length;
}

static bool apply_binary(Operation op, bool left, bool right)
{
    switch (op) {
        case EQUIVALENCE:   return left == right;
        case IMPLICATION:   return !left || right;
        case COIMPLICATION: return left && !right;
        case OR:            return left || right;
        case NOR:           return !(left || right);
        case XOR:           return left != right;
        case AND:           return left && right;
        case NAND:          return !(left && right);
        default:            return false;
    }
}

static bool evaluate(const Token *postfix, size_t length, const bool *variables,
                     bool *stack)
{
    size_t top = 0;
    for (size_t i = 0; i < length; ++i) {
        Operation op = postfix[i].operation;
        if (op == OPERAND) {
            char ch = postfix[i].operand;
            if (ch == '0' || ch == '1') {
                stack[top++] = ch == '1';
            } else {
                stack[top++] = variables[ch - 'a'];
            }
        } else if (op == NEGATION) {
            stack[top - 1] = !stack[top - 1];
        } else {
            bool right = stack[--top];
            stack[top - 1] = apply_binary(op, stack[top - 1], right);
        }
    }
    return stack[0];
}

bool variable_value(const TruthTable *table, size_t row, size_t column)
{
    // Первая переменная соответствует старшему биту номера строки.
    return (row >> (table->variable_count - 1 - column)) & 1;
}

static void collect_variables(const Token *postfix, size_t length, TruthTable *table)
{
    bool used[MAX_VARIABLES] = {false};
    for (size_t i = 0; i < length; ++i) {
        char ch = postfix[i].operand;
        if (ch >= 'a' && ch <= 'z') {
            used[ch - 'a'] = true;
        }
    }
    for (size_t i = 0; i < MAX_VARIABLES; ++i) {
        if (used[i]) {
            table->variables[table->variable_count++] = (char)('a' + i);
        }
    }
}

TableStatus build_truth_table(const char *formula, TruthTable *table)
{
    *table = (TruthTable){0};
    size_t size = strlen(formula);
    if (size == 0) {
        return INVALID_FORMULA;
    }
    if (size > SIZE_MAX / sizeof(Token)) {
        return OUT_OF_MEMORY;
    }

    Token *postfix = malloc(size * sizeof(*postfix));
    Operation *operator_stack = malloc(size * sizeof(*operator_stack));
    if (!postfix || !operator_stack) {
        free(postfix);
        free(operator_stack);
        return OUT_OF_MEMORY;
    }
    size_t length = to_postfix(formula, postfix, operator_stack);
    free(operator_stack);
    if (length == 0) {
        free(postfix);
        return INVALID_FORMULA;
    }

    collect_variables(postfix, length, table);
    table->row_count = (size_t)1 << table->variable_count;
    table->values = malloc(table->row_count * sizeof(*table->values));
    bool *stack = malloc(length * sizeof(*stack));
    if (!table->values || !stack) {
        free(postfix);
        free(stack);
        free_truth_table(table);
        return OUT_OF_MEMORY;
    }

    bool variables[MAX_VARIABLES] = {false};
    for (size_t row = 0; row < table->row_count; ++row) {
        for (size_t col = 0; col < table->variable_count; ++col) {
            variables[table->variables[col] - 'a'] = variable_value(table, row, col);
        }
        table->values[row] = evaluate(postfix, length, variables, stack);
    }
    free(stack);
    free(postfix);
    return TABLE_OK;
}

void free_truth_table(TruthTable *table)
{
    free(table->values);
    *table = (TruthTable){0};
}
