#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define QUEUE_SIZE 8

typedef struct {
    int              data[QUEUE_SIZE];
    int              head;
    int              tail;
    int              count;
    CRITICAL_SECTION cs_a;
    CRITICAL_SECTION cs_b;
} Queue;

void queue_init(Queue *q) {
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
    InitializeCriticalSection(&q->cs_a);
    InitializeCriticalSection(&q->cs_b);
}

void enqueue(Queue *q, int value) {
    EnterCriticalSection(&q->cs_a);
    printf("[WRITER] cs_a acquis, attente de cs_b...\n");
    Sleep(10);
    EnterCriticalSection(&q->cs_b);

    if (q->count < QUEUE_SIZE) {
        q->data[q->tail] = value;
        q->tail = (q->tail + 1) % QUEUE_SIZE;
        q->count++;
        printf("[WRITER] Enqueued %d\n", value);
    }

    LeaveCriticalSection(&q->cs_b);
    LeaveCriticalSection(&q->cs_a);
}

int dequeue(Queue *q) {
    EnterCriticalSection(&q->cs_b);
    printf("[READER] cs_b acquis, attente de cs_a...\n");
    Sleep(10);
    EnterCriticalSection(&q->cs_a);

    int value = -1;
    if (q->count > 0) {
        value = q->data[q->head];
        q->head = (q->head + 1) % QUEUE_SIZE;
        q->count--;
        printf("[READER] Dequeued %d\n", value);
    }

    LeaveCriticalSection(&q->cs_a);
    LeaveCriticalSection(&q->cs_b);
    return value;
}

DWORD WINAPI writer(LPVOID arg) {
    Queue *q = (Queue *)arg;
    for (int i = 0; i < 10; i++) enqueue(q, i);
    return 0;
}

DWORD WINAPI reader(LPVOID arg) {
    Queue *q = (Queue *)arg;
    for (int i = 0; i < 10; i++) dequeue(q);
    return 0;
}

int main(void) {
    printf("=== [WINDOWS] Version 2 : Deadlock ===\n");
    printf("Writer : Enter(cs_a) puis Enter(cs_b)\n");
    printf("Reader : Enter(cs_b) puis Enter(cs_a)\n");
    printf("→ Le programme va se figer\n\n");

    Queue q;
    queue_init(&q);

    HANDLE w = CreateThread(NULL, 0, writer, &q, 0, NULL);
    HANDLE r = CreateThread(NULL, 0, reader, &q, 0, NULL);

    HANDLE handles[2] = { w, r };
    WaitForMultipleObjects(2, handles, TRUE, INFINITE);

    CloseHandle(w);
    CloseHandle(r);

    printf("[MAIN] (jamais atteint)\n");
    return 0;
}
