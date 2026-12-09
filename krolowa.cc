#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <iostream>
#include <cstddef>
#include <string>
#include <system_error>
#include <unordered_set>

#include "Semaphore.h"

#define MAX_MROWKI 10
#define SEM_NAME "/mrowki"
#define SPICH_POJ 2
#define TINK 5
#define MAX_ITER 10
#define MAX_T_PRACY 5

void shoutdown(std::unordered_set<pid_t> &childList)
{
    for (auto it = childList.begin(); it != childList.end();)
    {
        if (kill(*it, SIGTERM) == -1)
        {
            perror("kill child");
            it = childList.erase(it);
        }
        else
        {
            it++;
        }
    }
    while (!childList.empty())
    {
        pid_t resoult = waitpid(-1, NULL, 0);

        if (resoult > 0)
        {
            childList.erase(resoult);
            continue;
        }
        if (resoult == -1)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "Nie udalo sie zwolnic wszystkich procesow");
        }
    }
}

int main()
{
    std::unordered_set<pid_t> childList;
    std::size_t nowaMaksymalnaLiczbaMrowek = MAX_MROWKI;

    semaphore sem("spichlerz", O_CREAT | O_EXCL, 0600, SPICH_POJ);

    sigset_t old_mask;
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGCHLD);
    sigaddset(&set, SIGUSR1);
    sigprocmask(SIG_BLOCK, &set, &old_mask);
    struct timespec timeout = {.tv_sec = TINK, .tv_nsec = 0};

    for (;;)
    {
        switch (sigtimedwait(&set, NULL, &timeout))
        {
        case SIGUSR1:
            nowaMaksymalnaLiczbaMrowek += 2;
            std::cout << "krolowa:Otrzymano sygnal SIGUSR1 oebcna liczba mrowek" << nowaMaksymalnaLiczbaMrowek << std::endl;
            continue;
        case SIGTERM:
        case SIGINT:
            std::cout << "krolowa:Otrzymano sygnal SIGTERM/SIGINT" << std::endl;
            return 2;
        case SIGCHLD:
        {
            pid_t resolut;
            while ((resolut = waitpid(-1, NULL, WNOHANG)) != 0)
            {
                if (resolut > 0)
                {
                    childList.erase(resolut);
                    std::cout << resolut << ":Proces zakonczyl sie" << std::endl;
                    continue;
                }
                if (resolut == -1)
                {
                    break;
                }
            }
            continue;
        }
        };

        if (childList.size() == nowaMaksymalnaLiczbaMrowek)
        {
            continue;
        }

        pid_t pid = fork();
        if (pid == 0)
        {
            if (sigprocmask(SIG_SETMASK, &old_mask, nullptr) == -1)
            {
                perror("sigprocmask");
                exit(1);
            }

            char worker[] = "mrowka";
            char semaphore_name[] = SEM_NAME;

            srand(time(0));
            int iteration = rand() % MAX_ITER;
            int timeOfWork = rand() % MAX_T_PRACY;
            std::string iteration_arg = std::to_string(iteration);
            std::string work_time_arg = std::to_string(timeOfWork);

            char *args[] = {worker, semaphore_name, iteration_arg.data(), work_time_arg.data(), nullptr};

            execv("./mrowka", args);
            std::cout << "krolowa:Polecenie execv() zwrocilo blad" << std::endl;
            perror("execv");
            return 1;
        }

        else if (pid < 0)
        {
            std::cout << "krolowa:Funkcja fork nie powiodla sie Kod bledu:" << pid;
            perror("fork");
            break;
        }
        std::cout << pid << ":Utworzono nowy proces" << std::endl;
        childList.insert(pid);
    }

    shoutdown(childList);
    return 0;
}