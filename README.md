# Swarm Engine

**1,000 agents · 10 gates · 256 ticks per lap**
A small C++17 pathfinding demo from MaksTick Labs.

![Mint, amber and violet agents weaving through four banks of gates](docs/swarm.gif)

Each bright pixel sprite marks a simulated position. Its tail shows the previous three ticks. Follow a stream off the right edge and it continues on the left. The GIF plays every second tick at 20 frames per second.

## Run locally

Use GNU Make and a C++17 compiler such as Clang or GCC. The simulation and tests use only the standard library.

```sh
make test
make bench
```

For offline playback, open [docs/swarm.gif](docs/swarm.gif) in a browser. To generate a fresh recording, use Python 3.9+ and Pillow (tested with 10.4.0).

```sh
python3 -m venv build/venv
. build/venv/bin/activate
python3 -m pip install Pillow==10.4.0
make demo
```

Open `build/swarm.gif` in a browser. The intermediate `build/frames.txt` contains the map dimensions, population, wall half-width, then one mask per wall (1 means solid). After the `frames` marker, each tick contains 1,000 lines of `x y color` in stable agent order.

## How a lap works

```mermaid
flowchart LR
    M[Gate layout + seed 741] --> G[Per-agent waypoint graph]
    G --> P[Shortest path]
    P --> S[C++ fixed-step simulation]
    S --> T[Invariant tests]
    S --> R[Position recording]
    R --> A[Pillow pixel renderer]
    A --> L[Looping GIF]
```

1. Sample a row inside each opening. Choose a start on the first wall and repeat it as the destination one lap later.
2. Use dynamic programming to minimize the sum of squared vertical displacements and seeded random gate costs. The costs spread traffic across alternate paths. Each agent searches its own sampled graph.
3. Advance one column per tick. Hold the selected row through each wall and use cubic smoothstep between walls. Random starting phases populate the entire map immediately.

The tests check all 256,000 positions for bounds and wall clearance, verify that every gate sees traffic, and compare the final swarm with a fresh deterministic initialization.

## Local benchmark

On an Apple M1 Pro with Apple Clang 17.0.0, arm64, `-O3`, a single thread updated all 1,000 agents in **2.86 µs per tick** (median of seven batch averages, range 2.62–3.14 µs). Each batch ran 10,000 ticks after one warm-up batch. The timed loop includes a sampled checksum and excludes planning, recording, rendering and file I/O. Results vary with hardware and system load.

## Scope

The map is static and wraps horizontally. Agents can overlap and have fixed horizontal speed, so steeper routes travel farther per tick. Gate costs are independent of live congestion. The solver optimizes only over the sampled waypoints. Colors are cosmetic.
