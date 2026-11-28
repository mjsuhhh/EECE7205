# Academic Advising and Course Planning Tool

Menu-driven C++ planner for a subset of the Northeastern BSCmpE requirements.
It compares two ways of assigning courses to semesters:

- topological earliest-semester packing
- backtracking on the same order, pruning on the best span

Student rows are synthetic. EECE titles, hours, and prerequisite clauses are
transcribed in `data/SOURCES.md`.

## Build

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -o planner src/main.cpp
```

## Run

From this directory:

```bash
./planner
```

Menu choices are 1 through 9. Load `data/catalog.csv`, then a student file:

- `data/student_cap16.csv` — nothing completed, 16-credit cap, prefers EECE 4520
- `data/student_cap8.csv` — EECE 2140 and EECE 2160 already completed, 8-credit cap
- `data/student_done.csv` — every required course already completed

`data/pqr.csv` with `data/student_pqr.csv` is the three-course case where the
two planners disagree (greedy span 4, backtracking span 3).

## Test

```bash
./run_tests.sh
```

The checks cover lookup, an unlocked course, the P/Q/R plans, an empty plan,
a zero credit cap, a duplicate code, an unknown clause, a cycle, and the
degree plan. `verifyPlan` is separate from both planners. It checks that every
required course is placed, prerequisites and corequisites hold, the course is
offered that term, and the credit cap holds.

## Experiment

```bash
./planner --experiment
```

This rewrites `experiments/results.csv`. Each row is the average of 7 runs.
Short calls are repeated inside the timer so the average is not one clock tick.
Three families:

| Family | What it is |
|---|---|
| `cap1` | V courses, no prerequisites, every term, one course per semester, S = V |
| `loose` | same courses, unlimited cap, S = 4, so a one-semester plan is found first |
| `chain` | each course is offered in only one semester and requires the previous course |

The time cap on a backtracking search is 2 seconds. A capped run is marked in
the CSV. The runs checked into `experiments/results.csv` did not hit the cap.

## Limitations

The catalog is a subset, not the whole BSCmpE. Offering terms are `FS` because
the catalog page does not list fall or spring. Alternative courses outside
EECE are not required, and their hours are placeholders. Both planners close
OR-clauses by taking the first clause, so they schedule the same set of
courses and differ in the semester assignment. Backtracking stops at 2 seconds.
No external libraries.
