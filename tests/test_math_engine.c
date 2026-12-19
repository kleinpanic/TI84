/* Headless checks for evaluate_expression(). Results go to stderr;
 * the engine's own trace log goes to stdout. */
#include <math.h>
#include <stdio.h>
#include "math_engine.h"

static int failures = 0;

static void expect(const char *expr, double want) {
    double got = evaluate_expression(expr);
    int ok = isnan(want) ? isnan(got) : fabs(got - want) < 1e-9;
    fprintf(stderr, "%s %-16s => %g (want %g)\n", ok ? "ok  " : "FAIL", expr, got, want);
    if (!ok) failures++;
}

int main(void) {
    /* arithmetic and precedence */
    expect("2+3*4", 14);
    expect("(2+3)*4", 20);
    expect("10/4", 2.5);
    expect("2^3^2", 64);          /* TI-84 evaluates ^ left to right */
    expect("1.5+.5", 2);
    expect("8/2*4", 16);

    /* (-) negation, as the keypad inserts it */
    expect("neg5+2", -3);
    expect("neg2^2", -4);
    expect("2^neg1", 0.5);
    expect("neg(2+3)", -5);
    expect("3*neg2", -6);

    /* functions (degree mode is the default) */
    expect("sin(30)", 0.5);
    expect("cos(60)+sin(30)", 1);
    expect("sin((1+2)*10)", 0.5);
    expect("log(1000)", 3);
    expect("ln(1)", 0);
    expect("tan(45", 1);          /* closing paren may be left off */

    /* implicit multiplication */
    expect("2sin(30)", 1);
    expect("8/2sin(30)", 2);
    expect("2(3+4)", 14);
    expect("(1+1)(2+2)", 8);

    /* malformed input gives NaN instead of reading past the stacks */
    expect("", NAN);
    expect("5+", NAN);
    expect("*5", NAN);
    expect("(1+2))", NAN);
    expect("sin30", NAN);
    expect("abcdefghijklmnop(1)", NAN);
    expect("1,2", NAN);

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    fprintf(stderr, "all tests passed\n");
    return 0;
}
