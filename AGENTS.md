# AGENTS.md

This file provides guidance to coding agents working with code in this repository.

## Project

asuka is a book scanner written in C++ and Qt Quick (QML), multiplatform and made for phones first. The camera stays in live feed while the user turns the pages of a printed book; asuka scans each page and puts them together as a PDF, which [autran](https://github.com/lucaaaaum/autran) can convert into an EPUB. [ARCHITECTURE.md](ARCHITECTURE.md) tells what is already built.

Every behavior a user could reasonably want another way is configurable, but ships with a default good enough that an ordinary user never has to touch it. When a behavior is decided, pick that default first, and add the setting that changes it to the roadmap when it is not built at once.

Design every feature for a phone first: a touch screen, a limited battery and memory, and a book of a thousand pages. Never hold every page of a book in memory, and never block the interface's thread with image work.

[ROADMAP.md](ROADMAP.md) lists what will be done, one line per item, with no explanations; questions still open are `Decide:` items, and only the user closes them. [ARCHITECTURE.md](ARCHITECTURE.md) describes what is implemented, and, in its Design section, what is decided but not built yet.

After every code change, reread ARCHITECTURE.md and ROADMAP.md and bring them in line with the code:

- Update ARCHITECTURE.md wherever the change adds, alters or removes something it describes; when the change builds something from its Design section, move that text to the section that describes the code, and update this file, or the nested `AGENTS.md` or skill that holds it, when the change affects a convention.
- When the change ships a roadmap item, check it (`- [x]`) instead of removing it. Remove an entry only when it is dropped for good and will never be implemented.

## Where the conventions live

This file holds what applies to every change. The rest lives in an `AGENTS.md` inside the directory it concerns, and in skills under `.agents/skills/`, so an agent reads it only when it works there. Agents that load nested `AGENTS.md` files on their own will find them as they open files; if yours does not, read the one for a directory before changing anything under it.

| File | What it holds |
|---|---|
| `src/AGENTS.md` | The program: the layers, what goes in C++ and what in QML, and the translations. |
| `nix/AGENTS.md` | The flake's shell, its package and its pinned inputs. |
| `.agents/skills/release/SKILL.md` | Branches, versions, CI and the release workflow. |

The skills follow the open [Agent Skills](https://agentskills.io) format. `.claude/skills/` only links to them, for Claude Code, which does not read `.agents/skills/`; `.gemini/settings.json` only tells Gemini CLI to read `AGENTS.md`. Keep every instruction in the neutral files.

## Environment and commands

The dev environment is a Nix flake loaded through direnv (`use flake`); `nix/AGENTS.md` describes its shell and package.

```bash
cmake -B build -G Ninja                       # configure, once
cmake --build build
./build/src/asuka
ctest --test-dir build --output-on-failure    # QT_QPA_PLATFORM=offscreen runs them without a screen
nix build .#asuka                             # build and test the package into result/
clang-format -i $(git ls-files '*.cpp' '*.h') # format the C++ files
qmlformat -i $(git ls-files '*.qml')          # format the QML files
nixfmt flake.nix nix/                         # format the Nix files
```

### Tests

Tests use Qt Test only and live in `tests/`, in a directory per layer, as `tst_<what they cover>`. `tests/support` holds the fakes and the made-up pages they share. The screens are tested from C++ (`tst_screens`), with frames handed to them in place of the camera.

- Cover a new behavior with tests in the same PR, error paths included.
- Tests never need a camera, a screen or the network, and never open the machine's own camera: what talks to the outside world stays behind a contract, so the tests pass fakes.

### Branches

Work for a version gathers in `release/vX.Y.Z`, branched from `main`, through ordinary PRs; urgent fixes go in `hotfix/vX.Y.Z`. Never bump a version by hand: the branch name is the version. The `release` skill (`.agents/skills/release/SKILL.md`) has the whole flow.

## Code style

- **Clarity over comments.** Avoid writing code comments as much as you possibly can. Make the code explain itself through names, small functions and plain control flow. Before adding a comment, check whether a better name or a clearer structure would make it unnecessary.
- **Comments explain *why*, never *how*.** When a comment is truly needed, it records the reason behind a decision that the code cannot show on its own: a standard being followed, a constraint, or a non-obvious trade-off. Never write a comment that describes what the code does or how it works: if the code needs that, it is not clear enough, and adding a comment instead of fixing the design is sloppy design. Keep comments short and true when the code changes, and never leave commented-out code, TODOs or notes about the change history.
- **`Id`, never `ID`**, in the identifiers we write (`BookId`, `pageId`).
- **Production code never knows tests exist.** Write code that is testable by design, for example by taking its dependencies as parameters, but never shape it, name it or comment it around tests.
- **Order functions and methods by call order, depth first.** A function comes right before the functions it calls, in the order it calls them, and each callee is followed by its own callees before the caller's next callee. If A calls B and D, and B calls C, the order in the file is A, B, C, D. A function called from several places goes after its first caller in that order. In C++, declare the functions first where this order needs it.
- **Ownership is explicit.** A `QObject` belongs to its parent, and everything else to a value or a smart pointer; no `delete` by hand.

## Examples and test data

In comments, documentation, examples and tests, use fictional names or historical figures (Machado de Assis, Ada Lovelace…), never real names of contributors, users or other living private people. Scanned pages used as test data come only from books in the public domain.
