#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define QUEUE_SIZE 8

typedef struct {
    int             data[QUEUE_SIZE];
    int             head;
    int             tail;
    int             count;
    pthread_mutex_t mutex_a;
    pthread_mutex_t mutex_b;
} Queue;

void queue_init(Queue *q) {
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
    pthread_mutex_init(&q->mutex_a, NULL);
    pthread_mutex_init(&q->mutex_b, NULL);
}

/* Writer : lock A → lock B */
void enqueue(Queue *q, int value) {
    pthread_mutex_lock(&q->mutex_a);
    printf("[WRITER] A acquis, attente de B...\n");
    usleep(10000); /* Force le switch de thread */
    pthread_mutex_lock(&q->mutex_b); /* PEUT BLOQUER si reader tient B */

    if (q->count < QUEUE_SIZE) {
        q->data[q->tail] = value;
        q->tail = (q->tail + 1) % QUEUE_SIZE;
        q->count++;
        printf("[WRITER] Enqueued %d\n", value);
    }

    pthread_mutex_unlock(&q->mutex_b);
    pthread_mutex_unlock(&q->mutex_a);
}

int dequeue(Queue *q) {
    pthread_mutex_lock(&q->mutex_b);
    printf("[READER] B acquis, attente de A...\n");
    usleep(10000); /* Force le switch de thread */
    pthread_mutex_lock(&q->mutex_a); /* PEUT BLOQUER si writer tient A */

    int value = -1;
    if (q->count > 0) {
        value = q->data[q->head];
        q->head = (q->head + 1) % QUEUE_SIZE;
        q->count--;
        printf("[READER] Dequeued %d\n", value);
    }

    pthread_mutex_unlock(&q->mutex_a);
    pthread_mutex_unlock(&q->mutex_b);
    return value;
}

void *writer(void *arg) {
    Queue *q = arg;
    for (int i = 0; i < 10; i++) enqueue(q, i);
    return NULL;
}

void *reader(void *arg) {
    Queue *q = arg;
    for (int i = 0; i < 10; i++) dequeue(q);
    return NULL;
}

int main(void) {
    printf("=== [LINUX] Version 2 : Deadlock ===\n");
    printf("Writer : lock(A) puis lock(B)\n");
    printf("Reader : lock(B) puis lock(A)\n");
    printf("→ Le programme va se figer (Ctrl+C pour quitter)\n\n");

    Queue q;
    queue_init(&q);

    pthread_t w, r;
    pthread_create(&w, NULL, writer, &q);
    pthread_create(&r, NULL, reader, &q);

    pthread_join(w, NULL); /* Ne retourne jamais */
    pthread_join(r, NULL);

    printf("[MAIN] (jamais atteint)\n");
    return 0;
}
