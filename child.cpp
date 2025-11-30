#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#endif

#include "common.h"

int main() {
#ifdef _WIN32
    HANDLE memory_handle = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, SHARED_MEMORY_NAME);
    if (memory_handle == NULL) {
        std::cerr << "Дочерний процесс: Не удалось открыть общую память (" << GetLastError() << ")" << std::endl;
        return 1;
    }

    char* shared_memory = (char*)MapViewOfFile(memory_handle, FILE_MAP_ALL_ACCESS, 0, 0, MEMORY_SIZE);
    if (shared_memory == NULL) {
        std::cerr << "Дочерний процесс: Не удалось отобразить память (" << GetLastError() << ")" << std::endl;
        CloseHandle(memory_handle);
        return 1;
    }

    HANDLE semaphore_handle = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, SEMAPHORE_NAME);
    if (semaphore_handle == NULL) {
        std::cerr << "Дочерний процесс: Не удалось открыть семафор (" << GetLastError() << ")" << std::endl;
        UnmapViewOfFile(shared_memory);
        CloseHandle(memory_handle);
        return 1;
    }

#else
    int memory_file = shm_open(SHARED_MEMORY_NAME, O_RDWR, 0666);
    if (memory_file == -1) {
        perror("Дочерний процесс: shm_open");
        return 1;
    }

    char* shared_memory = (char*)mmap(0, MEMORY_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, memory_file, 0);
    if (shared_memory == MAP_FAILED) {
        perror("Дочерний процесс: mmap");
        close(memory_file);
        return 1;
    }

    sem_t* semaphore = sem_open(SEMAPHORE_NAME, 0);
    if (semaphore == SEM_FAILED) {
        perror("Дочерний процесс: sem_open");
        munmap(shared_memory, MEMORY_SIZE);
        close(memory_file);
        return 1;
    }
#endif

    while (true) {
#ifdef _WIN32
        WaitForSingleObject(semaphore_handle, INFINITE);
#else
        sem_wait(semaphore);
#endif

        if (shared_memory[0] == '\0') {
            break;
        }

        std::string input_string(shared_memory);
        std::string output_string;

        if (checkFirstLetterUppercase(input_string)) {
            output_string = input_string + "\n";
        } else {
            output_string = ERROR_NOT_UPPERCASE;
        }

        strncpy(shared_memory, output_string.c_str(), MEMORY_SIZE - 1);
        shared_memory[MEMORY_SIZE - 1] = '\0';

#ifdef _WIN32
        ReleaseSemaphore(semaphore_handle, 1, NULL);
#else
        sem_post(semaphore);
#endif
    }

#ifdef _WIN32
    UnmapViewOfFile(shared_memory);
    CloseHandle(memory_handle);
    CloseHandle(semaphore_handle);
#else
    munmap(shared_memory, MEMORY_SIZE);
    close(memory_file);
    sem_close(semaphore);
#endif

    return 0;
}