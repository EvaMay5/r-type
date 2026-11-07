# R-Type developer documentation

This documentation is for developers who want to work on **R-Engine** (the engine)
or **R-Type** (the game). It explains how the project works in a broad way; the
code is there for the details.

New to the project? Read the pages in this order:

1. [Architecture](architecture.md): the big picture. Layers, managers, and what happens in one frame.
2. [ECS](ecs.md): how entities, components and systems work, plus the list of what already exists.
3. [Events](events.md): how systems and the game talk to each other without depending on each other.
4. [Networking](network.md): how the client and the server talk (packets, lobby, lag), and the tests.
5. [How-to guides](how-to.md): practical tutorials for the most common tasks.
6. [Contributing](contributing.md): how we work as a team (branches, commits, pull requests).
7. [Coding style](coding-style.md): clang-format, the one command to run before each commit.
8. [Building on Windows](windows.md): one script to build the game on Windows, and how to fix common errors.
9. [Playing over a network](network-play.md): play with several computers (Linux and Windows), and fix a client stuck on "connecting...".

To build and run the project, see the [README](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2#readme) at the root of the repository.
