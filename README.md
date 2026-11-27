# Farming shared rules library

The rules of Overby Industries' farming games in plain C++17, with no game engine: the crops and how they grow; a greenhouse or dome
with its water, nutrients, lights, power, sun and dust; the colony that has to be fed (three difficulties, success and failure, the
score, expansion and new colonists); and Mars's terraforming. The same rules can run in the Godot games and, compiled to WebAssembly,
in the browser edition of Mars Farming.

| Folder | What is in it |
|---|---|
| `core/` | The rules, header-only: `species.hpp`, `plant.hpp`, `bay.hpp`, `colony.hpp`, `terraform.hpp` |
| `tests/` | Their tests, including strategy runs that pin down which ways of farming win each difficulty |
| `bindings/web/` | The browser binding (Emscripten embind): a `Bay` class and a few functions for JavaScript |
| `scripts/` | `test.sh` runs the tests natively and as WebAssembly; `build-wasm.sh` makes the browser build in `dist/` |

## Test and build

On Linux, macOS or WSL, with CMake, g++, clang++, Emscripten and Node.js (Debian and WSL: `sudo apt install cmake g++ clang emscripten`):

```
bash scripts/test.sh
bash scripts/build-wasm.sh
```

From Windows PowerShell, run them through WSL: `wsl bash scripts/test.sh`.

`build-wasm.sh` writes `dist/farm-rules.mjs` (the loader, an ES module), `dist/farm-rules.wasm` and `dist/build-info.json` (the source
commit and Emscripten version). The build is single-threaded WebAssembly, so any web host can serve it with no special headers.

## Where the rules came from

Copied on 2026-11-27 from Mars Farming at commit `9352675`, where they were identical to the station game's. The two Godot games still
keep their own copies; switching them to this library is planned once the browser edition works.

## A note on the numbers

Every growth time, yield, colony number and terraforming number is a **design value**: a starting point to tune by playing, not a
validated agronomic or engineering model.

## License

See [LICENSE](LICENSE).
