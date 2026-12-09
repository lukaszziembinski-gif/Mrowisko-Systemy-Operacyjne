#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <signal.h>

#include "Semaphore.h"

static bool endOfLife = false;

void sygnal(int sig)
{
    if (sig == SIGTERM)
    {
        endOfLife = true;
    }
}

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Expected a semaphore name\n");
        return 1;
    }

    semaphore spichlerz(argv[1]);
    int i, sleepTime;

    try
    {
        i = std::stoi(argv[2]);
        sleepTime = std::stoi(argv[3]);
    }
    catch (const std::exception &)
    {
        return 1;
    }

    for (; i >= 0; i--)
    {

        spichlerz.wait();
        sleep(sleepTime);
        spichlerz.post();
        if (endOfLife)
        {
            break;
        }
    }
    return 0;
}