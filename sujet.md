## <center>INF3135 - Construction et maintenance de logiciels</center>
### <center>Tp2 - été 2025 : Observations brouillées </center>
### <center>Enseignant : _Serge Dogny_ </center>

## Description du problème

Une station d'observation météorologique a été touchée par un éclair, endommageant son électronique interne. En conséquence, les données qu'elle produit ont commencé à arriver dans le désordre et parfois en doublon.

L'emplacement de la station est suffisamment éloigné pour qu'un technicien ne puisse pas visiter le site pendant plusieurs mois, et les données de la station sont considérées comme critiques pour le Système National de Prévision Météorologique et Environnemental. Vous êtes chargé de développer une solution logicielle pour rendre les rapports de la station à nouveau utilisables.

## Objectifs

Développer un logiciel en langage C dont l'exécutable est nommé `scrambled_obs`, qui permet de :
- Lire des paquets représentant des messages.
- Réassembler les paquets dans le bon ordre.
- Gérer les doublons et les chevauchements de données.
- Valider les messages avec une somme de contrôle.
- Les insérer dans un fichier JSON (`db.json`).
- Générer des statistiques avec l'option `-S`.

## Types de base

#### Le type Packet
```c
typedef struct {
   int     ID;      // Identifiant du message parent
   int     seq;     // Numéro de séquence dans le message
   char    term;    // Indicateur de terminaison (1=dernier paquet)
   size_t  size;    // Taille des données du paquet
   size_t  offset;  // Position de début dans le message final
   char   *data;    // Données du paquet (allouées dynamiquement)
} Packet;
```

#### Le type Message
```c
typedef struct {
   int          ID;       // Identifiant unique du message
   size_t       size;     // Taille totale des données reconstituées
   char        *data;     // Données complètes reconstituées (allouées dynamiquement)
   Packet      *packets;  // Pointeur vers les paquets
} Message;
```

**Note :** 

- La liste des messages doit être implémentée sous forme de liste chaînée.
- Les paquets d'un même message doit être stockés dans une liste chainée.
- Vous pouvez ajouter l'autres types jugés nécéssaires sans modifier ces 2 types de base.
- La seule modification possible sur les types de base est sur le champ `Packet *packets` du `Message` selon votre modélisation de la liste des paquets
- Toutes les allocations de mémoire sont faites dynamiquement.

## Spécifications des paquets et messages 

- Chaque message a une étiquette d'identification (ID) unique
- Les paquets qui composent ensemble un message partagent le même identifiant
- Chaque paquet a un numéro de séquence, qui dénote l'ordre des paquets
- Chaque paquet a un offset qui indique la position ou commence les données du paquet dans le message
- Dans chaque message, les numéros de séquence commencent à zéro (0) et augmentent
  de un (1) jusqu'au dernier paquet
- Il n'y a pas de lacunes dans les numéros de séquence
- Le nombre de paquets par message n'est pas connu à l'avance
- Le dernier paquet de chaque message est marqué comme un paquet de fin, indiqué par
  une valeur VRAIE (non zéro) dans son champ `term`
- Tous les autres paquets contiennent la valeur FAUX (zéro) dans leur champ `term` 

## Exemple de message et répartition en paquets

```c
Message original: "abcdefghijklmnopqrstuvwxyz" (26 caractères)
                       ↓ Fragmentation avec chevauchements
┌─────────────────┬─────────────────┬─────────────────┐
│    Packet0      │    Packet1      │    Packet2      │
│ ID=5, seq=0     │ ID=5, seq=1     │ ID=5, seq=2     │
│ term=0, size=10 │ term=0, size=11 │ term=1, size=8  │
│ offset=0        │ offset=7        │ offset=18       │
│ "abcdefghij"    │ "hijklmnopqr"   │ "stuvwxyz"      │
└─────────────────┴─────────────────┴─────────────────┘
                       ↓ Reconstruction (élimination chevauchements)
              Message reconstruit: "abcdefghijklmnopqrstuvwxyz"

Position dans le message final:
 0123456789012345678901234567890
 abcdefghijklmnopqrstuvwxyz
 │      │          │
 │      └─ Packet1 commence ici (offset=7)
 │                 └─ Packet2 commence ici (offset=18)
 └─ Packet0 commence ici (offset=0)

Chevauchement détecté:
- Packet0[7-9] = "hij" (positions 7-9 dans le message final)
- Packet1[0-2] = "hij" (positions 7-9 dans le message final)
- Résolution: données identiques, pas de conflit
```

