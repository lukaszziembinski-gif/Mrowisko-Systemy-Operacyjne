#ifndef MROWISKO_SEMAPHOR_H
#define MROWISKO_SEMAPHOR_H

#include <cerrno>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <system_error>

#include <fcntl.h>
#include <semaphore.h>
#include <sys/types.h>

class semaphore
{
private:
    static sem_t *check_handle(sem_t *handle)
    {
        if (handle == SEM_FAILED)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "sem_open");
        }

        return handle;
    }

    std::string semName;
    bool remove;
    sem_t *handle;

public:
    explicit semaphore(const std::string &name)
        : semName(name), remove(false), handle(NULL)
    {
        handle = check_handle(sem_open(semName.c_str(), 0));
    }

    semaphore(const std::string &name, int flags, mode_t mode,
              unsigned int initial_count)
        : semName(name), remove(true), handle(NULL)
    {
        constexpr int allowed = O_CREAT | O_EXCL;

        if ((flags & O_CREAT) == 0 || (flags & ~allowed) != 0)
        {
            throw std::invalid_argument("Expected O_CREAT with optional O_EXCL");
        }

        handle = check_handle(sem_open(semName.c_str(), flags, mode, initial_count));
    }

    ~semaphore()
    {
        if (handle == NULL)
            return;
        if (sem_close(handle) == -1)
        {
            std::perror("sem_close");
        }
        handle = NULL;
        if (remove && sem_unlink(semName.c_str()) == -1)
        {
            std::perror("sem_unlink");
        }
    }

    semaphore(const semaphore &) = delete;
    semaphore &operator=(const semaphore &) = delete;

    void wait()
    {
        if (sem_wait(handle) == -1)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "sem_wait");
        }
    }

    void post()
    {
        if (sem_post(handle) == -1)
        {
            const int error = errno;
            throw std::system_error(error, std::system_category(), "sem_post");
        }
    }
};

#endif
