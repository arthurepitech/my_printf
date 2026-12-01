##
## EPITECH PROJECT, 2022
## my_printf
## File description:
## Builds libmy.a, runs the tests against glibc, builds the web playground
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2
CPPFLAGS	+=	-Iinclude
PYTHON		?=	python3

SRC			=	src/my_printf.c				\
				src/my_snprintf.c			\
				src/engine.c				\
				src/output.c				\
				src/output_end.c			\
				src/spec_parse.c			\
				src/spec_length.c			\
				src/args.c					\
				src/field.c					\
				src/conv_integer.c			\
				src/conv_pointer.c			\
				src/conv_text.c				\
				src/conv_wide.c				\
				src/conv_unknown.c			\
				src/conv_float.c			\
				src/conv_hex_float.c		\
				src/float_value.c			\
				src/float_emit.c			\
				src/bigdec.c				\
				src/bigdec_digits.c

OBJ			=	$(SRC:.c=.o)
NAME		=	libmy.a

UNIT_TESTS	=	unit_tests
GOLDEN		=	golden_tests
RECORDER	=	golden_record
MATRIX		=	matrix_tests
FUZZ		=	fuzz_tests
GENERATED	=	tests/golden/cases.gen.c
CASES		=	tests/golden/cases.json
REFERENCE	=	tests/golden/glibc.json
NATIVE		=	tests/golden/native.json
COMMIT		?=	$(shell git describe --always --dirty --abbrev=40 2>/dev/null)
TEST_FLAGS	=	-std=c11 -Wall -Wextra -Wno-format -Wno-format-extra-args \
				-Wno-format-zero-length -g
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all \
				-fno-omit-frame-pointer
TEST_IMAGE	=	my-printf-glibc

all: $(NAME)

$(NAME): $(OBJ)
	ar rcs $(NAME) $(OBJ)

$(UNIT_TESTS): $(SRC) $(wildcard tests/unit/*.c)
	$(CC) $(TEST_FLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

$(GENERATED): $(CASES) $(REFERENCE) tests/golden/generate.py
	$(PYTHON) -I tests/golden/generate.py $(CASES) $(REFERENCE) $@

$(GOLDEN): $(SRC) $(GENERATED) tests/golden/golden.c tests/golden/capture.c \
	tests/golden/json.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(CPPFLAGS) -Itests/golden -o $@ \
		$(SRC) tests/golden/golden.c tests/golden/capture.c \
		tests/golden/json.c

$(RECORDER): $(CASES) tests/golden/generate.py tests/golden/record.c \
	tests/golden/capture.c tests/golden/json.c
	$(PYTHON) -I tests/golden/generate.py $(CASES) - tests/golden/cases.rec.c
	$(CC) $(TEST_FLAGS) -Itests/golden -o $@ tests/golden/record.c \
		tests/golden/capture.c tests/golden/json.c

$(MATRIX): $(SRC) tests/compare/compare.c tests/compare/matrix.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(CPPFLAGS) -Itests/compare -o $@ \
		$(SRC) tests/compare/compare.c tests/compare/matrix.c

$(FUZZ): $(SRC) tests/compare/compare.c tests/compare/fuzz.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(CPPFLAGS) -Itests/compare -o $@ \
		$(SRC) tests/compare/compare.c tests/compare/fuzz.c -lm

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

golden: $(GOLDEN)
	./$(GOLDEN)

reference: $(RECORDER)
	./$(RECORDER) > $(REFERENCE).tmp && mv $(REFERENCE).tmp $(REFERENCE)

# my_printf's own results for the cases WebAssembly cannot run, recorded on
# this machine for this commit and checked against glibc: the web page
# shows them in place of a live run.
native: $(GOLDEN)
	./$(GOLDEN) --native "$(or $(COMMIT),unknown)" > $(NATIVE).tmp
	mv $(NATIVE).tmp $(NATIVE)

matrix: $(MATRIX)
	./$(MATRIX)

fuzz: $(FUZZ)
	./$(FUZZ) $(or $(SEED),1) $(or $(RUNS),200000)

# The two cases of 2^31 bytes stay out of the slow runs: plain golden covers them.
sanitize:
	$(MAKE) fclean_tests
	$(MAKE) $(GOLDEN) $(MATRIX) $(FUZZ) EXTRA="$(SANITIZE)"
	./$(GOLDEN) --skip-huge && ./$(MATRIX) && ./$(FUZZ) 7 50000
	$(MAKE) fclean_tests

# Rebuilt through a sub-make: in tests_run, sanitize has just deleted the
# binaries this make believes up to date. Docker raises the descriptor
# limit to 2^30, which Valgrind refuses.
valgrind:
	$(MAKE) fclean_tests
	$(MAKE) $(GOLDEN)
	ulimit -n 4096 && valgrind --error-exitcode=1 --leak-check=full \
		--errors-for-leak-kinds=all --trace-children=yes -q \
		./$(GOLDEN) --skip-huge

tests_run: unit golden matrix fuzz sanitize valgrind

# The reference environment (glibc 2.41, x86-64), for machines without it.
docker_tests:
	docker build --platform linux/amd64 -t $(TEST_IMAGE) -f tests/glibc.Dockerfile tests
	docker run --rm --platform linux/amd64 -v "$(CURDIR)":/src -w /src \
		$(TEST_IMAGE) make tests_run

web:
	$(MAKE) -C web

clean:
	rm -f $(OBJ) *.gcda *.gcno

fclean_tests:
	rm -f $(UNIT_TESTS) $(GOLDEN) $(RECORDER) $(MATRIX) $(FUZZ) \
		$(GENERATED) tests/golden/cases.rec.c

fclean: clean fclean_tests
	rm -f $(NAME)

re: fclean all

.PHONY: all unit golden reference native matrix fuzz sanitize valgrind tests_run \
	docker_tests web clean fclean_tests fclean re
