#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>

#include "Semaphore.h"

int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        printf("Nie przekazano nazwy semafora\n");
        sem.post();
        return 1;
    }

    // Otwarcie semafora przekazanego przez krolowa
    semaphore sem(argv[1]);

    // Wykonywanie zadania
    sleep(5);

    // Zwolnienie miejsca dla kolejnej mrowki
    sem.post();

    return 0;
}