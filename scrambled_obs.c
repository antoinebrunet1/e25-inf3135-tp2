#include "scrambled_obs.h"

#include "pile_packets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <jansson.h>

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
   ERROR_INVALID_ARGUMENTS = 6,
   ERROR_JSON_FILE_DUMB = 7,
   ERROR_FILE_OPENING = 8,
   ERROR_JSON_FILE_LOADING = 9,
   ERROR_MSG_WITH_ID_NOT_FOUND = 10,
   ERROR_MSG_ID_ALREADY_EXISTS = 11
} ReturnCode;

typedef struct {
   int ID_message;
   int nb_chevauchements;
} chevauchement_t;

typedef struct {
   int ID;
   int nb_packets;
} messsage_avec_le_plus_de_packets_t;

typedef struct {
   int nb_packets_recus;
   int nb_packets_dupliques;
   int nb_messages_avec_chevauchement;
   messsage_avec_le_plus_de_packets_t *messsage_avec_le_plus_de_packets;
   int nb_messages;
   chevauchement_t *chevauchements;
} statistiques_t;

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
 * Retourne le champ ID d'un message.
 * 
 * @param message Le message
 * @return Le champ ID du message
*/
int obtenir_id(json_t *message) {
   return (int) json_integer_value(json_object_get(message, "ID"));
}

/**
 * Fonction de compraison pour l'algorithme de tri QuickSort sur des JSON arrays de messages selon leur champ ID
 * 
 * @param a Le premier objet JSON de message
 * @param b Le deuxième objet JSON de message
 * @return Valeur < 0 si le 1er message doit être placé avant le 2e message, 0 si les messages sont égaux et une valeur
 * > 0 si le 1er message doit être placé après le 2e message.
*/
int comp_pour_qsort_pour_messages(const void *a, const void *b) {
   return (obtenir_id(*(json_t **)a) - obtenir_id(*(json_t **)b));
}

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
      fprintf(stderr, "Erreur : Échec d'allocation mémoire : %s\n", strerror(errno));
      exit(ERROR_MEMORY_ALLOCATION);
   }

   return resultat;
}

/**
 * Met les messages dans le bon ordre dans l'objet JSON root.
 * 
 * @param messages Le JSON array des messages
*/
void mettre_messages_en_ordre_croissant_de_id(json_t *messages) {
   size_t taille_messages = json_array_size(messages);  
   json_t **pointeurs_messages = malloc_avec_gestion_erreurs(taille_messages * sizeof(json_t *));
   for (size_t i = 0; i < taille_messages; i++)
     pointeurs_messages[i] = json_array_get(messages, i);
   qsort(pointeurs_messages, taille_messages, sizeof(json_t *), comp_pour_qsort_pour_messages);
   for (size_t i = 0; i < taille_messages; i++)
      json_array_set(messages, i, pointeurs_messages[i]);
   free(pointeurs_messages);
}

/**
 * Retourne le nombre de packets dans le message à un indice donné.
 * 
 * @param messages Le JSON array des messages
 * @param indice L'indice
 * @return Le nombre de packets dans le message à l'indice donné
*/
int obtenir_nb_packets_dans_message(json_t *messages, int indice) {
   return json_array_size(json_object_get(json_array_get(messages, indice), "packets"));
}

/**
 * Retourne l'indice dans le JSON array messages du message avec le plus de packets.
 * 
 * @param messages Le JSON array des messages
 * @return L'indice dans le JSON array messages du message avec le plus de packets
*/
int obtenir_indice_messsage_avec_le_plus_de_packets(json_t *messages) {
   int max = obtenir_nb_packets_dans_message(messages, 0), indice_max = 0;
   for (unsigned int i = 1; i < json_array_size(messages); i++) {
      if (obtenir_nb_packets_dans_message(messages, i) > max) {
         max = obtenir_nb_packets_dans_message(messages, i);
         indice_max = i;
      }
   }
   return indice_max;
}

/**
 * Retourne la valeur du champ messsage_avec_le_plus_de_packets de la struct qui représente les statistiques.
 * 
 * @param messages Le JSON array des messages
 * @return La valeur du champ messsage_avec_le_plus_de_packets de la struct qui représente les statistiques
*/
messsage_avec_le_plus_de_packets_t *obtenir_messsage_avec_le_plus_de_packets(json_t *messages) {
   int indice = obtenir_indice_messsage_avec_le_plus_de_packets(messages);
   json_t *message = json_array_get(messages, indice);
   messsage_avec_le_plus_de_packets_t *messsage_avec_le_plus_de_packets =
      malloc_avec_gestion_erreurs(sizeof(messsage_avec_le_plus_de_packets_t));
   messsage_avec_le_plus_de_packets->ID = (int) json_integer_value(json_object_get(message, "ID"));
   messsage_avec_le_plus_de_packets->nb_packets = json_array_size(json_object_get(message, "packets"));
   
   return messsage_avec_le_plus_de_packets;
}

/**
 * Remplit les champs manquants (messsage_avec_le_plus_de_packets et nb_messages) de la struct qui représente les
 * statistiques.
 * 
 * @param statistiques La struct qui représente les statistiques
 * @param root L'objet JSON root
 * @param argc Le nombre d'arguments du programme
*/ 
void remplir_statistiques_manquantes(statistiques_t *statistiques, json_t *root, int argc) {
   if (argc != 4) {
      return;
   }
   json_t *messages = json_object_get(root, "messages");
   statistiques->messsage_avec_le_plus_de_packets = obtenir_messsage_avec_le_plus_de_packets(messages);
   statistiques->nb_messages = json_array_size(messages);
}

/**
 * Retourne la data totale d'un message.
 * 
 * @param packets Le JSON array des packets
 * @return La data totale du message
*/
char *obtenir_data_un_message(json_t *packets) {
   char *data_message = malloc_avec_gestion_erreurs(256);
   data_message[0] = '\0';
   for (unsigned int i = 0; i < json_array_size(packets); i++) {
      json_t *packet = json_array_get(packets, i);
      const char *data_packet = json_string_value(json_object_get(packet, "data"));
      strcat(data_message, data_packet);
   }
   return data_message;
}

