/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Main.cpp
*/

#include <iostream>
#include <string>
#include "Client.hpp"

int main(int argc, char const *argv[])
{
    rtype::ClientOptions options;

    if (argc > 4 || (argc > 1 && std::string(argv[1]) == "-h")) {
        std::cerr << "Usage: " << argv[0] << " [host] [port] [name]   (default 127.0.0.1 4242 Player)" << std::endl;
        return 84;
    }
    if (argc > 1)
        options.host = argv[1];
    if (argc > 2)
        options.port = argv[2];
    if (argc > 3)
        options.name = argv[3];

    rtype::Client client(options);
    return client.run();
}
