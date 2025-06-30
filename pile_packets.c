#include "pile_packets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
#######################################################################
||                                                                   ||
||Début des déclarations et implémentations des fonctions auxiliaires||
||                                                                   ||
#######################################################################
*/

/**
 * Valide que la pile n'est pas vide pour pop.
 *
 * @param pile La pile
 */
void valider_pour_pop(const pile_packets *pile) {
   if (pile_de_packets_est_vide(pile)) {
      fprintf(stderr, "Erreur : Ne peut pas pop d'une pile vide\n");
      exit(1);
   }
}

/*
#####################################################################
||                                                                 ||
||Fin des déclarations et implémentations des fonctions auxiliaires||
||                                                                 ||
#####################################################################
*/

/*
#########################################################
||                                                     ||
||Début des implémentations des fonctions « publiques »||
||                                                     ||
#########################################################
*/

void initialiser_pile_de_packets(pile_packets *pile) {
   pile->premier = NULL;
   pile->taille = 0;
}

void empiler_sur_pile_de_packets(pile_packets *pile, Packet *packet) {
   struct chainon_pile_packets *chainon = malloc(sizeof(struct chainon_pile_packets));
   chainon->packet = packet;
   chainon->suivant = pile->premier;
   pile->premier = chainon;
   ++pile->taille;
}

bool pile_de_packets_est_vide(const pile_packets *pile) {
   return pile->taille == 0;
}

Packet pop_chainon_de_pile_de_packets(pile_packets *pile) {
   valider_pour_pop(pile);
   Packet packet = *(pile->premier->packet);
   struct chainon_pile_packets *chainon = pile->premier;
   pile->premier = chainon->suivant;
   //free(chainon->packet->data);
   free(chainon->packet);
   free(chainon);
   --pile->taille;

   return packet;
}

void supprimer_pile_de_packets(pile_packets *pile) {
   while (!pile_de_packets_est_vide(pile)) {
      pop_chainon_de_pile_de_packets(pile);
   }
}

/*
#######################################################
||                                                   ||
||Fin des implémentations des fonctions « publiques »||
||                                                   ||
#######################################################
*/