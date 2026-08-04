/*
 * ============================================================
 *  Driver de capteurs génériques
 * ------------------------------------------------------------
 *  Objectif : montrer comment gérer plusieurs types de capteurs
 *  différents avec UN SEUL code générique, grâce à :
 *    - des pointeurs de fonctions (chaque capteur "sait" comment
 *      se lire lui-même)
 *    - un contexte void* (chaque capteur peut avoir des réglages
 *      propres : offset, numéro de pin, etc.)
 *
 *  Les valeurs sont simulées avec rand() : dans un vrai projet
 *  embarqué (Arduino, STM32...), lire_temperature() par exemple
 *  contiendrait le vrai code d'acquisition (I2C, ADC...), mais
 *  tout le reste du programme resterait identique.
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ------------------------------------------------------------
 * Structure générique représentant N'IMPORTE QUEL capteur.
 * C'est le coeur du driver : elle ne connaît aucun capteur en
 * particulier, seulement "comment on doit s'en servir".
 * ------------------------------------------------------------ */
typedef struct Capteur
{
    char nom[20];

    /* Pointeur de fonction : "comment lire CE capteur".
     * Chaque capteur concret (temperature, luminosite...)
     * va assigner ici sa propre fonction de lecture. */
    int (*lire)(struct Capteur *self);

    int derniere_valeur;   /* dernière valeur mesurée, mise en cache */

    /* Contexte générique : pointeur vers les réglages propres
     * à CE capteur (offset, pin...). Type void* car la structure
     * Capteur ne peut pas connaître à l'avance tous les réglages
     * possibles de tous les capteurs futurs. */
    void *contexte;
} Capteur;

/* ------------------------------------------------------------
 * Contextes spécifiques : un type de contexte par capteur qui
 * en a besoin. Ce sont ces structures que "contexte" (void*)
 * pointera réellement, une fois castées au bon type.
 * ------------------------------------------------------------ */
typedef struct
{
    int offset;   /* correction de calibration, ex: +5°C */
} Contexte_temperature;

typedef struct
{
    int num_pin;  /* numéro de la broche sur laquelle le capteur est branché */
} Contexte_lum;

/* Déclarations (prototypes) des fonctions de lecture */
int lire_temperature(Capteur *self);
int lire_luminosite(Capteur *self);
int lire_humidite(Capteur *self);

/* ------------------------------------------------------------
 * Lecture du capteur de température.
 * Utilise son contexte (offset) pour corriger la mesure brute.
 * ------------------------------------------------------------ */
int lire_temperature(Capteur *self)
{
    /* On "révèle" le vrai type caché derrière le void* générique */
    Contexte_temperature *ctx = (Contexte_temperature *) self->contexte;

    int valeur_brute = 20 + (rand() % 10);   /* simulation d'une mesure 20-29 */
    int valeur = valeur_brute + ctx->offset; /* correction de calibration */

    self->derniere_valeur = valeur;          /* on met en cache la mesure */
    return valeur;
}

/* ------------------------------------------------------------
 * Lecture du capteur de luminosité.
 * Utilise son contexte (num_pin) pour savoir sur quelle broche
 * effectuer (dans un vrai projet) l'acquisition analogique.
 * ------------------------------------------------------------ */
int lire_luminosite(Capteur *self)
{
    Contexte_lum *ctx = (Contexte_lum *) self->contexte;

    int valeur = rand() % 1024;   /* simulation d'un ADC 10 bits (0-1023) */
    self->derniere_valeur = valeur;

    printf("(lecture sur pin %d) ", ctx->num_pin);
    return valeur;
}

/* ------------------------------------------------------------
 * Lecture du capteur d'humidité.
 * Ce capteur n'a pas besoin de réglages particuliers : il n'a
 * donc pas de contexte (self->contexte reste inutilisé ici).
 * ------------------------------------------------------------ */
int lire_humidite(Capteur *self)
{
    int valeur = rand() % 100;   /* simulation d'un pourcentage d'humidité */
    self->derniere_valeur = valeur;
    return valeur;
}

int main(void)
{
    srand(time(NULL));   /* initialise le générateur aléatoire (sinon rand() renvoie toujours la même suite) */

    /* --- Déclaration des 3 capteurs --- */
    Capteur temp;
    Capteur lumiere;
    Capteur humidite;

    /* --- Capteur de température : nom, fonction de lecture, contexte --- */
    strcpy(temp.nom, "Temperature");
    temp.lire = lire_temperature;
    Contexte_temperature ctx_temp = { .offset = 5 };
    temp.contexte = &ctx_temp;

    /* --- Capteur de luminosité --- */
    strcpy(lumiere.nom, "Luminosite");
    lumiere.lire = lire_luminosite;
    Contexte_lum ctx_lum = { .num_pin = 2 };
    lumiere.contexte = &ctx_lum;

    /* --- Capteur d'humidité (pas de contexte nécessaire) --- */
    strcpy(humidite.nom, "Humidite");
    humidite.lire = lire_humidite;
    humidite.contexte = NULL;   /* explicite : ce capteur n'utilise pas de contexte */

    /* Initialisation des valeurs mises en cache */
    temp.derniere_valeur = 0;
    lumiere.derniere_valeur = 0;
    humidite.derniere_valeur = 0;

    /* --- Tableau générique de capteurs ---
     * Le point clé du driver : ce tableau mélange des capteurs de
     * types physiques différents, mais tous manipulables de la
     * même façon grâce au pointeur de fonction "lire". */
    Capteur capteurs[] = { temp, lumiere, humidite };
    int nb_capteurs = sizeof(capteurs) / sizeof(capteurs[0]);

    /* --- Boucle générique de lecture ---
     * Cette boucle ne connaît AUCUN capteur en particulier :
     * elle appelle juste "le lire() de chacun", quel qu'il soit.
     * Ajouter un 4e capteur ne demanderait aucune modification ici. */
    for (int i = 0; i < nb_capteurs; i++)
    {
        int valeur = capteurs[i].lire(&capteurs[i]);
        printf("%s : %d\n", capteurs[i].nom, valeur);
    }

    return 0;
}
