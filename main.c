#include <assert.h>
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

//supprime les lignes ou colonne == valeur, l'ordre des autres lignes est conserve
//compactage en une seule passe : O(N x C), quel que soit le nombre de lignes supprimees
//(une version naive qui decale tout le tableau a chaque suppression serait en O(N^2 x C))
//renvoie le nombre de lignes supprimees, -1 si la colonne n'existe pas
int delete_rows(Table *t, const char *colonne, int valeur) {

    int pos = trouver_colonne(t, colonne);
    if (pos == -1) return -1;

    // deux curseurs : "lecture" parcourt toutes les lignes,
    // "ecriture" pointe la prochaine place libre pour une ligne conservee
    int ecriture = 0;
    for (int lecture = 0; lecture < t->taille; lecture++) {
        int *ligne = &t->lignes[lecture * t->nb_cols];

        if (ligne[pos] == valeur) continue;   // ligne supprimee : on ne la recopie pas

        // tant que rien n'a ete supprime, lecture == ecriture : pas de copie inutile
        // sinon ecriture < lecture, les deux lignes ne se chevauchent pas : memcpy suffit
        if (ecriture != lecture) {
            memcpy(&t->lignes[ecriture * t->nb_cols], ligne, t->nb_cols * sizeof *ligne);
        }
        ecriture++;
    }

    int supprimees = t->taille - ecriture;
    t->taille = ecriture;   // les lignes au-dela de taille sont ignorees, la capacite ne change pas
    return supprimees;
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

    // tests du delete : verifies par assert, le programme s'arrete si l'un echoue
    Table d;
    int donnees_d[5][3] = {{1, 20, 75}, {2, 25, 69}, {3, 20, 13}, {4, 30, 75}, {5, 20, 33}};
    if (create_table_struct(&d, "personnes", colonnes, 3) != 0) return 1;
    for (int i = 0; i < 5; i++) {
        if (insert_row(&d, donnees_d[i]) != 0) {
            free_table(&d);
            return 1;
        }
    }

    assert(delete_rows(&d, "inconnue", 1) == -1);   // colonne inexistante
    assert(delete_rows(&d, "age", 99) == 0);        // aucune ligne concernee
    assert(d.taille == 5);

    assert(delete_rows(&d, "age", 20) == 3);        // lignes 1, 3 et 5 supprimees
    assert(d.taille == 2);
    // les lignes restantes sont compactees au debut, dans leur ordre d'origine
    assert(d.lignes[0 * d.nb_cols + 0] == 2);
    assert(d.lignes[1 * d.nb_cols + 0] == 4);
    assert(d.lignes[1 * d.nb_cols + 2] == 75);      // la ligne a ete recopiee en entier

    assert(insert_row(&d, donnees_d[0]) == 0);      // on peut reinserer apres un delete
    assert(d.taille == 3);
    assert(d.lignes[2 * d.nb_cols + 0] == 1);

    assert(delete_rows(&d, "ville", 75) == 2);      // supprime les ids 4 et 1
    assert(d.taille == 1);
    assert(d.lignes[0] == 2);

    assert(delete_rows(&d, "id", 2) == 1);          // la table devient vide
    assert(d.taille == 0);
    assert(delete_rows(&d, "id", 2) == 0);          // delete sur table vide

    printf("delete_rows : tous les tests passent\n");
    free_table(&d);
    return 0;
}