### Message
| Champ | Valeur |
|-------|--------|
| ID | 5 |
| size | 26 |
| data | `abcdefghijklmnopqrstuvwxyz` |
| packets | [Packet0]-->[Packet1]-->[Packet2] |
|         
### Répartition en paquets

| Champ | Packet0 | Packet1 | Packet2 |
|-------|---------|---------|---------|
| **ID** | 5 | 5 | 5 |
| **seq** | 0 | 1 | 2 |
| **term** | 0 | 0 | 1 |
| **size** | 10 | 11 | 8 |
| **offset** | 0 | 7 | 18 |
| **data** | `abcdefghij` | `hijklmnopqr` | `stuvwxyz` |


**Note :** Dans cet exemple, le contenu du paquet 0 et du paquet 1 se chevauchent de 3 octets (les caractères `hij`).

## Fonctions API

### get_packet()
```c
/**
 * Place le prochain Packet dans le paramètre p. 
 * Le champ data du Packet est alloué dynamiquement.
 *
 * @param p: Pointeur vers le packet à remplir
 * @return: Le nombre de paquets retournés (0 ou 1). 
 *          Une valeur de 0 signifie qu'il n'y a plus de paquets.
 */ 
int get_packet(Packet* p);
```
### message_verify()
```c
/**
 * Vérifie la somme de contrôle (« checksum ») de la charge utile du message.
 *
 * @param m: Message à vérifier
 * @return: Zéro (0) si la somme de contrôle calculée est invalide, non nul sinon.
 */
int message_verify(const Message* m);
```

### message_commit()
```c
/**
 * Insère un message complet à la base de données. Les messages doivent être 
 * insérés par ordre croissant de numéro d'identification (ID).
 * Les champs data et packets sont alloués dynamiquement.
 *
 * @param m: Message à commettre
 * @return: 1 si inséré, 0 sinon
 */
int message_commit(const Message* m);
```

## Problèmes à résoudre

En raison du problème d'équipement de la station, les paquets peuvent :
- Arriver dans le désordre
- Arriver en doublon
- Contenir des contenus qui se chevauchent
- Plusieurs messages peuvent être entremêlés

Le logiciel doit réassembler les paquets en messages complets, utiliser `message_verify()` pour valider la reconstruction, puis commettre les messages via `message_commit()`.

## Format des données
#### Fichier d'entrée (exemple)

```c
Packet0: ID = 5, seq = 0, term = 0, size = 10, offset = 0, data = abcdefghij
Packet1: ID = 5, seq = 1, term = 0, size = 11, offset = 7, data = hijklmnopqr
Packet2: ID = 5, seq = 2, term = 1, size = 8, offset = 18, data = stuvwxyz
```

#### Fichier de sortie (db.json)

```c
{
  "messages": [
    {
      "ID": 5,
      "size": 26,
      "data": "abcdefghijklmnopqrstuvwxyz",
      "packets": [
        {
          "ID": 5,
          "seq": 0,
          "term": 0,
          "size": 10,
          "offset": 0,
          "data": "abcdefghij"
        },
        {
          "ID": 5,
          "seq": 1,
          "term": 0,
          "size": 11,
          "offset": 7,
          "data": "hijklmnopqr"
        },
        {
          "ID": 5,
          "seq": 2,
          "term": 1,
          "size": 8,
          "offset": 18,
          "data": "stuvwxyz"
        }
      ]
    }
  ]
}
```

## Compilation

```sh
make
```

Options utiles :
```sh
make clean       # Nettoyer les fichiers objets et binaires
make test        # Lancer les tests Bats et CUnit
```

## Utilisation du logiciel

#### Mode standard (reconstruction)
```sh
./scrambled_obs donnees.txt
./scrambled_obs < donnees.txt
```
- Le logiciel affiche le résultat sur `stdout` et l'écrit également dans le fichier 
`db.json`.