/**
 * Ajoute le champ data à un message.
 * 
 * @param message L'objet JSON du message
*/
void ajouter_data_un_message(json_t *message) {
   json_t *packets = json_object_get(message, "packets");
   char *data_message = obtenir_data_un_message(packets);
   json_object_set(message, "data", json_string(data_message));
   free(data_message);
}

/**
 * Retourne la taille totale d'un message.
 * 
 * @param packets Le JSON array des packets
 * @return La taille totale du message
*/
int obtenir_size_un_message(json_t *packets) {
   json_t *packet;
   int size_packet, size_message = 0;
   for (unsigned int i = 0; i < json_array_size(packets); i++) {
      packet = json_array_get(packets, i);
      size_packet = (int) json_integer_value(json_object_get(packet, "size"));
      size_message += size_packet;
   }
   return size_message;
}

/**
 * Ajoute le champ size à un message.
 * 
 * @param message L'objet JSON du message
*/
void ajouter_size_un_message(json_t *message) {
   json_t *packets = json_object_get(message, "packets");
   int size = obtenir_size_un_message(packets);
   json_object_set(message, "size", json_integer(size));
}

/**
 * Ajoute les champs size et data à un message.
 * 
 * @param message L'objet JSON du message
*/
void ajouter_size_et_data_un_message(json_t *message) {
   ajouter_size_un_message(message);
   ajouter_data_un_message(message);
}

/**
 * Remplit le champ data de root.
 * 
 * @param root root
 * @param messages Les messages
*/
void ajouter_data_root(json_t *root, json_t *messages) {
   char *data_root = malloc_avec_gestion_erreurs((int) json_integer_value(json_object_get(root, "size")) + 1);
   data_root[0] = '\0';
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      json_t *message = json_array_get(messages, i);
      const char *data_message = json_string_value(json_object_get(message, "data"));
      strcat(data_root, data_message);
   }
   json_t *data_root_json = json_string(data_root);
   json_object_set(root, "data", data_root_json);
   json_decref(data_root_json);
   free(data_root);
}

/**
 * Remplit le champ size de root.
 * 
 * @param root root
 * @param messages Les messages
*/
void ajouter_size_root(json_t *root, json_t *messages) {
   json_t *message;
   int size_root = 0, size_message;
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      message = json_array_get(messages, i);
      size_message = (int) json_integer_value(json_object_get(message, "size"));
      size_root += size_message;
   }
   json_t *size_root_json = json_integer(size_root);
   json_object_set(root, "size", size_root_json);
   json_decref(size_root_json);
}

/**
 * Ajoute les champs size et data à tous les messages.
 * 
 * @param messages Le JSON array des messages
*/
void ajouter_size_et_data_tous_les_messages(json_t *messages) {
   json_t *message;
   
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      message = json_array_get(messages, i);
      ajouter_size_et_data_un_message(message);
   }
}

/**
 * Ajoute les champs size et data à tous les messages.
 * 
 * @param messages Le JSON array des messages
*/
void ajouter_size_et_data(json_t *root, json_t *messages) {
   ajouter_size_et_data_tous_les_messages(messages);
   ajouter_size_root(root, messages);
   ajouter_data_root(root, messages);
}

/**
 * Affiche root avec une indentation de 2.
 * 
 * @param root L'objet JSON root
*/
void montrer_resultat_sur_stdout(json_t *root) {
   char *root_chaine = json_dumps(root, 2);
   if (root_chaine == NULL) {
      fprintf(stderr, "Erreur lors de la génération du format JSON\n");
      exit(ERROR_JSON_FORMAT);
   }
   printf("%s\n", root_chaine);
   free(root_chaine);
}

/**
 * Enregistre dans db.json root avec une indentation de 2.
 * 
 * @param root L'objet JSON root
*/
void enregistrer_resultat_dans_fichier(json_t *root) {
   const char *nom_fichier = "db.json";
   if (json_dump_file(root, nom_fichier, JSON_INDENT(2))) {
      fprintf(stderr, "Erreur de dump de fichier JSON pour la création de db.json\n");
      exit(ERROR_JSON_FILE_DUMB);
   }
}

/**
 * Enregistre dans db.json et affiche root avec une indentation de 2.
 * 
 * @param root L'objet JSON root
*/
void montrer_resultat(json_t *root) {
   enregistrer_resultat_dans_fichier(root);
   montrer_resultat_sur_stdout(root);
}

/**
 * Retourne la nouvelle data pour un packet après la gestion de chevauchement pour ce paquet.
 * 
 * @param packet L'objet JSON de packet
 * @param vraie_taille_packet La vraie taille du packet obtenue après la gestion de chevauchement pour ce paquet
 * @return La nouvelle data pour le packet après la gestion de chevauchement pour ce paquet
*/
char *obtenir_nouvelle_data_packet(json_t *packet, int vraie_taille_packet) {
   const char *data_packet = json_string_value(json_object_get(packet, "data"));
   char *nouvelle_data_packet = malloc_avec_gestion_erreurs(256);
   nouvelle_data_packet[0] = '\0';
   strcpy(nouvelle_data_packet, data_packet);
   nouvelle_data_packet[vraie_taille_packet] = '\0';
   
   return nouvelle_data_packet;
}

/**
 * Met à jour le champs nb_messages_avec_chevauchement de la struct qui représente les statistiques.
 * 
 * @param champ_size_packet Le champs size d'un packet
 * @param diff_offset offset du 2e packet - offset du 1er packet
 * @param statistiques La struct qui représente les statistiques
 * @param chevauchement struct de chevauchements pour le message pour les statistiques
*/
void ajouter_stats_nb_avec_chevauchements(int champ_size_packet, int diff_offset, statistiques_t *statistiques,
      chevauchement_t *chevauchement) {
   if (champ_size_packet != diff_offset) {
      statistiques->nb_messages_avec_chevauchement++;
      chevauchement->nb_chevauchements++;
   }
}

