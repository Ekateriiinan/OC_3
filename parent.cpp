#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <signal.h>
#endif

#include "common.h"

int main() {
    std::cout << PROMPT_FILENAME;
    std::string filename;
    std::getline(std::cin, filename);

#ifdef _WIN32
    HANDLE memory_handle = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        MEMORY_SIZE,
        SHARED_MEMORY_NAME
    );
    if (memory_handle == NULL) {
        std::cerr << "Родительский процесс: Не удалось создать общую память (" << GetLastError() << ")" << std::endl;
        return 1;
    }

    char* shared_memory = (char*)MapViewOfFile(memory_handle, FILE_MAP_ALL_ACCESS, 0, 0, MEMORY_SIZE);
    if (shared_memory == NULL) {
        std::cerr << "Родительский процесс: Не удалось отобразить память (" << GetLastError() << ")" << std::endl;
        CloseHandle(memory_handle);
        return 1;
    }

    HANDLE semaphore_handle = CreateSemaphoreA(NULL, 1, 1, SEMAPHORE_NAME);
    if (semaphore_handle == NULL) {
        std::cerr << "Родительский процесс: Не удалось создать семафор (" << GetLastError() << ")" << std::endl;
        UnmapViewOfFile(shared_memory);
        CloseHandle(memory_handle);
        return 1;
    }

#else
    int memory_file = shm_open(SHARED_MEMORY_NAME, O_CREAT | O_RDWR, 0666);
    if (memory_file == -1) {
        perror("Родительский процесс: shm_open");
        return 1;
    }

    if (ftruncate(memory_file, MEMORY_SIZE) == -1) {
        perror("Родительский процесс: ftruncate");
        close(memory_file);
        shm_unlink(SHARED_MEMORY_NAME);
        return 1;
    }

    char* shared_memory = (char*)mmap(0, MEMORY_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, memory_file, 0);
    if (shared_memory == MAP_FAILED) {
        perror("Родительский процесс: mmap");
        close(memory_file);
        shm_unlink(SHARED_MEMORY_NAME);
        return 1;
    }

    sem_t* semaphore = sem_open(SEMAPHORE_NAME, O_CREAT, 0666, 1);
    if (semaphore == SEM_FAILED) {
        perror("Родительский процесс: sem_open");
        munmap(shared_memory, MEMORY_SIZE);
        close(memory_file);
        shm_unlink(SHARED_MEMORY_NAME);
        return 1;
    }
#endif

#ifdef _WIN32
    HANDLE output_file = CreateFileA(
        filename.c_str(),
        FILE_APPEND_DATA,
        FILE_SHARE_READ,
        NULL,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (output_file == INVALID_HANDLE_VALUE) {
        std::cerr << ERROR_FILE_OPEN << std::endl;
        UnmapViewOfFile(shared_memory);
        CloseHandle(memory_handle);
        CloseHandle(semaphore_handle);
        return 1;
    }
#else
    FILE* output_file = fopen(filename.c_str(), "a");
    if (output_file == NULL) {
        std::cerr << ERROR_FILE_OPEN << std::endl;
        munmap(shared_memory, MEMORY_SIZE);
        close(memory_file);
        shm_unlink(SHARED_MEMORY_NAME);
        sem_close(semaphore);
        sem_unlink(SEMAPHORE_NAME);
        return 1;
    }
#endif

#ifdef _WIN32
    STARTUPINFO startup_info;
    PROCESS_INFORMATION process_info;
    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    ZeroMemory(&process_info, sizeof(process_info));

    if (!CreateProcessA(NULL, (LPSTR)"child.exe", NULL, NULL, FALSE, 0, NULL, NULL, &startup_info, &process_info)) {
        std::cerr << "Ошибка CreateProcess: " << GetLastError() << std::endl;
        UnmapViewOfFile(shared_memory);
        CloseHandle(memory_handle);
        CloseHandle(semaphore_handle);
        CloseHandle(output_file);
        return 1;
    }
#else
    pid_t child_pid = fork();
    if (child_pid < 0) {
        perror("Родительский процесс: fork");
        munmap(shared_memory, MEMORY_SIZE);
        close(memory_file);
        shm_unlink(SHARED_MEMORY_NAME);
        sem_close(semaphore);
        sem_unlink(SEMAPHORE_NAME);
        fclose(output_file);
        return 1;
    }

    if (child_pid == 0) {
        execl("./child", "./child", NULL);
        perror("Родительский процесс: execl");
        exit(1);
    }
#endif

    while (true) {
        std::cout << PROMPT_STRING;
        std::string user_input;
        std::getline(std::cin, user_input);

        if (user_input.empty()) {
            break;
        }

#ifdef _WIN32
        WaitForSingleObject(semaphore_handle, INFINITE);
#else
        sem_wait(semaphore);
#endif

        strncpy(shared_memory, user_input.c_str(), MEMORY_SIZE - 1);
        shared_memory[MEMORY_SIZE - 1] = '\0';

#ifdef _WIN32
        ReleaseSemaphore(semaphore_handle, 1, NULL);
#else
        sem_post(semaphore);
#endif

#ifdef _WIN32
        WaitForSingleObject(semaphore_handle, INFINITE);
#else
        sem_wait(semaphore);
#endif

        std::string result_string(shared_memory);

#ifdef _WIN32
        DWORD bytes_written;
        WriteFile(output_file, result_string.c_str(), result_string.length(), &bytes_written, NULL);
#else
        fwrite(result_string.c_str(), 1, result_string.length(), output_file);
        fflush(output_file);
#endif

#ifdef _WIN32
        ReleaseSemaphore(semaphore_handle, 1, NULL);
#else
        sem_post(semaphore);
#endif
    }

#ifdef _WIN32
    WaitForSingleObject(semaphore_handle, INFINITE);
#else
    sem_wait(semaphore);
#endif

    shared_memory[0] = '\0';

#ifdef _WIN32
    ReleaseSemaphore(semaphore_handle, 1, NULL);
#else
    sem_post(semaphore);
#endif

#ifdef _WIN32
    WaitForSingleObject(process_info.hProcess, INFINITE);
    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);
    CloseHandle(output_file);
#else
    wait(NULL);
    fclose(output_file);
#endif

#ifdef _WIN32
    UnmapViewOfFile(shared_memory);
    CloseHandle(memory_handle);
    CloseHandle(semaphore_handle);
#else
    munmap(shared_memory, MEMORY_SIZE);
    close(memory_file);
    shm_unlink(SHARED_MEMORY_NAME);
    sem_close(semaphore);
    sem_unlink(SEMAPHORE_NAME);
#endif

    return 0;
}