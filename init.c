#include <errno.h> // perror
#include <stdlib.h> // EXIT_SUCCESS, EXIT_FAILURE
#include <stdio.h> // fprintf
#include <unistd.h> // getpid, pause, fork, execv
#include <sys/mount.h> // mount
#include <sys/wait.h> // waitpid

void sigchld_handler(int signo)
{
    // kernel polls signals so a while loop
    // is needed to not miss any zombies
    // -1 means wait for children
    // NULL because I don't care about exit code
    // WNOHANG means exit immediatly if no child exited
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int launch_shell()
{
    const char *path_shell = "/bin/sh";

    // returns pid to parent
    // returns 0 to child
    // -1 on error, no child created
    pid_t pid = fork();

    if (pid == 0)
    {
        char *args[] = {
            path_shell,
            NULL
        };

        if (execv(args[0], args) == -1)
        {
            perror("execv failed");
        }
        // because execv replaces the program, anything after this shouldn't run
        // if it does, it means execv failed
        fprintf(stderr, "Roestinit: Error: launching shell failed: execv failed\n");
        return EXIT_FAILURE;

    } else if (pid == -1)
    {
        fprintf(stderr, "Roestinit: Error: launching shell failed: fork failed\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    // check if I'm PID 1
    if (getpid() != 1)
    {
        fprintf(stderr, "Roestinit must be run as PID 1\n");
        return EXIT_FAILURE;
    }

    // mount peusdo filesystems
    mount("proc", "/proc", "proc", 0, NULL);
    mount("sysfs", "/sys", "sysfs", 0, NULL);
    mount("devtmpfs", "/dev", "devtmpfs", 0, NULL);

    // sigchld handler
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);

    printf("Ello from Roestinit!\n");

    launch_shell();

    // never exit, else kernel will panic
    while (true) {pause();}

    return EXIT_SUCCESS;
}
