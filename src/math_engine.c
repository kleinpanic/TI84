#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <ctype.h>
#include "math_engine.h"

int use_degrees = 1;


#define STACK_MAX 100      // Max depth of the value/operator/function stacks
#define FUNC_NAME_MAX 10   // Max length of a function name, including the NUL

// Helper function to determine operator precedence.
// 'n' is unary negation (the TI-84 (-) key): it binds tighter than * and /
// but looser than ^, so neg2^2 = -4 like on the calculator.
int precedence(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    if (op == 'n') return 3;
    if (op == '^') return 4;
    return 0;
}

// Helper function to apply an operation
double apply_operation(double a, double b, char op) {
    switch (op) {
        case '+': return add(a, b);
        case '-': return subtract(a, b);
        case '*': return multiply(a, b);
        case '/': return divide(a, b);
        case '^': return pow(a, b);
        default: return 0.0;
    }
}

// Handle the negation case
double negate(double value) {
    return -value;
}

// Convert degrees to radians if necessary
double convert_to_radians(double value) {
    if (use_degrees) {
        return value * M_PI / 180.0;  // Convert degrees to radians
    }
    return value;  // If radians, return as is
}

// Helper function to handle math functions
double evaluate_function(const char* func, double value) {
    if (strcmp(func, "log") == 0) {
        return log10(value);  // Logarithm base 10
    } else if (strcmp(func, "ln") == 0) {
        return log(value);    // Natural logarithm
    } else if (strcmp(func, "sin") == 0) {
        value = convert_to_radians(value);  // Convert to radians if necessary
        return sin(value);    // Sine
    } else if (strcmp(func, "cos") == 0) {
        value = convert_to_radians(value);  // Convert to radians if necessary
        return cos(value);    // Cosine
    } else if (strcmp(func, "tan") == 0) {
        value = convert_to_radians(value);  // Convert to radians if necessary
        return tan(value);    // Tangent
    }
    return 0.0;
}

// Evaluator state: a value stack, an operator stack, and a stack of function
// names. paren_func[k] says which function (index into func_stack) owns the
// '(' at ops[k], or -1 for a plain parenthesis.
typedef struct {
    double values[STACK_MAX];
    int value_top;
    char ops[STACK_MAX];
    int paren_func[STACK_MAX];
    int op_top;
    char func_stack[STACK_MAX][FUNC_NAME_MAX];
    int func_top;
} eval_state;

// Pop the top operator and apply it. Returns 0 on a malformed expression.
static int reduce_top(eval_state* st) {
    if (st->op_top < 0) return 0;
    char op = st->ops[st->op_top];
    if (op == '(') return 0;
    if (op == 'n') {
        if (st->value_top < 0) return 0;
        st->op_top--;
        st->values[st->value_top] = negate(st->values[st->value_top]);
        printf("Applied negation: %.2f\n", st->values[st->value_top]);
        return 1;
    }
    if (st->value_top < 1) return 0;
    st->op_top--;
    double val2 = st->values[st->value_top--];
    double val1 = st->values[st->value_top--];
    double result = apply_operation(val1, val2, op);
    st->values[++st->value_top] = result;
    printf("Applied operation %c: %.2f %c %.2f = %.2f\n", op, val1, op, val2, result);
    return 1;
}

// Pop a '(' and, if a function owns it, apply that function to the top value.
static int close_paren(eval_state* st) {
    int owner = st->paren_func[st->op_top];
    st->op_top--;  // Pop the opening parenthesis
    printf("Popped open parenthesis\n");
    if (owner >= 0) {
        if (st->value_top < 0 || owner != st->func_top) return 0;
        double result = evaluate_function(st->func_stack[st->func_top--], st->values[st->value_top]);
        st->values[st->value_top] = result;
        printf("Applied function result: %.2f\n", result);
    }
    return 1;
}

// Push a binary operator after resolving operators of higher or equal precedence
static int push_binary(eval_state* st, char op) {
    while (st->op_top >= 0 && st->ops[st->op_top] != '(' &&
           precedence(st->ops[st->op_top]) >= precedence(op)) {
        if (!reduce_top(st)) return 0;
    }
    if (st->op_top + 1 >= STACK_MAX) return 0;
    st->ops[++st->op_top] = op;
    st->paren_func[st->op_top] = -1;
    printf("Pushed operator to stack: %c\n", op);
    return 1;
}

