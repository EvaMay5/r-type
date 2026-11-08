# R-Type developer documentation

This documentation is for developers who want to work on **R-Engine** (the engine)
or **R-Type** (the game). It explains how the project works in a broad way; the
code is there for the details.

New to the project? Start with the [README](readme.md) to build and run the game, then
read the pages in this order:

**Getting started**

- [README](readme.md): what the project is, supported platforms, build, run, controls.
- [Building on Windows](windows.md): one script to build the game on Windows, and how to fix common errors.
- [Playing over a network](network-play.md): play with several computers, and fix a client stuck on "connecting...".

**Engine**

- [Architecture](architecture.md): the big picture. Layers, managers, and what happens in one frame.
- [ECS](ecs.md): how entities, components and systems work, plus the list of what already exists.
- [Events](events.md): how systems and the game talk to each other without depending on each other.
- [Scenes](scenes.md): JSON scenes, prefabs and scene behaviours (levels, waves, transitions).
- [Scripting](scripting.md): game logic written in Lua scripts.
- [Accessibility](accessibility.md): the colorblind filter, and how the game stays playable without sound.

**Second game**

- [Block Break](block-break.md): a local brick breaker built on the engine without changing it.

**Network**

- [Networking](network.md): how the client and the server talk (lobby, lag, tick order), and the tests.
- [Protocol specification](protocol.md): the wire format, in RFC style (types, packets, error handling).

**Guides**

- [How-to guides](how-to.md): practical tutorials for the most common tasks.
- [Contributing](contributing.md): how we work as a team (branches, commits, pull requests).
- [Coding style](coding-style.md): clang-format, the one command to run before each commit.

**License**

- [License](license.md): the project is released under the MIT License.
