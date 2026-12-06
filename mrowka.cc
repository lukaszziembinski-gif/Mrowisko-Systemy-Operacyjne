#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>



int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        printf("Nie przekazano nazwy semafora\n");
        return 1;
    }

    // Otwarcie semafora przekazanego przez krolowa
    sem_t *sem = sem_open(argv[1], 0);

    if (sem == SEM_FAILED)
    {
        perror("sem_open");
        return 1;
    }

    // Wykonywanie zadania
    sleep(5);

    // Zwolnienie miejsca dla kolejnej mrowki
    if (sem_post(sem) == -1)
    {
        perror("sem_post");
        sem_close(sem);
        return 1;
    }

    sem_close(sem);

    return 0;
}