// Evaluate an expression as typed on the calculator screen, e.g.
// "2+3*4", "sin(30)", "neg5^2", "2(3+4)". Closing parentheses may be left
// off at the end, as on a TI-84. Returns NAN for a malformed expression.
double evaluate_expression(const char* expression) {
    eval_state st;
    st.value_top = -1;
    st.op_top = -1;
    st.func_top = -1;
    int len = strlen(expression);
    int prev_is_value = 0;        // Last token ended a value (number or ')')
    int pending_func = -1;        // A function name is waiting for its '('

    printf("Evaluating expression: %s\n", expression);  // Log the full expression

    for (int i = 0; i < len; i++) {
        char c = expression[i];
        // Skip spaces
        if (c == ' ') continue;

        int is_number = isdigit((unsigned char)c) ||
                        (c == '.' && i + 1 < len && isdigit((unsigned char)expression[i + 1]));
        int is_neg = (strncmp(&expression[i], "neg", 3) == 0 || c == '~');
        int starts_value = is_number || c == '(' || is_neg || isalpha((unsigned char)c);

        // A function name must be followed directly by its '('
        if (pending_func >= 0 && c != '(') return NAN;

        // Implicit multiplication, e.g. "2sin(30)", "2(3)", "(1)(2)"
        if (prev_is_value && starts_value) {
            printf("Inserted implicit multiplication\n");
            if (!push_binary(&st, '*')) return NAN;
            prev_is_value = 0;
        }

        // Current character is a number, parse the full number
        if (is_number) {
            double val = 0;
            while (i < len && isdigit((unsigned char)expression[i])) {
                val = (val * 10) + (expression[i] - '0');
                i++;
            }
            if (i < len && expression[i] == '.') {
                i++;
                double decimal_place = 0.1;
                while (i < len && isdigit((unsigned char)expression[i])) {
                    val += (expression[i] - '0') * decimal_place;
                    decimal_place *= 0.1;
                    i++;
                }
            }
            i--;
            if (st.value_top + 1 >= STACK_MAX) return NAN;
            st.values[++st.value_top] = val;
            printf("Pushed number to stack: %.2f\n", val);  // Log the number
            prev_is_value = 1;
        }
        // Handle negation "neg" (the (-) key), also written as "~"
        else if (is_neg) {
            i += (c == '~') ? 0 : 2;  // Skip past "neg" if found
            if (st.op_top + 1 >= STACK_MAX) return NAN;
            st.ops[++st.op_top] = 'n';  // Unary: pushed without reducing
            st.paren_func[st.op_top] = -1;
            printf("Pushed negation\n");
        }
        // Handle functions like "sin", "log", etc.
        else if (isalpha((unsigned char)c)) {
            char func[FUNC_NAME_MAX] = {0};
            int j = 0;
            while (i < len && isalpha((unsigned char)expression[i])) {
                if (j >= FUNC_NAME_MAX - 1) return NAN;  // Name too long
                func[j++] = expression[i++];
            }
            i--;  // Reevaluate the parenthesis after the function
            if (st.func_top + 1 >= STACK_MAX) return NAN;
            strcpy(st.func_stack[++st.func_top], func);  // Push function to stack
            pending_func = st.func_top;
            printf("Pushed function to stack: %s\n", func);  // Log the function
        }
        // Current character is an opening parenthesis
        else if (c == '(') {
            if (st.op_top + 1 >= STACK_MAX) return NAN;
            st.ops[++st.op_top] = '(';
            st.paren_func[st.op_top] = pending_func;
            pending_func = -1;
            printf("Pushed open parenthesis to stack\n");  // Log the parenthesis
        }
        // Current character is a closing parenthesis, resolve parenthesis content
        else if (c == ')') {
            while (st.op_top >= 0 && st.ops[st.op_top] != '(') {
                if (!reduce_top(&st)) return NAN;
            }
            if (st.op_top < 0) return NAN;  // Unmatched ')'
            if (!close_paren(&st)) return NAN;
            prev_is_value = 1;
        }
        // Current character is an operator
        else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^') {
            if (!prev_is_value) return NAN;  // Operator with no left operand
            if (!push_binary(&st, c)) return NAN;
            prev_is_value = 0;
        }
        else {
            return NAN;  // Unknown character
        }
    }

    if (pending_func >= 0) return NAN;

    // Apply remaining operators, closing any parentheses left open
    while (st.op_top >= 0) {
        if (st.ops[st.op_top] == '(') {
            if (!close_paren(&st)) return NAN;
        } else if (!reduce_top(&st)) {
            return NAN;
        }
    }

    // A well-formed expression leaves exactly one value
    if (st.value_top != 0) return NAN;

    printf("Final result: %.2f\n", st.values[0]);  // Log the final result
    return st.values[0];
}

// Basic arithmetic functions
double add(double a, double b) {
    return a + b;
}

double subtract(double a, double b) {
    return a - b;
}

double multiply(double a, double b) {
    return a * b;
}

double divide(double a, double b) {
    if (b == 0) {
        printf("Error: Division by zero\n");
        return 0;
    }
    return a / b;
}
