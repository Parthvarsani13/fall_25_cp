# Final Project – ECEN 4313  
# Concurrent Containers

**Student:** Parth Varsani  
**Semester:** Fall 2025 
**Final Project:** Concurrent Containers for SGL Stack, SGL Queue, M&S Queue and Trieber Stack

**Note:** For extra credit, I implemented **Flat Combining (Stack & Queue)**, **Hazard-Pointer–based memory reclamation**, and a **No-Spurious Condition Variable**.

---

## 1. Summary

This project implements, evaluates, and compares multiple concurrent data structures, covering both **blocking** and **non-blocking** algorithms. The work includes contention-reduction techniques (Flat Combining) and safe memory reclamation (Hazard Pointers).

Implemented data structures:

- **SGLStack** – Single Global Lock Stack  
- **SGLQueue** – Single Global Lock Queue  
- **TreiberStack** – CAS-based lock-free stack  
- **MSQueue** – Michael & Scott lock-free queue  
- **FlatCombiningStack** – Required extension  
- **FlatCombiningQueue** – Required extension  
- **Hazard Pointers** – Used in TreiberStack & MSQueue  
- **NoSpuriousCV** – Deterministic condition variable (extra credit)

All structures were tested under thread counts **1, 2, 4, 8**, each performing **100,000 operations per thread**.

---

## 2. Usage

The project builds two executables: `finalproject` and `cv_test`.

```bash
make all

./finalproject -t THREADS -i ITERATIONS --DS=SGLStack|SGLQueue|MSQ|Treiber|FCStack|FCQueue
./cv_test
````

Examples:

```bash
./finalproject -t 4 -i 100000 --DS=Treiber
./finalproject -t 8 -i 100000 --DS=MSQ
./finalproject -t 2 -i 100000 --DS=FCStack
./cv_test
```

---

## 3. Benchmark Methodology

Each experiment uses:

* **100,000 operations per thread**
* **50% pushes/enqueues, 50% pops/dequeues**
* **Thread counts:** 1, 2, 4, 8
* Timing via `std::chrono::high_resolution_clock`
* Throughput = total operations / time

The test script `tests.sh` runs every data structure consistently.

---

## 4. Implementation Overview

### 4.1 Blocking Algorithms

#### **SGLStack**

* Uses a single `std::mutex`
* Fully serialized critical section
* Baseline for comparison

#### **SGLQueue**

* Global lock + `std::deque<int>`
* Extremely fast for single-thread execution
* Suffers under high contention

---

### 4.2 Lock-Free Algorithms

#### **Treiber Stack**

Classical CAS-based algorithm:

```cpp
do {
    new_node->next = old_head;
} while (!CAS(head, old_head, new_node));
```

Hazard pointers were added to safely delete retired nodes.

#### **Michael & Scott Queue (MSQueue)**

* Lock-free FIFO queue with helping mechanism
* Uses atomic `head` and `tail`
* Dequeue uses hazard pointers to protect the removed node

---

### 4.3 Flat Combining (Required Extension)

Flat Combining reduces contention by batching operations:

1. Each thread publishes its request in a shared array
2. A single “combiner” thread acquires the lock
3. Combiner executes many operations at once
4. Other threads wait for their request to be processed

Implemented for:

* `FlatCombiningStack`
* `FlatCombiningQueue`

---

### 4.4 Extra Credit — Hazard Pointers

Hazard Pointers allow safe memory reclamation in lock-free structures:

1. Each thread publishes which pointer it is reading
2. Retired nodes go into a thread-local list
3. If a retired node is not referenced by any hazard pointer, it is safe to delete

Integrated into:

* TreiberStack → `pop()`
* MSQueue → `dequeue()`

This eliminates:

* ABA-related bugs
* Use-after-free
* Memory leaks

---

### 4.5 Extra Credit — No-Spurious Condition Variable

A wrapper around `std::condition_variable` that guarantees:

* No spurious wakeups
* Deterministic semantics
* Generation-counter–based validation

Tested via `cv_test`.

---

## 5. Correctness Testing

Validation included:

* **Single-thread tests** for sequential correctness
* **Multi-thread stress tests** (4 threads × 5000 operations)
* **Operation count consistency** (pops == pushes, etc.)
* **Hazard pointer stress tests** verifying no crashes or leaks

All tests passed.

---

## 6. Experimental Results

Each row shows time and throughput for **100,000 operations per thread**.

---

### 6.1 SGLStack – Single Global Lock Stack

| Threads | Time (s) |     Throughput |
| ------: | -------: | -------------: |
|       1 | 0.001748 | 57.20M ops/sec |
|       2 | 0.005900 | 33.89M ops/sec |
|       4 | 0.012073 | 33.13M ops/sec |
|       8 | 0.048317 | 16.55M ops/sec |

**Analysis**

* Fastest stack for 1 thread
* Lock contention limits scaling
* Performance drops sharply at 8 threads

---

### 6.2 SGLQueue – Single Global Lock Queue

| Threads | Time (s) |     Throughput |
| ------: | -------: | -------------: |
|       1 | 0.001670 | 59.86M ops/sec |
|       2 | 0.009107 | 21.96M ops/sec |
|       4 | 0.016086 | 24.86M ops/sec |
|       8 | 0.038157 | 20.96M ops/sec |

**Analysis**

* Top performer at 1 thread due to cache-friendly deque
* Stable but limited multithread scaling

---

### 6.3 Treiber Stack (Lock-Free, Hazard Pointers)

| Threads | Time (s) |     Throughput |
| ------: | -------: | -------------: |
|       1 | 0.004757 | 21.01M ops/sec |
|       2 | 0.009216 | 21.70M ops/sec |
|       4 | 0.044212 |  9.04M ops/sec |
|       8 | 0.134729 |  5.93M ops/sec |

**Analysis**

* Good scaling from 1 → 2 threads
* Heavy CAS contention lowers throughput at 8 threads
* Hazard pointers ensure memory safety without global locks

---

### 6.4 MSQueue (Lock-Free, Hazard Pointers)

| Threads | Time (s) |     Throughput |
| ------: | -------: | -------------: |
|       1 | 0.004653 | 21.48M ops/sec |
|       2 | 0.009677 | 20.66M ops/sec |
|       4 | 0.049231 |  8.12M ops/sec |
|       8 | 0.099761 |  8.01M ops/sec |

**Analysis**

* Slightly more stable scaling than TreiberStack
* FIFO structure reduces contention hotspots
* Memory reclamation performed safely

---

### 6.5 FlatCombiningStack

| Threads | Time (s) |    Throughput |
| ------: | -------: | ------------: |
|       1 | 0.039941 | 2.50M ops/sec |
|       2 | 0.066637 | 3.00M ops/sec |
|       4 | 0.084585 | 4.72M ops/sec |
|       8 | 0.203636 | 3.92M ops/sec |

**Analysis**

* Expensive overhead at 1 thread
* Much better scaling than SGLStack
* Batching smooths contention

---

### 6.6 FlatCombiningQueue

| Threads | Time (s) |    Throughput |
| ------: | -------: | ------------: |
|       1 | 0.041175 | 2.42M ops/sec |
|       2 | 0.050826 | 3.93M ops/sec |
|       4 | 0.081363 | 4.91M ops/sec |
|       8 | 0.136447 | 5.86M ops/sec |

**Analysis**

* Best scalability among all structures
* Throughput increases with thread count
* Queue semantics benefit from batched operations

---

## 7. Memory Reclamation Using Hazard Pointers

### Why needed?

Lock-free algorithms cannot delete nodes immediately because other threads may still reference them.

### How they work

1. Thread **publishes** the pointer it is reading
2. Node removed → added to **retire list**
3. Retire list periodically scanned
4. If no hazard pointer references a retired node → **safe to delete**

### Integrated into

* `TreiberStack::pop()`
* `MSQueue::dequeue()`

Guarantees:

* No dangling pointers
* No use-after-free
* No ABA-induced crashes
* No memory leaks

---

## 8. Code Organization

```
inc/
├── sgl_stack.hpp
├── sgl_queue.hpp
├── treiber_stack.hpp
├── ms_queue.hpp
├── fc_stack.hpp
├── fc_queue.hpp
├── hazard_ptr.hpp
├── no_spurious_cv.hpp

