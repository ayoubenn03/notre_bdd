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

#define NB_CASES 11

typedef struct Entree {
    int valeur;
    int *positions;
    int taille;
    int capacite;
    struct Entree *next;
} Entree;

typedef struct {
    int colonne;
    Entree *cases[NB_CASES];
} Index;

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

//cherche l'entree d'une valeur, NULL si absente : O(1) en moyenne si peu de collisions
Entree *trouver_entree(const Index *idx, int valeur) {
    int c = (unsigned)valeur % NB_CASES;

    Entree *current = idx->cases[c];
    while (current != NULL) {
        if (current->valeur == valeur) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

//ajoute une position pour une valeur, renvoi -1 si erreur memoire
int index_add(Index *idx, int valeur, int position) {
    Entree *e = trouver_entree(idx, valeur);

    if (e == NULL) {
        int c = (unsigned)valeur % NB_CASES;
        e = calloc(1, sizeof *e);
        if (e == NULL) return -1;
        e->valeur = valeur;
        e->next = idx->cases[c];
        idx->cases[c] = e;
    }

    if (e->taille == e->capacite) {
        int nouvelle = (e->capacite == 0) ? 4 : e->capacite * 2;
        int *tmp = realloc(e->positions, nouvelle * sizeof *tmp);
        if (tmp == NULL) return -1;
        e->positions = tmp;
        e->capacite = nouvelle;
    }
    e->positions[e->taille] = position;
    e->taille++;
    return 0;
}

//construit l'index sur une colonne
int create_index(Index *idx, const Table *t, const char *colonne) {
    *idx = (Index){ .colonne = -1 };

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) return -1;
    idx->colonne = pos;

    for (int i = 0; i < t->taille; i++) {
        int valeur = t->lignes[i * t->nb_cols + pos];
        if (index_add(idx, valeur, i) != 0) return -1;
    }
    return 0;
}

//select avec index : O(1 + k) en moyenne si peu de collisions
void select_index(const Index *idx, const Table *t, int valeur) {
    Entree *e = trouver_entree(idx, valeur);
    if (e == NULL) return;

    for (int i = 0; i < e->taille; i++) {
        afficher_ligne(t, e->positions[i]);
    }
}

void free_index(Index *idx) {
    for (int c = 0; c < NB_CASES; c++) {
        Entree *current = idx->cases[c];
        while (current != NULL) {
            Entree *tmp = current;
            current = current->next;
            free(tmp->positions);
            free(tmp);
        }
        idx->cases[c] = NULL;
    }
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

    printf("--- sans index ---\n");
    select_values(&t, "age", 20);

    Index idx;
    if (create_index(&idx, &t, "age") == 0) {
        printf("--- avec index ---\n");
        select_index(&idx, &t, 20);
    }

    if (save_table(&t, "personnes.csv") != 0) printf("Erreur ecriture\n");

    free_index(&idx);
    free_table(&t);
    return 0;
}
