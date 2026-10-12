/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkManager
*/

#ifndef NETWORKMANAGER_HPP_
    #define NETWORKMANAGER_HPP_

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <asio.hpp>

namespace rengine
{
    class Engine;

    class NetworkManager
    {
    public:
        using Endpoint = asio::ip::udp::endpoint;

        explicit NetworkManager(Engine &engine) : _engine(engine) {};
        
        void startup();
        void shutdown();
        void update();
    private:
        Engine &_engine;
    };
}

#endif /* !NETWORKMANAGER_HPP_ */