/**
 * Retourne la vraie taille d'un packet (le minumum entre la taille récupérée et la différence d'offset avec l'offset
 * suivant).
 * 
 * @param packet L'objet JSON de packet
 * @param packet_suivant L'objet JSON du packet suivant
 * @param statistiques La struct qui représente les statistiques
 * @param chevauchement struct de chevauchements pour le message pour les statistiques
 * @return La vraie taille du packet (le minumum entre la taille récupérée et la différence d'offset avec l'offset
 * suivant)
*/
int obtenir_vraie_taille_packet(json_t *packet, json_t *packet_suivant, statistiques_t *statistiques,
      chevauchement_t *chevauchement) {
   int champ_size_packet = (int) json_integer_value(json_object_get(packet, "size"));
   int offset_packet = (int) json_integer_value(json_object_get(packet, "offset"));
   int offset_packet_suivant = (int) json_integer_value(json_object_get(packet_suivant, "offset"));
   int diff_offset = offset_packet_suivant - offset_packet;
   ajouter_stats_nb_avec_chevauchements(champ_size_packet, diff_offset, statistiques, chevauchement);
   
   return (champ_size_packet == diff_offset) ? champ_size_packet : diff_offset;
}

/**
 * Gère les chevauchements entre les packets pour un message.
 * 
 * @param packets Le JSON array des packets
 * @param statistiques La struct qui représente les statistiques
 * @param chevauchement struct de chevauchements pour le message pour les statistiques
*/
void gerer_chevauchements_pour_un_message(json_t *packets, statistiques_t *statistiques, chevauchement_t *chevauchement) {
   for (unsigned int i = 0; i < json_array_size(packets) - 1; i++) {
      json_t *packet = json_array_get(packets, i), *packet_suivant = json_array_get(packets, i + 1);
      int vraie_taille_packet = obtenir_vraie_taille_packet(packet, packet_suivant, statistiques, chevauchement);
      char *nouvelle_data_packet = obtenir_nouvelle_data_packet(packet, vraie_taille_packet);
      json_object_set(packet, "data", json_string(nouvelle_data_packet));
      free(nouvelle_data_packet);
      json_object_set(packet, "size", json_integer(vraie_taille_packet));
   }
}

/**
 * Gère les chevauchements entre les packets pour tous les messages.
 * 
 * @param messages Le JSON array des messages
 * @param statistiques La struct qui représente les statistiques
*/
void gerer_chevauchements_pour_tous_les_messages(json_t *messages, statistiques_t *statistiques) {
   json_t *message, *packets;
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      message = json_array_get(messages, i);
      chevauchement_t chevauchement = {(int) json_integer_value(json_object_get(message, "ID")), 0};
      *(statistiques->chevauchements + i * sizeof(chevauchement_t*)) = chevauchement;
      packets = json_object_get(message, "packets");
      gerer_chevauchements_pour_un_message(packets, statistiques, statistiques->chevauchements + i * sizeof(chevauchement_t*));
   }
}

/**
 * Retourne true seulement si deux packets données sont des doublons.
 * 
 * @param packet_1 Le premier objet JSON de packet
 * @param packet_2 Le deuxième objet JSON de packet
 * @param statistiques La struct qui représente les statistiques
 * @return true seulement si les deux packets sont des doublons
*/
bool packets_sont_doublons(json_t *packet_1, json_t *packet_2, statistiques_t *statistiques) {
   json_t *id_packet_1 = json_object_get(packet_1, "ID");
   json_t *id_packet_2 = json_object_get(packet_2, "ID");
   json_t *seq_packet_1 = json_object_get(packet_1, "seq");
   json_t *seq_packet_2 = json_object_get(packet_2, "seq");
   bool packets_sont_doublons = json_equal(id_packet_1, id_packet_2) && json_equal(seq_packet_1, seq_packet_2);
   if (packets_sont_doublons)
      statistiques->nb_packets_dupliques++;
   return packets_sont_doublons;
}

/**
 * Supprime les doublons pour les packets pour un message donné.
 * 
 * @param packets Le JSON array des packets
 * @param statistiques La struct qui représente les statistiques
*/
void supprimer_packets_en_double_pour_un_message(json_t *packets, statistiques_t *statistiques) {
   json_t *packet_precedent = json_array_get(packets, 0);
   for (unsigned int i = 1; i < json_array_size(packets); i++) {
      if (packets_sont_doublons(packet_precedent, json_array_get(packets, i), statistiques)) {
         json_array_remove(packets, i);
         i--;
      }
      else packet_precedent = json_array_get(packets, i);
   }
}

/**
 * Supprime les doublons pour les packets pour chaque message.
 * 
 * @param messages Le JSON array des messages
 * @param statistiques La struct qui représente les statistiques
*/
void supprimer_packets_en_double_pour_tous_les_messages(json_t *messages, statistiques_t *statistiques) {
   json_t *message;
   json_t* packets;
   
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      message = json_array_get(messages, i);
      packets = json_object_get(message, "packets");
      supprimer_packets_en_double_pour_un_message(packets, statistiques);
   }
}

/**
 * Retourne l'objet JSON du packet dans le JSON array des packets à un indice donné.
 * 
 * @param packets Le JSON array des packets
 * @param indice L'indice
 * @return L'objet JSON du packet
*/
json_t *obtenir_packet(json_t *packets, size_t indice) {
   return json_array_get(packets, indice);
}

/**
 * Retourne le offset d'un objet JSON d'un packet à un indice donné.
 * 
 * @param packets Le JSON array des packets
 * @param indice L'indice
 * @return Le offset
*/
int obtenir_offset(json_t *packets, size_t indice) {
   json_t *packet = json_array_get(packets, indice);
   
   return (int) json_integer_value(json_object_get(packet, "offset"));
}

/**
 * Retourne le champ offset d'un packet.
 * 
 * @param packet Le packet
 * @return Le champ offset du packet
*/
int obtenir_offset_pour_packet(json_t *packet) {
   return (int) json_integer_value(json_object_get(packet, "offset"));
}

