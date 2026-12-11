#include "proclaunch.h"
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>

int pl_start(const char *const argv[], pl_process *proc) {
    size_t len = 0;
    for (int i = 0; argv[i]; i++) len += strlen(argv[i]) + 3;
    char *cmd = malloc(len);
    if (!cmd) return -1;
    cmd[0] = '\0';
    for (int i = 0; argv[i]; i++) {
        if (i > 0) strcat(cmd, " ");
        strcat(cmd, "\"");
        strcat(cmd, argv[i]);
        strcat(cmd, "\"");
    }
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        free(cmd);
        return -1;
    }
    free(cmd);
    CloseHandle(pi.hThread);
    proc->handle = (intptr_t)pi.hProcess;
    proc->pid = (long)pi.dwProcessId;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code) {
    HANDLE h = (HANDLE)proc->handle;
    if (WaitForSingleObject(h, INFINITE) != WAIT_OBJECT_0) return -1;
    DWORD code;
    if (!GetExitCodeProcess(h, &code)) return -1;
    *exit_code = (int)code;
    CloseHandle(h);
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code) {
    HANDLE h = (HANDLE)proc->handle;
    DWORD res = WaitForSingleObject(h, 0);
    if (res == WAIT_TIMEOUT) return 0;
    if (res != WAIT_OBJECT_0) return -1;
    DWORD code;
    if (!GetExitCodeProcess(h, &code)) return -1;
    *exit_code = (int)code;
    CloseHandle(h);
    return 1;
}

#else
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

int pl_start(const char *const argv[], pl_process *proc) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    proc->pid = pid;
    proc->handle = 0;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code) {
    int status;
    pid_t res;
    do { res = waitpid(proc->pid, &status, 0); } while (res == -1 && errno == EINTR);
    if (res == -1) return -1;
    if (WIFEXITED(status)) *exit_code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status)) *exit_code = 128 + WTERMSIG(status);
    else *exit_code = -1;
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code) {
    int status;
    pid_t res = waitpid(proc->pid, &status, WNOHANG);
    if (res == -1) return -1;
    if (res == 0) return 0;
    if (WIFEXITED(status)) *exit_code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status)) *exit_code = 128 + WTERMSIG(status);
    else *exit_code = -1;
    return 1;
}
#endif
