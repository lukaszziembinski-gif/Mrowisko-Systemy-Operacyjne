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

#define MAX_MROWKI 10
#define SEM_NAME "spichlerz"
#define SPICH_CAP 2
#define TINK 1
#define MAX_ITER 10
#define MAX_T_WORK 2

void reapWorkers(std::unordered_set<int> &childList);
void shoutdown(std::unordered_set<pid_t> &childList);
pid_t startMrowka(const sigset_t &old_mask);

int main()
{
    std::unordered_set<pid_t> childList;
    std::size_t newMaxNumberOfMrowka = MAX_MROWKI;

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

    semaphore sem(SEM_NAME, O_CREAT | O_EXCL, 0600, SPICH_CAP);
    struct timespec timeout = {.tv_sec = TINK, .tv_nsec = 0};

    for (;;)
    {
        switch (sigtimedwait(&set, NULL, &timeout))
        {
        case SIGUSR1:
            newMaxNumberOfMrowka += 2;
            std::cout << "krolowa:Otrzymano sygnal SIGUSR1 Nowy limit mrowek" << newMaxNumberOfMrowka << std::endl;
            continue;
        case SIGTERM:
        case SIGINT:
            std::cout << "krolowa:Otrzymano sygnal SIGTERM/SIGINT" << std::endl;
            shoutdown(childList);
            std::cout << "krolowa:Koniec procesu" << std::endl;
            return 0;
        case SIGCHLD:
        {
            reapWorkers(childList);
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

        if (childList.size() == newMaxNumberOfMrowka)
        {
            std::cout << "krolowa:Osiagnieto limit mrowek: " << childList.size() << std::endl;
            continue;
        }

        pid_t pid = startMrowka(old_mask);

        if (pid < 0)
        {
            std::cout << "krolowa:Funkcja fork nie powiodla sie Kod bledu:" << pid;
            perror("fork");
            break;
        }
        std::cout << "krolowa:Proces " << pid << " zostal utworzony" << std::endl;
        childList.insert(pid);
    }

    shoutdown(childList);
    std::cout << "krolowa:Koniec procesu" << std::endl;
    return 0;
}

pid_t startMrowka(const sigset_t &old_mask)
{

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
        int timeOfWork = rand() % MAX_T_WORK;
        std::string iteration_arg = std::to_string(iteration);
        std::string work_time_arg = std::to_string(timeOfWork);

        char *args[] = {worker, semaphore_name, iteration_arg.data(), work_time_arg.data(), nullptr};

        execv("./mrowka", args);
        std::cout << "krolowa:Polecenie execv() zwrocilo blad" << std::endl;
        perror("execv");
    }
    return pid;
}

void reapWorkers(std::unordered_set<int> &childList)
{
    pid_t result;
    while ((result = waitpid(-1, NULL, WNOHANG)) != 0)
    {
        if (result > 0)
        {
            childList.erase(result);
            std::cout << "krolowa:Proces " << result << " zakonczyl sie" << std::endl;
            continue;
        }
        if (result == -1)
        {
            break;
        }
    }
}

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
        pid_t result = waitpid(-1, NULL, 0);

        if (result > 0)
        {
            childList.erase(result);
            std::cout << "krolowa:Proces " << result << " zakonczyl sie po smierci krolowej" << std::endl;
            continue;
        }
        if (result == -1)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "Nie udalo sie zwolnic wszystkich procesow");
        }
    }
    std::cout << "krolowa:Wszystkie procesy zostaly zakonczone" << std::endl;
}
