#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NB_CASES 11

// ===================== STRUCTURES =====================

typedef struct {
    const char *nom;
    const char **colonnes;
    int nb_cols;
    int *lignes;      // ligne i, colonne j : lignes[i * nb_cols + j]
    int taille;       // lignes remplies
    int capacite;     // places disponibles
} Table;

// une valeur et les numeros des lignes qui la contiennent
typedef struct Entree {
    int valeur;
    int *positions;
    int taille;
    int capacite;
    struct Entree *next;   // collision : entree suivante de la meme case
} Entree;

// index par table de hachage sur une colonne
typedef struct {
    int colonne;
    Entree *cases[NB_CASES];
} Index;

// ===================== TABLE =====================

//cree une table vide, renvoi -1 si erreur memoire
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
    *t = (Table){ 0 };
}

//renvoi index de la colonne, -1 si inconnue : O(C)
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

    // capacite doublee si plein
    if (t->taille == t->capacite) {
        int nouvelle = (t->capacite == 0) ? 4 : t->capacite * 2;
        int *tmp = realloc(t->lignes, (size_t)nouvelle * t->nb_cols * sizeof *tmp);
        if (tmp == NULL) return -1;
        t->lignes = tmp;
        t->capacite = nouvelle;
    }

    memcpy(&t->lignes[t->taille * t->nb_cols], valeurs, t->nb_cols * sizeof *valeurs);
    t->taille++;
    return 0;
}

//supprime les lignes ou colonne == valeur, en une seule passe : O(N x C)
//renvoi le nombre de lignes supprimees, -1 si colonne inconnue
//attention : les lignes changent de numero, les index sont a reconstruire
int delete_rows(Table *t, const char *colonne, int valeur) {

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) return -1;

    // "lecture" parcourt tout, "ecriture" est la prochaine place d'une ligne gardee
    int ecriture = 0;
    for (int lecture = 0; lecture < t->taille; lecture++) {
        int *ligne = &t->lignes[lecture * t->nb_cols];

        if (ligne[pos] == valeur) continue;

        if (ecriture != lecture) {
            memcpy(&t->lignes[ecriture * t->nb_cols], ligne, t->nb_cols * sizeof *ligne);
        }
        ecriture++;
    }

    int supprimees = t->taille - ecriture;
    t->taille = ecriture;
    return supprimees;
}

// ===================== REQUETES =====================

void afficher_ligne(const Table *t, int i) {
    for (int j = 0; j < t->nb_cols; j++) {
        printf("%s=%d ", t->colonnes[j], t->lignes[i * t->nb_cols + j]);
    }
    printf("\n");
}

//select sans index : O(N)
void select_values(const Table *t, const char *colonne, int valeur) {

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) {
        printf("Colonne inconnue : %s\n", colonne);
        return;
    }

    for (int i = 0; i < t->taille; i++) {
        if (t->lignes[i * t->nb_cols + pos] == valeur) {
            afficher_ligne(t, i);
        }
    }
}

// ===================== INDEX =====================

//numero de case, jamais negatif
int hachage(int valeur) {
    return (unsigned)valeur % NB_CASES;
}

