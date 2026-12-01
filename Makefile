##
## EPITECH PROJECT, 2022
## my_printf
## File description:
## Builds libmy.a and runs the unit tests
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2
CPPFLAGS	+=	-Iinclude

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
TEST_FLAGS	=	-std=c11 -Wall -Wextra -Wno-format -Wno-format-extra-args \
				-Wno-format-zero-length -g

all: $(NAME)

$(NAME): $(OBJ)
	ar rcs $(NAME) $(OBJ)

$(UNIT_TESTS): $(SRC) $(wildcard tests/unit/*.c)
	$(CC) $(TEST_FLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

tests_run: unit

clean:
	rm -f $(OBJ) *.gcda *.gcno

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS)

re: fclean all

.PHONY: all unit tests_run clean fclean re
