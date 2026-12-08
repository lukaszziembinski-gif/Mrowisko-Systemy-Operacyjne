#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>

#include "Semaphore.h"
#include <iostream>
#include <csignal>

#define MAX_MROWKI 10
#define SEM_NAME "/mrowki"
#define TINK 5

static int aktualnaLiczbaMrowek = 0;
static int nowaMaksymalnaLiczbaMrowek = MAX_MROWKI;
static bool koniecProgramu = false;

extern "C"
{

    void sygnal(int sig)
    {
        if (sig == SIGUSR1)
        {
            nowaMaksymalnaLiczbaMrowek += 2;
            return;
        }
        if (sig == SIGTERM || sig == SIGINT)
        {
            koniecProgramu = true;
            return;
        }
        if (sig == SIGCHLD)
        {
            int status;
            pid_t resolut;
            while ((resolut = waitpid(-1, &status, WNOHANG)) != 0)
            {
                if (resolut > 0)
                {
                    aktualnaLiczbaMrowek--;
                    continue;
                }
                if (resolut == -1)
                {
                    perror("waitpid failure");
                    break;
                }
            }
        }
    }
}

int main()
{
    // Automatyczne usuwanie procesow zombie
    if (signal(SIGCHLD, sygnal))
    {
        perror("signal");
        return 1;
    }
    if (signal(SIGUSR1, sygnal))
    {
        perror("signal");
        return 1;
    }
    if (signal(SIGTERM, sygnal))
    {
        perror("signal");
        return 1;
    }
    if (signal(SIGINT, sygnal))
    {
        perror("signal");
        return 1;
    }

    for (; !koniecProgramu;)
    {

        if (aktualnaLiczbaMrowek == nowaMaksymalnaLiczbaMrowek)
        {
            sleep(TINK);
            continue;
        }

        pid_t pid = fork();
        if (pid == 0)
        {

            // Uruchomienie programu mrowki
            execl("./mrowka", "mrowka", static_cast<char *>(nullptr));
            // Obsluga bledu execv
            perror("execv");
            return 1;
        }

        else if (pid < 0)
        {
            // Obsluga bledu fork
            perror("fork");
            break;
        }
        aktualnaLiczbaMrowek++;
    }

    // Usuniecie semafora
    return 1;
}