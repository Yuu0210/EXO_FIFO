#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define QUEUE_SIZE  8
#define NB_WRITERS  3
#define NB_READERS  3
#define ITEMS_EACH  5

typedef struct {
    int             data[QUEUE_SIZE];
    int             head;
    int             tail;
    int             count;
    pthread_mutex_t mutex;
    pthread_cond_t  non_vide;
    pthread_cond_t  non_pleine;
} Queue;

void queue_init(Queue *q) {
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
    pthread_mutex_init(&q->mutex,      NULL);
    pthread_cond_init (&q->non_vide,   NULL);
    pthread_cond_init (&q->non_pleine, NULL);
}

void queue_destroy(Queue *q) {
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy (&q->non_vide);
    pthread_cond_destroy (&q->non_pleine);
}

void enqueue(Queue *q, int value) {
    pthread_mutex_lock(&q->mutex);
    while (q->count == QUEUE_SIZE)
        pthread_cond_wait(&q->non_pleine, &q->mutex);

    q->data[q->tail] = value;
    q->tail = (q->tail + 1) % QUEUE_SIZE;
    q->count++;
    printf("[WRITER] Enqueued %d  (count=%d)\n", value, q->count);

    pthread_cond_signal(&q->non_vide);
    pthread_mutex_unlock(&q->mutex);
}

int dequeue(Queue *q) {
    pthread_mutex_lock(&q->mutex);
    while (q->count == 0)
        pthread_cond_wait(&q->non_vide, &q->mutex);

    int value = q->data[q->head];
    q->head = (q->head + 1) % QUEUE_SIZE;
    q->count--;
    printf("[READER] Dequeued %d  (count=%d)\n", value, q->count);

    pthread_cond_signal(&q->non_pleine);
    pthread_mutex_unlock(&q->mutex);
    return value;
}

typedef struct { Queue *q; int id; } ThreadArg;

void *writer(void *arg) {
    ThreadArg *a = arg;
    for (int i = 0; i < ITEMS_EACH; i++) {
        enqueue(a->q, a->id * 100 + i);
        usleep(100000);
    }
    printf("[WRITER %d] terminé\n", a->id);
    return NULL;
}

void *reader(void *arg) {
    ThreadArg *a = arg;
    int per_reader = (NB_WRITERS * ITEMS_EACH) / NB_READERS;
    for (int i = 0; i < per_reader; i++) {
        dequeue(a->q);
        usleep(150000);
    }
    printf("[READER %d] terminé\n", a->id);
    return NULL;
}

int main(void) {
    printf("=== [LINUX] Version 1 : Queue correcte ===\n\n");

    Queue q;
    queue_init(&q);

    pthread_t writers[NB_WRITERS], readers[NB_READERS];
    ThreadArg wargs[NB_WRITERS],   rargs[NB_READERS];

    for (int i = 0; i < NB_WRITERS; i++) {
        wargs[i] = (ThreadArg){ &q, i+1 };
        pthread_create(&writers[i], NULL, writer, &wargs[i]);
    }
    for (int i = 0; i < NB_READERS; i++) {
        rargs[i] = (ThreadArg){ &q, i+1 };
        pthread_create(&readers[i], NULL, reader, &rargs[i]);
    }

    for (int i = 0; i < NB_WRITERS; i++) pthread_join(writers[i], NULL);
    for (int i = 0; i < NB_READERS; i++) pthread_join(readers[i], NULL);

    queue_destroy(&q);
    printf("\n[MAIN] Tout s'est passé correctement.\n");
    return 0;
}
