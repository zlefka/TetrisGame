CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g
LDFLAGS = -lncurses
CHECKFLAGS = -pthread -lcheck -lrt -lm -lsubunit

SRC = $(wildcard  brick_game/tetris/*.c)
LIB_NAME = tetris_lib.a

TEST_SRC = $(wildcard test/*.c)


LCOV = $(shell which lcov || echo ~/.local/bin/lcov)
GHTML = $(shell which genhtml || echo ~/.local/bin/genhtml)

.PHONY: all clean

all: clean tetris

tetris: $(LIB_NAME)
	mkdir -p build
	$(CC) $(CFLAGS) -o build/tetris $(wildcard gui/cli/*.c) $(LIB_NAME) $(LDFLAGS)
	rm -f *.o

tetris_lib.a:
	$(CC) -c $(CFLAGS) $(SRC)
	ar rcs $(LIB_NAME) *.o
	rm -f *.o

test: tetris_test.a
	rm -f highscore.txt
	$(CC) --coverage $(TEST_SRC) -o test_runner tetris_test.a $(CHECKFLAGS) --coverage
	./test_runner

tetris_test.a:
	$(CC) -c $(CFLAGS) --coverage $(SRC)
	ar rcs tetris_test.a *.o
	rm -f *.o

gcov_report: CFLAGS += --coverage -fprofile-arcs -ftest-coverage
gcov_report: clean test
	$(LCOV) --capture -o test.info -d . $(BRANCHES)
	lcov --remove test.info '*/tests/*' --output-file test.info $(BRANCHES)
	$(GHTML) test.info -o report $(BRANCHES)

install: uninstall tetris
	@mkdir -p install/tetris/
	@mv build/tetris install/tetris/
	@touch install/tetris/high_score.txt

uninstall:
	@rm -rf install

play: tetris
	./build/tetris
rebuild: clean install

dvi:
	@doxygen Doxyfile
	@cd latex && xelatex refman.tex && cd ../	
for_dvi_install:
	sudo apt install texlive-base texlive-latex-recommended
	sudo apt-get install doxygen
	sudo apt-get install doxygen-gui

dist:
	rm -rf dist/
	mkdir -p dist
	tar cvzf dist/BrickGame_1.0.tgz brick_game gui test Doxyfile Makefile mainpage.dox

valgrind_test_tetris:
	@valgrind --tool=memcheck --leak-check=yes --show-leak-kinds=all --track-origins=yes -s ./build/tetris
valgrind_test_test: rebuild test
	rm -f highscore.txt
	@valgrind --tool=memcheck --leak-check=yes --show-leak-kinds=all --track-origins=yes -s ./test_runner

clean:
	rm -f build/tetris test_runner tetris_lib.a tetris_test.a *.o *.gcno *.gcda *.gcov *.info highscore.txt
	rm -rf gcov_report valgrind-out.txt dvi/* q.log latex report html build
	rm -f test/.tetris_tests.c.swp

cppcheck_test:
	cppcheck --enable=all --suppress=missingIncludeSystem brick_game/tetris/*.c brick_game/*.c gui/cli/*.c tests/*.c

style_fix:
	@cp ../materials/linters/.clang-format .clang-format
	@clang-format -i \
		brick_game/*.h \
		brick_game/tetris/*.c brick_game/tetris/*.h \
		gui/cli/*.c gui/cli/*.h \
		test/*.c test/*.h
	@rm -f .clang-format