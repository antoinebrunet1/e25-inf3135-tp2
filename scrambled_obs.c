#include "scrambled_obs.h"

#include "pile_packets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/*
################################################
||                                            ||
||Début des déclarations des types auxiliaires||
||                                            ||
################################################
*/

typedef enum {
   SUCCESS = 0,                    // Opération réussie sans erreur
   ERROR_MEMORY_ALLOCATION = 1,    // Échec d'allocation mémoire (malloc/calloc)
   ERROR_INVALID_PACKET = 2,       // Paquet invalide ou données corrompues
   ERROR_FILE_ACCESS = 3,          // Problème d'accès aux fichiers (lecture/écriture)
   ERROR_JSON_FORMAT = 4,          // Erreur lors de la génération du format JSON
   ERROR_DUPLICATE_PACKET = 5,     // Paquet en doublon détecté (même ID + seq)
   ERROR_INVALID_ARGUMENTS = 6
} ReturnCode;

/*
##############################################
||                                          ||
||Fin des déclarations des types auxiliaires||
||                                          ||
##############################################
*/

/*
#######################################################################
||                                                                   ||
||Début des déclarations et implémentations des fonctions auxiliaires||
||                                                                   ||
#######################################################################
*/

/**
 * Crée un pointeur avec malloc avec la taille spécifiée et gère l'erreur avec un message sur la sortie d'erreur
 * standard et un code de sortie s'il n'y a plus d'espace mémoire.
 *
 * @param size Le nombre d'octets à réserver
 * @return Le pointeur créé
 */
void *malloc_avec_gestion_erreurs(size_t size) {
   void *resultat = malloc(size);

   if (resultat == NULL) {
      fprintf(stderr, "Erreur : Échec d'allocation mémoire\n");
      exit(ERROR_MEMORY_ALLOCATION);
   }

   return resultat;
}

/**
 * Remplit l'attribut data d'un packet donné avec le data donné.
 *
 * @param data Le data
 * @param packet Le packet
 */
void remplir_data_dans_packet(const char *data, Packet *packet) {
   // J'utilise 247 au lieu de 256 parce que je sais qu'il n'y aura pas "Packet", au moins un chiffre et ": ".
   packet->data = malloc_avec_gestion_erreurs(247);
   strcpy(packet->data, data);
}

/**
 * Retourne la valeur d'une paire nom/valeur provenant d'une ligne lue correspondant à un packet.
 *
 * @param token La valeur d'une paire nom/valeur provenant d'une ligne lue correspondant à un packet
 * @return La valeur d'une paire nom/valeur provenant d'une ligne lue correspondant à un packet
 */
char *obtenir_valeur(const char *token) {
   return strchr(token, '=') + 2;
}

/**
 * Retourne la partie après ": " d'une ligne donnée lue.
 *
 * @param ligne La ligne lue
 * @return La partie après ": " d'une ligne donnée lue
 */
char *obtenir_chaine_attributs(const char* ligne) {
   // J'utilise 247 au lieu de 256 parce que je sais qu'il n'y aura pas "Packet", au moins un chiffre et ": ".
   char *attributs = malloc_avec_gestion_erreurs(247);
   const char *partie_des_attributs = strchr(ligne, ':');
   // + 2 pour sauter ": "
   strncpy(attributs, partie_des_attributs + 2, 247);

   return attributs;
}

/**
 * Remplit les attributs d'un packet donné à partir de la ligne donnée lue correspondant à ce packet.
 *
 * @param ligne La ligne lue correspondant au packet donnée
 * @param packet Le packet
 */
void remplir_attributs_dans_packet(const char* ligne, Packet *packet) {
   char *attributs = obtenir_chaine_attributs(ligne);
   packet->ID = atoi(obtenir_valeur(strtok(attributs, ",")));
   packet->seq = atoi(obtenir_valeur(strtok(NULL, ",")));
   packet->term = obtenir_valeur(strtok(NULL, ","))[0];
   packet->size = (size_t) atoi(obtenir_valeur(strtok(NULL, ",")));
   packet->offset = (size_t) atoi(obtenir_valeur(strtok(NULL, ",")));
   remplir_data_dans_packet(obtenir_valeur(strtok(NULL, ",")), packet);
   free(attributs);
}

/**
 * Empile un packet lu sur une pile donnée à partir de la ligne correspondant à ce packet.
 *
 * @param ligne La ligne correspondant au packet lu
 * @param pile La pile
 */
void empiler_packet(const char *ligne, pile_packets *pile) {
   Packet *packet = malloc_avec_gestion_erreurs(sizeof(Packet));
   remplir_attributs_dans_packet(ligne, packet);
   empiler_sur_pile_de_packets(pile, packet);
}

/**
 * Emplie les packets lus sur une pile donnée.
 *
 * @param stream Le stream
 * @param pile La pile
 */
void empiler_packets(FILE* stream, pile_packets *pile) {
   char *ligne = malloc_avec_gestion_erreurs(256);
   initialiser_pile_de_packets(pile);

   while (fgets(ligne, 256, stream)) {
      // Supprime le saut de ligne s'il y en a un.
      ligne[strcspn(ligne, "\n")] = '\0';
      empiler_packet(ligne, pile);
   }

   free(ligne);
}

/**
 * Valide que le descripteur de fichier du fichier n'est pas null.
 *
 * @param fichier Le fichier
 */
void valider_fichier(const FILE *fichier) {
   if (fichier == NULL) {
      fprintf(stderr, "Erreur : %s\n", strerror(errno));
      exit(ERROR_FILE_ACCESS);
   }
}

/**
 * Remplit une pile de packets donnée avec les packets lus.
 *
 * @param argc Le nombre d'arguments du programme
 * @param argv Les arguments du programme
 * @param pile La pile
 */
void remplir_packets_lus(const int argc, const char *argv[], pile_packets *pile) {
   if (argc == 1) {
      empiler_packets(stdin, pile);
   } else { // Si argc == 2
      FILE *fichier = fopen(argv[1], "r");
      valider_fichier(fichier);
      empiler_packets(fichier, pile);
      fclose(fichier);
   }
}

/**
 * Valide que le nombre d'arguments du programme n'est pas supérieur à 2.
 *
 * @param argc Le nombre d'arguments du programme
 */
void valider_arguments_main(const int argc) {
   if (argc > 2) {
      fprintf(stderr, "Erreur : Le nombre d'arguments (excluant le nom de l'exécutable ne doit pas dépasser 2\n");
      exit(ERROR_INVALID_ARGUMENTS);
   }
}

/**
 * Fonction principale du programme
 *
 * @param argc Le nombre d'arguments
 * @param argv Les arguments
 * @return 0
 */
int main(const int argc, const char *argv[]) {
   valider_arguments_main(argc);
   pile_packets *pile = malloc_avec_gestion_erreurs(sizeof(pile_packets));
   remplir_packets_lus(argc, argv, pile);
   supprimer_pile_de_packets(pile);
   free(pile);

   return SUCCESS;
}

/*
#####################################################################
||                                                                 ||
||Fin des déclarations et implémentations des fonctions auxiliaires||
||                                                                 ||
#####################################################################
*/
