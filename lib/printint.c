#include <stdio.h>

/*
 * The functions the language can call. The compiler emits calls to them
 * for the print statements, and generated programs are linked with this
 * file.
 */
void printint(int x) {
    printf("%d\n", x);
}

/*
 * The print statement keeps the full 64-bit value it worked out, so it has
 * an internal entry point of its own rather than the int-valued function
 * programs may call.
 */
void __printvalue(long long x) {
    printf("%lld\n", x);
}

void printchar(int x) {
    putc((unsigned char)(x & 0xff), stdout);
}