/**
 * Fonction de compraison pour l'algorithme de tri QuickSort sur des JSON arrays de packets selon leur champ offset
 * 
 * @param a Le premier objet JSON de packet
 * @param b Le deuxième objet JSON de packet
 * @return Valeur < 0 si le 1er packet doit être placé avant le 2e packet, 0 si les packets sont égaux et une valeur > 0
 * si le 1er packet doit être placé après le 2e packet.
*/
int comp_pour_qsort_pour_packets(const void *a, const void *b) {
   return (obtenir_offset_pour_packet(*(json_t **)a) - obtenir_offset_pour_packet(*(json_t **)b));
}

/**
 * Place les packets d'un message dans le bon ordre selon leur champ offset.
 * 
 * @param packets Les packet
*/
void mettre_un_message_dans_le_bon_ordre(json_t *packets) {
   size_t taille_packet = json_array_size(packets);  
   json_t **pointeurs_packets = malloc_avec_gestion_erreurs(taille_packet * sizeof(json_t *));
   for (size_t i = 0; i < taille_packet; i++)
     pointeurs_packets[i] = json_array_get(packets, i);
   qsort(pointeurs_packets, taille_packet, sizeof(json_t *), comp_pour_qsort_pour_packets);
   for (size_t i = 0; i < taille_packet; i++)
      json_array_set(packets, i, pointeurs_packets[i]);
   free(pointeurs_packets);
}

/**
 * Met les packets dans le bon ordre dans l'objet JSON root
 * 
 * @param messages Le JSON array des messages
*/
void mettre_packets_dans_bon_ordre(json_t *messages) {
   json_t *message;
   json_t *packets;
   
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      message = json_array_get(messages, i);
      packets = json_object_get(message, "packets");
      mettre_un_message_dans_le_bon_ordre(packets);
   }
}

/**
 * Ajoute un JSON objet représentant un packet donné au JSON array messages dans le cas où le message est déjà dans le JSON array.
 * 
 * @param messages Le JSON array
 * @param indice_message_json_arr L'indice du message dans le JSON array
 * @param packet_json_obj L'objet JSON
*/
void ajouter_packet_a_root_json_obj_message_present(json_t *messages, int indice_message_json_arr, json_t *packet_json_obj) {
   json_t *message = json_array_get(messages, indice_message_json_arr);
   json_t *packets = json_object_get(message, "packets");
   json_array_append(packets, packet_json_obj);
}

/**
 * Ajoute un JSON objet représentant un packet donné au JSON array messages dans le cas où le message n'est pas dans le JSON array.
 * 
 * @param messages Le JSON array
 * @param packet Le packet
 * @param packet_json_obj L'objet JSON
*/
void ajouter_packet_a_root_json_obj_message_absent(json_t *messages, Packet *packet, json_t *packet_json_obj) {
   json_t *message = json_object();
   json_object_set_new(message, "ID", json_integer(packet->ID));
   json_array_append(messages, message);
   json_t *packets = json_array();
   json_array_append(packets, packet_json_obj);
   json_object_set_new(message, "packets", packets);
}

/**
 * Retourne l'indice (0-based) du message dans le JSON array messages qui correspond à un packet donné ou -1 si le message est absent.
 * 
 * @param messages Le JSON array
 * @param packet Le packet
 * @return L'indice (0-based) du message dans le JSON array messages qui correspond à un packet donné ou -1 si le message est absent
*/
int obtenir_indice_message_json_arr(json_t *messages, Packet *packet) {
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      json_t *message_id_json = json_object_get(json_array_get(messages, i), "ID");
      json_t *packet_id_json = json_integer(packet->ID);
      json_decref(packet_id_json);
      if (json_equal(message_id_json, packet_id_json))
         return i;
   }
   return -1;
}

/**
 * Remplit un JSON objet qui représente un packet donné.
 * 
 * @param packet_json_obj L'objet JSON
 * @param packet Le packet
*/
void remplir_packet_json_obj(json_t *packet_json_obj, Packet packet) {
   json_object_set_new(packet_json_obj, "ID", json_integer(packet.ID));
   json_object_set_new(packet_json_obj, "seq", json_integer(packet.seq));
   json_object_set_new(packet_json_obj, "term", json_integer(packet.term));
   json_object_set_new(packet_json_obj, "size", json_integer(packet.size));
   json_object_set_new(packet_json_obj, "offset", json_integer(packet.offset));
   json_object_set_new(packet_json_obj, "data", json_string(packet.data));
   free(packet.data);
}

/**
 * Ajoute un packet donné à l'objet JSON root dans le bon message.
 * 
 * @param messages Le JSON array des messages
 * @param packet Le packet
*/
void ajouter_packet_a_root_json_obj(json_t *messages, Packet packet) {
   int indice_message_json_arr = obtenir_indice_message_json_arr(messages, &packet);
   json_t *packet_json_obj = json_object();
   remplir_packet_json_obj(packet_json_obj, packet);
   if (indice_message_json_arr == -1) {
      ajouter_packet_a_root_json_obj_message_absent(messages, &packet, packet_json_obj);
   } else {
      ajouter_packet_a_root_json_obj_message_present(messages, indice_message_json_arr, packet_json_obj);
   }
}

/**
 * S'occupe de mettre les packets dans le bon ordre, de supprimer les packets en double, de gérer les chevauchements de
 * packets et de mettre les messages en ordre croissant d'ID.
 * 
 * @param messages Le JSON array de messages
 * @param statistiques La struct qui représente les statistiques
*/
void gerer_packets(json_t *messages, statistiques_t *statistiques) {
   mettre_packets_dans_bon_ordre(messages);
   supprimer_packets_en_double_pour_tous_les_messages(messages, statistiques);
   gerer_chevauchements_pour_tous_les_messages(messages, statistiques);
   mettre_messages_en_ordre_croissant_de_id(messages);
}

/**
 * Remplit l'objet JSON root qui représente les données récupérées.
 * 
 * @param root L'objet JSON root
 * @param pile La pile
 * @param statistiques La struct qui représente les statistiques
*/
void remplir_root_json_obj(json_t *root, pile_packets *pile, statistiques_t *statistiques) {
   json_t *messages = json_array();
   json_object_set_new(root, "messages", messages);
   while (!pile_de_packets_est_vide(pile))
      ajouter_packet_a_root_json_obj(messages, pop_chainon_de_pile_de_packets(pile));
   supprimer_pile_de_packets(pile);
   free(pile);
   gerer_packets(messages, statistiques);
   ajouter_size_et_data(root, messages);
}

