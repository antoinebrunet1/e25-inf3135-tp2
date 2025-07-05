#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include <CUnit/CUError.h>
#include <CUnit/TestDB.h>
#include <CUnit/TestRun.h>
#include <CUnit/Automated.h>
#include <CUnit/Console.h>

#include "../../pile_packets.h"

// Suite 1 : Tests des structures de données

void test1_initialiser_pile() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    initialiser_pile_de_packets(pile);
    CU_ASSERT_EQUAL(pile->taille, 0);
    CU_ASSERT_PTR_NULL(pile->premier);
}

void test2_empiler_sur_pile_vide() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    Packet *packet = NULL;
    empiler_sur_pile_de_packets(pile, packet);
    CU_ASSERT_EQUAL(pile->taille, 1);
    CU_ASSERT_PTR_NOT_NULL(pile->premier);
}

void test3_empiler_sur_pile_non_vide() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    Packet *packet = NULL;
    empiler_sur_pile_de_packets(pile, packet);
    empiler_sur_pile_de_packets(pile, packet);
    CU_ASSERT_EQUAL(pile->taille, 2);
    CU_ASSERT_PTR_NOT_NULL(pile->premier->suivant);
}

void test4_pile_de_packets_est_vide_pour_pile_vide() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    CU_ASSERT_TRUE(pile_de_packets_est_vide(pile));
}

void test5_pile_de_packets_est_vide_pour_pile_non_vide() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    Packet *packet = NULL;
    empiler_sur_pile_de_packets(pile, packet);
    CU_ASSERT_FALSE(pile_de_packets_est_vide(pile));
}

void test6_pop_chainon_pile_non_vide() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    Packet *packetEmpile = malloc(sizeof(Packet*));
    empiler_sur_pile_de_packets(pile, packetEmpile);
    Packet packetPopped = pop_chainon_de_pile_de_packets(pile);
    CU_ASSERT_TRUE(pile_de_packets_est_vide(pile));
}

void test7_supprimer_pile_un_chainon() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    Packet *packet = malloc(sizeof(Packet*));
    empiler_sur_pile_de_packets(pile, packet);
    supprimer_pile_de_packets(pile);
    CU_ASSERT_TRUE(pile_de_packets_est_vide(pile));
}

void test8_supprimer_pile_deux_chainons() {
    pile_packets *pile = malloc(sizeof(pile_packets*));
    pile->premier = NULL;
    pile->taille = 0;
    empiler_sur_pile_de_packets(pile, malloc(sizeof(Packet*)));
    empiler_sur_pile_de_packets(pile, malloc(sizeof(Packet*)));
    supprimer_pile_de_packets(pile);
    CU_ASSERT_TRUE(pile_de_packets_est_vide(pile));
}

void ajouter_tests_suite1(void) {
    CU_pSuite suite1 = CU_add_suite("Suite 1 : Tests des structures de données", NULL, NULL);
    CU_add_test(suite1, "Test 1 : Initialiser pile", test1_initialiser_pile);
    CU_add_test(suite1, "Test 2 : Empiler sur pile vide", test2_empiler_sur_pile_vide);
    CU_add_test(suite1, "Test 3 : Empiler sur pile non vide", test3_empiler_sur_pile_non_vide);
    CU_add_test(suite1, "Test 4 : pile_de_packets est vide pour pile vide", test4_pile_de_packets_est_vide_pour_pile_vide);
    CU_add_test(suite1, "Test 5 : pile_de_packets est vide pour pile non vide", test5_pile_de_packets_est_vide_pour_pile_non_vide);
    CU_add_test(suite1, "Test 6 : pop_chainon pour pile non vide", test6_pop_chainon_pile_non_vide);
    CU_add_test(suite1, "Test 7 : supprimer_pile_de_packets pour pile avec un chaînon", test7_supprimer_pile_un_chainon);
    CU_add_test(suite1, "Test 8 : supprimer_pile_de_packets pour pile avec deux chaînons", test8_supprimer_pile_deux_chainons);
}

int main(int argc, char **argv) {
    CU_initialize_registry();
    ajouter_tests_suite1();
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    CU_cleanup_registry();
    return 0;
}