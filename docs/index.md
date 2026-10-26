# R-Type developer documentation

This documentation is for developers who want to work on **R-Engine** (the
engine, in `R-engine/`) or **R-Type** (the game, in `R-type/`). It explains how
the project works as a whole; the code is there for the details.

New to the project? Read the pages in this order:

1. [Architecture](architecture.md): the big picture. Layers, modules, and what happens in one tick.
2. [ECS](ecs.md): how entities, components and systems work, plus the list of what already exists.
3. [Events](events.md): how systems and the game talk to each other without depending on each other.
4. [Networking](network.md): how the server and the client are organized around the network, how lag is hidden, and the tests.
5. [Protocol (RFC)](protocol.md): the exact bytes on the wire. Only needed to change the protocol or to write a new client or server.
6. [How-to guides](how-to.md): practical tutorials for the most common tasks.
7. [Contributing](contributing.md): how we work as a team (branches, commits, pull requests).

To build and run the project, see the
[README](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2#readme)
at the root of the repository.
