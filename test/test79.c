#include <stddef.h>

int *global_pointer = NULL;
int *global_array[1] = { NULL };
int null_integer = NULL;
size_t null_size = NULL;

int main() {
    int *pointer;

    if (sizeof(size_t) == sizeof(void *)) { print 1; }
    if (sizeof(ptrdiff_t) == sizeof(void *)) { print 2; }

    pointer = NULL;
    if (pointer == NULL) { print 3; }
    if (NULL == pointer) { print 4; }
    if (!NULL) { print 5; }

    print null_integer;
    print (int)null_size;

    switch (NULL) {
        case 0: { print 6; break; }
        default: { print 7; }
    }

    if (global_pointer == NULL) { print 8; }
    if (global_array[0] == NULL) { print 9; }

    return(0);
}