#### Mode statistiques
```sh
./scrambled_obs donnees.txt -S stats.txt
```
- Si le fichier de sortie n'existe pas, il sera créé ; s'il existe, il sera écrasé.


## Statistiques produites

- Nombre total de paquets reçus
- Nombre de paquets en double
- Nombre de messages avec chevauchement et pour chacun le nombre de chevauchements
- Nombre de messages sans chevauchement
- Message avec le plus grand nombre de paquets
- Nombre total de messages reconstruits

#### Exemple de fichier de statistiques

```c
=== STATISTIQUES ===
Paquets reçus: 25
Paquets dupliqués: 3
Messages avec chevauchement: 2
  - Message ID 5: 2 chevauchements
  - Message ID 8: 1 chevauchement
Messages sans chevauchement: 3
Message avec le plus de paquets: ID 12 (8 paquets)
Messages totaux: 5
```

## Exigeances techniques et normes de codage
- Langage : C (Standard à partir de C99)
- Indentation : 3 espaces (pas de tabulations)
- Variables et fonctions en `snake_case`
- Fonctions : Maximun 10 lignes par fonction, commentées et bien nommées
- Code modulaire (header `.h`, fichiers `.c`)
- Les erreurs systèmes doivent être gérées correctement
- Serveur de compiliation: java.labunix.uqam.ca (CodeMS et mot de passe requis)
- Utilisation de branches avec `merge request`
- Couverture de test ≥ 80%
- CI via `.gitlab-ci.yml`
- La structure de données utilisée pour assembler les paquets et les messages à partir des paquets doit être une liste simplement chaînée (allouée dynamiquement).
- Les champs `data` des paquets et des messages doivent être alloués dynamiquement
- Fournir un Makefile qui exprime les dépendances de façon complète
- Compilation : Sans erreur et sans avertissement 
- Fournir un fichier `.gitignore` en fonction de votre environnement de développemen

## Gestion des erreurs

Le programme gère les erreurs suivantes :
- Allocation mémoire : Vérification de toutes les allocations dynamiques
- Paquets invalides : ID incohérents, séquences manquantes
- Fichiers : Échec d'ouverture/écriture
- Format JSON : Erreurs de génération du fichier de sortie

#### Codes de retour

```c
typedef enum {
   SUCCESS = 0,                    // Opération réussie sans erreur
   ERROR_MEMORY_ALLOCATION = 1,    // Échec d'allocation mémoire (malloc/calloc)
   ERROR_INVALID_PACKET = 2,       // Paquet invalide ou données corrompues
   ERROR_FILE_ACCESS = 3,          // Problème d'accès aux fichiers (lecture/écriture)
   ERROR_JSON_FORMAT = 4,          // Erreur lors de la génération du format JSON
   ERROR_DUPLICATE_PACKET = 5      // Paquet en doublon détecté (même ID + seq)
} ReturnCode;
```

## Tests

- Tests unitaires avec `Cunit` dans le dossier `tests/`, et tests fonctionnels avec `bats` dans `tests/bats/`.
- Objectif de couverture : 80%
- La qualité du code de test et la pertinence des tests seront évaluées

#### Tests unitaires (CUnit)

- Tests des structures de données
- Tests d'allocation/libération mémoire
- Tests de reconstruction de messages
- Tests de gestion des erreurs

#### Tests fonctionnels (Bats)

- Tests d'exécution complète
- Tests avec différents formats d'entrée
- Tests de génération de statistiques
- Tests de cas d'erreur

#### Exécution des tests
```sh
make test-unit         # Tests unitaires uniquement
make test-func         # Tests fonctionnels uniquement
make test             # Tous les tests
make coverage         # Couverture de code (objectif: 80%)
```

## Dépôt GitLab
### Configuration du dépôt

- Nom du dépôt : e25-inf3135-tp2 (exactement)
- URL : https://gitlab.info.uqam.ca/utilisateur/e25-inf3135-tp2 où `utilisateur`
  doit être remplacé par votre identifiant
