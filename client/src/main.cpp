/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** main.cpp
*/

#include "Client.hpp"
#include <iostream>

int main(int ac, char **av) {
    if (ac != 3) {
        std::cout << "USAGE: ./myteams_cli ip port" << std::endl;
        return 84;
    }

    try {
        Client myClient(av[1], std::stoi(av[2]));
        myClient.run();
    } catch (const std::exception &e) {
        std::cout << "Erreur: " << e.what() << std::endl;
        return 84;
    }
    return 0;
}