//renvoi l'entree d'une valeur, NULL si absente : O(1) en moyenne si peu de collisions
Entree *trouver_entree(const Index *idx, int valeur) {
    Entree *current = idx->cases[hachage(valeur)];

    while (current != NULL) {
        if (current->valeur == valeur) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

//ajoute la ligne "position" a l'entree de la valeur, renvoi -1 si erreur memoire
int index_add(Index *idx, int valeur, int position) {
    Entree *e = trouver_entree(idx, valeur);

    // valeur absente : nouvelle entree en tete de case
    if (e == NULL) {
        int c = hachage(valeur);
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

//construit l'index sur une colonne, renvoi -1 si echec
int create_index(Index *idx, const Table *t, const char *colonne) {
    *idx = (Index){ .colonne = trouver_colonne(t, colonne) };
    if (idx->colonne == -1) return -1;

    for (int i = 0; i < t->taille; i++) {
        int valeur = t->lignes[i * t->nb_cols + idx->colonne];
        if (index_add(idx, valeur, i) != 0) {
            free_index(idx);
            return -1;
        }
    }
    return 0;
}

//select avec index : O(1 + k) en moyenne si peu de collisions, k = nb de resultats
void select_index(const Index *idx, const Table *t, int valeur) {
    Entree *e = trouver_entree(idx, valeur);
    if (e == NULL) return;

    for (int i = 0; i < e->taille; i++) {
        afficher_ligne(t, e->positions[i]);
    }
}

// ===================== FICHIERS =====================

//ecrit la table en CSV : O(N x C)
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

//lit un CSV dans une table deja creee et vide : O(N x C)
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
            if (lu == EOF && j == 0) { resultat = 0; goto fin; }   // fin normale
            if (lu != 1) goto fin;
            if (j < t->nb_cols - 1 && fgetc(f) != ',') goto fin;
        }
        if (insert_row(t, valeurs) != 0) goto fin;
    }

fin:   // un seul endroit pour liberer
    free(valeurs);
    if (f != NULL) fclose(f);
    return resultat;
}

// ===================== TESTS =====================

//table de test commune
void remplir_table_test(Table *t) {
    const char *colonnes[] = {"id", "age", "ville"};
    int donnees[5][3] = {{1, 20, 75}, {2, 25, 69}, {3, 20, 13}, {4, 30, 75}, {5, 20, 33}};

    assert(create_table_struct(t, "personnes", colonnes, 3) == 0);
    for (int i = 0; i < 5; i++) {
        assert(insert_row(t, donnees[i]) == 0);
    }
}

void test_delete(void) {
    Table d;
    remplir_table_test(&d);
    int ligne[3] = {1, 20, 75};

    assert(delete_rows(&d, "inconnue", 1) == -1);
    assert(delete_rows(&d, "age", 99) == 0);
    assert(d.taille == 5);

    assert(delete_rows(&d, "age", 20) == 3);
    assert(d.taille == 2);
    assert(d.lignes[0 * d.nb_cols + 0] == 2);       // ordre d'origine conserve
    assert(d.lignes[1 * d.nb_cols + 0] == 4);
    assert(d.lignes[1 * d.nb_cols + 2] == 75);      // ligne recopiee en entier

    assert(insert_row(&d, ligne) == 0);             // reinsertion apres delete
    assert(d.taille == 3);
    assert(d.lignes[2 * d.nb_cols + 0] == 1);

    assert(delete_rows(&d, "ville", 75) == 2);
    assert(d.taille == 1);
    assert(d.lignes[0] == 2);

    assert(delete_rows(&d, "id", 2) == 1);          // table vide
    assert(d.taille == 0);
    assert(delete_rows(&d, "id", 2) == 0);

    free_table(&d);
    printf("delete_rows : tous les tests passent\n");
}

void test_index(void) {
    Table t;
    remplir_table_test(&t);
    Index idx;

    assert(create_index(&idx, &t, "age") == 0);
    Entree *e = trouver_entree(&idx, 20);
    assert(e != NULL && e->taille == 3);
    assert(e->positions[0] == 0 && e->positions[1] == 2 && e->positions[2] == 4);
    assert(trouver_entree(&idx, 99) == NULL);

    free_index(&idx);
    free_table(&t);
    printf("index : tous les tests passent\n");
}

void test_fichier(void) {
    Table t;
    remplir_table_test(&t);
    assert(save_table(&t, "test.csv") == 0);

    Table copie;
    assert(create_table_struct(&copie, t.nom, t.colonnes, t.nb_cols) == 0);
    assert(load_table(&copie, "test.csv") == 0);
    assert(copie.taille == t.taille);
    assert(memcmp(copie.lignes, t.lignes, (size_t)t.taille * t.nb_cols * sizeof *t.lignes) == 0);

    free_table(&copie);
    free_table(&t);
    remove("test.csv");
    printf("fichier : tous les tests passent\n");
}

// ===================== MAIN =====================

int main(void) {
    Table t;
    remplir_table_test(&t);

    printf("--- sans index ---\n");
    select_values(&t, "age", 20);

    Index idx;
    if (create_index(&idx, &t, "age") == 0) {
        printf("--- avec index ---\n");
        select_index(&idx, &t, 20);
        free_index(&idx);
    }
    free_table(&t);

    printf("--- tests ---\n");
    test_delete();
    test_index();
    test_fichier();
    return 0;
}
