#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *nom;
    const char **colonnes;
    int nb_cols;
    int *lignes;      // ligne i, colonne j : lignes[i * nb_cols + j]
    int taille;
    int capacite;
} Table;

//cree une table vide avec son schema
int create_table_struct(Table *t, const char *nom, const char *colonnes[], int nb_cols) {
    *t = (Table){ .nom = nom, .nb_cols = nb_cols };
    t->colonnes = malloc(nb_cols * sizeof *t->colonnes);
    if (t->colonnes == NULL) return -1;
    for (int j = 0; j < nb_cols; j++) {
        t->colonnes[j] = colonnes[j];
    }
    return 0;
}

void free_table(Table *t) {
    free(t->colonnes);
    free(t->lignes);
}

//renvoi index de la colonne : O(C)
int trouver_colonne(const Table *t, const char *nom) {
    for (int j = 0; j < t->nb_cols; j++) {
        if (strcmp(t->colonnes[j], nom) == 0) {
            return j;
        }
    }
    return -1;
}

//ajoute une ligne : O(C) amorti
int insert_row(Table *t, const int *valeurs) {

    if (t->taille == t->capacite) {
        int nouvelle = (t->capacite == 0) ? 4 : t->capacite * 2;
        int *tmp = realloc(t->lignes, (size_t)nouvelle * t->nb_cols * sizeof *tmp);
        if (tmp == NULL) return -1;
        t->lignes = tmp;
        t->capacite = nouvelle;
    }

    for (int j = 0; j < t->nb_cols; j++) {
        t->lignes[t->taille * t->nb_cols + j] = valeurs[j];
    }
    t->taille++;
    return 0;
}

void afficher_ligne(const Table *t, int i) {
    for (int j = 0; j < t->nb_cols; j++) {
        printf("%s=%d ", t->colonnes[j], t->lignes[i * t->nb_cols + j]);
    }
    printf("\n");
}

//affiche les lignes trouvees
void select_values(const Table *t, const char *colonne, int valeur) {

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) {
        printf("Colonne inconnue : %s\n", colonne);
        return;
    }

    // pour l'instant algo O(N)
    for (int i = 0; i < t->taille; i++) {
        if (t->lignes[i * t->nb_cols + pos] == valeur) {
            afficher_ligne(t, i);
        }
    }
}

//ecrit la table dans un fichier : O(N x C)
int save_table(const Table *t, const char *chemin) {
    FILE *f = fopen(chemin, "w");
    if (f == NULL) return -1;

    for (int j = 0; j < t->nb_cols; j++) {
        fprintf(f, "%s%c", t->colonnes[j], j == t->nb_cols - 1 ? '\n' : ',');
    }
    for (int i = 0; i < t->taille; i++) {
        for (int j = 0; j < t->nb_cols; j++) {
            fprintf(f, "%d%c", t->lignes[i * t->nb_cols + j], j == t->nb_cols - 1 ? '\n' : ',');
        }
    }

    int erreur = ferror(f);
    if (fclose(f) != 0 || erreur) return -1;
    return 0;
}

//lit le fichier dans une table vide deja creee : O(N x C)
int load_table(Table *t, const char *chemin) {
    FILE *f = fopen(chemin, "r");
    int *valeurs = malloc(t->nb_cols * sizeof *valeurs);
    char entete[1024];
    int resultat = -1;

    if (f == NULL || valeurs == NULL) goto fin;
    if (fgets(entete, sizeof entete, f) == NULL) goto fin;

    // l'en-tete doit correspondre au schema
    entete[strcspn(entete, "\r\n")] = '\0';
    char *nom = strtok(entete, ",");
    for (int j = 0; j < t->nb_cols; j++) {
        if (nom == NULL || strcmp(nom, t->colonnes[j]) != 0) goto fin;
        nom = strtok(NULL, ",");
    }
    if (nom != NULL) goto fin;

    while (1) {
        for (int j = 0; j < t->nb_cols; j++) {
            int lu = fscanf(f, "%d", &valeurs[j]);
            if (lu == EOF && j == 0) { resultat = 0; goto fin; }
            if (lu != 1) goto fin;
            if (j < t->nb_cols - 1 && fgetc(f) != ',') goto fin;
        }
        if (insert_row(t, valeurs) != 0) goto fin;
    }

fin:
    free(valeurs);
    if (f != NULL) fclose(f);
    return resultat;
}

int main(void) {
    const char *colonnes[] = {"id", "age", "ville"};
    int donnees[3][3] = {{1, 20, 75}, {2, 25, 69}, {3, 20, 13}};

    Table t;
    if (create_table_struct(&t, "personnes", colonnes, 3) != 0) return 1;
    for (int i = 0; i < 3; i++) {
        if (insert_row(&t, donnees[i]) != 0) {
            free_table(&t);
            return 1;
        }
    }

    if (save_table(&t, "personnes.csv") != 0) printf("Erreur ecriture\n");
    free_table(&t);

    Table copie;
    if (create_table_struct(&copie, "personnes", colonnes, 3) != 0) return 1;
    if (load_table(&copie, "personnes.csv") != 0) printf("Erreur lecture\n");
    select_values(&copie, "age", 20);
    free_table(&copie);
    return 0;
}