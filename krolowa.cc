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
#include <cstring>
#include <exception>
#include <string>
#include <system_error>
#include <unordered_set>

#include "Semaphore.h"

#define MAX_MROWKI 100
#define SEM_NAME "/mrowki"
#define SPICH_POJ 2
#define TINK 0
#define MAX_ITER 10
#define MAX_T_PRACY 2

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
            std::cout << "krolowa:Proces " << resoult << " zakonczyl sie po smierci krolowej" << std::endl;
            continue;
        }
        if (resoult == -1)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "Nie udalo sie zwolnic wszystkich procesow");
        }
    }
    std::cout << "krolowa:Wszystkie procesy zostaly zakonczone" << std::endl;
}

int main()
{
    std::unordered_set<pid_t> childList;
    std::size_t nowaMaksymalnaLiczbaMrowek = MAX_MROWKI;

    sigset_t old_mask;
    sigset_t set;
    if (sigemptyset(&set) == -1)
    {
        std::cout << "krolowa:Polecenie sigemptyset() zwrocilo blad" << std::endl;
        return 1;
    }
    if (sigaddset(&set, SIGINT) == -1)
    {
        std::cout << "krolowa:Polecenie sigaddset(SIGINT) zwrocilo blad" << std::endl;
        return 1;
    }
    if (sigaddset(&set, SIGTERM) == -1)
    {
        std::cout << "krolowa:Polecenie sigaddset(SIGTERM) zwrocilo blad" << std::endl;
        return 1;
    }
    if (sigaddset(&set, SIGCHLD) == -1)
    {
        std::cout << "krolowa:Polecenie sigaddset(SIGCHLD) zwrocilo blad" << std::endl;
        return 1;
    }
    if (sigaddset(&set, SIGUSR1) == -1)
    {
        std::cout << "krolowa:Polecenie sigaddset(SIGUSR1) zwrocilo blad" << std::endl;
        return 1;
    }
    if (sigprocmask(SIG_BLOCK, &set, &old_mask) == -1)
    {
        std::cout << "krolowa:Polecenie sigprocmask(SIG_BLOCK) zwrocilo blad" << std::endl;
        return 1;
    }

    semaphore sem(SEM_NAME, O_CREAT | O_EXCL, 0600, SPICH_POJ);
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
            shoutdown(childList);
            std::cout << "krolowa:Koniec procesu" << std::endl;
            return 0;
        case SIGCHLD:
        {
            pid_t resolut;
            while ((resolut = waitpid(-1, NULL, WNOHANG)) != 0)
            {
                if (resolut > 0)
                {
                    childList.erase(resolut);
                    std::cout << "krolowa:Proces " << resolut << " zakonczyl sie" << std::endl;
                    continue;
                }
                if (resolut == -1)
                {
                    break;
                }
            }
            continue;
        }
        case -1:
        {
            const int error = errno;
            if (error == EAGAIN)
            {
                break;
            }
            if (error == EINTR)
            {
                continue;
            }

            std::cout << "krolowa:Polecenie sigtimedwait() zwrocilo blad: "
                      << std::strerror(error) << std::endl;
            break;
        }
        };

        if (childList.size() == nowaMaksymalnaLiczbaMrowek)
        {
            std::cout << "krolowa:Osiagnieto pelne mrowisko: " << childList.size() << std::endl;
            continue;
        }

        pid_t pid = fork();
        if (pid == 0)
        {
            if (setpgid(0, 0) == -1)
            {
                std::cout << "krolowa:Polecenie setpgid(0,0) zwrocilo blad" << std::endl;
                _exit(1);
            }
            if (sigprocmask(SIG_SETMASK, &old_mask, nullptr) == -1)
            {
                std::cout << "krolowa:Polecenie sigprocmask(SIG_SETMASK) zwrocilo blad" << std::endl;
                _exit(1);
            }

            char worker[] = "mrowka";
            char semaphore_name[] = SEM_NAME;

            srand(time(NULL));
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
        std::cout << "krolowa:Proces " << pid << " zostal utowrzony" << std::endl;
        childList.insert(pid);
    }

    shoutdown(childList);
    std::cout << "krolowa:Koniec procesu" << std::endl;
    return 0;
}
