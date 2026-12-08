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
#include <unordered_set>
#include <exception>

#define MAX_MROWKI 10
#define SEM_NAME "/mrowki"
#define TINK 5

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
            continue;
        case SIGTERM:
        case SIGINT:
            return 2;
        case SIGCHLD:
        {
            pid_t resolut;
            while ((resolut = waitpid(-1, NULL, WNOHANG)) != 0)
            {
                if (resolut > 0)
                {
                    childList.erase(resolut);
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

            execl("./mrowka", "mrowka", static_cast<char *>(nullptr));
            perror("execv");
            return 1;
        }

        else if (pid < 0)
        {
            perror("fork");
            break;
        }
        childList.insert(pid);
    }

    shoutdown(childList);
    return 0;
}