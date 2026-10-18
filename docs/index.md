# R-Type developer documentation

This documentation is for developers who want to work on **R-Engine** (the engine)
or **R-Type** (the game). It explains how the project works in a broad way; the
code is there for the details.

New to the project? Read the pages in this order:

1. [Architecture](architecture.md): the big picture. Layers, managers, and what happens in one frame.
2. [ECS](ecs.md): how entities, components and systems work, plus the list of what already exists.
3. [Events](events.md): how systems and the game talk to each other without depending on each other.
4. [Networking](network.md): what the engine does for you over the network, and how a game uses it.
5. [Protocol](protocol.md): the binary protocol, byte by byte (enough to write a new client).
6. [How-to guides](how-to.md): practical tutorials for the most common tasks.
7. [Contributing](contributing.md): how we work as a team (branches, commits, pull requests).

To build and run the project, see the [README](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2#readme) at the root of the repository.
