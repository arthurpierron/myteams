/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** main.cpp
*/

#include "server.hpp"
#include <iostream>
#include <string>
#include <csignal>

Server* g_server = nullptr;

void signalHandler(int signum) {
    std::cout << "\n[SIGNAL] Interruption reçue (" << signum << "). Arrêt propre..." << std::endl;
    delete g_server; 
    
    std::exit(0);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "USAGE: ./myteams_server port\n";
        return 84;
    }
    std::signal(SIGINT, signalHandler);

    try {
        int port = std::stoi(argv[1]);
        g_server = new Server(port); 
        g_server->run();
        
    } catch (const std::exception& e) {
        std::cerr << "Erreur fatale: " << e.what() << std::endl;
        delete g_server;
        return 84;
    }

    delete g_server;
    return 0;
}