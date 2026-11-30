# PDA HW2 — k-way Min-cut Partitioner

Homework 2 for CS6135 VLSI Physical Design Automation: a two-way / four-way min-cut partitioner based on the Fiduccia–Mattheyses (FM) algorithm.

## Problem

Given a set of cells (each with a size) and a netlist, partition the cells into `k` disjoint groups (`k = 2` or `4`):

- The **cut size** is the number of nets that have cells in more than one group.
- Each group must satisfy the balance constraint:
  - 2-way: `0.45 ≤ size(G) / size(Total) ≤ 0.55`
  - 4-way: `0.225 ≤ size(G) / size(Total) ≤ 0.275`

The objective is to **minimize the cut size** subject to the balance constraint.

## Input / Output Format

**Input** (`testcase/*.txt`)

```text
NumCells <N>
Cell <cellName> <size>
...
NumNets <M>
Net <netName> <numCells>
Cell <cellName>
...
```

**Output** (`output/*.out`): the cut size, then the cells in each group. The groups are `GroupA`–`GroupB` for 2-way and `GroupA`–`GroupD` for 4-way.

```text
CutSize <cut size>
GroupA <number of cells>
<cellName>
...
GroupB <number of cells>
...
```

## Algorithm

1. **Initial partition.** Sort cells by size from largest to smallest, randomly shuffle cells that have the same size, then greedily put each cell into the currently smaller group.
2. **FM refinement.** Use a gain bucket list. Each group tracks its cell count and the highest non-empty bucket, so `empty()` is O(1) and the max-gain search does not rescan empty buckets. In each pass, repeatedly move the highest-gain unlocked cell that keeps both groups balanced, then lock it. Afterwards, roll back to the prefix with the maximum partial gain sum. Repeat passes until the maximum partial sum is no longer positive.
3. **4-way (recursive bisection + all-pair refinement).** First run 2-way FM to split the cells into groups (A, B). Then split A into (A, C) and B into (B, D), and refine (C, D), (A, C) and (B, D). After that, run FM on **all 6 group pairs** for several rounds until the cut size stops decreasing. Pairwise FM gains do not always match the global 4-way cut, so the result of any pair that makes the global cut worse is reverted.
4. **Multilevel V-cycle.**
   - *Coarsening:* visit cells in random order and pair each unmatched cell `u` with the unmatched neighbor `v` of highest rating `Σ 1/(|n|−1) / (size(u)·size(v))`, summed over the nets they share. Nets with more than 50 pins are ignored, and merged size is capped. Build the coarser hypergraph: cell sizes are summed, each net is mapped to coarse cells with duplicates removed, and nets left with one cell are dropped. Repeat until about 200 cells remain (public2: 11 levels).
   - *Initial partition:* run steps 1–3 on the coarsest graph 10 times and keep the best balanced result.
   - *Uncoarsening:* project the partition level by level (each fine cell takes its coarse cell's group, so cut size and balance are unchanged), then refine with FM (2-way) or the all-pair refinement (4-way).
5. **Multi-start.** Run 0 is the flat flow (steps 1–3 on the original graph with seed 187). Runs 1, 2, … are multilevel V-cycles with seeds `188, 189, …`. The partition with the smallest balanced cut is kept. A new run starts only if `elapsed + 1.2 × (last run time)` is still before the deadline (`0.9 × limit − 0.5 × parse time`), so larger inputs automatically get fewer runs.

The tie shuffle uses its own `legacyShuffle` instead of `std::shuffle`, because the output of `std::shuffle` depends on the libstdc++ version. Random cell orders in coarsening use the same function. Each run is therefore reproducible across GCC versions. The number of multi-start runs depends on machine speed, so the final result can vary between machines.

## Build and Run

Requires `g++` (C++11) and `make` on Linux.

```bash
# Build; the executable is placed at bin/hw2
cd src
make            # Release build (-O3)
make DEBUG=1    # Debug build (-O0 -g, with AddressSanitizer / UBSan)
make clean      # Remove build artifacts
cd ..

# Run: ./bin/hw2 [-t <time limit sec>] <input> <output> <number of partitions>
./bin/hw2 testcase/public1.txt output/public1.2way.out 2

# Run all public cases with a 24-second limit (default limit is 100 s)
for i in 1 2; do for k in 2 4; do ./bin/hw2 -t 24 testcase/public$i.txt output/public$i.${k}way.out $k; done; done
```

## Verification

Use the TA-provided verifier to check that an output is legal:

```bash
chmod +x verifier/verify   # if you get "Permission denied"
./verifier/verify testcase/public1.txt output/public1.2way.out 2
```

A legal output prints `[Success] Your output file satisfies our basic requirements.`

## Results

All runs used `-t 24`. The grading workstation is roughly 4× slower than the machine used here, so 24 s here is about the spec's 100 s limit there.

| Case    | Cells  | Nets   | 2-way cut | 4-way cut | Multi-start runs (2-way / 4-way) | Runtime (2-way / 4-way) |
|---------|--------|--------|-----------|-----------|----------------------------------|-------------------------|
| public1 | 12752  | 14111  | 219       | 521       | 559 / 140                        | 21.6 s / 21.5 s         |
| public2 | 210613 | 201920 | 1697      | 3820      | 14 / 4                           | 21.1 s / 19.0 s         |

For comparison:

- The original single-run version (seed 187, no all-pair refinement) gave 350 / 1315 on public1 and 2257 / 6393 on public2.
- Flat multi-start with all-pair refinement (no multilevel) gave 263 / 720 and 2257 / 4784.

Runtimes vary with machine load.

## Project Structure

```text
├── bin/hw2                  # Executable
├── src/
│   ├── main.cpp
│   ├── Makefile
│   ├── README
│   ├── Parser/              # Input file and command-line argument parsing
│   ├── Partitioner/         # Initial partition, FM (gain buckets), 4-way all-pair refinement, multilevel
│   ├── OutputWriter/        # Output file writer
│   ├── Structure/           # Cell / Net / Group / HyperGraph data structures
│   └── Timer/               # Timing utilities
├── testcase/                # Public test cases
├── output/                  # Partitioning results
├── verifier/                # TA-provided checker
└── CS6135_HW2_spec.pdf      # Assignment specification
```
