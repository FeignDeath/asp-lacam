# Goals
Trying to get LACAM to work with ASP. Current goals:
- [x] oneshot debugging
- [x] reformat to one encoding with setting flags
- [x] dont compute order/priorities if it is not needed
  - order/priorities are also used for adding low level constraints
  - [ ] make this a flag to try different things
    - [ ] static order
    - [ ] random order
- [ ] integrate Clingo Info with -v
- [ ] extend benchmark information
- try different asp encodings
  - [x] simulate PIBT (priorities+distance)
    - [x] via minimize
    - [x] via heuristic
  - [x] sum of cost
    - [x] via minimize
    - [ ] via heuristic
  - [ ] reasoning about space around agent
    - [x] copy PIBT swap handling
    - [ ] orderless swap handling
  - [ ] reasoning about past states

  - get rid of priorities
  - sum of remainder distance as cost? (kinda priorities)
  - maybe better reasoning of space around an agent
  - maybe reasoning about past states
  - split instances?
- [ ] flag having asp as the low level node
- [ ] compare to PIBT
  - [ ] maybe in a skipgringo fassion
- [ ] adapt for flatland
- [ ] maybe do asp refiner

# Setup

All you need is [CMake](https://cmake.org/) (≥v3.16).
The code is written in C++(17).

First, clone this repo with submodules.

```sh
git clone --recursive https://github.com/FeignDeath/asp-lacam.git && cd asp-lacam
```

Then, build the project.

```sh
cmake -B build && make -C build
```

# Usage

```sh
build/main -i assets/random-32-32-10-random-1.scen -m assets/random-32-32-10.map -N 300 -v 3
```

The result will be saved in `build/result.txt`.

You can find details of all parameters with:

```sh
build/main --help
```

# ASP Interface
This project creates an option, to replace PIBT with asp. To that end an encoding can be passed via `--asp {encoding}`. For this encoding the following inputs are provided and outputs expected:

## Inputs
- `agent/1`
  - agent A
- `position/2`
  - agent A
  - agent A's current position as cell id
- `fixed/2`
  - agent A
  - agent A's next position predetermined by high level constraints

## Outputs
- `next/2`
  - agent A
  - agent A's next positions cell id

## Functions
In addition some functions are provided to extend the functionality.
- `@neigh(V) = {W1..WN}` returns all neighbours for a cell id
  - cell id V
  - cell ids W1..WN for all neighbours
- `@dist(A,V) = N` provides the distance for a vertex and agent to its goal
  - agent A
  - cell id V
  - correct precomputed distance to goal N
- `@scatter(A,V) = W` provides for a position on an agents scatter path, the next position along the path
  - agent A
  - position on agents scatter path V
  - next position on the scatter path W
- `@order(A) = N` provides PIBT's prioritisation of agents
  - agent A
  - priority N (in ascending order from 0)

All cells are passed as unique cell ids.

# Things to discuss in thesis
- Priorities, yes or no?
  - priorities are not only used for the encoding but also for high level nodes
  - maybe an ablation study to justify ignoring the order in a pure PIBT setting
  - priorities seem to be very important for a pure cost based heuristic, as the adding of constraints seems to be more useful there for fast finding of solutions
- Heuristic vs minimize
- refiner vs no-refiner
  - earlier solution allows for more refining
  - ablation study to showcase differences in that case
