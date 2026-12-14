# Pthreads Barrier Comparison

A comparative implementation and performance analysis of two barrier synchronization mechanisms using POSIX Threads (Pthreads) in C++.

**Author:** Zemzem Ertekin
**University:** Istanbul Health and Technology University
**Department:** Software Engineering
**Course:** BYM464 – Parallel Programming
**Assignment:** Homework 4 – Barrier Synchronization

## Project Overview

This project investigates the correctness, performance, and scalability of two barrier synchronization techniques:

- Busy-Wait + Mutex
- Condition Variable + Mutex

Both implementations perform a two-phase parallel computation on a shared integer array.

In the first phase, each thread squares the elements in its assigned range. A barrier ensures that all threads complete this phase before proceeding to the second phase, where partial sums are calculated and combined into a global result.

## Technologies

- C++17
- POSIX Threads (Pthreads)
- Mutex synchronization
- Condition variables
- GCC / MSYS2 UCRT64
- Python
- Windows Process Time API

## Project Structure

```
Pthreads-Barrier-Comparison/
├── Zemzem_Ertekin_Pthreads_1.cpp
├── Zemzem_Ertekin_Pthreads_2.cpp
├── run_benchmarks.py
├── graphs/
├── results/
├── screenshots/
├── tests/
├── README.md
└── .gitignore
```

## Compilation

The project was developed and tested on Windows using MSYS2 UCRT64 and GCC 16.2.0.

Busy-Wait implementation:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pthread Zemzem_Ertekin_Pthreads_1.cpp -o Pthreads_1.exe
```

Condition Variable implementation:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pthread Zemzem_Ertekin_Pthreads_2.cpp -o Pthreads_2.exe
```

## Usage

```bash
Pthreads_1.exe 4 100000000
Pthreads_2.exe 4 100000000
```

The first argument specifies the number of threads, and the second specifies the array size.

## Experimental Setup

- Array size: 100,000,000 integers
- Random seed: 42
- Random integer range: 1–100
- Logical processors: 8
- Thread counts: 1, 2, 4, 8, and 16
- Repetitions per configuration: 5
- Total benchmark runs: 50
- Compiler optimization: -O2

Array initialization and reference sum calculation are excluded from the measured execution interval.

Execution time is measured using `std::chrono::steady_clock`. Process CPU time is measured using the Windows `GetProcessTimes` API.

## Automated Benchmarks

```bash
python run_benchmarks.py
```

The benchmark script executes both implementations, validates their results, and saves numerical measurements and raw program outputs in the `results/` directory.

## Performance Results

All 50 benchmark runs produced the correct sum of squares:

**338315836746**

Average execution times:

| Threads | Busy-Wait (ms) | Condition Variable (ms) |
|---:|---:|---:|
| 1 | 116.42 | 109.11 |
| 2 | 81.87 | 82.49 |
| 4 | 86.07 | 86.37 |
| 8 | 93.32 | 92.36 |
| 16 | 317.64 | 91.44 |

### Execution Time

![Execution Time](graphs/time.png)

### CPU Time

![CPU Time](graphs/cpu.png)

### CPU Utilization

![CPU Utilization](graphs/usage.png)

### Speedup

![Speedup](graphs/speedup.png)

### Parallel Efficiency

![Parallel Efficiency](graphs/efficiency.png)

## Key Findings

- Both synchronization mechanisms produced correct results in all benchmark runs.
- Both implementations achieved their lowest average execution time with two threads.
- Busy-Wait experienced a substantial performance degradation when the number of threads exceeded the available logical processors.
- At 16 threads, Condition Variable reduced average execution time by approximately 71.2% and total CPU time by approximately 72.2% compared with Busy-Wait.
- Condition Variable demonstrated better scalability under oversubscription in this experimental environment.

## Limitations

The results are specific to the tested hardware, operating system, compiler, and workload.

The barrier implementations are designed for a single synchronization point. CPU measurements depend on Windows process accounting resolution and may fluctuate during short execution intervals.

The CPU measurement implementation is Windows-specific.

## Conclusion

Condition variables provide an effective alternative to active waiting, particularly when thread counts exceed available processing resources. The experiments demonstrate the importance of selecting an appropriate synchronization mechanism based on workload characteristics and hardware limitations.

## Academic Context

This project was developed as an individual assignment for the BYM464 Parallel Programming course.
