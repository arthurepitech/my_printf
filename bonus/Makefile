##
## EPITECH PROJECT, 2022
## my_printf
## File description:
## The bonus library: the core sources, with bonus/src/extension.c in place
## of src/extension.c (%b, %B, %S, %C), plus my_dprintf and my_snprintf
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2 $(COVERAGE)
CPPFLAGS	+=	-I../include -Iinclude

CORE		=	my_printf.c					\
				engine.c					\
				output.c					\
				output_end.c				\
				spec_parse.c				\
				spec_length.c				\
				args.c						\
				field.c						\
				conv_integer.c				\
				conv_pointer.c				\
				conv_text.c					\
				conv_wide.c					\
				conv_unknown.c				\
				conv_float.c				\
				conv_hex_float.c			\
				float_value.c				\
				float_emit.c				\
				bigdec.c					\
				bigdec_digits.c

BONUS		=	extension.c					\
				my_snprintf.c

OBJ			=	$(addprefix obj/core_,$(CORE:.c=.o)) \
				$(addprefix obj/bonus_,$(BONUS:.c=.o))
NAME		=	libmy.a
UNIT_TESTS	=	unit_tests

all: $(NAME)

$(NAME): $(OBJ)
	ar rcs $(NAME) $(OBJ)

obj/core_%.o: ../src/%.c
	@mkdir -p obj
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

obj/bonus_%.o: src/%.c
	@mkdir -p obj
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	rm -rf obj *.gcda *.gcno

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS)

re: fclean
	$(MAKE) $(NAME)

unit_tests: fclean
	$(MAKE) $(NAME)
	$(CC) -std=c11 -Wall -Wextra -Wno-format -g $(CPPFLAGS) -o $(UNIT_TESTS) \
		tests/test_bonus.c -L. -lmy -lcriterion

tests_run: unit_tests
	./$(UNIT_TESTS)

.PHONY: all clean fclean re unit_tests tests_run