/**
 * Remplit l'attribut data d'un packet donné avec le data donné.
 *
 * @param data Le data
 * @param packet Le packet
 */
void remplir_data_dans_packet(const char *data, Packet *packet) {
   packet->data = malloc_avec_gestion_erreurs(strlen(data) + 1);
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
   packet->term = obtenir_valeur(strtok(NULL, ","))[0] - 48; // 48 = code ASCII de '0'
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
 * @param statistiques La struct qui représente les statistiques
 */
void empiler_packets(FILE* stream, pile_packets *pile, statistiques_t *statistiques) {
   char *ligne = malloc_avec_gestion_erreurs(256);
   initialiser_pile_de_packets(pile);
   while (fgets(ligne, 256, stream)) {
      statistiques->nb_packets_recus++;
      ligne[strcspn(ligne, "\n")] = '\0'; // Supprime le saut de ligne s'il y en a un.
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
 * @param statistiques La struct qui représente les statistiques
 */
void remplir_packets_lus(const int argc, const char *argv[], pile_packets *pile, statistiques_t *statistiques) {
   if (argc == 1) {
      empiler_packets(stdin, pile, statistiques);
   } else { // Si argc == 2
      FILE *fichier = fopen(argv[1], "r");
      valider_fichier(fichier);
      empiler_packets(fichier, pile, statistiques);
      fclose(fichier);
   }
}

/**
 * Retourne true seulement si les arguments du programme sont valides.
 * 
 * @param argc Le nombre d'arguments du programme
 * @param argv Les arguments du programme
 * @return true seulement si les arguments du programme sont valides.
*/
bool arguments_sont_valides(const int argc, const char *argv[]) {
   if (argc == 3 || argc > 4)
      return false;
   if (argc == 4 && strcmp(argv[2], "-S"))
      return false;
   return true;
}

/**
 * Valide les arguments du programme.
 *
 * @param argc Le nombre d'arguments du programme
 * @param argv Les arguments du programme
 */
void valider_arguments_main(const int argc, const char *argv[]) {
   if (!arguments_sont_valides(argc, argv)) {
      fprintf(stderr, "Erreur : Erreur d'arguments\n");
      exit(ERROR_INVALID_ARGUMENTS);
   }
}

/**
 * Retourne la struct intialisée qui représente les statistiques
 * 
 * @return La struct intialisée qui représente les statistiques
*/
statistiques_t *obtenir_statistiques(void) {
   statistiques_t *statistiques = malloc_avec_gestion_erreurs(sizeof(statistiques_t));
   statistiques->chevauchements = malloc_avec_gestion_erreurs(100 * sizeof(chevauchement_t));
   statistiques->nb_packets_recus = 0;
   statistiques->nb_packets_dupliques = 0;
   statistiques->nb_messages_avec_chevauchement = 0;
   
   return statistiques;
}

/**
 * Retourne une chaîne qui est la concaténation d'une chaîne donnée et un d'un int donné suivie d'un saut de ligne.
 * 
 * @param msg La chaîne dans la concaténation
 * @param nb Le nombre dans la concaténation
 * @return Le résultat de la concaténation
*/
char *obtenir_ligne_msg_nb(char* msg, int nb) {
   char *ligne = malloc_avec_gestion_erreurs(strlen(msg) + 8);
   ligne[0] = '\0';
   strcat(ligne, msg);
   char chaine_nb[7];
   sprintf(chaine_nb, "%d", nb);
   strcat(ligne, chaine_nb);
   strcat(ligne, "\n");
   return ligne;
}

/**
 * Retourne une chaîne vide de taille donnée (incluant le \0).
 * 
 * @param taille La taille pour malloc
 * @return Une chaîne vide de la taille donnée (incluant le \0)
*/
char *obtenir_chaine_vide(size_t taille) {
   char *chaine = malloc_avec_gestion_erreurs(taille + 1);
   chaine[0] = '\0';
   return chaine;
}

/**
 * Fait la concaténation à la 1e chaîne de la 2e chaînes concaténée à un numbre et libère l'espace mémoire pour la 2e.
 * 
 * @param chaine_1 La 1e chaîne
 * @param chaine_2 La 2e chaîne
 * @param Le nombre
*/
void strcat_avec_free_2e_chaine(char *chaine_1, char* msg, int nb) {
   char *chaine_2 = obtenir_ligne_msg_nb(msg, nb);
   strcat(chaine_1, chaine_2);
   free(chaine_2);
}

/**
 * Retourne la chaîne qui indique l'ID du message qui a le plus de packets et le nombre de packets du message.
 * 
 * @param statistiques La struct qui représente les statistiques
 * @return La chaîne qui indique l'ID du message qui a le plus de packets et le nombre de packets du message
*/
char *obtenir_ligne_messsage_avec_le_plus_de_packets(statistiques_t *statistiques) {
   char *ligne = obtenir_chaine_vide(59);
   strcat_avec_free_2e_chaine(ligne, "Message avec le plus de paquets: ID ",
                              statistiques->messsage_avec_le_plus_de_packets->ID);
   ligne[strlen(ligne) - 1] = '\0'; // Pour retirer le saut de ligne
   strcat_avec_free_2e_chaine(ligne, " (", statistiques->messsage_avec_le_plus_de_packets->nb_packets);
   ligne[strlen(ligne) - 1] = '\0'; // Pour retirer le saut de ligne
   strcat(ligne, " paquets)\n");
   return ligne;
}

/**
 * Retourne la chaîne qui indique combien de chevauchements il y a un pour un certain message.
 * 
 * @param chevauchement La struct qui indique combien de chevauchements il y a pour le message identifié dans la struct
 * par son ID
 * @return La chaîne qui indique combien de chevauchements il y a un pour le message
*/
char *obtenir_ligne_message_avec_chevauchement(chevauchement_t *chevauchement) {
   char *ligne = malloc_avec_gestion_erreurs(44);
   ligne[0] = '\0';
   strcat_avec_free_2e_chaine(ligne, "  - Message ID ", chevauchement->ID_message);
   ligne[strlen(ligne) - 1] = '\0'; // Pour retirer le saut de ligne
   strcat_avec_free_2e_chaine(ligne, ": ", chevauchement->nb_chevauchements);
   ligne[strlen(ligne) - 1] = '\0'; // Pour retirer le saut de ligne
   strcat(ligne, " chevauchements\n");
   return ligne;
}

/**
 * Retourne la chaîne formée de plusieurs lignes qui indique le nombre de messages avec chevauchements et le nombre de
 * chevauchements pour chaque message.
 * 
 * @param statistiques La struct qui représente les statistiques
 * @return La chaîne formée de plusieurs lignes qui indique le nombre de messages avec chevauchements et le nombre de
 * chevauchements pour chaque message
*/
char *obtenir_lignes_messages_avec_chevauchement(statistiques_t *statistiques) {
   char *chaine = obtenir_chaine_vide(420);
   strcat_avec_free_2e_chaine(chaine, "Messages avec chevauchement: ", statistiques->nb_messages_avec_chevauchement);
   for (int i = 0; i < statistiques->nb_messages; i++) {
      char *ligne_message_avec_chevauchement = obtenir_ligne_message_avec_chevauchement(statistiques->chevauchements + (i * sizeof(chevauchement_t*)));
      strcat(chaine, ligne_message_avec_chevauchement);
      free(ligne_message_avec_chevauchement);
   }
   return chaine;
}

/**
 * Fait la concaténation de deux chaînes et libère la mémoire pour la 2e chaîne.
 * 
 * @param chaine1 La 1e chaîne
 * @param chaine2 La 2e chaîne
*/
void strcat_free_2e_chaine_sans_nb(char *chaine1, char *chaine2) {
   strcat(chaine1, chaine2);
   free(chaine2);
}

/**
 * Retourne la chaîne pour les statistiques.
 * 
 * @param statistiques La struct qui représente les statistiques
 * @return La chaîne pour les statistiques
*/
char *obtenir_chaine_stats(statistiques_t *statistiques) {
   char *chaine = obtenir_chaine_vide(2046);
   strcat_avec_free_2e_chaine(chaine, "=== STATISTIQUES ===\nPaquets reçus: ", statistiques->nb_packets_recus);
   strcat_avec_free_2e_chaine(chaine, "Paquets dupliqués: ", statistiques->nb_packets_dupliques);
   strcat(chaine, obtenir_lignes_messages_avec_chevauchement(statistiques));
   strcat_avec_free_2e_chaine(chaine, "Messages sans chevauchement: ", statistiques->nb_messages - statistiques->nb_messages_avec_chevauchement);
   strcat(chaine, obtenir_ligne_messsage_avec_le_plus_de_packets(statistiques));
   strcat_avec_free_2e_chaine(chaine, "Messages totaux: ", statistiques->nb_messages);
   return chaine;
}

/**
 * Valide que le descripteur de fichier du fichier n'est pas null pour l'ouverture.
 *
 * @param fichier Le fichier
 */
void valider_fichier_ouverture(const FILE *fichier) {
   if (fichier == NULL) {
      fprintf(stderr, "Erreur : Erreur d'ouverture de fichier");
      exit(ERROR_FILE_OPENING);
   }
}

/**
 * Enregistre les statistiques dans le fichier statistiques.txt.
 * 
 * @param statistiques La struct qui représente les statistiques
 * @param argc Le nombre d'arguments du programme
 * @param argv Les arguments du programme
*/
void enregistrer_stats(statistiques_t *statistiques, int argc, const char *argv[]) {
   if (argc != 4)
      return;
   char *chaine = obtenir_chaine_stats(statistiques);
   chaine[strlen(chaine) - 1] = '\0'; // Pour retirer le saut de ligne
   FILE *fichier = fopen(argv[argc - 1], "w");
   valider_fichier_ouverture(fichier);
   fprintf(fichier, "%s", chaine);
   fclose(fichier);
}

/**
 * Effectue la libération de mémoire reliée au type statistiques_t.
 * 
 * @parma statistiques Les statistiques
*/
void liberer_statistiques(statistiques_t *statistiques) {
   free(statistiques->messsage_avec_le_plus_de_packets);
   free(statistiques->chevauchements);
   free(statistiques);
}

/**
 * Montre le résultat (root) sur stdout et dans db.json et enregistre les statistiques dans le fichier approporié.
 * 
 * @param argc Le nombre d'arguments
 * @param argv Les arguments
 * @param pile La pile
 * @param statistiques Les statistiques
 * @param root root
*/
void montrer_resultat_et_enregistrer_stats(const int argc, const char *argv[], pile_packets *pile,
                                           statistiques_t *statistiques, json_t *root) {
   remplir_packets_lus(argc, argv, pile, statistiques);
   remplir_root_json_obj(root, pile, statistiques);
   remplir_statistiques_manquantes(statistiques, root, argc);
   montrer_resultat(root);
   json_decref(root);
   enregistrer_stats(statistiques, argc, argv);
   liberer_statistiques(statistiques);
}

/**
 * Fonction principale du programme
 *
 * @param argc Le nombre d'arguments
 * @param argv Les arguments
 * @return 0
 */
int main(const int argc, const char *argv[]) {
   valider_arguments_main(argc, argv);
   pile_packets *pile = malloc_avec_gestion_erreurs(sizeof(pile_packets));
   statistiques_t *statistiques = obtenir_statistiques();
   json_t *root = json_object();
   montrer_resultat_et_enregistrer_stats(argc, argv, pile, statistiques, root);
   return SUCCESS;
}

/**
 * Retourne une copie de la chaîne donnée.
 * 
 * @param data La chaîne à copier
 * @return La chaîne copiée
*/
char *obtenir_copie_de_data(const char *data) {
   char *copie = malloc(strlen(data));
   strcpy(copie, data);
   return copie;
}

/**
 * Retourn la version struct du JSON array de packets donné.
 * 
 * @param prochain_packet_json Le JSON array de packets
 * @return La version struct du JSON array de packets
*/
Packet obtenir_prochain(json_t *prochain_packet_json) {
   Packet prochain;
   prochain.ID = (int) json_integer_value(json_object_get(prochain_packet_json, "ID"));
   prochain.seq = (int) json_integer_value(json_object_get(prochain_packet_json, "seq"));
   prochain.term = (int) json_integer_value(json_object_get(prochain_packet_json, "term"));
   prochain.size = (int) json_integer_value(json_object_get(prochain_packet_json, "size"));
   prochain.offset = (int) json_integer_value(json_object_get(prochain_packet_json, "offset"));
   prochain.data = obtenir_copie_de_data(json_string_value(json_object_get(prochain_packet_json, "data")));
   return prochain;
}

/**
 * Retourne l'indice de la struct de packet donnée dans le JSON array de packets donné.
 * 
 * @param p La struct de packet
 * @param packets Le JSON array de packets
 * @return L'indice de la struct de packet dans le JSON array de packets
*/
int obtenir_indice_packet_dans_message_json(Packet* p, json_t *packets) {
   json_t *packet_courant;
   for (unsigned int i = 0; i < json_array_size(packets); i++) {
      packet_courant = json_array_get(packets, i);
      if ((int) json_integer_value(json_object_get(packet_courant, "seq")) == p->seq)
         return i;
   }
   fprintf(stderr, "%s\n", "Erreur : Le packet n'existe pas dans la base de données");
   exit(ERROR_INVALID_PACKET);
}

/**
 * Retourne l'objet JSON associé à la struct de packet donnée dans l'objet JSON root donné.
 * 
 * @param p La struct de packet
 * @param root L'objet JSON root
 * @return L'objet JSON associé à la struct de packet dans l'objet JSON root
*/
json_t *obtenir_message_json_du_packet(Packet* p, json_t *root) {
   int id_packet= p->ID;
   json_t *messages = json_object_get(root, "messages");
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      if ((int) json_integer_value(json_object_get(json_array_get(messages, i), "ID")) == id_packet)
         return json_array_get(messages, i);
   }
   fprintf(stderr, "%s\n", "Erreur : Le paquet n'appartient à aucun message");
   exit(ERROR_INVALID_PACKET);
}

/**
 * Retourne l'objet JSON root contenu dans la base de données (json.db).
 * 
 * @return L'objet JSON root contenu dans la base de données (json.db)
*/
json_t *obtenir_root_de_db(void) {
   json_t *root;
   json_error_t erreur;
   root = json_load_file("db.json", JSON_INDENT(2), &erreur);
   if (!root) {
      fprintf(stderr, "%s\n", erreur.text);
      exit(ERROR_JSON_FILE_LOADING);
   }
   return root;
}

/**
 * Retourne la vraie taille d'un packet (le minumum entre la taille récupérée et la différence d'offset avec l'offset
 * suivant).
 * 
 * @param packet L'objet JSON de packet
 * @param packet_suivant L'objet JSON du packet suivant
 * @return La vraie taille du packet (le minumum entre la taille récupérée et la différence d'offset avec l'offset
 * suivant)
*/
int obtenir_vraie_taille_packet_sans_stats(json_t *packet, json_t *packet_suivant) {
   int champ_size_packet = (int) json_integer_value(json_object_get(packet, "size"));
   int offset_packet = (int) json_integer_value(json_object_get(packet, "offset"));
   int offset_packet_suivant = (int) json_integer_value(json_object_get(packet_suivant, "offset"));
   int diff_offset = offset_packet_suivant - offset_packet;
   
   return (champ_size_packet == diff_offset) ? champ_size_packet : diff_offset;
}

/**
 * Gère les chevauchements entre les packets pour un message.
 * 
 * @param packets Le JSON array des packets
*/
void gerer_chevauchements_pour_un_message_sans_stats(json_t *packets) {
   for (unsigned int i = 0; i < json_array_size(packets) - 1; i++) {
      int vraie_taille_packet = obtenir_vraie_taille_packet_sans_stats(json_array_get(packets, i), json_array_get(packets, i + 1));
      char *nouvelle_data_packet = obtenir_nouvelle_data_packet(json_array_get(packets, i), vraie_taille_packet);
      json_object_set(json_array_get(packets, i), "data", json_string(nouvelle_data_packet));
      free(nouvelle_data_packet);
      json_object_set(json_array_get(packets, i), "size", json_integer(vraie_taille_packet));
   }
}

/**
 * Retourne true seulement si deux packets données sont des doublons.
 * 
 * @param packet_1 Le premier objet JSON de packet
 * @param packet_2 Le deuxième objet JSON de packet
 * @return true seulement si les deux packets sont des doublons
*/
bool packets_sont_doublons_sans_stats(json_t *packet_1, json_t *packet_2) {
   json_t *id_packet_1 = json_object_get(packet_1, "ID");
   json_t *id_packet_2 = json_object_get(packet_2, "ID");
   json_t *seq_packet_1 = json_object_get(packet_1, "seq");
   json_t *seq_packet_2 = json_object_get(packet_2, "seq");
   bool packets_sont_doublons = json_equal(id_packet_1, id_packet_2) && json_equal(seq_packet_1, seq_packet_2);
   return packets_sont_doublons;
}

/**
 * Supprime les doublons pour les packets pour un message donné.
 * 
 * @param packets Le JSON array des packets
*/
void supprimer_packets_en_double_pour_un_message_sans_stats(json_t *packets) {
   json_t *packet_precedent = json_array_get(packets, 0);
   for (unsigned int i = 1; i < json_array_size(packets); i++) {
      if (packets_sont_doublons_sans_stats(packet_precedent, json_array_get(packets, i))) {
         json_array_remove(packets, i);
         i--;
      }
      else packet_precedent = json_array_get(packets, i);
   }
}

/**
 * Met les packets d'un object JSON de message dans le bon ordre.
 * 
 * @param message Le message
*/
void mettre_packets_dans_bon_ordre_pour_un_message(json_t *message) {
   json_t *packets;
   packets = json_object_get(message, "packets");
   mettre_un_message_dans_le_bon_ordre(packets);
}

/**
 * Vérifie si l'ID de message existe déjà.
 * 
 * @messages Les messages
 * @id L'ID
*/
void verifier_si_id_existe_deja(json_t *messages, int id) {
   bool id_trouve = false;
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      if ((int) json_integer_value(json_object_get(json_array_get(messages, i), "ID")) == id) id_trouve = true;
   }
   if (id_trouve) {
      fprintf(stderr, "%s\n", "Erreur : L'ID du message existe déjà");
      exit(ERROR_MSG_ID_ALREADY_EXISTS);
   }
}

/**
 * Retourne l'objet JSON du message avec l'ID donné
 * 
 * @param messages Le JSON array de messages
 * @param id L'ID
 * @return L'objet JSON du message
*/
json_t *obtenir_message_avec_id(json_t *messages, int id) {
   for (unsigned int i = 0; i < json_array_size(messages); i++) {
      json_t *message = json_array_get(messages, i);
      int id_courant = (int) json_integer_value(json_object_get(message, "ID"));
      if (id_courant == id) return message;
   }
   fprintf(stderr, "%s\n", "Erreur : Message avec id non trouvé");
   exit(ERROR_MSG_WITH_ID_NOT_FOUND);
}

/**
 * Ajoute les packets d'une pile donnée au JSON array de messages donné qui est dans l'objet JSON root donné.
 * 
 * @param pile La pile
 * @param messages Le JSON array de messages
*/
void ajouter_packets_a_root_json_obj(pile_packets *pile, json_t *messages) {
   Packet packet;
   while (!pile_de_packets_est_vide(pile)) {
      packet = pop_chainon_de_pile_de_packets(pile);
      ajouter_packet_a_root_json_obj(messages, packet);
   }
   supprimer_pile_de_packets(pile);
   free(pile);
}

/**
 * S'occupe de mettre les packets dans le bon ordre, de supprimer les packets en double, de gérer les chevauchements de
 * packets et de mettre les messages en ordre croissant d'ID.
 * 
 * @param messages Le JSON array de messages
 * @param message La struct qui représente un message
*/
void gerer_packets_sans_stats(json_t *messages, json_t *message) {
   mettre_packets_dans_bon_ordre_pour_un_message(message);
   supprimer_packets_en_double_pour_un_message_sans_stats(message);
   gerer_chevauchements_pour_un_message_sans_stats(messages);
   mettre_messages_en_ordre_croissant_de_id(messages);
}

/**
 * Retourne true seulement s'il n'y a pas de doublons dans les packets donnés.
 * 
 * @param packets Les packets donnés
 * @return true seulement s'il n'y a pas de doublons dans les packets donnés
*/
bool pas_de_doublons_dans_packets(json_t *packets) {
   json_t *packet_precedent = json_array_get(packets, 0), *packet_courant;
   for (unsigned int i = 1; i < json_array_size(packets); i++) {
      packet_courant = json_array_get(packets, i);
      if (packets_sont_doublons_sans_stats(packet_precedent, packet_courant)) return false;
   }
   return true;
}

/**
 * Retourne true seulement si les packets donnés sont dans le bon ordre.
 * 
 * @param packets Les packets
 * @return true seulement si les packets donnés sont dans le bon ordre
*/
bool packets_dans_le_bon_ordre(json_t *packets) {
   for (int i = json_array_size(packets); i > 0; i--)
      if (obtenir_offset(packets, i) > obtenir_offset(packets, i - 1)) return false;
   return true;
}

/**
 * Retourne le message donné sous forme d'objet JSON sans les champs data et size.
 * 
 * @param Le message donné
 * @return Le message donné sous forme d'objet JSON sans les champs data et size
*/
json_t *obtenir_message_json_sans_data_et_size(const Message *m) {
   json_t *message_json = json_object(), *packets_json = json_array();
   json_object_set(message_json, "ID", json_integer(m->ID));
   json_object_set(message_json, "packets", packets_json);
   while (!pile_de_packets_est_vide(m->packets)) {
      json_t *packet_json_obj = json_object();
      remplir_packet_json_obj(packet_json_obj, pop_chainon_de_pile_de_packets(m->packets));
      json_array_append(packets_json, packet_json_obj);
   }
   return message_json;
}

/*
#####################################################################
||                                                                 ||
||Fin des déclarations et implémentations des fonctions auxiliaires||
||                                                                 ||
#####################################################################
*/

/*
#####################################################
||                                                 ||
||Début des implémentations des fonctions publiques||
||                                                 ||
#####################################################
*/

int get_packet(Packet* p) {
   json_t *root = obtenir_root_de_db();
   json_t *message = obtenir_message_json_du_packet(p, root);
   json_t *packets = json_object_get(message, "packets");
   unsigned int indice_packet = obtenir_indice_packet_dans_message_json(p, packets);
   if (indice_packet == json_array_size(packets) - 1)
      return 0;
   *p = obtenir_prochain(json_array_get(packets, indice_packet + 1));
   return 1;
}

int message_commit(const Message* m) {
   json_t *root = obtenir_root_de_db();
   verifier_si_id_existe_deja(json_object_get(root, "messages"), m->ID);
   ajouter_packets_a_root_json_obj(m->packets, json_object_get(root, "messages"));
   gerer_packets_sans_stats(json_object_get(root, "messages"), obtenir_message_avec_id(json_object_get(root, "messages"), m->ID));
   ajouter_size_et_data(root, json_object_get(root, "messages"));
   enregistrer_resultat_dans_fichier(root);
   json_decref(root);
   return 1;
}

int message_verify(const Message* m) {
   json_t *message = obtenir_message_json_sans_data_et_size(m);
   json_t *packets = json_object_get(message, "packets");
   if (!packets_dans_le_bon_ordre(packets) || !pas_de_doublons_dans_packets(packets))
      return 0;
   return 1;
}

/*
###################################################
||                                               ||
||Fin des implémentations des fonctions publiques||
||                                               ||
###################################################
*/