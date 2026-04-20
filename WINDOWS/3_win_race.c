#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define TAILLE      1000000
#define NB_WRITERS  2

int tableau[TAILLE];

DWORD WINAPI writer(LPVOID arg) {
    int id = *(int *)arg;
    printf("[WRITER %d] demarre\n", id);
    for (int i = 0; i < TAILLE; i++) {
        tableau[i]++;
    }
    printf("[WRITER %d] termine\n", id);
    return 0;
}

int main(void) {
    printf("============================================================\n");
    printf(" [WINDOWS] Version 3 : Race condition\n");
    printf(" %d writers incrementent %d cases en meme temps\n",
           NB_WRITERS, TAILLE);
    printf(" Valeur attendue par case : %d\n", NB_WRITERS);
    printf("============================================================\n\n");

    for (int i = 0; i < TAILLE; i++) tableau[i] = 0;

    HANDLE handles[NB_WRITERS];
    int    ids[NB_WRITERS];

    for (int i = 0; i < NB_WRITERS; i++) {
        ids[i]     = i + 1;
        handles[i] = CreateThread(NULL, 0, writer, &ids[i], 0, NULL);
    }
    WaitForMultipleObjects(NB_WRITERS, handles, TRUE, INFINITE);
    for (int i = 0; i < NB_WRITERS; i++) CloseHandle(handles[i]);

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