compliation: scrambled_obs.c pile_packets.c scrambled_obs.h pile_packets.h
	gcc -std=c99 -Wall -Wextra -Werror -o scrambled_obs scrambled_obs.c pile_packets.c -ljansson

doc: README.md misc/github-pandoc.css
	pandoc -f markdown -t html5 -o questions.html README.md -c misc/github-pandoc.css

test: test-unit test-bats

test-unit: test-unit-compilation test-unit-execution
	
test-unit-compilation: tests/unit/cunit.c scrambled_obs.c pile_packets.c scrambled_obs.h pile_packets.h
	gcc -std=c99 -Wall -Wextra -Werror tests/unit/cunit.c pile_packets.c -lcunit -ljansson -o tests/unit/cunit_tests

test-unit-execution: tests/unit/cunit_tests
	./tests/unit/cunit_tests

test-func: tests/bats/tests.bats scrambled_obs.c pile_packets.c scrambled_obs.h pile_packets.h
	bats tests/bats/tests.bats
	
coverage: test-unit-compilation-coverage test-unit-execution-coverage

test-unit-compilation-coverage: tests/unit/cunit.c scrambled_obs.c pile_packets.c scrambled_obs.h pile_packets.h
	gcc -std=c99 -Wall -Wextra -Werror -fprofile-arcs -ftest-coverage tests/unit/cunit.c pile_packets.c -lcunit -ljansson -o tests/unit/cunit_tests

test-unit-execution-coverage: tests/unit/cunit_tests
	gcov -s ./tests/unit/cunit_tests