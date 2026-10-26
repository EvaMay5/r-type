# RFC: R-Type Documentation Index

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-0                                  October 2026
Category: Informational

                    R-Type Documentation Series Index
```

## Status of This Memo

This memo lists the documents of the R-Type documentation series and the
order in which a new developer should read them. Distribution of this memo is
unlimited.

## Abstract

R-Type is a networked remake of the classic shoot'em up, built on top of
R-Engine, a game engine written by the team. The project is documented as a
series of RFC-style memos. Each memo covers one part of the project, uses
numbered sections, and states requirements with the RFC 2119 keywords. This
index is the entry point of the series.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions](#2-conventions)
3. [Document Series](#3-document-series)
4. [Reading Order](#4-reading-order)
5. [Building and Running](#5-building-and-running)
6. [Security Considerations](#6-security-considerations)

## 1. Introduction

This documentation is for developers who want to work on **R-Engine** (the
engine, in `R-engine/`) or **R-Type** (the game, in `R-type/`). It explains how
the project works as a whole; the code is the reference for the details.

## 2. Conventions

The key words "MUST", "MUST NOT", "REQUIRED", "SHALL", "SHALL NOT", "SHOULD",
"SHOULD NOT", "RECOMMENDED", "MAY", and "OPTIONAL" in every document of this
series are to be interpreted as described in
[RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

Every memo starts with a header block, a status, an abstract and a table of
contents, and ends with a Security Considerations section, like an IETF RFC.

| Category | Meaning |
|---|---|
| Standards Track | Defines something that implementations MUST follow to work together (the network protocol). |
| Informational | Describes how the project is built and how to use it. |
| Best Current Practice | Describes how the team works. |

## 3. Document Series

| Number | Title | Category | Page |
|---|---|---|---|
| RTD-0 | Documentation Series Index | Informational | this page |
| RTD-1 | R-Engine and R-Type Architecture | Informational | [architecture.md](architecture.md) |
| RTD-2 | The Entity Component System | Informational | [ecs.md](ecs.md) |
| RTD-3 | The Event Bus | Informational | [events.md](events.md) |
| RTD-4 | Networking Implementation | Informational | [network.md](network.md) |
| RTNP-3 | The R-Type Network Protocol, Version 3 | Standards Track | [protocol.md](protocol.md) |
| RTD-5 | Developer Procedures (How-To) | Informational | [how-to.md](how-to.md) |
| RTD-6 | Contribution Guidelines | Best Current Practice | [contributing.md](contributing.md) |

## 4. Reading Order

A new developer SHOULD read the memos in this order:

1. **RTD-1, Architecture**: the big picture. Layers, modules, and what happens
   in one tick.
2. **RTD-2, ECS**: how entities, components and systems work, and the list of
   what already exists.
3. **RTD-3, Events**: how systems and the game talk to each other without
   depending on each other.
4. **RTD-4, Networking**: how the server and the client are organized around
   the network, and how lag is hidden.
5. **RTNP-3, Protocol**: the exact bytes on the wire. Required only to change
   the protocol or to write a new client or server.
6. **RTD-5, How-To**: step-by-step procedures for the most common tasks.
7. **RTD-6, Contributing**: branches, commits, pull requests and code style.

## 5. Building and Running

Build and run instructions are in the
[README](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2#readme)
at the root of the repository.

## 6. Security Considerations

This memo is an index and raises no security issue by itself. The security
properties of the network protocol are described in
[RTNP-3, Section 12](protocol.md#12-security-considerations).
