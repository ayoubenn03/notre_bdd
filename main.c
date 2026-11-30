#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NB_COLS 2

typedef struct {
    const char *nom;
    const char *colonnes[NB_COLS];
    int (*lignes)[NB_COLS];
    int taille;
    int capacite;
} Table;

//renvoi index de la colonne
int trouver_colonne(const Table *t, const char *nom) {
    for (int i = 0; i < NB_COLS; i++) {
        if (strcmp(t->colonnes[i], nom) == 0) {
            return i;
        }
    }
    return -1;
}

int insert_row(Table *t, const int valeurs[NB_COLS]) {

    // capacite doublee si plein : O(1) 
    if (t->taille == t->capacite) {
        int nouvelle = (t->capacite == 0) ? 4 : t->capacite * 2;
        int (*tmp)[NB_COLS] = realloc(t->lignes, nouvelle * sizeof *tmp);
        if (tmp == NULL) return -1;
        t->lignes = tmp;
        t->capacite = nouvelle;
    }

    for (int j = 0; j < NB_COLS; j++) {
        t->lignes[t->taille][j] = valeurs[j];
    }
    t->taille++;
    return 0;
}

//renvoi les ligne
void select_values(const Table *t, const char *colonne, int valeur) {

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) {
        printf("Colonne inconnue : %s\n", colonne);
        return;
    }

    // pour l'instant algo O(N)
    for (int i = 0; i < t->taille; i++) {
        if (t->lignes[i][pos] == valeur) {
            printf("id=%d age=%d\n", t->lignes[i][0], t->lignes[i][1]);
        }
    }
}

int main(void) {

    Table t = {
        .nom = "personnes",
        .colonnes = {"id", "age"}
    };

    int donnees[3][NB_COLS] = {{1, 20}, {2, 25}, {3, 20}};
    for (int i = 0; i < 3; i++) {
        if (insert_row(&t, donnees[i]) != 0) {
            free(t.lignes);
            return 1;
        }
    }

    printf("age -> %d (attendu : 1)\n", trouver_colonne(&t, "age"));
    printf("id -> %d (attendu : 0)\n", trouver_colonne(&t, "id"));
    printf("ville -> %d (attendu : -1)\n", trouver_colonne(&t, "ville"));
    select_values(&t, "age", 20);
    select_values(&t, "age", 99);
    select_values(&t, "ville", 1);

    free(t.lignes);
    return 0;
}