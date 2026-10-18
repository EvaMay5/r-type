/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Shared
*/

#include "Shared.hpp"
#include "Life.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

void rtype::registerShared(rengine::Engine &engine)
{
    engine.getRegistry().registerComponent<PlayerSlot>();

    auto &replication = engine.getReplication();
    replication.addComponent<rengine::Transform>(0);
    replication.addComponent<rengine::Velocity>(1);
    replication.addComponent<rengine::Life>(2);
    replication.addComponent<PlayerSlot>(3);

    auto &messages = engine.getMessages();
    messages.add<PlayerJoined>(32, rengine::Reliability::Reliable);
    messages.add<PlayerLeft>(33, rengine::Reliability::Reliable);
}
