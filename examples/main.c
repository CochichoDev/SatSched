#include <stdio.h>
#include <assert.h>
#include <unistd.h>

int main(int argc, char *argv[argc]) {
    assert( argc > 1 );

    while (1) {
        puts(argv[1]);
        sync();
        sleep(1);
    }
}
