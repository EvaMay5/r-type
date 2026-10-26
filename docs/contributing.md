# RFC: Contribution Guidelines

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-6                                  October 2026
BCP: 1
Category: Best Current Practice

                      R-Type Contribution Guidelines
```

## Status of This Memo

This memo specifies the development workflow of the R-Type team. Every team
member is expected to follow it. Distribution of this memo is unlimited.

## Abstract

This memo defines how the team uses Git (branches, commits, pull requests),
the code style of the project, and when the documentation must be updated.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions](#2-conventions)
3. [Branches](#3-branches)
4. [Commits](#4-commits)
5. [Pull Requests](#5-pull-requests)
6. [Code Style](#6-code-style)
7. [Documentation](#7-documentation)
8. [Security Considerations](#8-security-considerations)

## 1. Introduction

Several people work on the same code at the same time. These rules keep
`main` working, keep the history readable, and keep the documentation true.

## 2. Conventions

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

## 3. Branches

1. `main` is the stable branch. Nobody MAY push to it directly.
2. Each feature or fix MUST be developed on its own branch, created from an
   up-to-date `main`.
3. A branch name MUST start with one of these prefixes:

   | Prefix | For | Example |
   |---|---|---|
   | `feat/` | a new feature | `feat/ClientSound`, `feat/DamageSystem` |
   | `fix/` | a bug fix | `fix/CollisionOffset` |

4. A branch SHOULD be updated from `main` (merge or rebase) before its pull
   request is opened.

## 4. Commits

1. A commit SHOULD be small and contain one idea.
2. A commit message MUST start with a type prefix:

   | Type | For |
   |---|---|
   | `feat:` | new behavior |
   | `fix:` | bug fix |
   | `docs:` | documentation only |
   | `refactor:` | code change with no new behavior |

   Examples:

   ```
   feat: add scrolling background system
   fix: remove finished sounds without skipping elements
   docs: add how-to for sound effects
   ```

## 5. Pull Requests

1. Before opening a pull request, the author MUST check that the project
   builds (`cmake --build build`), that the tests pass
   (`cd build && ctest`), and that the game starts.
2. The pull request MUST target `main` and describe what changed and how to
   test it.
3. At least one other team member MUST review and approve it before it is
   merged.

## 6. Code Style

1. Engine code MUST be in the `rengine` namespace, game code in `rtype`.
2. Each component or system SHOULD be in its own file, named after the class.
3. Components MUST be plain structs with data only. The logic MUST go in
   systems ([RTD-2](ecs.md)).
4. Headers MUST use the Epitech header and `#ifndef NAME_HPP_` include guards.
5. Naming:

   | Element | Style | Example |
   |---|---|---|
   | Classes and structs | `PascalCase` | `GameServer` |
   | Functions and variables | `camelCase` | `spawnEnemy` |
   | Private members | `_` prefix | `_clients` |
   | Constants | `UPPER_SNAKE_CASE` | `MAX_PLAYERS` |

## 7. Documentation

The documentation is a series of RFC-style memos ([RTD-0](index.md)). A pull
request that changes what a memo describes MUST update that memo:

| When you add or change... | Update |
|---|---|
| a component or a system | the tables of [RTD-2](ecs.md) |
| an event | the table of [RTD-3](events.md) |
| a module or the loop | [RTD-1](architecture.md) |
| a network system | [RTD-4](network.md) |
| a packet, a field or a constant on the wire | [RTNP-3](protocol.md), and bump `VERSION` if the wire format changes |
| something others will need to do again | a procedure in [RTD-5](how-to.md) |

New memos MUST follow the same format: header block, Status of This Memo,
Abstract, Table of Contents, numbered sections, Security Considerations.

## 8. Security Considerations

Review (Section 5, rule 3) is the main defense against bugs in the code that
parses network data. Changes to `R-type/common/src/Protocol.cpp`,
`R-engine/modules/network/src/` or the server's `NetworkReceiveSystem`
SHOULD come with tests for malformed packets in `ProtocolTests`.
