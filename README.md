# Hospital Emergency Patient Queue Manager

![Language](https://img.shields.io/badge/Language-C%20(C89%2FC11)-00599C?style=for-the-badge&logo=c&logoColor=white)
![IDE](https://img.shields.io/badge/IDE-Code%3A%3ABlocks-1E88E5?style=for-the-badge)
![Topic](https://img.shields.io/badge/Course-Algorithms%20%26%20DSA-2E7D32?style=for-the-badge)

A color-coded, console-based **Hospital Emergency Patient Queue Manager** written in pure **C** for **Code::Blocks** (MinGW GCC). Designed as a 4th-semester Algorithms & Data Structures project, it implements **Max-Heap Priority Queues, Indexed Hash Tables, Starvation Prevention (Aging), Dijkstra's Shortest Path, and 0/1 Knapsack Dynamic Programming** from scratch—and displays an `[ALGORITHM & DATA STRUCTURE USED]` trace box after every operation.

---

## Why This Project?

A standard **FIFO Queue** fails in a hospital Emergency Room because critical patients (e.g., cardiac arrest) must be treated ahead of minor cases. At the same time, low-severity patients risk **starvation** if urgent cases keep arriving. Once prioritized, patients must also be routed to the **nearest available suitable room**, and limited doctor shift time must be scheduled **optimally**.

This system solves all four problems using classical Data Structures & Algorithms without external libraries.

---

## Algorithms & Data Structures Implemented

| Module / Menu Option | Data Structure / Algorithm | Time Complexity | Purpose |
| :--- | :--- | :--- | :--- |
| **[1] Admit New Patient** | Binary Max-Heap + Open-Addressing Hash Table | `O(log n)` insert, `O(1)` avg index | Admits patient with dynamic priority score |
| **[2] Treat Next Patient** | Extract-Max + Dijkstra's Shortest Path | `O(log n + V^2)` | Dispatches top patient & routes to nearest free suitable room |
| **[3] View Live Queue** | Non-Destructive Heap Sort (Temp Copy) | `O(n log n)` | Prints ranked triage table without mutating live heap |
| **[4] Search Patient by ID** | Open-Addressing Hash Table (Linear Probing) | `O(1)` average | Instant lookup across waiting, active, and discharged patients |
| **[5] Escalate Condition** | Indexed Priority Queue (`Increase-Key`) | `O(1)` lookup + `O(log n)` heapify-up | Boosts severity/score using stored `heapIndex` |
| **[6] Visualize Max-Heap** | Binary Heap Array & Parent-Child Inspector | `O(n)` | Verifies heap invariant (`parent >= children`) live |
| **[7] Advance Time / Aging** | Aging Mechanism + Room Timer Update | `O(n)` per tick | Adds `+50` priority/tick to prevent starvation & frees finished rooms |
| **[8] Hospital Map & Routing** | Weighted Undirected Graph + Dijkstra | `O(V^2)` (`V = 6`) | Computes shortest corridor path (in meters) between any two units |
| **[9] Optimal Batch Scheduler** | 0/1 Knapsack Dynamic Programming + Backtracking | `O(n * W)` | Maximizes total urgency score within a doctor time budget `W` vs Greedy |

---

## Priority Scoring Formula

```text
PriorityScore = (Severity * 1000) + AgeBonus + (WaitTicks * 50)
```

- **Severity:** `3 = CRITICAL` (Red), `2 = URGENT` (Yellow), `1 = NORMAL` (Green)
- **AgeBonus:** `+150` for vulnerable ages (`age <= 5` or `age >= 65`), otherwise `0`
- **Aging (`WaitTicks * 50`):** Every waiting tick increases priority by `+50` so normal patients eventually rise and never starve
- **Tie-Breaker:** Earlier `arrivalOrder` wins when scores are equal

---

## Hospital Floor Graph (Dijkstra Routing)

```mermaid
graph LR
    N0["[0] Emergency Gate"] ---|10m| N1["[1] Reception Desk"]
    N0 ---|22m| N2["[2] General ER (Normal)"]
    N1 ---|12m| N2
    N1 ---|18m| N3["[3] Trauma Bay (Urgent)"]
    N1 ---|30m| N5["[5] Operation Theater (OT)"]
    N2 ---|14m| N3
    N3 ---|15m| N4["[4] Trauma ICU (Critical)"]
    N3 ---|20m| N5
    N4 ---|12m| N5
```

When treating a patient (`[2]`), Dijkstra runs from `[0] Emergency Gate` to find the **nearest available room** matching their severity tier (or falls back to the nearest free room if ideal rooms are occupied).

---

## Optimal Resource Scheduler (0/1 Knapsack DP vs. Greedy)

Under limited emergency team time budget `W` (10–180 mins), treating strictly by highest priority (Greedy) can leave minutes wasted and save less total urgency. Option `[9]` computes the optimal subset via bottom-up **0/1 Knapsack DP**:

```text
dp[i][w] = max(dp[i-1][w], priority[i] + dp[i-1][w - treatMins[i]])
```

- Backtracks through `dp` to list selected patients
- Compares **0/1 Knapsack DP** directly against **Greedy Priority-First** on the live queue

---

## How to Build & Run

### Option 1: Code::Blocks (Recommended)
1. Clone or download this repository.
2. Open `hospital_queue.cbp` (or `main.c`) in **Code::Blocks**.
3. Press **`F9`** (**Build and Run**).

### Option 2: GCC Command Line (Windows / Linux / macOS)
```bash
gcc -Wall -Wextra -std=c11 main.c -o hospital_queue
./hospital_queue
```
*(Also verified to compile cleanly with `-std=c89 -pedantic -Wall -Wextra -Werror`.)*

---

## Quick Demo Walkthrough

1. Select **`[10]`** to load **6 realistic demo patients** (`#101`–`#106`).
2. Select **`[3]`** to view the color-coded priority queue sorted by rank.
3. Select **`[6]`** to inspect the internal Binary Max-Heap array & parent-child invariant.
4. Select **`[5]`** to escalate a waiting patient (e.g., `#103`) and watch `heapIndex` jump upward.
5. Select **`[2]`** to dispatch the top critical patient with Dijkstra's shortest path.
6. Select **`[7]`** to advance time ticks, apply aging (`+50/tick`), and release occupied rooms.
7. Select **`[9]`** and enter budget **`60`** to see **0/1 Knapsack DP** beat Greedy live!

---

## Project Structure

```text
Hospital-Emergency-Patient-Queue-Manager/
├── main.c               # Complete C source code (UI, Heap, Hash, Dijkstra, DP)
├── hospital_queue.cbp   # Code::Blocks project configuration
├── VIVA_GUIDE.md        # Detailed algorithm notes & viva Q&A guide
├── README.md            # Project documentation
└── .gitignore           # Excludes compiled binaries & IDE artifacts
```