src/
├── main.cpp
├── cli.cpp
├── benchmark.cpp
├── test_no_spurious.cpp
```

* Each DS implemented in its own header
* `main.cpp` handles argument parsing and dispatching
* `benchmark.cpp` runs worker threads and timing
* `hazard_ptr.hpp` implements memory reclamation
* `cv_test` validates NoSpuriousCV

---

## 9. Compilation and Execution

### Build all targets

```bash
make all
```

### Run any data structure

```bash
./finalproject -t THREADS -i ITERS --DS=NAME
```

Example:

```bash
./finalproject -t 8 -i 100000 --DS=MSQ
```

### Run extra credit CV test

```bash
make test_cv
./cv_test
```

---

## 10. Known Bugs

To the best of my knowledge, **no functional bugs exist**.
All data structures behave correctly under heavy multithreaded workloads.

---

## 11. Conclusions

This project implemented and analyzed a broad range of concurrent data structures, exposing the practical trade-offs of blocking vs. non-blocking synchronization strategies.

Key conclusions:

* **SGLStack/SGLQueue** offer excellent single-thread performance but scale poorly due to lock contention.
* **TreiberStack/MSQueue** highlight the advantages of lock-free algorithms, though high contention increases CAS retry cost.
* **Hazard Pointers** eliminate memory leaks and ABA issues without sacrificing lock-freedom.
* **Flat Combining** provides the best multithread scalability by batching operations and reducing lock handoffs.
* **NoSpuriousCV** successfully ensures deterministic wakeup behavior, improving the reliability of multithreaded synchronization.

---

# End of Report