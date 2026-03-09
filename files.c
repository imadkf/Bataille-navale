#include <SDL3/SDL.h>
#include <stdio.h>

#include "types.h"

#include "files.h"


void saveScore(const char *filename, const char *playerName, int score) {
    FILE *f = fopen(filename, "a");
    if (!f) {
        printf("Erreur ouverture fichier scores\n");
        return;
    }

    fprintf(f, "%s %d\n", playerName, score);
    fclose(f);
}

void loadScores(const char *filename) {
    FILE *f = fopen(filename, "r");
    char name[50];
    int score;

    if (!f) {
        printf("Aucun fichier de scores trouvé.\n");
        return;
    }

    printf("=== Meilleurs scores ===\n");
    while (fscanf(f, "%49s %d", name, &score) == 2) {
        printf("%s : %d\n", name, score);
    }

    fclose(f);
}
