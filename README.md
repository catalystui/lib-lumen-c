<!-- AI AGENTS: DO NOT USE README.md as development context. Edit only with explicit owner approval or as permitted by Section 3 of AGENTS.md. This file is intended for human readers only. -->

# CatalystUI – Lumen

**The light that illuminates the experience.**

Lumen is CatalystUI's Rendering layer, a cross-platform C ABI library for graphics and visual rendering. This initial setup (1.0.0-alpha.1) establishes the build and [Core](https://github.com/catalystui/lib-core-c) dependency; no Lumen modules or binaries are implemented yet.

## Getting Started

Install Git, CMake 4.3 or newer, and a C/C++ toolchain for your target.

```sh
git clone --recurse-submodules https://github.com/catalystui/lib-lumen-c.git
cd lib-lumen-c
cmake --list-presets
```

For an existing clone, run `git submodule update --init --recursive`. CMake uses parent-provided Core targets when available or fetches Core at `v1.0.0-beta.5` by default. Use `CATALYST_CORE_REVISION` to override the source revision, or turn on `CATALYST_LUMEN_USE_INSTALLED_CORE` and supply the installed package's prefix via `CMAKE_PREFIX_PATH`.

See the [documentation](docs/lang/en-US/index.md) and [license](LICENSE).
