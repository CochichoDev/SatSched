#include <stdio.h>
#include <stdint.h>

int main(void) {
    for ( uint64_t i = 0; ; i++ ) {
        printf("Test1: %lu\n", i);
    }

    return 0;
}   
