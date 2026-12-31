#include <errno.h> // perror
#include <fcntl.h> // open
#include <stdbool.h> // true
#include <stdio.h> // printf, fprintf
#include <sys/ioctl.h> // ioctl
#include <sys/mount.h> // mount
#include <sys/wait.h> // waitpid
#include <unistd.h> // getpid, pause, fork, execv, dup2, setsid, close

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

// new severity type
typedef enum {
    SEV_LOW,
    SEV_MEDIUM,
    SEV_HIGH
} sev_t;

// turn severity into string
const char *sev_str(sev_t sev) {
    switch (sev) {
        case SEV_LOW:    return "low";
        case SEV_MEDIUM: return "medium";
        case SEV_HIGH:   return "high";
        default:         return "unknown";
    }
}

void sigchld_handler(int signo)
{
    (void) signo;
    // kernel polls signals so a while loop
    // is needed to not miss any zombies
    // -1 means wait for children
    // NULL because I don't care about exit code
    // WNOHANG means exit immediatly if no child exited
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

// prints on error
int mount_h(const char *source, const char *target, const char *type, unsigned long flags, const void *data, const sev_t severity)
{
    if (mount(source, target, type, flags, data) != 0)
    {
        perror("mount");
        printf("Roestinit: Error: mounting %s failed, severity: %s\n", source, sev_str(severity));
        return -1;
    }
    return 0;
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
        if (setsid() == -1)
        {
            perror("setsid failed");
        }

        // open console with read/write permission
        // returns a file descriptor (fd) greater or equals 0,
        // else negative number means failure
        // fd references console
        int fd = open("/dev/console", O_RDWR);
        if (fd < 0)
        {
            perror("open /dev/console failed");

        } else {

            // attach fd (points to console) to current session from setsid
            if (ioctl(fd, TIOCSCTTY, 0) == -1)
            {
                perror("ioctl TIOCSCTTY failed");
            }

            // copy fd (points to console)
            // into STDIN_FILENO, STDOUT_FILENO and STDERR_FILENO
            dup2(fd, STDIN_FILENO);
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            // fd was a temporary reference,
            // close it as it's not needed anymore
            if (fd > STDERR_FILENO)
            {
                close(fd);
            }
        }

        char *args[] = {
            (char *)path_shell,
            NULL
        };

        if (execv(args[0], args) == -1)
        {
            perror("execv failed");
        }
        // because execv replaces the program, anything after this shouldn't run
        // if it does, it means execv failed
        fprintf(stderr, "Roestinit: Error: launching shell failed: execv failed\n");
        _exit(EXIT_FAILURE);

    } else if (pid == -1)
    {
        fprintf(stderr, "Roestinit: Error: launching shell failed: fork failed\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int main()
{
    // check if I'm PID 1
    if (getpid() != 1)
    {
        fprintf(stderr, "Roestinit must be run as PID 1\n");
        return EXIT_FAILURE;
    }

    // mount peusdo filesystems
    mount_h("devtmpfs", "/dev", "devtmpfs", 0, NULL, SEV_HIGH);
    mount_h("proc", "/proc", "proc", 0, NULL, SEV_HIGH);
    mount_h("sysfs", "/sys", "sysfs", 0, NULL, SEV_HIGH);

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
