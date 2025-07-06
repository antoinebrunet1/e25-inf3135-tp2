# Tp2 - été 2025 :  Observations brouillées


## Identification

| Description    | Valeur               |
|----------------|----------------------|
| Prénom         | Antoine              |
| Nom            | Brunet               |
| Code permanent | BRUA01129701         |
| Cours          | INF3135              |
| Session        | Été 2025             |
| Enseignant     | Gnagnely Serge Dogny |

## Description du projet

Ce projet a pour objectif de rendre les rapports d'une station d'observation météorologique touchée par un éclaire à
nouveau utilisables.

## Usage

On peut compiler le programme avec la commande `make`.

On peut exécuter le programme en mode standard avec les commandes

```shell
./scrambled_obs file
```

ou

```shell
./scrambled_obs < file
```

où `file` est le fichier texte des messages. Ceci affiche le JSON des messages et enregistre le JSON des messages dans
`db.json`.

On peut exécuter le programme en mode statistiques avec la commandes

```shell
./scrambled_obs file -S file
```

où le 1er `file` est le fichier texte des messages et le 2e `file` est le fichier où les statistiques sont enregistrées.
De plus, ceci affiche le JSON des messages et enregistre le JSON des messages dans `db.json`.

## Dépendances

Ce projet utilise la librairie Jansson, qui permet de facilement manipuler des données sous le format JSON en C.

## Technologies

Ce projet utilise les technologies suivantes :

* Le language de programmation C
* CUnit (un framework de tests unitaires pour C)
* Bats (un framework de tests)
* Le format JSON (à l'aide de la librairie Jansson)
* `gcov` (une commande pour connaître la couverture des tests)
* pandoc (pour produire de la documentation HTML)
* GitLab CI (utilisé avec `.gitlab-ci.yml` pour l'intégration continue)

## Vérifications et état votre projet

Indiquez tous les éléments qui ont été complétés dans la liste ci-bas en
insérant un `X` entre les crochets. Si un élément n'a pas été complété,
expliquez pourquoi.

* [X] Le nom du dépôt GitLab est exactement `e25-inf3135-tp2`
* [X] L'URL du dépôt GitLab est exactement (remplacer `utilisateur` par votre
  nom identifiant GitLab) `https://gitlab.info.uqam.ca/inf3135-sdo/e25-inf3135-tp2`
* [X] Les utilisateurs `Axel` et `dogny_g` ont accès au projet en mode `Maintainer`
* [X] Le dépôt GitLab est un *fork* de [ce
  dépôt](`https://gitlab.info.uqam.ca/inf3135-sdo/e25-inf3135-tp2`)
* [X] Le dépôt GitLab est **privé**
* [X] Le dépôt contient au moins un fichier `.gitignore`.
* [X] Ajouter des sections jugées nécéssaires à ce fichier `README.md` pour documenter votre projet.
* [X] Le fichier `Makefile` permet de compiler et de générer la documentation.
* [X] Le fichier `.gitlab-ci.yml` est fournit et permet au moins de compilier et d'exécuter les tests `Bats` et `CUnit`.


