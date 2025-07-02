/**
* Ce programme a pour but de rendre les rapports d'une station d'observation météorologique qui a été touchée par un
 * éclaire à nouveau utilisables.
 *
 * @author Antoine Brunet
 */
#ifndef SCRAMBLED_OBS_H
#define SCRAMBLED_OBS_H
#include "pile_packets.h"
#include <stddef.h>

/*
####################################
||                                ||
||Début des déclarations des types||
||                                ||
####################################
*/

typedef struct pile_packets pile_packets;

typedef struct Packet {
   int     ID;      // Identifiant du message parent
   int     seq;     // Numéro de séquence dans le message
   char    term;    // Indicateur de terminaison (1=dernier paquet)
   size_t  size;    // Taille des données du paquet
   size_t  offset;  // Position de début dans le message final
   char   *data;    // Données du paquet (allouées dynamiquement)
} Packet;

typedef struct {
   int           ID;       // Identifiant unique du message
   size_t        size;     // Taille totale des données reconstituées
   char         *data;     // Données complètes reconstituées (allouées dynamiquement)
   pile_packets *packets;  // Pointeur vers les paquets
} Message;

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
 * Place le prochain Packet dans le paramètre p.
 * Le champ data du Packet est alloué dynamiquement.
 *
 * @param p: Pointeur vers le packet à remplir
 * @return: Le nombre de paquets retournés (0 ou 1).
 *          Une valeur de 0 signifie qu'il n'y a plus de paquets.
 */
int get_packet(Packet* p);

/**
 * Vérifie la somme de contrôle (« checksum ») de la charge utile du message.
 *
 * @param m: Message à vérifier
 * @return: Zéro (0) si la somme de contrôle calculée est invalide, non nul sinon.
 */
int message_verify(const Message* m);

/**
 * Insère un message complet à la base de données. Les messages doivent être
 * insérés par ordre croissant de numéro d'identification (ID).
 * Les champs data et packets sont alloués dynamiquement.
 *
 * @param m: Message à commettre
 * @return: 1 si inséré, 0 sinon
 */
int message_commit(const Message* m);

/*
####################################################
||                                                ||
||Fin des déclarations des fonctions « publiques »||
||                                                ||
####################################################
*/

#endif