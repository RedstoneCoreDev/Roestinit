#include <stdlib.h> // EXIT_SUCCESS, EXIT_FAILURE
#include <stdio.h> // fprintf
#include <unistd.h> // getpid, pause

int main(int argc, char *argv[])
{
    // check if I'm PID 1
    if (getpid() != 1) {
        fprintf(stderr, "Roestinit must be run as PID 1\n");
        return EXIT_FAILURE;
    }

    printf("Ello from Roestinit!\n");

    while (true) {pause();}

    return EXIT_SUCCESS;
}
