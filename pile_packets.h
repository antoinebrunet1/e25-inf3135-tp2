/**
 * Ceci est un module util qui a pour but d'implémenter une pile pour des packets.
 *
 * @author Antoine Brunet
 */
#ifndef PILE_PACKETS_H
#define PILE_PACKETS_H
#include "scrambled_obs.h"

#include <stdbool.h>

/*
####################################
||                                ||
||Début des déclarations des types||
||                                ||
####################################
*/

typedef struct Packet Packet;

struct chainon_pile_packets {
   Packet *packet;
   struct chainon_pile_packets *suivant;
};

typedef struct pile_packets {
   struct chainon_pile_packets* premier;
   unsigned int taille;
} pile_packets;

/*
##################################
||                              ||
||Fin des déclarations des types||
||                              ||
##################################
*/

/*
######################################################
||                                                  ||
||Début des déclarations des fonctions « publiques »||
||                                                  ||
######################################################
*/

/**
 * Initialise la pile.
 *
 * @param pile La pile
 */
void initialiser_pile_de_packets(pile_packets *pile);

/**
 * Empile un chainon avec le packet donné sur une pile donnée.
 *
 * @param pile La pile
 * @param packet Le packet
 */
void empiler_sur_pile_de_packets(pile_packets *pile, Packet *packet);

/**
 * Retourne true seulement si la pile est vide.
 * @param pile La pile
 * @return True seulement si la pile est vide
 */
bool pile_de_packets_est_vide(const pile_packets *pile);

/**
 * Retire le chainon du dessus d'une pile.
 *
 * @param pile La pile
 * @return Le packet du chainon du dessus de la pile
 */
Packet pop_chainon_de_pile_de_packets(pile_packets *pile);

/**
 * Supprime la pile donnée.
 *
 * @param pile La pile
 */
void supprimer_pile_de_packets(pile_packets *pile);

/*
####################################################
||                                                ||
||Fin des déclarations des fonctions « publiques »||
||                                                ||
####################################################
*/

#endif