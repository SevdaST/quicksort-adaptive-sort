# The Anatomy of Quicksort
### Adaptive Sorting Library in C++ — Algorithm Analysis Final Project

**Toros University — Department of Computer Engineering**  
**Course:** Algorithm Analysis  
**Student:** Sevda ŞAHİN TİLKİ — 245060033  
**Date:** June 12, 2026

---

## What is this project?

This project implements an **adaptive sorting library in C++** that combines three sorting algorithms and switches between them dynamically — similar to how `std::sort` works in the C++ standard library.

The three algorithms used:
- **Quicksort** (Hoare partition scheme — original 1962 design)
- **Insertion Sort** (for small subarrays, n ≤ 16)
- **Heap Sort** (safety net when recursion depth is exceeded)

This combination is known as **Introsort**, first described by Musser (1997).

---

## Project Structure

```
quicksort-adaptive-sort/
├── adaptive_sort.cpp        ← Full implementation + benchmark harness
├── benchmark_chart.png      ← Performance results chart
├── architecture_diagram.png ← Algorithm decision flow diagram
├── Quicksort_Report_ENGLISH.docx ← Full project report
└── README.md
```

---

## How to Compile and Run

```bash
# Compile
g++ -O2 -std=c++17 -o adaptive_sort adaptive_sort.cpp

# Run
./adaptive_sort
```

Output is printed to the console and saved to `benchmark_results.csv`.

---

## Hoare vs Lomuto Partition

The core of Quicksort is the partition step. There are two well-known ways to do it:

| Feature | Hoare (1962) | Lomuto |
|---|---|---|
| Average swaps | ~n/6 | ~n/3 |
| Pivot's final position | Ambiguous (j or j+1) | Exact (arr[i+1]) |
| All-equal elements | Works fine — O(n log n) | Breaks — O(n²) |
| Code complexity | Slightly harder | Simpler |
| Performance | Faster (33% fewer swaps) | Slower |
| Used in this project | ✅ Main algorithm | For comparison only |

**This project uses Hoare's scheme** because it is more efficient and handles edge cases better.

---

## Preventing the O(n²) Worst Case

Basic Quicksort degrades to O(n²) on sorted or reverse-sorted arrays. Two techniques prevent this:

### 1. Median-of-Three Pivot Selection
Instead of always picking the first or last element, we look at three elements (first, middle, last) and pick the **median** as the pivot. This gives a much more balanced split on sorted inputs.

### 2. Depth Limit → Heap Sort Fallback
We track recursion depth. If it exceeds `2 × floor(log₂(n))`, we switch to Heap Sort which guarantees O(n log n) in all cases.

```
depth_limit = 2 × floor(log₂(n))
For n = 1,000,000  →  depth_limit ≈ 40 levels
```

---

## Complexity Analysis

| Algorithm | Best (Ω) | Average (Θ) | Worst (O) | Space |
|---|---|---|---|---|
| Insertion Sort | Ω(n) | Θ(n²) | O(n²) | O(1) |
| Heap Sort | Ω(n log n) | Θ(n log n) | O(n log n) | O(1) |
| Quicksort — vanilla | Ω(n log n) | Θ(n log n) | O(n²) ⚠ | O(log n) |
| **Introsort — this project** | **Ω(n log n)** | **Θ(n log n)** | **O(n log n) ✓** | **O(log n)** |

---

## Architecture Diagram

![Architecture Diagram](architecture_diagram.png)

The decision flow at each recursion step:
1. If subarray size ≤ 16 → **Insertion Sort**
2. If depth limit reached → **Heap Sort**
3. Otherwise → **Hoare Partition + recurse**

---

## Benchmark Results

Tested on **4 datasets of 1,000,000 integers** each. All results verified against `std::sort`.

![Benchmark Chart](benchmark_chart.png)

| Algorithm | Dataset | Time (ms) | Correct? |
|---|---|---|---|
| Adaptive Introsort (Hoare) | Random | 78.88 ms | ✓ |
| std::sort (reference) | Random | 78.21 ms | ✓ |
| Adaptive Introsort (Hoare) | Sorted | 12.59 ms | ✓ |
| std::sort (reference) | Sorted | 10.87 ms | ✓ |
| Adaptive Introsort (Hoare) | Reverse-Sorted | 12.72 ms | ✓ |
| std::sort (reference) | Reverse-Sorted | 8.52 ms | ✓ |
| Adaptive Introsort (Hoare) | Partially Sorted | 64.28 ms | ✓ |
| std::sort (reference) | Partially Sorted | 68.24 ms | ✓ |

### Key Observations

- **Random data:** Both algorithms run at nearly identical speed (~78 ms). Expected, since they use the same underlying logic.
- **Sorted & Reverse-Sorted:** Both finish in ~12 ms. Basic Quicksort would degrade to O(n²) here. Median-of-three and the depth limit prevent this completely.
- **Partially Sorted:** Our Introsort was slightly faster than std::sort (64 ms vs 68 ms) on this run.
- **Correctness:** All 8 tests returned ✓ — output matched std::sort exactly.

---

## References

- Hoare, C.A.R. (1962). *Quicksort*. The Computer Journal, 5(1), 10–16.
- Musser, D.R. (1997). *Introspective Sorting and Selection Algorithms*. Software: Practice and Experience, 27(8), 983–993.
- Sedgewick, R. (1978). *Implementing Quicksort Programs*. Communications of the ACM, 21(10), 847–857.
- Cormen, T.H. et al. (2009). *Introduction to Algorithms*, 3rd Edition. MIT Press. Chapter 7.
- cppreference.com — [std::sort](https://en.cppreference.com/w/cpp/algorithm/sort)
