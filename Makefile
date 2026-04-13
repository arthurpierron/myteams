## EPITECH PROJECT, 2026
## My Teams
## File description:
## Makefile
##

CC			=	gcc
CFLAGS		=	-W -Wall -Wextra -I./include -I./libs/myteams

LDFLAGS		=	-L./libs/myteams -lmyteams -luuid

SRCS_SERV	=	server/main.c \

OBJ_SERV	=	$(SRCS_SERV:.c=.o)
NAME_SERV	=	myteams_server

SRCS_CLI	=	client/main.c \

OBJ_CLI		=	$(SRCS_CLI:.c=.o)
NAME_CLI	=	myteams_cli

all: server cli

server: $(OBJ_SERV)
	$(CC) -o $(NAME_SERV) $(OBJ_SERV) $(LDFLAGS)

cli: $(OBJ_CLI)
	$(CC) -o $(NAME_CLI) $(OBJ_CLI) $(LDFLAGS)

clean:
	rm -f $(OBJ_SERV) $(OBJ_CLI)

fclean: clean
	rm -f $(NAME_SERV) $(NAME_CLI)

re: fclean all

.PHONY: all server cli clean fclean re