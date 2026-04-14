## EPITECH PROJECT, 2026
## My Teams
## File description:
## Makefile for C++
##

CXX			=	g++
CXXFLAGS 	=	-W -Wall -Wextra -std=c++20 -I./include -I./server/include -I./client/include -I./libs/myteams

LDFLAGS		=	-L./libs/myteams -lmyteams -luuid

SRCS_SERV	=	server/src/main.cpp \
				server/src/server.cpp \
				server/src/database.cpp \

OBJ_SERV	=	$(SRCS_SERV:.cpp=.o)
NAME_SERV	=	myteams_server

SRCS_CLI	=	client/src/main.cpp	\
				client/src/Client.cpp \
				client/src/parseCommand.cpp \

OBJ_CLI		=	$(SRCS_CLI:.cpp=.o)
NAME_CLI	=	myteams_cli

all: server cli

server: $(OBJ_SERV)
	$(CXX) -o $(NAME_SERV) $(OBJ_SERV) $(LDFLAGS)

cli: $(OBJ_CLI)
	$(CXX) -o $(NAME_CLI) $(OBJ_CLI) $(LDFLAGS)

clean:
	rm -f $(OBJ_SERV) $(OBJ_CLI)

fclean: clean
	rm -f $(NAME_SERV) $(NAME_CLI)

re: fclean all

.PHONY: all server cli clean fclean re