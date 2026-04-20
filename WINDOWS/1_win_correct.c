#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define QUEUE_SIZE  8
#define NB_WRITERS  3
#define NB_READERS  3
#define ITEMS_EACH  5

typedef struct {
    int                data[QUEUE_SIZE];
    int                head;
    int                tail;
    int                count;

    CRITICAL_SECTION   cs; 
    CONDITION_VARIABLE non_vide; 
    CONDITION_VARIABLE non_pleine;
} Queue;

void queue_init(Queue *q) {
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
    InitializeCriticalSection(&q->cs);
    InitializeConditionVariable(&q->non_vide);
    InitializeConditionVariable(&q->non_pleine);
}

void queue_destroy(Queue *q) {
    DeleteCriticalSection(&q->cs);
}

void enqueue(Queue *q, int value) {
    EnterCriticalSection(&q->cs);

    
    while (q->count == QUEUE_SIZE)
        SleepConditionVariableCS(&q->non_pleine, &q->cs, INFINITE);

    q->data[q->tail] = value;
    q->tail = (q->tail + 1) % QUEUE_SIZE;
    q->count++;
    printf("[WRITER] Enqueued %d  (count=%d)\n", value, q->count);

    WakeConditionVariable(&q->non_vide); 
    LeaveCriticalSection(&q->cs);
}

int dequeue(Queue *q) {
    EnterCriticalSection(&q->cs);

    while (q->count == 0)
        SleepConditionVariableCS(&q->non_vide, &q->cs, INFINITE);

    int value = q->data[q->head];
    q->head = (q->head + 1) % QUEUE_SIZE;
    q->count--;
    printf("[READER] Dequeued %d  (count=%d)\n", value, q->count);

    WakeConditionVariable(&q->non_pleine); 
    LeaveCriticalSection(&q->cs);
    return value;
}

typedef struct { Queue *q; int id; } ThreadArg;

DWORD WINAPI writer(LPVOID arg) {
    ThreadArg *a = (ThreadArg *)arg;
    for (int i = 0; i < ITEMS_EACH; i++) {
        enqueue(a->q, a->id * 100 + i);
        Sleep(100); /* millisecondes sur Windows */
    }
    printf("[WRITER %d] terminé\n", a->id);
    return 0;
}

DWORD WINAPI reader(LPVOID arg) {
    ThreadArg *a = (ThreadArg *)arg;
    int per_reader = (NB_WRITERS * ITEMS_EACH) / NB_READERS;
    for (int i = 0; i < per_reader; i++) {
        dequeue(a->q);
        Sleep(150);
    }
    printf("[READER %d] terminé\n", a->id);
    return 0;
}

int main(void) {
    printf("=== [WINDOWS] Version 1 : Queue correcte ===\n\n");

    Queue q;
    queue_init(&q);

    HANDLE   whandles[NB_WRITERS], rhandles[NB_READERS];
    ThreadArg wargs[NB_WRITERS],   rargs[NB_READERS];

    for (int i = 0; i < NB_WRITERS; i++) {
        wargs[i].q  = &q;
        wargs[i].id = i + 1;
        whandles[i] = CreateThread(NULL, 0, writer, &wargs[i], 0, NULL);
    }
    for (int i = 0; i < NB_READERS; i++) {
        rargs[i].q  = &q;
        rargs[i].id = i + 1;
        rhandles[i] = CreateThread(NULL, 0, reader, &rargs[i], 0, NULL);
    }

    WaitForMultipleObjects(NB_WRITERS, whandles, TRUE, INFINITE);
    WaitForMultipleObjects(NB_READERS, rhandles, TRUE, INFINITE);

    for (int i = 0; i < NB_WRITERS; i++) CloseHandle(whandles[i]);
    for (int i = 0; i < NB_READERS; i++) CloseHandle(rhandles[i]);

    queue_destroy(&q);
    printf("\n[MAIN] Tout s'est passé correctement.\n");
    return 0;
}
