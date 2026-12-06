#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>

#include "Semaphore.h"
#include <iostream>

#define MAX_MROWKI 3
#define SEM_NAME "/mrowki"

int main()
{

    // Automatyczne usuwanie procesow zombie
    if (signal(SIGCHLD, SIG_IGN) == SIG_ERR)
    {
        perror("signal");
        return 1;
    }
    semaphore sem(SEM_NAME, O_CREAT | O_EXCL, 0600, MAX_MROWKI);

    // okres legowy co jakis interval,
    // obsluga zwiekszenia mrowiska
    // obsluga zakonczenia dzialania SIGTERM/SIGINT
    for (;;)
    {
        // Oczekiwanie na wolne miejsce w mrowisku
        sem.wait();

        pid_t pid = fork();

        if (pid == 0)
        {
            // Argumenty przekazywane do mrowki
            char worker[] = "mrowka";
            char semaphore_name[] = SEM_NAME;
            char *args[] = {worker, semaphore_name};

            // Uruchomienie programu mrowki
            execv("./mrowka", args);

            // Obsluga bledu execv
            perror("execv");
            sem.post();
            return 1;
        }

        else if (pid < 0)
        {
            // Obsluga bledu fork
            perror("fork");
            sem.post();
            break;
        }
    }

    // Usuniecie semafora
    sem.remove();
    return 1;
}