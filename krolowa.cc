#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>

#include "Semaphore.h"
#include <iostream>
#include <csignal>

#define MAX_MROWKI 10
#define SEM_NAME "/mrowki"
#define TINK 5

static bool zwiekszenieLiczbyMrowek = 0;
static bool koniecProgramu = 0;

extern "C"
{

    void sygnal(int sig)
    {
        if (sig == SIGUSR1)
        {
            zwiekszenieLiczbyMrowek = 1;
            return;
        }
        if (sig == SIGTERM || sig == SIGINT)
        {
            koniecProgramu = 1;
        }
    }
}

int main()
{
    // Automatyczne usuwanie procesow zombie
    if (signal(SIGCHLD, SIG_IGN) == SIG_ERR)
    {
        perror("signal");
        return 1;
    }
    signal(SIGUSR1, sygnal);
    signal(SIGTERM, sygnal);
    signal(SIGINT, sygnal);

    semaphore sem(SEM_NAME, O_CREAT | O_EXCL, 0600, MAX_MROWKI);

    int aktualnaLiczbaMrowek = MAX_MROWKI;

    // okres legowy co jakis interval, zrobione
    // obsluga zwiekszenia mrowiska,zrobione
    // obsluga zakonczenia dzialania SIGTERM/SIGINT, zrobione

    for (;; sleep(TINK))
    {
        if (zwiekszenieLiczbyMrowek)
        {
            zwiekszenieLiczbyMrowek = 0;
            if (aktualnaLiczbaMrowek + 2 < MAX_MROWKI * 2)
            {
                sem.post();
                sem.post();
                aktualnaLiczbaMrowek += 2;
            }
        }
        if (koniecProgramu)
        {
            break;
        }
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