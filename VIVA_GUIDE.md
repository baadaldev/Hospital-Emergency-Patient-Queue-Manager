# Viva & Algorithm Explanation Guide

This guide matches `main.c` line-for-line so you can explain every design decision clearly during evaluation.

---

## 1. Core Design Decisions ("Why X instead of Y?")

### Why Binary Max-Heap instead of Queue, Sorted Array, or Linked List?
- **Normal FIFO Queue:** Treats arrival order only; critical patients wait behind minor cases.
- **Sorted Array:** Insertion requires shifting elements -> `O(n)`.
- **Unsorted Linked List:** Finding/removing max priority requires scanning -> `O(n)`.
- **Binary Max-Heap:** Balances both `insert` and `extractMax` to **`O(log n)`**.

### Why Open-Addressing Hash Table alongside the Max-Heap?
- Searching a patient by ID in a regular Heap takes `O(n)` linear scan.
- Our `hashTable[103]` stores `(patientId, status, heapIndex, record)` using linear probing (`h(id) = id % 103`).
- `swapHeap(i, j)` updates `heapIndex` in the hash table on every swap.
- Result: **`[4] Search`** runs in **`O(1)` average**, and **`[5] Escalate (Increase-Key)`** locates the patient in `O(1)` and bubbles up in `O(log n)`.

### Why Aging (`+50` per tick)?
- Without aging, continuous arrival of `CRITICAL` (`3000+`) patients causes **starvation** for `NORMAL` (`1000`) patients.
- Option `[7]` adds `ticks * 50` to every waiting patient's priority so long-waiting patients eventually get treated.

### Why Dijkstra instead of BFS?
- BFS finds shortest paths only when all edges have equal weight.
- Hospital corridors have unequal distances in meters (`10m`, `12m`, `14m`, `15m`, `18m`, `20m`, `22m`, `30m`), so **Dijkstra's Algorithm** (`O(V^2)` for `V = 6`) computes true shortest paths.

### Why 0/1 Knapsack DP instead of Greedy?
- With 6 demo patients (`[10]`) and a doctor time budget of **`60` mins** in Option `[9]`:
  - **Greedy** picks `#101 Rahim (3150, 45m)` + `#103 Karim (1000, 15m)` = **`4150` pts**.
  - **0/1 Knapsack DP** picks `#104 Baby Ayaan (3150, 25m)` + `#105 Salma (2150, 20m)` + `#103 Karim (1000, 15m)` or `#106 Tanvir (1000, 10m)` = **`6300` pts** (`+2150` higher total urgency within `60` mins).
- Recurrence: `dp[i][w] = max(dp[i-1][w], priority[i] + dp[i-1][w - treatMins[i]])`, Complexity `O(n * W)`.
