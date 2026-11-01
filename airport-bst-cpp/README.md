# Airport Code Lookup Service

EECE 2560 · Fundamentals of Engineering Algorithms · Fall 2026  
MyungJin Suh

A travel desk looks an airport up by its three-letter IATA code. This program keeps that directory in a binary search tree: search, insert, and delete, plus alphabetical listings and range queries such as every code from BOS to BWI. The tree is loaded from the OpenFlights airport file.

## The problem

Every booking, boarding pass, and bag tag names an airport by its IATA code (`BOS` for Boston Logan, `JFK` for New York Kennedy). The service has to return the name, city, country, and location for a code, stay correct as airports are added and removed, and answer range questions without walking subtrees that cannot contain a match.

The key is the IATA code. The record stores the name, city, country, ICAO code, latitude, and longitude. Insert and search are iterative. Inserting the 6,072 codes in sorted order builds a chain of length n − 1, and a recursive insert on that chain can overflow the call stack.

## Data

The file `data/airports.dat` is the OpenFlights airport database posted for the course ([openflights.org/data.php](https://openflights.org/data.php), repository `jpatokal/openflights`). It is published under the Open Database License. Credit: **OpenFlights.org**.

One airport per line, comma-separated, text in double quotes, `\N` for a missing value. Names can contain commas and quotes (`Harstad/Narvik Airport, Evenes`, `Magdeburg "City" Airport`), so the loader parses quotes instead of splitting on every comma. Lines whose IATA code is `\N` are skipped. Fields after longitude are ignored.

Checked against the posted file:

| Fact | This program |
|---|---|
| 7,698 lines | 7,698 lines read |
| 6,072 airports with a 3-letter IATA code | 6,072 loaded |
| lines with no IATA code | 1,626 skipped |
| distinct codes | 6,072, so 0 duplicates |
| countries | 235 |
| airports in the United States | 1,251 |

## Build and run

From this directory:

```bash
g++ -std=c++17 -O2 src/*.cpp -o airports
./airports
```

The same command with `-Wall -Wextra -pedantic` compiles with no warnings. Two other entry points:

```bash
./airports --test          # every milestone check, exits 0 only if all pass
./airports --experiment    # the Task 6 table only
```

`./airports --load data/airports.dat` loads the file and then opens the prompt.

## Commands

| Command | What it does |
|---|---|
| `load FILE` | Build the tree from `airports.dat`, or rebuild it from a preorder code file |
| `find CODE` | Print the airport, the path of every code compared, and the comparison count |
| `remove CODE` | Delete the airport and name the case (D1 leaf, D2 one child, D3 two children) |
| `add` | Insert `QQQ`, MyungJin Suh Airport, Boston, then validate |
| `min` / `max` | Smallest and largest IATA codes |
| `list` | Every airport in code order (inorder), then a sorted check |
| `save FILE` | Write the codes in preorder, one per line |
| `range FROM TO` | Every airport with a code from `FROM` to `TO`, and how many nodes were visited |
| `levels [N]` | Level order of the top N levels (default 3) |
| `rebalance` | Rebuild by the middle-element rule |
| `validate` | Check the BST property with the (lo, hi) method |
| `shape` | Size, height, and average depth |
| `experiment` | Task 6: file order, sorted order, balanced, and a random shuffle |
| `help` / `quit` | |

Height is the number of edges on the longest path. The depth of the root is 0. A duplicate key is reported and not inserted (rule I4).

## Sample session

The prompts below are what the program prints. The paths are the real search paths for this file.

```
> load data/airports.dat
Loaded 6072 airports (1626 lines skipped: no IATA code). Duplicates: 0
Height: 177 Average depth: 18.3
> find BOS
Path: GKA -> AEY -> EGS -> BUJ -> BJA -> BSK -> BOY -> BNI -> BOH -> BOO -> BOU -> BOS (comparisons: 12)
BOS General Edward Lawrence Logan International Airport, Boston, United States
> find XYZ
Path: GKA -> MAG -> POM -> WWK -> YAM -> XFW -> XGN -> XLS -> XRY -> XVS -> YAI -> YAA -> XYA -> XYE -> (NULL) (comparisons: 14) not found
> range BOS BWI
BOS General Edward Lawrence Logan International Airport, Boston, United States
BOR Borges Airport, Bauru, Brazil
...
BWI Baltimore/Washington International Thurgood Marshall Airport, Baltimore, United States
113 airports, 127 nodes visited
> remove BOS
Deleted BOS (case D2: only a left child, BOR) validate: OK
> remove MAG
Deleted MAG (case D3: two children, successor MAH) validate: OK
> rebalance
Height: 12 Average depth: 10.7
validate: OK
```

`range` prints every matching airport; the block above keeps the first, the last, and the total. `MAG` has two children, so that delete is case D3. The successor `MAH` is copied into `MAG`'s place and the successor node is removed.

`./airports --test` rebuilds the file-order tree before each delete and prints the top three levels before and after. It also searches the root (`GKA`, 1 comparison), a leaf (`AAC`), a node at depth 177 (`YZR`, Chris Hadfield Airport, Sarnia, 178 comparisons), a code smaller than every key (`000`, which falls off the left of `AAA`), and a code larger than every key (`ZZZ`, which falls off the right of `ZZV`). Minimum is `AAA`, maximum is `ZZV`.

The made-up airport is `QQQ` / MyungJin Suh Airport / Boston. On the file-order tree it inserts as a leaf, `find QQQ` takes 22 comparisons, and `remove QQQ` is case D1.

## Deletion cases on the file-order tree

| Case | Code | Result |
|---|---|---|
| D1, leaf | `AAC` | El Arish. The node is unlinked. |
| D2, left child only | `BOS` | `BOR` takes its place. |
| D2, right child only | `YAZ` | `YBB` takes its place. |
| D3, two children | `MAG` | Inorder successor `MAH` replaces it. Level 1 changes from `AEY MAG` to `AEY MAH`. |
| Root | `GKA` | Also D3. Successor `GKE` becomes the key stored at the root. |

`AAC`, `BOS`, and `YAZ` sit below level 2, so the top three levels stay `GKA` / `AEY MAG` / `AAE EGS HGU POM`. `validate` is true after each of these, and the inorder listing stays sorted.

Saving the preorder codes and loading that file rebuilds a tree with the same height (177), the same average depth (18.3), and the same level order.

## Task 6 — why the shape changes the running time

Same 6,072 keys, four insertion orders. Each timing is 10,000 successful searches of codes drawn with `mt19937` seed 2560. The shuffle uses seed 2. Heights and average depths are properties of the tree. The milliseconds are one `g++ -O2` run and will move a little on another machine.

| Build order | Height | Average depth | Time for 10,000 searches | Comparisons |
|---|---:|---:|---:|---:|
| File order | 177 | 18.3 | 4.46 ms | 196,675 |
| Sorted order | 6,071 | 3,035.5 | 347.77 ms | 30,354,864 |
| Balanced (middle rule) | 12 | 10.7 | 3.45 ms | 116,441 |
| Random shuffle (bonus) | 27 | 14.2 | 4.13 ms | 152,042 |

These are the heights the handout gives for the posted file: file order 177, sorted order n − 1 = 6,071, balanced ⌊log₂ 6072⌋ = 12. The shuffle height 27 sits in the handout's "about 25 to 29". Other seeds land in the mid-20s to low-30s.

Search, insert, and delete each follow one path from the root, so each is O(h). The comparison counts follow the shape. A balanced search looks at about 11.6 nodes. A file-order search looks at about 19.7, which is the average depth 18.3 plus the node itself. A search in the sorted chain looks at about 3,035 nodes, and 10,000 of those searches cost about 260 times as many comparisons as the balanced tree. The clock moves with that cost, from 3.45 ms to 348 ms.

File order is much taller than a shuffle even though its average depth (18.3) is only a little worse than the shuffle (14.2). Most nodes are not on the long path. The height is a thin tail, and a key on that tail pays for it: `YZR` is at depth 177, so finding it costs 178 comparisons. After `rebalance` the same tree has height 12, and every search is a short walk.

The file produces that tail because of the order of the lines, not because the codes themselves are unbalanced. OpenFlights lists airports by id, and the ids were assigned region by region. Inside a region the codes tend to increase: 3,509 of the 6,071 adjacent pairs go up, and the longest increasing run is 162 codes. Iceland in the file is the whole idea in one block: `AEY EGS HFN HZK IFJ KEF PFJ RKV SIJ VEY`, already sorted. Canada is a long run of `Y` codes. Each next code in a rising run is inserted as the right child of the one before it, so the run becomes a spine. The path to `YZR` is that Canadian spine. A random shuffle breaks the runs, the root lands near the middle of the key space, and the height stays near 27. Sorted order is the same phenomenon with nothing but rising pairs, so the tree is one right spine of height 6,071.

The balanced build avoids the insertion order entirely. It sorts the keys, takes the middle element as the root, and builds each half the same way (see `docs/pseudocode.md`). The height is ⌊log₂ n⌋ and the average depth is 10.7.

## Layout

```
src/Airport.h        the record
src/Airport.cpp
src/AirportBST.h     the tree; root is private
src/AirportBST.cpp   insert, search, delete, validate, range, rebalance
src/main.cpp         command loop, loader, Task 6
data/airports.dat    OpenFlights airport file
docs/pseudocode.md   build, insert, search, delete, validate, range, balanced build
```

`./airports --test` is the milestone check: load counts, every search case, every deletion case, validate after each insert and delete, inorder sorted, preorder save/load with the same shape, `range BOS BWI` = 113 airports and 127 nodes, and the four heights above. The last run reported `All checks passed (88)`.

`docs/airport_bst_session.mp4` is a short session: `find BOS`, `find XYZ`, `range BOS BWI` (113 airports, 127 nodes), `remove MAG` (case D3, successor MAH), `validate`, and `rebalance` (height 12, average depth 10.7).
