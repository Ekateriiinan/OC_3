#ifndef COMMON_H
#define COMMON_H

#include <string>

const std::string ERROR_NOT_UPPERCASE = "Ошибка: строка не начинается с заглавной буквы\n";
const std::string PROMPT_FILENAME = "Введите имя файла: ";
const std::string PROMPT_STRING = "Введите строку: ";
const std::string ERROR_FILE_OPEN = "Ошибка открытия файла\n";
const std::string ERROR_SHARED_MEMORY = "Ошибка создания общей памяти\n";
const std::string ERROR_SEMAPHORE = "Ошибка создания семафора\n";

const int MEMORY_SIZE = 4096;
const int MAX_STRING_SIZE = 256;

#ifdef _WIN32
const char* SHARED_MEMORY_NAME = "Local\\MySharedMemory";
const char* SEMAPHORE_NAME = "Local\\MySemaphore";
#else
const char* SHARED_MEMORY_NAME = "/my_shared_memory";
const char* SEMAPHORE_NAME = "/my_semaphore";
#endif

bool checkFirstLetterUppercase(const std::string &text);

#endif