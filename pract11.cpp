// pract11.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <windows.h>
using namespace std;

#define MAX_LOGS 1000
#define MAX_TEXT 128

struct LogRecord {
    DWORD threadId;
    int priority;
    DWORD tick;
    char message[MAX_TEXT];
};

struct LogBuffer {
    LogRecord records[MAX_LOGS];
    LONG index;
};

LogBuffer logBuffer;
CRITICAL_SECTION crit_sect;
bool stopThread = false;

DWORD WINAPI WriterThread(LPVOID param) {
    int* priorityPtr = (int*)param;
    int priority = *priorityPtr;

    while (!stopThread) {
        LogRecord record;
        record.threadId = GetCurrentThreadId();
        record.priority = priority;
        record.tick = GetTickCount();
        sprintf_s(record.message, "Поток ", record.threadId);
        EnterCriticalSection(&crit_sect);
        if (logBuffer.index < MAX_LOGS) {
            logBuffer.records[logBuffer.index] = record;
            logBuffer.index++;
            if (logBuffer.index >= MAX_LOGS) {
                stopThread = true;
            }
        }

        LeaveCriticalSection(&crit_sect);
        Sleep(10 + (rand() % 91));
    }
    return 0;
}

DWORD WINAPI ReaderThread(LPVOID) {
    while (!stopThread) {
        EnterCriticalSection(&crit_sect);
        int start = logBuffer.index - 5;
        if (start < 0) start = 0;
        cout << "\nЧитатель" << endl;

        for (int i = start; i < logBuffer.index; i++) {
            cout << "Запись №" << i << ", Поток: " << logBuffer.records[i].threadId << ", Приоритет: " << logBuffer.records[i].priority << endl;
        }

        LeaveCriticalSection(&crit_sect);
        Sleep(100);
    }
    return 0;
}

int main() {
    setlocale(0, "rus");
    srand(GetTickCount());
    InitializeCriticalSection(&crit_sect);
    logBuffer.index = 0;
    HANDLE threads[4];

    int priorities[3] = {
        THREAD_PRIORITY_HIGHEST,
        THREAD_PRIORITY_NORMAL,
        THREAD_PRIORITY_BELOW_NORMAL
    };

    for (int i = 0; i < 3; i++) {
        int* priorityPtr = new int;
        *priorityPtr = priorities[i];
        threads[i] = CreateThread(NULL, 0, WriterThread, priorityPtr, 0, NULL);
        SetThreadPriority(threads[i], priorities[i]);
    }

    threads[3] = CreateThread(NULL, 0, ReaderThread, NULL, 0, NULL);
    SetThreadPriority(threads[3], THREAD_PRIORITY_LOWEST);

    Sleep(100);
    WaitForMultipleObjects(4, threads, TRUE, INFINITE);

    for (int i = 0; i < 4; i++) {
        CloseHandle(threads[i]);
    }

    DeleteCriticalSection(&crit_sect);
    return 0;
}
