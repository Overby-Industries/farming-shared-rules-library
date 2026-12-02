# Farming shared rules library

The rules of Overby Industries' farming games in plain C++17, with no game engine: the crops and how they grow; a greenhouse or dome
with its water, nutrients, lights, power, sun and dust; the colony that has to be fed (three difficulties, success and failure, the
score, expansion and new colonists); and Mars's terraforming. The same rules can run in the Godot games and, compiled to WebAssembly,
in the browser edition of Mars Farming.

| Folder | What is in it |
|---|---|
| `core/` | The rules, header-only: `species.hpp`, `plant.hpp`, `bay.hpp`, `colony.hpp`, `terraform.hpp` |
| `tests/` | Their tests, including a check that every crop grows in both greenhouses and strategy runs that pin down which ways of farming win each difficulty |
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

## The crops

29 crops, which a menu sorts into five groups (`Group` and `kGroups` in `core/species.hpp`):

| Group | Crops |
|---|---|
| Leafy greens | lettuce, cabbage, broccoli, spinach, kale |
| Roots and tubers | radish, potato, sweet potato, carrot, beet, onion |
| Fruit and vegetables | tomato, pepper, cucumber, zucchini, strawberry |
| Grains and seeds | quinoa, wheat, rice, maize, barley, oats, sunflower |
| Beans, peas and lentils | lentil, chickpea, soybean, bean, pea, peanut |

The first four (lettuce, radish, tomato, potato) are the original crops and keep their numbers. The other 25 follow them in the
table (ids 4 to 28), so a crop's id, which saves use, never changes. The food energy, growing time, yield and light of the new crops
come from published figures (USDA FoodData Central, FAOSTAT, seed catalogues, NASA's work with dwarf crops); the comment at the top of
`core/species.hpp` names the sources and says how each figure was scaled to a 0.09 m² slot. Every crop also carries its protein, from the
same food entry as its energy (`protein_g_per_kg`): the diet score below reads it.

## The diet in the score

A colony lives or dies on calories alone (`core/colony.hpp`), and that has not changed. What the farm *grows* decides how well it
*scores*. Besides the points for the days lasted, the food grown and the number of different crops (up to 8), the score has two diet
bonuses. They are shares of the food points, so they grow with the harvest and with the difficulty multiplier:

| Bonus | Worth | How it is earned |
|---|---|---|
| Balanced menu | up to 30% of the food points | Each food group's share of the energy grown, against the share it is asked for: greens 5%, roots 10%, fruit 5%, grains 20%, legumes 10% (half of the energy is left free). A group earns up to its share, and the bonus is scaled by the average of the five groups. |
| Protein | up to 10% of the food points | Grams of protein per 1,000 kcal of everything grown: nothing at 15 g or less, in full at 30 g (about 12% of the energy). |

A complete diet makes the food worth 40% more. Both are judged on what the farm *grew*, not on what the crew ate, and neither can decide
whether the colony survives.

Only crops that are not mostly water count towards the protein: at least 600 kcal a kilo, which is the potato, the sweet potato and
every grain, pulse and seed (15 crops). Lettuce holds a lot of protein for its calories (91 g per 1,000 kcal) but nobody can live on its
calories, so counting it would let a farm of lettuce claim a full-protein menu. The energy of every crop still counts in what the
protein is divided by, so a farm that grows mostly leaf and fruit dilutes its protein.

`tests/test_colony.cpp` pins what this is for. On Easy, a bed each of lettuce, potato, wheat and soybean (four of the five groups, and
over the protein target) earns a bigger diet bonus than a farm of any one of those crops, although it grew less food than the potato
farm. On Difficult, three beds of potato with a mixed bed beside them (lettuce, tomato, wheat, lentils) win as the plain lettuce-and-potato
farm does, and score more for their diet. When it was designed that was about 23,650 points against 21,800, of which about 1,850 and
1,250 were diet. Scores from before the diet existed are not comparable with these.

## Where the rules came from

Copied on 2026-11-27 from Mars Farming at commit `9352675`, where they were identical to the station game's. The two Godot games still
keep their own copies; switching them to this library is planned once the browser edition works.

## A note on the numbers

Every growth time, yield, colony number and terraforming number is a **design value**: a starting point to tune by playing, not a
validated agronomic or engineering model.

## License

See [LICENSE](LICENSE).
