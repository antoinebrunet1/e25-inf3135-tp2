#include "scrambled_obs.h"

/*
##################################################
||                                              ||
|| Début des déclarations des types auxiliaires ||
||                                              ||
##################################################
*/

typedef struct {
   int     ID;      // Identifiant du message parent
   int     seq;     // Numéro de séquence dans le message
   char    term;    // Indicateur de terminaison (1=dernier paquet)
   size_t  size;    // Taille des données du paquet
   size_t  offset;  // Position de début dans le message final
   char   *data;    // Données du paquet (allouées dynamiquement)
} Packet;

typedef struct {
   int          ID;       // Identifiant unique du message
   size_t       size;     // Taille totale des données reconstituées
   char        *data;     // Données complètes reconstituées (allouées dynamiquement)
   Packet      *packets;  // Pointeur vers les paquets
} Message;

/*
################################################
||                                            ||
|| Fin des déclarations des types auxiliaires ||
||                                            ||
################################################
*/
