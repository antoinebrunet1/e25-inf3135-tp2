@test "Test 1 : packets pas en ordre:non, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:n" {
    run ./scrambled_obs data/resources/tests/bats/test1/input.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
}

@test "Test 2 : packets pas en ordre:non, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:non, -S:n" {
    run ./scrambled_obs < data/resources/tests/bats/test1/input.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
}

@test "Test 3 : packets pas en ordre:non, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:oui" {
    run ./scrambled_obs data/resources/tests/bats/test1/input.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test3/stats_attendu.txt)" ]
}

@test "Test 4 : packets pas en ordre:non, packets doublons:oui, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:n" {
    run ./scrambled_obs data/resources/tests/bats/test4/entree.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
}

@test "Test 5 : packets pas en ordre:non, packets doublons:oui, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:oui" {
    run ./scrambled_obs data/resources/tests/bats/test4/entree.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test5/stats_attendu.txt)" ]
}

@test "Test 6 : packets pas en ordre:non, packets doublons:non, chevauchements:oui, entremêlement messages:non, nom fichier en arg:oui, -S:n" {
    run ./scrambled_obs data/resources/tests/bats/test6/entree.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
}

@test "Test 7 : packets pas en ordre:non, packets doublons:non, chevauchements:oui, entremêlement messages:non, nom fichier en arg:oui, -S:oui" {
    run ./scrambled_obs data/resources/tests/bats/test6/entree.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test7/stats_attendu.txt)" ]
}

@test "Test 8 : packets pas en ordre:non, packets doublons:non, chevauchements:oui, entremêlement messages:non, nom fichier en arg:oui, -S:n" {
    run ./scrambled_obs data/resources/tests/bats/test8/entree.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test8/sortie_attendu.json)" ]
}

@test "Test 9 : packets pas en ordre:non, packets doublons:non, chevauchements:oui, entremêlement messages:non, nom fichier en arg:oui, -S:oui" {
    run ./scrambled_obs data/resources/tests/bats/test8/entree.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test8/sortie_attendu.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test9/stats_attendu.txt)" ]
}

@test "Test 10 : packets pas en ordre:oui, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:n" {
    run ./scrambled_obs data/resources/tests/bats/test10/entree.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
}

@test "Test 11 : packets pas en ordre:oui, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:oui" {
    run ./scrambled_obs data/resources/tests/bats/test10/entree.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test1/expected_output.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test3/stats_attendu.txt)" ]
}

@test "Test 12 : packets pas en ordre:non, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:n, message pas en ordre:oui" {
    run ./scrambled_obs data/resources/tests/bats/test12/entree.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test8/sortie_attendu.json)" ]
}

@test "Test 13 : packets pas en ordre:non, packets doublons:non, chevauchements:non, entremêlement messages:non, nom fichier en arg:oui, -S:oui, message pas en ordre:oui" {
    run ./scrambled_obs data/resources/tests/bats/test12/entree.txt -S stats.txt
    [ "$(cat db.json)" == "$(cat data/resources/tests/bats/test8/sortie_attendu.json)" ]
    [ "$(cat stats.txt)" == "$(cat data/resources/tests/bats/test9/stats_attendu.txt)" ]
}

@test "Test 14 : Erreur (3 arguments)" {
    run ./scrambled_obs data/resources/tests/bats/test1/input.txt a
    [ "${lines[0]}" == "Erreur : Erreur d'arguments" ]
    [ "$status" -eq 6 ]
}

@test "Test 15 : Erreur (> 4 arguments)" {
    run ./scrambled_obs data/resources/tests/bats/test1/input.txt a b c
    [ "${lines[0]}" == "Erreur : Erreur d'arguments" ]
    [ "$status" -eq 6 ]
}

@test "Test 16 : Erreur (4 arguments mais pas -S pour le 3e)" {
    run ./scrambled_obs data/resources/tests/bats/test1/input.txt a stats.txt
    [ "${lines[0]}" == "Erreur : Erreur d'arguments" ]
    [ "$status" -eq 6 ]
}

@test "Test 17 : Aucune fuite mémoire" {
    run valgrind --exit-code=1 ./scrambled_obs data/resources/tests/bats/test1/input.txt
    [ "$status" -neq 1 ]
}