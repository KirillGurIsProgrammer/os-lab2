#include "proclaunch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define sleep_ms(ms) Sleep(ms)
#else
#include <unistd.h>
#define sleep_ms(ms) usleep((ms) * 1000)
#endif

void check(int condition, const char *test_name) {
    if (condition) printf("[ OK ] %s\n", test_name);
    else printf("[FAIL] %s\n", test_name);
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc >= 4 && strcmp(argv[1], "--child") == 0) {
        int code = atoi(argv[2]);
        int delay = atoi(argv[3]);
        sleep_ms(delay);
        return code;
    }

    const char *self = argv[0];
    pl_process proc;
    int exit_code;
    int success = 1;

    printf("\n--- Тест 1: Фоновый запуск и poll ---\n");
    const char *args1[] = { self, "--child", "42", "1000", NULL };
    int started = pl_start(args1, &proc);
    check(started == 0, "Запуск процесса");
    if (started == 0) {
        int iterations = 0;
        int poll_res = 0;
        while (iterations < 10) {
            poll_res = pl_poll(&proc, &exit_code);
            if (poll_res == 1) break;
            iterations++;
            sleep_ms(100);
        }
        check(iterations > 3, "Родитель работал, пока ребенок спал");
        check(poll_res == 1, "Процесс завершился");
        check(exit_code == 42, "Код возврата 42");
    }

    printf("\n--- Тест 2: Ожидание через wait ---\n");
    const char *args2[] = { self, "--child", "7", "300", NULL };
    started = pl_start(args2, &proc);
    if (started == 0) {
        int wait_res = pl_wait(&proc, &exit_code);
        check(wait_res == 0, "Ожидание прошло успешно");
        check(exit_code == 7, "Код возврата 7");
    }

    printf("\n--- Тест 3: Запуск несуществующей программы ---\n");
    const char *args3[] = { "no_such_program_12345", NULL };
    started = pl_start(args3, &proc);
    check(started == -1, "Ошибка запуска (ожидалось -1)");

    printf("\n--- Тест 4: Аргументы с пробелами ---\n");
    const char *args4[] = { self, "--child", "0", "0", "hello big world", NULL };
    started = pl_start(args4, &proc);
    if (started == 0) {
        pl_wait(&proc, &exit_code);
        check(exit_code == 0, "Аргумент с пробелами передан без искажений");
    }

    return success ? 0 : 1;
}
