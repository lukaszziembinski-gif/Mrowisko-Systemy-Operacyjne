#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <signal.h>

#include <iostream>

#include "Semaphore.h"

static volatile bool endOfLife = false;

void sygnal(int sig)
{
    if (sig == SIGTERM)
    {
        endOfLife = true;
    }
}

int main(int argc, char *argv[])
{
    pid_t pid = getpid();
    std::cout << pid << ":Proces wystartowal" << std::endl;
    if (argc != 4)
    {
        std::cout << pid << ":Zla ilosc argumentow" << std::endl;
        return 1;
    }
    if (signal(SIGTERM, sygnal) == SIG_ERR)
    {
        std::cout << pid << ":Polecenie signal(SIGTERM, sygnal) zwrocilo blad" << std::endl;
        return 1;
    }
    semaphore spichlerz(argv[1]);
    int i, sleepTime;
    try
    {
        i = std::stoi(argv[2]);
        sleepTime = std::stoi(argv[3]);
    }
    catch (const std::exception &e)
    {
        std::cout << pid << ":Blad konwersji: " << e.what() << std::endl;
        return 1;
    }

    for (; i >= 0; i--)
    {
        std::cout << pid << ":Proces wchodzi do spichlerza" << std::endl;
        spichlerz.wait();
        unsigned int remaining = sleep(sleepTime);
        while (remaining > 0)
        {
            remaining = sleep(remaining);
        }
        spichlerz.post();
        std::cout << pid << ":Proces wyszedl z spichlerza" << std::endl;
        if (endOfLife)
        {
            break;
        }
    }
    std::cout << pid << ":Koniec procesu" << std::endl;
    return 0;
}