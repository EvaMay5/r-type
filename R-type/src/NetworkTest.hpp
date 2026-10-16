/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkTest
*/

#ifndef NETWORKTEST_HPP_
#define NETWORKTEST_HPP_

#include <cstdint>
#include <string>

// Manual test of rengine::NetworkManager.
//
// The server assigns an id to each client that connects; each id gets its own
// block colour. Every client moves its own block with the arrow keys and sees
// the blocks of every other client. The server window shows all blocks.
//
//   ./r-type --server [port]          (default port 4242)
//   ./r-type --client [host] [port]   (default 127.0.0.1 4242, run as many as you want)
namespace networktest
{
    int runServer(std::uint16_t port);
    int runClient(const std::string &host, const std::string &port);
}

#endif /* !NETWORKTEST_HPP_ */
