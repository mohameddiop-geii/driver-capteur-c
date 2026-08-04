# Driver de capteurs génériques en C

## Contexte du projet

Ce projet a été réalisé dans le cadre d'un entraînement personnel à la
programmation C, en tant qu'étudiant en GEII (Génie Électrique et
Informatique Industrielle). L'objectif est de se rapprocher de la
manière dont sont conçus les **drivers** dans les systèmes embarqués
réels (Arduino, STM32, cartes industrielles...) : un code générique
capable de piloter plusieurs périphériques différents, sans dupliquer
la logique pour chacun.

Les capteurs (température, luminosité, humidité) sont **simulés** avec
`rand()`, faute de matériel branché. Le principe reste identique avec
un vrai capteur : seule la fonction de lecture concernée changerait
(remplacement de `rand()` par une vraie acquisition I2C/SPI/ADC), le
reste du programme n'aurait pas à être modifié.

## Objectif technique

Gérer plusieurs types de capteurs différents avec **un seul code
générique**, plutôt que d'écrire une logique spécifique pour chacun
(ce qui obligerait à multiplier les `if`/`switch` selon le type de
capteur à chaque endroit du programme).

## Notions abordées

### 1. Pointeurs de fonctions

Une fonction, une fois compilée, est stockée en mémoire et possède
donc une adresse — comme une variable. Un pointeur de fonction est une
variable qui stocke cette adresse, et qui peut donc être réassignée
pour pointer vers différentes fonctions au cours de l'exécution.

Dans ce projet, chaque capteur définit son propre comportement de
lecture via le champ `lire` de la structure `Capteur` :

```c
int (*lire)(struct Capteur *self);
```

Cela permet à la boucle principale d'appeler `capteurs[i].lire(...)`
sans jamais connaître, ni avoir besoin de connaître, le type réel du
capteur traité (température, luminosité...). C'est ce qu'on appelle du
**polymorphisme** en programmation orientée objet — ici recréé en C
pur, sans classes.

**Utilité en embarqué** : c'est le mécanisme derrière les callbacks
(ex. `attachInterrupt()` sur Arduino), les tables de gestionnaires
d'état, et plus généralement tout code qui doit rester générique face
à des comportements variables.

### 2. Contexte générique via `void*`

Chaque capteur peut avoir des réglages qui lui sont propres (un offset
de calibration pour la température, un numéro de pin pour la
luminosité...). Comme la structure `Capteur` doit rester générique,
elle ne peut pas prévoir à l'avance tous les réglages possibles de
tous les capteurs futurs.

La solution : un pointeur `void *contexte`, capable de pointer vers
n'importe quel type de donnée. Chaque fonction de lecture reconvertit
(`cast`) ce pointeur vers le type de contexte qu'elle attend :

```c
Contexte_temperature *ctx = (Contexte_temperature *) self->contexte;
```

**Point de vigilance** : un pointeur `void*` non initialisé ne vaut
jamais `NULL` par défaut — il contient une adresse mémoire aléatoire.
Le déréférencer sans l'avoir assigné provoque un plantage
(*segmentation fault*). Réflexe à prendre : initialiser explicitement
à `NULL` tout pointeur non utilisé, et vérifier avant de le
déréférencer.

### 3. Structures et organisation du code

- Utilisation d'un `typedef struct` pour définir un type de donnée
  réutilisable (`Capteur`).
- À l'intérieur même de la définition d'une structure, le nom du type
  (`Capteur`) n'existe pas encore tant que le `typedef` n'est pas
  terminé — il faut donc utiliser `struct Capteur` (et non `Capteur`)
  pour les références internes, comme dans le pointeur de fonction.
- Initialisation de structures avec la syntaxe des **initialiseurs
  désignés** (`{ .offset = 5 }`), plus lisible et plus sûre qu'un
  simple `{ 5 }` dépendant de l'ordre des champs.

### 4. Tableaux génériques et boucles polymorphiques

```c
Capteur capteurs[] = { temp, lumiere, humidite };
for (int i = 0; i < nb_capteurs; i++) {
    int valeur = capteurs[i].lire(&capteurs[i]);
    ...
}
```

Cette boucle traite indifféremment tous les capteurs du tableau, quel
que soit leur type réel. Ajouter un quatrième capteur ne nécessite
aucune modification de cette boucle — seulement l'ajout d'une nouvelle
fonction de lecture et d'une nouvelle entrée dans le tableau.

## Structure du fichier

| Élément | Rôle |
|---|---|
| `struct Capteur` | Structure générique commune à tous les capteurs |
| `Contexte_temperature`, `Contexte_lum` | Réglages spécifiques à chaque type de capteur |
| `lire_temperature`, `lire_luminosite`, `lire_humidite` | Fonctions de lecture concrètes, une par type de capteur |
| `main()` | Configuration des capteurs et boucle de lecture générique |

## Compilation et exécution

```bash
gcc -Wall -Wextra -std=c11 -o driver_capteurs driver_capteurs.c
./driver_capteurs
```

Exemple de sortie :
```
Temperature : 26
(lecture sur pin 2) Luminosite : 123
Humidite : 45
```

## Limites connues / pistes d'amélioration

- Le contexte du capteur d'humidité n'existe pas (`NULL`) : ce capteur
  n'a actuellement besoin d'aucun réglage particulier.
- Pas de gestion d'erreur si `contexte` est `NULL` alors qu'une
  fonction de lecture tente de le déréférencer (à ajouter si le projet
  évolue vers plus de capteurs).
- Les valeurs sont simulées (`rand()`) : sur une vraie carte, chaque
  fonction `lire_XXX` serait remplacée par du code d'acquisition
  matérielle réel, sans changer le reste de l'architecture.
