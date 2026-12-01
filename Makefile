##
## EPITECH PROJECT, 2022
## my_printf
## File description:
## Builds libmy.a (the subject's rules), and runs the tests against glibc
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2 $(COVERAGE)
CPPFLAGS	+=	-Iinclude
PYTHON		?=	python3

SRC			=	src/my_printf.c				\
				src/engine.c				\
				src/extension.c				\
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

UNIT_SRC	=	tests/unit/helpers.c			\
				tests/unit/test_api.c			\
				tests/unit/test_bigdec.c		\
				tests/unit/test_conversions.c	\
				tests/unit/test_float_value.c	\
				tests/unit/test_output.c		\
				tests/unit/test_regressions.c	\
				tests/unit/test_spec.c

# The suites against glibc use the bonus build: my_snprintf, my_dprintf, %b.
BONUS_SRC	=	$(filter-out src/extension.c,$(SRC))	\
				bonus/src/extension.c		\
				bonus/src/my_snprintf.c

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
TEST_INC	=	-Iinclude -Ibonus/include
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all \
				-fno-omit-frame-pointer
TEST_IMAGE	=	my-printf-glibc

all: $(NAME)

$(NAME): $(OBJ)
	ar rcs $(NAME) $(OBJ)

clean:
	rm -f $(OBJ) src/*.gcda src/*.gcno *.gcda *.gcno

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS) $(GOLDEN) $(RECORDER) $(MATRIX) $(FUZZ) \
		$(GENERATED) tests/golden/cases.rec.c

re: fclean
	$(MAKE) $(NAME)

# The subject's rules: fclean, libmy.a, then the tests linked with the lib.
unit_tests: fclean
	$(MAKE) $(NAME) COVERAGE=--coverage
	$(CC) $(TEST_FLAGS) $(CPPFLAGS) --coverage -o $(UNIT_TESTS) $(UNIT_SRC) \
		-L. -lmy -lcriterion

tests_run: unit_tests
	./$(UNIT_TESTS)

$(GENERATED): $(CASES) $(REFERENCE) tests/golden/generate.py
	$(PYTHON) -I tests/golden/generate.py $(CASES) $(REFERENCE) $@

$(GOLDEN): $(BONUS_SRC) $(GENERATED) tests/golden/golden.c \
	tests/golden/capture.c tests/golden/json.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(TEST_INC) -Itests/golden -o $@ \
		$(BONUS_SRC) tests/golden/golden.c tests/golden/capture.c \
		tests/golden/json.c

$(RECORDER): $(CASES) tests/golden/generate.py tests/golden/record.c \
	tests/golden/capture.c tests/golden/json.c
	$(PYTHON) -I tests/golden/generate.py $(CASES) - tests/golden/cases.rec.c
	$(CC) $(TEST_FLAGS) -Itests/golden -o $@ tests/golden/record.c \
		tests/golden/capture.c tests/golden/json.c

$(MATRIX): $(BONUS_SRC) tests/compare/compare.c tests/compare/matrix.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(TEST_INC) -Itests/compare -o $@ \
		$(BONUS_SRC) tests/compare/compare.c tests/compare/matrix.c

$(FUZZ): $(BONUS_SRC) tests/compare/compare.c tests/compare/fuzz.c
	$(CC) $(TEST_FLAGS) -O1 $(EXTRA) $(TEST_INC) -Itests/compare -o $@ \
		$(BONUS_SRC) tests/compare/compare.c tests/compare/fuzz.c -lm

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

# The subject's rules on the delivered libraries; the CI runs it in the
# reference image, so the list is what the Makefiles build there.
functions:
	COMMIT="$(COMMIT)" sh ci/check-functions.sh

matrix: $(MATRIX)
	./$(MATRIX)

fuzz: $(FUZZ)
	./$(FUZZ) $(or $(SEED),1) $(or $(RUNS),200000)

# The two cases of 2^31 bytes stay out of the slow runs: plain golden covers them.
sanitize:
	$(MAKE) fclean
	$(MAKE) $(GOLDEN) $(MATRIX) $(FUZZ) EXTRA="$(SANITIZE)"
	./$(GOLDEN) --skip-huge && ./$(MATRIX) && ./$(FUZZ) 7 50000
	$(MAKE) fclean

# Rebuilt through a sub-make: in check, sanitize has just deleted the
# binaries this make believes up to date. Docker raises the descriptor
# limit to 2^30, which Valgrind refuses.
valgrind:
	$(MAKE) fclean
	$(MAKE) $(GOLDEN)
	ulimit -n 4096 && valgrind --error-exitcode=1 --leak-check=full \
		--errors-for-leak-kinds=all --trace-children=yes -q \
		./$(GOLDEN) --skip-huge

# Everything, on Linux x86-64 with glibc 2.41 (or make docker_tests).
check: tests_run functions golden matrix fuzz sanitize valgrind
	$(MAKE) -C bonus tests_run

docker_tests:
	docker build --platform linux/amd64 -t $(TEST_IMAGE) -f tests/glibc.Dockerfile tests
	docker run --rm --platform linux/amd64 -v "$(CURDIR)":/src -w /src \
		$(TEST_IMAGE) make check

web:
	$(MAKE) -C web

.PHONY: all clean fclean re unit_tests tests_run golden reference native \
	functions matrix fuzz sanitize valgrind check docker_tests web
