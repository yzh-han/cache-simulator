# Cache Simulator

This is a cache simulator. The simulator models various types of cache hierarchies and replacement policies, processing memory access traces to analyze cache performance.

This is a coursework for Computer Architecture course at the University of St Andrews.

## Project Structure

``` bash
repo
├── Makefile                    # Build system configuration
├── cache_sim/                  # Main source code directory
│   ├── cache/                  # Cache implementation
│   │   ├── Cache.cpp/hpp       # Core cache functionality
│   │   ├── configuration/      # Cache configuration components
│   │   └── line/               # Cache line definition
│   ├── main.cpp                # Application entry point
│   └── utils/                  # Utility functions
├── tests/                      # Test suite
└── third_party/                # External dependencies
    ├── catch2/                 # Testing framework
    └── nlohmann/               # JSON parsing library

```

## Building and Running

### Compilation

The project uses a Makefile for building. To compile the main program, run:

``` bash
make clean all
```

This will create the executable `my-cache-simulator` in the project directory.


### Running the Simulator

``` bash
./my-cache-simulator <configuration-file> <trace-file>

# e.g. ./my-cache-simulator direct.json mcf.trace
```

### Run Test

``` bash
make clean test
```

### To Clean Build Artifacts
```
make clean
```

## Optimizations

Using `perf` and `Flame Graph`, to identify performance bottlenecks in the cache simulator, Visualisation as follow:

![alt text](flamegraph.svg)

The profiling revealed several key bottlenecks:

- Excessive memory access operations in the accessLine method
- Inefficient address translation operations (tag, index, offset calculations)
- High overhead from vector bounds checking with .at() method
- Recursive implementation of the access method causing stack overhead
- Inefficient file I/O when parsing trace files


### Optimization Strategies Implemented

#### 1. Address Translation Optimization

Replaced runtime calculations with precomputed bit masks stored as member variables: `m_lineMask`, `m_offsetMask`,  `m_indexMask`,  `m_indexShift`, `m_tagShift`. 

#### 2. Eliminated Vector Bounds Checking

Replaced vector `.at()` method with direct array access `[]` operator where safe.

#### 3. Converted Recursive Method to Iterative

Replaced the recursive implementation of `access` with an iterative approach.

#### 4. Optimized Trace File Processing

Improved file I/O performance with buffering and direct parsing.

#### 5. Optimized Cache Victim Selection Logic

Improved the performance of victim line selection.

### Performance Improvement Results

``` bash
# using l1l2l3.json and bwaves.out to test runing time
time ./my-cache-simulator /cs/studres/CS4202/Coursework/P1-CacheSim/sample-inputs/l1l2l3.json /cs/studres/CS4202/Coursework/P1-CacheSim/trace-files/bwaves.out `
```

- Before optimization: `real 0m12.533s user 0m12.417s sys 0m0.102s`
- After optimization: `real 0m4.324s user 0m4.135s sys 0m0.087s`