- Visibilité : `Privé` (`Penalité : -50%`)
- Accès Maintainer : `Axel` et `@dogny_g` (`Penalité : -50%`)
- Votre dépôt doit être un `fork` de [ce projet](https://gitlab.info.uqam.ca/inf3135-sdo/e25-inf3135-tp2)

### Structure minimale du dépôt

Voici une suggestion de structure minimale pour votre projet.
```sh
e25-tp2-inf3135/
├── src/
├── include/
├── tests/
│   ├── unit/
│   └── bats/
├── data/
│   ├── resources/
│   └── db/
├── stats.txt
├── Makefile
├── README.md
├── .gitignore
└── .gitlab-ci.yml
```

## Remise
- Dépôt GitLab : `https://gitlab.info.uqam.ca/<utilisateur>/e25-inf3135-tp2`
- Branche `master` sera celle corrigée.
- Remise automatique le **6 juillet 2025 à 23h55**.
- Important : Tous les commits après cette date ne seront pas considérés

## Barème (Total: 100 points)

| Critère | Points | Détails |
|---------|--------|-------------|
| **Fonctionnalité** | 50 | Programmes compilent et affichent les résultats attendus|
| **Utilisation de Git** | 10 |Commits atomiques, .gitignore, branches, merge requests, messages significatifs |
| **Tests** | 20 | CUnit et Bats, pertinence des cas, code de test propre, couverture 80% |
| **Qualité/Documentation/CI** | 20 | README.md, Makefile, GitLab-CI, qualité du code |
| **TOTAL** | **100** | **100%** |

---

## Détails des critères

**Fonctionnalité (50 points)** : Tous les programmes compilent et affichent les résultats attendus.

**Utilisation de Git (10 points)**: Les modifications sont réparties en commits atomiques. Le fichier .gitignore est complet. Utilisation des branches et des requêtes d'intégration (merge request). Les messages de commit sont significatifs et uniformes.

**Tests (20 points)** : Bonne utilisation des cadres de test Cunit et Bats, pertinence des cas de tests, le code de test est propre avec une couverture de tests de 80 % sur le projet.

**Makefile, Documentation, GitLab-CI, Qualité du code (20 points)** :

- **Documentation** : Le fichier README.md est complet et respecte le format Markdown. Il explique comment compiler et exécuter vos programmes.

- **Makefile** : Le Makefile qui met en œuvre de façon adéquate, la construction de votre logiciel et qui génère la documentation en html.

- **GitLab-CI** : Votre projet doit supporter le système d'intégration continue de GitLab (GitLab-CI) qui construit et roule tous vos tests à chaque commit sur la branche principale.

- **Qualité du code** : Lisibilité, uniformité, testabilité


## Cas de tests

### Test 1 : Cas simple sans chevauchement
Fichier : `test1_no_overlap.txt`
```c
Packet0: ID = 1, seq = 0, term = 0, size = 5, offset = 0, data = Hello
Packet1: ID = 1, seq = 1, term = 0, size = 1, offset = 5, data =  
Packet2: ID = 1, seq = 2, term = 1, size- = 5, offset = 6, data = World
```
- Message attendu : `Hello World` (11 caractères)
- Chevauchements : 0

### Test 2 : Message court avec 1 chevauchement
Fichier : `test2_one_overlap.txt`
```c
Packet0: ID = 2, seq = 0, term = 0, size = 8, offset = 0, data = Program
Packet1: ID = 2, seq = 1, term = 1, size = 7, offset = 4, data = gramming
```
- Message attendu : `Programming` (11 caractères)
- Chevauchements : 1 (`gram` positions 4-7)

### Test 3 : Message moyen avec 2 chevauchements
Fichier : `test3_two_overlaps.txt`
```c
Packet0: ID = 3, seq = 0, term = 0, size = 10, offset = 0, data = Computer S
Packet1: ID = 3, seq = 1, term = 0, size = 12, offset = 8, data = er Science is
Packet2: ID = 3, seq = 2, term = 1, size = 8, offset = 17, data = ce is fun
```
- Message attendu : `Computer Science is fun` (23 caractères)
- Chevauchements : 2
   - `er S` positions 8-11
   - `ce is` positions 17-21


### Test 4 : Paquets en désordre avec 1 chevauchement
Fichier : `test4_disorder_one_overlap.txt`
```c
Packet2: ID = 4, seq = 2, term = 1, size = 9, offset = 15, data = structure
Packet0: ID = 4, seq = 0, term = 0, size = 12, offset = 0, data = Data structu
Packet1: ID = 4, seq = 1, term = 0, size = 11, offset = 9, data = ructure and
```
- Message attendu : `Data structure and` (18 caractères)
- Chevauchements : 1 (`ructu` positions 9-13)

### Test 5 : Message long avec 3 chevauchements
Fichier : `test5_three_overlaps.txt`
```c
Packet0: ID = 5, seq = 0, term = 0, size = 15, offset = 0, data = The quick brown
Packet1: ID = 5, seq = 1, term = 0, size = 13, offset = 10, offset = brown fox jum
Packet2: ID = 5, seq = 2, term = 0, size = 14, offset = 19, data = fox jumps over
Packet3: ID = 5, seq = 3, term = 1, size = 13, offset = 29, data = ps over a dog
```
- Message attendu : `The quick brown fox jumps over a dog` (36 caractères)
- Chevauchements : 3
   - `brown` positions 10-14
   - `fox jum` positions 19-25
   - `ps over` positions 29-35


### Test 6 : Messages multiples avec doublons
Fichier : `test6_multiple_messages.txt`
```c
Packet0: ID = 6, seq = 0, term = 1, size = 7, offset = 0, data = Message
Packet1: ID = 7, seq = 0, term = 0, size = 9, offset = 0, data = Algorithm
Packet0: ID = 6, seq = 0, term = 1, size = 7, offset = 0, data = Message
Packet2: ID = 7, seq = 1, term = 1, size = 10, offset = 6, data = rithm test
```
- Messages attendus : 
   - Message ID=6: `Message` (7 caractères)
   - Message ID=7: `Algorithm test` (13 caractères)
- Chevauchements : 1 dans message ID=7 (`rithm` positions 6-10)
- Doublons : 1 (Packet0 ID=6 dupliqué)

### Test 7 : Message complexe avec 4 chevauchements
Fichier : `test7_four_overlaps.txt`
```c
Packet0: ID = 8, seq = 0, term = 0, size = 18, offset = 0, data = Software engineeri
Packet1: ID = 8, seq = 1, term = 0, size = 20, offset = 12, data = engineering requires
Packet2: ID = 8, seq = 2, term = 0, size = 19, offset = 26, data = quires good design
Packet3: ID = 8, seq = 3, term = 0, size = 17, offset = 38, data = design and coding
Packet4: ID = 8, seq = 4, term = 1, size = 15, offset = 49, data = and coding best
```
- Message attendu : `Software engineering requires good design and coding best` (57 caractères)
- Chevauchements : 4
   - `engineeri` positions 12-20
   - `quires` positions 26-31
   - `design` positions 38-43
   - `and coding` positions 49-58


### Test 8 : Cas complexe avec multiples messages et chevauchements
Fichier : `test8_complex_multiple.txt`
```c
Packet1: ID = 10, seq = 1, term = 0, size = 14, offset = 8, data = testing is very
Packet0: ID = 9, seq = 0, term = 0, size = 10, offset = 0, data = Unit testi
Packet2: ID = 10, seq = 2, term = 1, size = 11, offset = 17, data = is very hard
Packet1: ID = 9, seq = 1, term = 1, size = 8, offset = 5, data = testing!
Packet0: ID = 10, seq = 0, term = 0, size = 12, offset = 0, data = Unit testing
```
- Messages attendus : 
   - Message ID=9: `Unit testing!` (13 caractères), 1 chevauchement
   - Message ID=10: `Unit testing is very hard` (25 caractères), 2 chevauchements

### Test 9 : Message très long avec chevauchements complexes
Fichier : `test9_very_long.txt`
```c
Packet0: ID = 11, seq = 0, term = 0, size = 25, offset = 0, data = Distributed systems requi
Packet1: ID = 11, seq = 1, term = 0, size = 28, offset = 20, data = systems require careful plann
Packet2: ID = 11, seq = 2, term = 0, size = 26, offset = 42, data = careful planning and design
Packet3: ID = 11, seq = 3, term = 0, size = 24, offset = 61, data = ning and design for scal
Packet4: ID = 11, seq = 4, term = 1, size = 20, offset = 77, data = design for scalability
```
- Message attendu : `Distributed systems require careful planning and design for scalability` (73 caractères)
- Chevauchements : 4 complexes avec overlaps multiples

### Test 10 : Cas extrême avec désordre et multiples chevauchements
Fichier : `test10_extreme_case.txt`
```c
Packet3: ID = 12, seq = 3, term = 0, size = 22, offset = 45, data = performance optimizatio
Packet1: ID = 12, seq = 1, term = 0, size = 26, offset = 15, data = systems architecture requi
Packet4: ID = 12, seq = 4, term = 1, size = 18, offset = 62, data = optimization is key
Packet0: ID = 12, seq = 0, term = 0, size = 20, offset = 0, data = Modern computer syste
Packet2: ID = 12, seq = 2, term = 0, size = 25, offset = 35, data = architecture requires good
Packet5: ID = 13, seq = 0, term = 1, size = 12, offset = 0, data = Simple test!
Packet1: ID = 12, seq = 1, term = 0, size = 26, offset = 15, data = systems architecture requi
```
- Messages attendus : 
   - Message ID=12: `Modern computer systems architecture requires good performance optimization is key` (79 caractères), 4 chevauchements
   - Message ID=13: `Simple test!` (12 caractères), 0 chevauchement,  Doublons: 1 (Packet1 ID=12 dupliqué), Paquets en désordre: Oui

### Test 11 : 4 messages avec complexité variée
Fichier : `test11_four_messages.txt`
```c
Packet0: ID = 15, seq = 0, term = 1, size = 8, offset = 0, data = Message1
Packet1: ID = 16, seq = 1, term = 1, size = 10, offset = 5, data = sage2 test
Packet0: ID = 16, seq = 0, term = 0, size = 8, offset = 0, data = Message
Packet2: ID = 17, seq = 2, term = 1, size = 7, offset = 12, data = rd test
Packet0: ID = 17, seq = 0, term = 0, size = 8, offset = 0, data = Message
Packet1: ID = 17, seq = 1, term = 0, size = 9, offset = 6, data = age3 thi
Packet0: ID = 18, seq = 0, term = 0, size = 12, offset = 0, data = Final messag
Packet1: ID = 18, seq = 1, term = 1, size = 8, offset = 8, data = message4
```
- Messages attendus : 
   - Message ID=15: `Message1` (8 caractères), 0 chevauchement
   - Message ID=16: `Message2 test` (13 caractères), 1 chevauchement
   - Message ID=17: `Message3 third test` (19 caractères), 2 chevauchements
   - Message ID=18: `Final message4` (14 caractères), 1 chevauchement


### Test 12 : 5 messages avec doublons et désordre
Fichier : `test12_five_messages.txt`
```c
Packet2: ID = 22, seq = 2, term = 1, size = 8, offset = 10, data = database
Packet0: ID = 20, seq = 0, term = 1, size = 5, offset = 0, data = First
Packet1: ID = 21, seq = 1, term = 1, size = 9, offset = 6, data = cond task
Packet0: ID = 21, seq = 0, term = 0, size = 9, offset = 0, data = Second ta
Packet1: ID = 22, seq = 1, term = 0, size = 8, offset = 5, data = rd datab
Packet0: ID = 22, seq = 0, term = 0, size = 8, offset = 0, data = Third da
Packet0: ID = 23, seq = 0, term = 0, size = 10, offset = 0, data = Fourth tes
Packet1: ID = 23, seq = 1, term = 1, size = 5, offset = 7, data = test
Packet0: ID = 24, seq = 0, term = 0, size = 8, offset = 0, data = Last one
Packet1: ID = 24, seq = 1, term = 1, size = 7, offset = 5, data = one end
Packet0: ID = 21, seq = 0, term = 0, size = 9, offset = 0, data = Second ta
```
- Messages attendus : 
   - Message ID=20: `First` (5 caractères), 0 chevauchement
   - Message ID=21: `Second task` (11 caractères), 1 chevauchement
   - Message ID=22: `Third database` (14 caractères), 2 chevauchements
   - Message ID=23: `Fourth test` (11 caractères), 1 chevauchement
   - Message ID=24: `Last one end` (12 caractères), 1 chevauchement, Doublons: 1 (Packet0 ID=21) 


### Test 13 : 6 messages avec chevauchements complexes
Fichier : `test13_six_messages.txt`
```c
Packet0: ID = 30, seq = 0, term = 0, size = 12, offset = 0, data = Algorithm an
Packet1: ID = 30, seq = 1, term = 1, size = 10, offset = 8, data = thm and DS
Packet0: ID = 31, seq = 0, term = 0, size = 15, offset = 0, data = Data structures
Packet1: ID = 31, seq = 1, term = 0, size = 13, offset = 10, data = structures ar
Packet2: ID = 31, seq = 2, term = 1, size = 11, offset = 20, data = ures are fun
Packet0: ID = 32, seq = 0, term = 0, size = 14, offset = 0, data = Object oriente
Packet1: ID = 32, seq = 1, term = 1, size = 16, offset = 10, data = riented programm
Packet0: ID = 33, seq = 0, term = 1, size = 17, offset = 0, data = Simple short msg
Packet0: ID = 34, seq = 0, term = 0, size = 13, offset = 0, data = Software deve
Packet1: ID = 34, seq = 1, term = 0, size = 15, offset = 9, data = are development
Packet2: ID = 34, seq = 2, term = 1, size = 12, offset = 20, data = pment is art
Packet0: ID = 35, seq = 0, term = 0, size = 11, offset = 0, data = Final chall
Packet1: ID = 35, seq = 1, term = 1, size = 12, offset = 7, data = challenge ok
```
- Messages attendus : 
   - Message ID=30: `Algorithm and DS` (16 caractères), 1 chevauchement
   - Message ID=31: `Data structures are fun` (23 caractères), 2 chevauchements
   - Message ID=32: `Object oriented programm` (24 caractères), 1 chevauchement
   - Message ID=33: `Simple short msg` (16 caractères), 0 chevauchement
   - Message ID=34: `Software development is art` (27 caractères), 2 chevauchements
   - Message ID=35: `Final challenge ok` (18 caractères), 1 chevauchement


### Test 14 : 7 messages avec forte complexité
Fichier : `test14_seven_messages.txt`
```c
Packet3: ID = 43, seq = 3, term = 1, size = 8, offset = 24, data = networks
Packet0: ID = 40, seq = 0, term = 1, size = 6, offset = 0, data = Quick1
Packet1: ID = 41, seq = 1, term = 1, size = 8, offset = 4, data = ick2 end
Packet0: ID = 41, seq = 0, term = 0, size = 7, offset = 0, data = Quick2
Packet2: ID = 42, seq = 2, term = 1, size = 10, offset = 12, data = puter nets
Packet0: ID = 42, seq = 0, term = 0, size = 8, offset = 0, data = Computer
Packet1: ID = 42, seq = 1, term = 0, size = 9, offset = 6, data = uter comp
Packet0: ID = 43, seq = 0, term = 0, size = 12, offset = 0, data = Distributed
Packet1: ID = 43, seq = 1, term = 0, size = 11, offset = 8, data = ributed sys
Packet2: ID = 43, seq = 2, term = 0, size = 12, offset = 16, data = ted systems
Packet0: ID = 44, seq = 0, term = 0, size = 14, offset = 0, data = Machine learni
Packet1: ID = 44, seq = 1, term = 1, size = 10, offset = 10, data = learning AI
Packet0: ID = 45, seq = 0, term = 1, size = 11, offset = 0, data = Short test5
Packet0: ID = 46, seq = 0, term = 0, size = 16, offset = 0, data = Cybersecurity an
Packet1: ID = 46, seq = 1, term = 0, size = 15, offset = 12, data = security and pr
Packet2: ID = 46, seq = 2, term = 1, size = 12, offset = 23, data = and privacy
```
- Messages attendus : 
   - Message ID=40: `Quick1` (6 caractères), 0 chevauchement
   - Message ID=41: `Quick2 end` (10 caractères), 1 chevauchement
   - Message ID=42: `Computer computer nets` (21 caractères), 2 chevauchements
   - Message ID=43: `Distributed systems networks` (28 caractères), 3 chevauchements
   - Message ID=44: `Machine learning AI` (19 caractères), 1 chevauchement
   - Message ID=45: `Short test5` (11 caractères), 0 chevauchement
   - Message ID=46: `Cybersecurity and privacy` (25 caractères), 2 chevauchements


### Test 15 : 8 messages avec cas extrême
Fichier : `test15_eight_messages.txt`
```c
Packet2: ID = 52, seq = 2, term = 1, size = 9, offset = 15, data = base tech
Packet0: ID = 50, seq = 0, term = 1, size = 4, offset = 0, data = Msg1
Packet1: ID = 51, seq = 1, term = 1, size = 6, offset = 3, data = g2 end
Packet0: ID = 51, seq = 0, term = 0, size = 5, offset = 0, data = Msg2
Packet1: ID = 52, seq = 1, term = 0, size = 10, offset = 8, data = ata databa
Packet0: ID = 52, seq = 0, term = 0, size = 12, offset = 0, data = Big data dat
Packet3: ID = 53, seq = 3, term = 1, size = 11, offset = 30, data = and testing
Packet0: ID = 53, seq = 0, term = 0, size = 15, offset = 0, data = Quality assuran
Packet1: ID = 53, seq = 1, term = 0, size = 14, offset = 11, data = assurance test
Packet2: ID = 53, seq = 2, term = 0, size = 13, offset = 21, data = test and test
Packet0: ID = 54, seq = 0, term = 0, size = 13, offset = 0, data = Cloud computi
Packet1: ID = 54, seq = 1, term = 1, size = 10, offset = 9, data = computing!
Packet0: ID = 55, seq = 0, term = 1, size = 12, offset = 0, data = Simple msg55
Packet2: ID = 56, seq = 2, term = 1, size = 10, offset = 15, data = blockchain
Packet0: ID = 56, seq = 0, term = 0, size = 10, offset = 0, data = Crypto and
Packet1: ID = 56, seq = 1, term = 0, size = 11, offset = 7, data = and blockch
Packet0: ID = 57, seq = 0, term = 0, size = 18, offset = 0, data = Internet of things
Packet1: ID = 57, seq = 1, term = 0, size = 15, offset = 12, data = of things and I
Packet2: ID = 57, seq = 2, term = 1, size = 8, offset = 23, data = and IoT!
Packet0: ID = 51, seq = 0, term = 0, size = 5, offset = 0, data = Msg2
```
- Messages attendus : 
   - Message ID=50: `Msg1` (4 caractères), 0 chevauchement
   - Message ID=51: `Msg2 end` (8 caractères), 1 chevauchement
   - Message ID=52: `Big data database tech` (22 caractères), 2 chevauchements
   - Message ID=53: `Quality assurance test and testing` (34 caractères), 3 chevauchements
   - Message ID=54: `Cloud computing!` (16 caractères), 1 chevauchement
   - Message ID=55: `Simple msg55` (12 caractères), 0 chevauchement
   - Message ID=56: `Crypto and blockchain` (21 caractères), 2 chevauchements
   - Message ID=57: `Internet of things and IoT!` (27 caractères), 2 chevauchements, Doublons: 1 (Packet0 ID=51) Paquets en désordre: Oui 

### Statistiques attendues pour le cas de test : test15 (`test15_eight_messages.txt`) 

```c
=== STATISTIQUES ===
Paquets reçus: 20
Paquets dupliqués: 1
Messages avec chevauchement: 6
  - Message ID 51: 1 chevauchement
  - Message ID 52: 2 chevauchements
  - Message ID 53: 3 chevauchements
  - Message ID 54: 1 chevauchement
  - Message ID 56: 2 chevauchements
  - Message ID 57: 2 chevauchements
Messages sans chevauchement: 2
Message avec le plus de paquets: ID 53 (4 paquets)
Messages totaux: 8
```