# cpp-playground

A personal playground for trying out C++ concepts, language features, and utility ideas **in
isolation**. Nothing here is consumed by another project, and nothing here needs to be
production-ready.

## Proof of concept, not implementation

The deliverable for any task in this repo is the **smallest code that demonstrates the idea
works**. That means:

- Skip error handling, configurability, logging, and API completeness — unless the experiment is
  specifically *about* one of those.
- Don't generalize past what the experiment shows. No extra overloads, no "while we're here"
  hardening, no abstraction layers for hypothetical future use.
- One concept per experiment. If an idea has three interesting parts, do the interesting one.
- Prefer a demo that prints its result over a design that merely compiles.

If a task seems to call for a full subsystem, build the PoC slice of it and say what was left out.

## Where code goes

**Implement the experiment in `src/main.cpp`.** It is the driver: `main()` sets up the concept,
exercises it, and prints what happened.

- **Each new experiment replaces the previous contents of `main.cpp`.** One experiment owns
  `main()` at a time. Clear out what's there — no need to ask; prior work stays recoverable in
  git history.
- **Creating files outside `main.cpp` is fine and expected** when the concept needs a reusable
  type of its own. Put it in a topic folder under `src/`, alongside the existing ones:
  - `src/utils/` — `Timer.h`, `ThreadSafeQueue.h`, `vector.h` (a hand-rolled `std::vector`)
  - `src/math/` — `si.h` (compile-time dimensional analysis)
  - `src/frame_graph/` — a render-graph PoC
  - …or a new folder for a new topic.
- **Any new header must be added to the `FILE_SET HEADERS` list in `src/CMakeLists.txt`**, or it
  won't show up in the IDE project. (That list currently repeats `resource_pool.h` — harmless.)
- `src/pch.h` is a precompiled header already pulling in ~35 STL headers, so most of the standard
  library is available without an `#include`. Add broadly useful STL includes there; keep
  experiment-specific includes in the file that needs them.
- `WORKING_DIRECTORY` is defined as a string literal pointing at the repo root, for experiments
  that need to read a file from disk.

## Build & run

The build is driven by **CMake presets** (Ninja generator, C++23). Default to **`clang-debug`**.

```sh
cmake --preset clang-debug           # configure — once per preset, and after editing CMakeLists
cmake --build --preset clang-debug   # build
build/clang-debug/src/cpp-playground.exe   # run
```

Every preset builds into `build/<preset-name>/` and produces
`build/<preset-name>/src/cpp-playground.exe`.

| Preset | Build type | When |
| --- | --- | --- |
| `clang-debug` | Debug | **Default — use this.** |
| `clang-development` | RelWithDebInfo | Optimized but debuggable |
| `clang-release` | Release | Only when the experiment is about optimizer behaviour or timing |
| `msvc-debug` / `msvc-development` / `msvc-release` | same | Only to check MSVC-specific behaviour |

Requires the **Vulkan SDK** — `find_package(Vulkan COMPONENTS glslc REQUIRED)` hard-fails the
configure step without it, even though most experiments never touch Vulkan.

## Verification

**Always build *and* run after implementing, and report the program's actual output.**

Have the experiment print something observable (`std::print`) so that "it works" is demonstrated
rather than assumed. There is no test framework here — the `testPresets` in `CMakePresets.json`
have no registered tests, so `ctest` finds nothing. **Running the executable is the test.**

## Conventions

Match the surrounding code:

- Tabs for indentation, Allman braces, `#pragma once` in headers.
- Trailing return types are the norm: `auto elapsed() const -> Unit`.
- `PascalCase` types, `camelCase` functions, `m_`-prefixed private members.
- Wrap a self-contained concept in a lowercase namespace (`mystd`, `si`) so it can't collide with
  the standard library.
- `snake_case` for directories; file naming is inconsistent (`ThreadSafeQueue.h` next to
  `vector.h`) — follow whatever the neighbouring files in that folder do.
- Modern C++ is the point: concepts and `requires` clauses, `std::expected`, ranges, `std::print`.

## Don't

- Don't build the full/production version of a concept — see above.
- Don't add third-party dependencies without asking.
- Don't commit `build/`, `.vs/`, or `.idea/`, and don't edit files inside them.
- Don't add a test framework unless the experiment is about testing.
