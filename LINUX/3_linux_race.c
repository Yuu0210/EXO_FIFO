#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define TAILLE      1000000   /* 1 million de cases */
#define NB_WRITERS  2

/* Tableau partagé SANS protection */
int tableau[TAILLE];

void *writer(void *arg) {
    int id = *(int *)arg;
    printf("[WRITER %d] démarre\n", id);
    for (int i = 0; i < TAILLE; i++) {
        tableau[i]++;
    }
    printf("[WRITER %d] terminé\n", id);
    return NULL;
}

int main(void) {
    printf("============================================================\n");
    printf(" [LINUX] Version 3 : Race condition\n");
    printf(" %d writers incrementent %d cases en meme temps\n",
           NB_WRITERS, TAILLE);
    printf(" Valeur attendue par case : %d\n", NB_WRITERS);
    printf("============================================================\n\n");

    /* Initialise tout à 0 */
    for (int i = 0; i < TAILLE; i++) tableau[i] = 0;

    pthread_t threads[NB_WRITERS];
    int ids[NB_WRITERS];

    /* Lance les writers en même temps */
    for (int i = 0; i < NB_WRITERS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, writer, &ids[i]);
    }
    for (int i = 0; i < NB_WRITERS; i++) pthread_join(threads[i], NULL);

    /* ---- Analyse du résultat ---- */
    int cases_correctes = 0;
    int cases_perdues   = 0;

    for (int i = 0; i < TAILLE; i++) {
        if (tableau[i] == NB_WRITERS)
            cases_correctes++;
        else
            cases_perdues++;
    }

    printf("\n============================================================\n");
    printf(" BILAN FINAL\n");
    printf("------------------------------------------------------------\n");
    printf(" Cases correctes (valeur = %d) : %d\n", NB_WRITERS, cases_correctes);
    printf(" Cases corrompues (valeur < %d) : %d\n", NB_WRITERS, cases_perdues);
    printf(" Taux de corruption : %.2f%%\n",
           (double)cases_perdues / TAILLE * 100.0);

    if (cases_perdues > 0) {
        printf("\n [!!!] RACE CONDITION DETECTEE !\n");
        printf("       %d incrementation(s) perdue(s) sur %d.\n",
               cases_perdues, TAILLE * NB_WRITERS);
    } else {
        printf("\n [?] Aucune corruption detectee ce run.\n");
        printf("     Relancez : c'est non deterministe.\n");
    }
    printf("============================================================\n");

    return 0;
}