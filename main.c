/*
 * ============================================================================
 *  HOSPITAL EMERGENCY QUEUE MANAGER  (Styled & Colored Code::Blocks Edition)
 * ============================================================================
 *  Compatible with C89 / C99 / C11 in any Code::Blocks (MinGW GCC) setup.
 *
 *  Algorithms & Data Structures Included:
 *   1. Binary Max-Heap (Priority Queue)    -> Insert & Extract-Max O(log n)
 *   2. Open-Addressing Hash Table          -> Patient Lookup O(1) avg
 *   3. Indexed Increase-Key (Escalation)   -> Fast Priority Update O(log n)
 *   4. Aging Algorithm                     -> Starvation Prevention O(n)
 *   5. Non-Destructive Heap Sort           -> Sorted Queue Table O(n log n)
 *   6. Weighted Graph + Dijkstra           -> Nearest Room Routing O(V^2)
 *   7. 0/1 Knapsack Dynamic Programming    -> Optimal Batch Schedule O(n * W)
 * ============================================================================
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_PATIENTS 50
#define HASH_SIZE    103
#define NODES        6
#define INF          99999
#define AGING_RATE   50
#define MAX_BUDGET   180

/* --------------------------- Data Structures ----------------------------- */

typedef struct {
    int id;
    char name[40];
    int age;
    int severity;      /* 1 = NORMAL, 2 = URGENT, 3 = CRITICAL */
    int waitTicks;
    int treatMins;     /* Weight for 0/1 Knapsack DP */
    int priority;      /* Key for Max-Heap & Value for DP */
    int arrivalOrder;  /* Tie-breaker: smaller wins */
    int assignedRoom;  /* -1 if waiting, else room node index */
} Patient;

typedef struct {
    int used;          /* 0 = empty, 1 = occupied */
    int patientId;
    int status;        /* 1 = WAITING, 2 = IN TREATMENT, 3 = DISCHARGED */
    int heapIndex;     /* Live index in heap[] when status == 1 */
    Patient record;
} HashSlot;

Patient heap[MAX_PATIENTS];
HashSlot hashTable[HASH_SIZE];
int heapSize = 0;
int nextId = 101;
int nextArrival = 1;
int currentTick = 0;
int totalTreated = 0;

/* 6-Node Weighted Hospital Graph */
const char *nodeNames[NODES] = {
    "Emergency Gate",
    "Reception Desk",
    "General ER (Normal)",
    "Trauma Bay (Urgent)",
    "Trauma ICU (Critical)",
    "Operation Theater (OT)"
};
int isRoom[NODES]     = {0, 0, 1, 1, 1, 1};
int roomIdeal[NODES]  = {0, 0, 1, 2, 3, 3};
int roomBusy[NODES]   = {0, 0, 0, 0, 0, 0};
int roomPatId[NODES]  = {0, 0, 0, 0, 0, 0};
int roomTicks[NODES]  = {0, 0, 0, 0, 0, 0};

int graph[NODES][NODES] = {
    {0,   10,  22,  INF, INF, INF},  /* 0: Emergency Gate */
    {10,  0,   12,  18,  INF, 30 },  /* 1: Reception Desk */
    {22,  12,  0,   14,  INF, INF},  /* 2: General ER */
    {INF, 18,  14,  0,   15,  20 },  /* 3: Trauma Bay */
    {INF, INF, INF, 15,  0,   12 },  /* 4: Trauma ICU */
    {INF, 30,  INF, 20,  12,  0  }   /* 5: Operation Theater */
};

/* --------------------------- Console Colors & UI ------------------------- */

enum {
    C_DEFAULT = 0,
    C_RED     = 1,
    C_YELLOW  = 2,
    C_GREEN   = 3,
    C_CYAN    = 4,
    C_WHITE   = 5
};

#ifdef _WIN32
static WORD g_defaultAttr = 7;
static int g_attrInit = 0;

void setColor(int c) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    WORD attr;
    if (!g_attrInit) {
        if (GetConsoleScreenBufferInfo(hOut, &info)) {
            g_defaultAttr = info.wAttributes;
        }
        g_attrInit = 1;
    }
    attr = g_defaultAttr;
    if (c == C_RED)    attr = FOREGROUND_RED | FOREGROUND_INTENSITY;
    if (c == C_YELLOW) attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    if (c == C_GREEN)  attr = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    if (c == C_CYAN)   attr = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    if (c == C_WHITE)  attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    SetConsoleTextAttribute(hOut, attr);
}

void resetColor(void) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), g_defaultAttr);
}

void clearScreen(void) {
    system("cls");
}
#else
void setColor(int c) {
    if (c == C_RED)    printf("\033[1;31m");
    if (c == C_YELLOW) printf("\033[1;33m");
    if (c == C_GREEN)  printf("\033[1;32m");
    if (c == C_CYAN)   printf("\033[1;36m");
    if (c == C_WHITE)  printf("\033[1;37m");
}
void resetColor(void) { printf("\033[0m"); }
void clearScreen(void) { system("clear"); }
#endif

void printSectionHeader(const char *title) {
    setColor(C_CYAN);
    printf("\n+====================================================================+\n");
    printf("| %-66s |\n", title);
    printf("+====================================================================+\n");
    resetColor();
}

void printAlgoBox(const char *algoName, const char *complexity, const char *detail) {
    setColor(C_CYAN);
    printf("\n  +--- [ALGORITHM & DATA STRUCTURE USED] -----------------------------+\n");
    printf("  | Used       : %-53s|\n", algoName);
    printf("  | Complexity : %-53s|\n", complexity);
    printf("  | Note       : %-53s|\n", detail);
    printf("  +-------------------------------------------------------------------+\n");
    resetColor();
}

/* --------------------------- Safe Input Helpers -------------------------- */

void readLine(char *buf, int maxLen) {
    int len, ch;
    if (fgets(buf, maxLen, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
}

int readInt(const char *prompt, int minV, int maxV) {
    char line[64];
    char *endPtr;
    long val;
    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));
        if (line[0] == '\0') {
            setColor(C_RED);
            printf("  [!] Please enter a number (%d to %d).\n", minV, maxV);
            resetColor();
            continue;
        }
        val = strtol(line, &endPtr, 10);
        while (*endPtr != '\0' && isspace((unsigned char)*endPtr)) endPtr++;
        if (*endPtr != '\0' || val < minV || val > maxV) {
            setColor(C_RED);
            printf("  [!] Invalid input. Enter an integer between %d and %d.\n", minV, maxV);
            resetColor();
            continue;
        }
        return (int)val;
    }
}

void readText(const char *prompt, char *dest, int maxLen) {
    char buf[128];
    int i;
    while (1) {
        printf("%s", prompt);
        readLine(buf, sizeof(buf));
        i = 0;
        while (buf[i] != '\0' && isspace((unsigned char)buf[i])) i++;
        if (buf[i] == '\0') {
            setColor(C_RED);
            printf("  [!] Text cannot be empty.\n");
            resetColor();
            continue;
        }
        strncpy(dest, buf + i, (size_t)(maxLen - 1));
        dest[maxLen - 1] = '\0';
        return;
    }
}

void pauseScreen(void) {
    char dummy[8];
    setColor(C_WHITE);
    printf("\n  Press ENTER to return to menu...");
    resetColor();
    readLine(dummy, sizeof(dummy));
}

/* --------------------------- Helper Formatters --------------------------- */

const char *sevText(int sev) {
    if (sev == 3) return "CRITICAL";
    if (sev == 2) return "URGENT";
    return "NORMAL";
}

int sevColor(int sev) {
    if (sev == 3) return C_RED;
    if (sev == 2) return C_YELLOW;
    return C_GREEN;
}

const char *statusText(int st) {
    if (st == 1) return "WAITING IN QUEUE";
    if (st == 2) return "IN TREATMENT";
    if (st == 3) return "DISCHARGED";
    return "UNKNOWN";
}

int calcPriority(int sev, int age, int wait) {
    int ageBonus = (age <= 5 || age >= 65) ? 150 : 0;
    return sev * 1000 + ageBonus + wait * AGING_RATE;
}

int countFreeRooms(void) {
    int i, freeCnt = 0;
    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && !roomBusy[i]) freeCnt++;
    }
    return freeCnt;
}

/* --------------------------- 1. Hash Table ------------------------------- */

int hashFunc(int id) {
    int h = id % HASH_SIZE;
    return (h < 0) ? (h + HASH_SIZE) : h;
}

void hashUpsert(const Patient *p, int status, int heapIdx) {
    int idx = hashFunc(p->id);
    int step, probe;
    for (step = 0; step < HASH_SIZE; step++) {
        probe = (idx + step) % HASH_SIZE;
        if (!hashTable[probe].used || hashTable[probe].patientId == p->id) {
            hashTable[probe].used = 1;
            hashTable[probe].patientId = p->id;
            hashTable[probe].status = status;
            hashTable[probe].heapIndex = heapIdx;
            hashTable[probe].record = *p;
            return;
        }
    }
}

int hashFind(int id) {
    int idx = hashFunc(id);
    int step, probe;
    for (step = 0; step < HASH_SIZE; step++) {
        probe = (idx + step) % HASH_SIZE;
        if (!hashTable[probe].used) return -1;
        if (hashTable[probe].patientId == id) return probe;
    }
    return -1;
}

/* --------------------------- 2. Max-Heap Priority Queue ------------------ */

int higherPriority(const Patient *a, const Patient *b) {
    if (a->priority != b->priority) return a->priority > b->priority;
    return a->arrivalOrder < b->arrivalOrder;
}

void swapHeap(int i, int j) {
    Patient t = heap[i];
    heap[i] = heap[j];
    heap[j] = t;
    hashUpsert(&heap[i], 1, i);
    hashUpsert(&heap[j], 1, j);
}

void heapifyUp(int idx) {
    int parent;
    while (idx > 0) {
        parent = (idx - 1) / 2;
        if (higherPriority(&heap[idx], &heap[parent])) {
            swapHeap(idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

void heapifyDown(int idx) {
    int left, right, best;
    while (1) {
        left = 2 * idx + 1;
        right = 2 * idx + 2;
        best = idx;
        if (left < heapSize && higherPriority(&heap[left], &heap[best])) best = left;
        if (right < heapSize && higherPriority(&heap[right], &heap[best])) best = right;
        if (best != idx) {
            swapHeap(idx, best);
            idx = best;
        } else {
            break;
        }
    }
}

int admitInternal(const char *name, int age, int sev, int mins) {
    Patient p;
    if (heapSize >= MAX_PATIENTS) return -1;
    p.id = nextId++;
    strncpy(p.name, name, 39);
    p.name[39] = '\0';
    p.age = age;
    p.severity = sev;
    p.waitTicks = 0;
    p.treatMins = mins;
    p.priority = calcPriority(sev, age, 0);
    p.arrivalOrder = nextArrival++;
    p.assignedRoom = -1;

    heap[heapSize] = p;
    hashUpsert(&p, 1, heapSize);
    heapifyUp(heapSize);
    heapSize++;
    return p.id;
}

/* --------------------------- 3. Dijkstra Graph Routing ------------------- */

void runDijkstra(int src, int dist[NODES], int parent[NODES]) {
    int visited[NODES];
    int i, count, u, v, best;
    for (i = 0; i < NODES; i++) {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = 0;
    }
    dist[src] = 0;

    for (count = 0; count < NODES; count++) {
        u = -1;
        best = INF;
        for (v = 0; v < NODES; v++) {
            if (!visited[v] && dist[v] < best) {
                best = dist[v];
                u = v;
            }
        }
        if (u == -1) break;
        visited[u] = 1;
        for (v = 0; v < NODES; v++) {
            if (!visited[v] && graph[u][v] < INF && dist[u] + graph[u][v] < dist[v]) {
                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
            }
        }
    }
}

void printRoute(const int parent[NODES], int target) {
    int path[NODES], len = 0, cur, i;
    for (cur = target; cur != -1 && len < NODES; cur = parent[cur]) {
        path[len++] = cur;
    }
    for (i = len - 1; i >= 0; i--) {
        printf("%s", nodeNames[path[i]]);
        if (i > 0) printf(" -> ");
    }
}

/* --------------------------- 4. Menu Actions ----------------------------- */

void optAdmitPatient(void) {
    char name[40];
    int age, sev, mins, pid, slot;
    printSectionHeader("[1] ADMIT NEW PATIENT");
    if (heapSize >= MAX_PATIENTS) {
        setColor(C_RED);
        printf("  [!] Queue is full!\n");
        resetColor();
        return;
    }
    readText("  Patient Name                 : ", name, 40);
    age  = readInt("  Age (0-120)                  : ", 0, 120);
    printf("  Severity -> [1] NORMAL (Green)  [2] URGENT (Yellow)  [3] CRITICAL (Red)\n");
    sev  = readInt("  Select Severity (1-3)        : ", 1, 3);
    mins = readInt("  Est. Treatment Time (5-120m) : ", 5, 120);

    pid = admitInternal(name, age, sev, mins);
    slot = hashFind(pid);

    setColor(C_GREEN);
    printf("\n  [OK] Admitted #%d %s!\n", pid, name);
    resetColor();
    printf("       Severity: ");
    setColor(sevColor(sev));
    printf("%s", sevText(sev));
    resetColor();
    printf(" | Priority Score: %d | Heap Index: %d\n",
           hashTable[slot].record.priority, hashTable[slot].heapIndex);

    printAlgoBox("Binary Max-Heap + Open-Addressing Hash Table",
                 "Insert O(log n) | Hash Indexing O(1)",
                 "Priority = Sev*1000 + AgeBonus(+150) + Wait*50");
}

void optTreatNextPatient(void) {
    int dist[NODES], parent[NODES], i, bestRoom = -1, bestDist = INF;
    Patient top;
    printSectionHeader("[2] TREAT NEXT CRITICAL PATIENT");
    if (heapSize == 0) {
        setColor(C_YELLOW);
        printf("  [i] No patients waiting in the queue.\n");
        resetColor();
        return;
    }

    runDijkstra(0, dist, parent);
    /* Pass 1: Ideal free room for severity */
    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && !roomBusy[i] && roomIdeal[i] == heap[0].severity && dist[i] < bestDist) {
            bestDist = dist[i];
            bestRoom = i;
        }
    }
    /* Pass 2: Fallback nearest free room */
    if (bestRoom == -1) {
        for (i = 0; i < NODES; i++) {
            if (isRoom[i] && !roomBusy[i] && dist[i] < bestDist) {
                bestDist = dist[i];
                bestRoom = i;
            }
        }
    }

    if (bestRoom == -1) {
        setColor(C_RED);
        printf("  [!] All 4 rooms are BUSY! Use Option [7] Advance Time to free rooms.\n");
        resetColor();
        return;
    }

    top = heap[0];
    heapSize--;
    if (heapSize > 0) {
        heap[0] = heap[heapSize];
        hashUpsert(&heap[0], 1, 0);
        heapifyDown(0);
    }

    top.assignedRoom = bestRoom;
    hashUpsert(&top, 2, -1);
    roomBusy[bestRoom] = 1;
    roomPatId[bestRoom] = top.id;
    roomTicks[bestRoom] = (top.treatMins + 19) / 20;
    totalTreated++;

    setColor(C_GREEN);
    printf("  [DISPATCHED] #%d %s (Age %d) | Score: %d | Severity: ",
           top.id, top.name, top.age, top.priority);
    setColor(sevColor(top.severity));
    printf("%s\n", sevText(top.severity));
    resetColor();

    printf("  Assigned Room : %s\n", nodeNames[bestRoom]);
    printf("  Shortest Path : ");
    setColor(C_WHITE);
    printRoute(parent, bestRoom);
    resetColor();
    printf(" (%d meters)\n", dist[bestRoom]);

    printAlgoBox("Max-Heap Extract-Max + Dijkstra Shortest Path",
                 "Extract O(log n) + Dijkstra O(V^2)",
                 "Popped top patient & routed to nearest free room.");
}

void tempHeapDown(Patient arr[], int n, int idx) {
    int l, r, b;
    Patient t;
    while (1) {
        l = 2 * idx + 1;
        r = 2 * idx + 2;
        b = idx;
        if (l < n && higherPriority(&arr[l], &arr[b])) b = l;
        if (r < n && higherPriority(&arr[r], &arr[b])) b = r;
        if (b != idx) {
            t = arr[idx]; arr[idx] = arr[b]; arr[b] = t;
            idx = b;
        } else break;
    }
}

void optViewQueue(void) {
    Patient copy[MAX_PATIENTS], top;
    int i, n = heapSize, rank = 1;
    printSectionHeader("[3] LIVE EMERGENCY QUEUE (SORTED ORDER)");
    if (heapSize == 0) {
        printf("  [i] Queue is empty.\n");
        return;
    }
    for (i = 0; i < n; i++) copy[i] = heap[i];

    printf("  +------+------+--------------------+-----+----------+-------+------+------+\n");
    printf("  | Rank |  ID  | Patient Name       | Age | Severity | Score | Wait | Time |\n");
    printf("  +------+------+--------------------+-----+----------+-------+------+------+\n");
    while (n > 0) {
        top = copy[0];
        copy[0] = copy[n - 1];
        n--;
        if (n > 0) tempHeapDown(copy, n, 0);

        printf("  | #%2d  | %-4d | %-18.18s | %3d | ", rank++, top.id, top.name, top.age);
        setColor(sevColor(top.severity));
        printf("%-8s", sevText(top.severity));
        resetColor();
        printf(" | %5d | %3dt | %3dm |\n", top.priority, top.waitTicks, top.treatMins);
    }
    printf("  +------+------+--------------------+-----+----------+-------+------+------+\n");

    printAlgoBox("Non-Destructive Heap Sort (on temporary copy)",
                 "Time O(n log n) | Extra Space O(n)",
                 "Sorted display without modifying the live Max-Heap.");
}

void optSearchPatient(void) {
    int id, slot;
    const Patient *p;
    printSectionHeader("[4] SEARCH PATIENT BY ID (HASH TABLE)");
    id = readInt("  Enter Patient ID (e.g. 101): ", 100, 99999);
    slot = hashFind(id);
    if (slot == -1) {
        setColor(C_RED);
        printf("  [!] Patient #%d not found.\n", id);
        resetColor();
    } else {
        p = &hashTable[slot].record;
        printf("\n  Found at Hash Slot [%d]:\n", slot);
        printf("   ID: #%d | Name: %s (Age %d) | Severity: ", p->id, p->name, p->age);
        setColor(sevColor(p->severity));
        printf("%s\n", sevText(p->severity));
        resetColor();
        printf("   Score: %d | Wait: %dt | Status: %s\n",
               p->priority, p->waitTicks, statusText(hashTable[slot].status));
    }

    printAlgoBox("Open-Addressing Hash Table (Linear Probing)",
                 "Time Complexity: O(1) average",
                 "h(id) = id % 103 -> Instant lookup by Patient ID.");
}

void optEscalatePatient(void) {
    int id, slot, hIdx, newSev, boost, oldScore, newScore;
    printSectionHeader("[5] ESCALATE PATIENT CONDITION (INCREASE-KEY)");
    if (heapSize == 0) {
        printf("  [i] Queue is empty.\n");
        return;
    }
    id = readInt("  Enter Waiting Patient ID: ", 100, 99999);
    slot = hashFind(id);
    if (slot == -1 || hashTable[slot].status != 1) {
        setColor(C_RED);
        printf("  [!] Patient #%d is not currently waiting in queue.\n", id);
        resetColor();
        return;
    }

    hIdx = hashTable[slot].heapIndex;
    printf("  Patient: #%d %s | Current: %s (Score %d, Heap Index %d)\n",
           heap[hIdx].id, heap[hIdx].name, sevText(heap[hIdx].severity),
           heap[hIdx].priority, hIdx);

    newSev = readInt("  New Severity (1=Normal, 2=Urgent, 3=Critical): ", heap[hIdx].severity, 3);
    boost  = readInt("  Extra Emergency Boost Points (0-500)         : ", 0, 500);

    oldScore = heap[hIdx].priority;
    heap[hIdx].severity = newSev;
    newScore = calcPriority(newSev, heap[hIdx].age, heap[hIdx].waitTicks) + boost;
    if (newScore <= oldScore) newScore = oldScore + boost + 100;
    heap[hIdx].priority = newScore;

    heapifyUp(hIdx);
    slot = hashFind(id);

    setColor(C_GREEN);
    printf("\n  [OK] Escalated #%d! Score: %d -> %d | New Heap Index: %d\n",
           id, oldScore, newScore, hashTable[slot].heapIndex);
    resetColor();

    printAlgoBox("Indexed Priority Queue (Hash + Increase-Key)",
                 "Find O(1) + Heapify-Up O(log n)",
                 "Jumped via Hash heapIndex and bubbled node up.");
}

void optVisualizeHeap(void) {
    int i, l, r;
    printSectionHeader("[6] MAX-HEAP ARRAY & TREE VISUALIZER");
    if (heapSize == 0) {
        printf("  [i] Heap is empty.\n");
        return;
    }
    printf("  1) Heap Array (0-indexed):\n     ");
    for (i = 0; i < heapSize; i++) {
        setColor(sevColor(heap[i].severity));
        printf("[%d:#%d(%d)] ", i, heap[i].id, heap[i].priority);
        resetColor();
        if ((i + 1) % 4 == 0 && i + 1 < heapSize) printf("\n     ");
    }
    printf("\n\n  2) Parent -> Children Links (Max-Heap Invariant):\n");
    for (i = 0; i < heapSize; i++) {
        l = 2 * i + 1;
        r = 2 * i + 2;
        if (l >= heapSize) break;
        printf("     [%d] %s (%d) -> L:[%d] %s (%d)",
               i, heap[i].name, heap[i].priority, l, heap[l].name, heap[l].priority);
        if (r < heapSize) {
            printf(" | R:[%d] %s (%d)", r, heap[r].name, heap[r].priority);
        }
        printf("\n");
    }

    printAlgoBox("Binary Max-Heap Structure",
                 "Parent = (i-1)/2 | Left = 2i+1 | Right = 2i+2",
                 "Every parent has priorityScore >= both of its children.");
}

void optAdvanceTime(void) {
    int ticks, i, freed = 0, slot;
    printSectionHeader("[7] ADVANCE TIME / AGING SIMULATION");
    ticks = readInt("  Advance how many time ticks (1-10)? ", 1, 10);
    currentTick += ticks;

    for (i = 0; i < heapSize; i++) {
        heap[i].waitTicks += ticks;
        heap[i].priority += ticks * AGING_RATE;
        hashUpsert(&heap[i], 1, i);
    }

    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && roomBusy[i]) {
            roomTicks[i] -= ticks;
            if (roomTicks[i] <= 0) {
                slot = hashFind(roomPatId[i]);
                if (slot != -1) hashTable[slot].status = 3; /* Discharged */
                setColor(C_GREEN);
                printf("  [DISCHARGED] Patient #%d finished in %s (Room FREE)\n",
                       roomPatId[i], nodeNames[i]);
                resetColor();
                roomBusy[i] = 0;
                roomPatId[i] = 0;
                roomTicks[i] = 0;
                freed++;
            }
        }
    }

    setColor(C_YELLOW);
    printf("  [OK] Now Tick %d | %d waiting patients gained +%d aging points | %d room(s) freed.\n",
           currentTick, heapSize, ticks * AGING_RATE, freed);
    resetColor();

    printAlgoBox("Aging Mechanism (Starvation Prevention)",
                 "Time Complexity: O(n) per tick",
                 "Added +50 priority/tick so Normal cases never starve.");
}

void optHospitalMap(void) {
    int i, j, dist[NODES], parent[NODES], src, dst;
    printSectionHeader("[8] HOSPITAL FLOOR GRAPH & SHORTEST PATHS");

    printf("  Hospital Units & Room Status:\n");
    for (i = 0; i < NODES; i++) {
        printf("   [%d] %-24s ", i, nodeNames[i]);
        if (!isRoom[i]) {
            printf("(Transit / Hub)\n");
        } else if (roomBusy[i]) {
            setColor(C_RED);
            printf("[BUSY: Patient #%d, %dt left]\n", roomPatId[i], roomTicks[i]);
            resetColor();
        } else {
            setColor(C_GREEN);
            printf("[AVAILABLE]\n");
            resetColor();
        }
    }

    printf("\n  Corridor Connections (Meters):\n");
    for (i = 0; i < NODES; i++) {
        printf("   [%d] -> ", i);
        for (j = 0; j < NODES; j++) {
            if (i != j && graph[i][j] < INF) printf("[%d](%dm) ", j, graph[i][j]);
        }
        printf("\n");
    }

    src = readInt("\n  Source Node (0-5)      : ", 0, NODES - 1);
    dst = readInt("  Destination Node (0-5) : ", 0, NODES - 1);
    runDijkstra(src, dist, parent);

    setColor(C_GREEN);
    printf("\n  [SHORTEST PATH] Distance = %d meters\n", dist[dst]);
    resetColor();
    printf("  Route: ");
    printRoute(parent, dst);
    printf("\n");

    printAlgoBox("Weighted Graph + Dijkstra Shortest Path",
                 "Time Complexity: O(V^2) with V = 6 nodes",
                 "Finds shortest distance (meters) between units.");
}

void optKnapsackDP(void) {
    static int dp[MAX_PATIENTS + 1][MAX_BUDGET + 1];
    int budget, i, w, wt, val, take, skip, remW, usedMins = 0, chosenCount = 0;
    int chosen[MAX_PATIENTS];
    Patient sorted[MAX_PATIENTS], t;
    int j, best, gScore = 0, gTime = 0, gCount = 0;

    printSectionHeader("[9] OPTIMAL RESOURCE SCHEDULER (0/1 KNAPSACK DP)");
    if (heapSize == 0) {
        printf("  [i] Queue is empty.\n");
        return;
    }

    budget = readInt("  Enter Doctor Time Budget in mins (10-180, try 60): ", 10, MAX_BUDGET);

    for (i = 0; i <= heapSize; i++) {
        for (w = 0; w <= budget; w++) {
            if (i == 0 || w == 0) {
                dp[i][w] = 0;
            } else {
                wt = heap[i - 1].treatMins;
                val = heap[i - 1].priority;
                skip = dp[i - 1][w];
                take = (wt <= w) ? (val + dp[i - 1][w - wt]) : -1;
                dp[i][w] = (take > skip) ? take : skip;
            }
        }
    }

    for (i = 0; i < heapSize; i++) chosen[i] = 0;
    remW = budget;
    for (i = heapSize; i >= 1; i--) {
        if (dp[i][remW] != dp[i - 1][remW]) {
            chosen[i - 1] = 1;
            remW -= heap[i - 1].treatMins;
            usedMins += heap[i - 1].treatMins;
            chosenCount++;
        }
    }

    setColor(C_GREEN);
    printf("\n  [DP OPTIMAL] Selected %d patient(s) | Total Score = %d | Time = %d/%dm\n",
           chosenCount, dp[heapSize][budget], usedMins, budget);
    resetColor();
    for (i = 0; i < heapSize; i++) {
        if (chosen[i]) {
            printf("   -> #%d %-18s | ", heap[i].id, heap[i].name);
            setColor(sevColor(heap[i].severity));
            printf("%-8s", sevText(heap[i].severity));
            resetColor();
            printf(" | Time: %2dm | Score: %d\n", heap[i].treatMins, heap[i].priority);
        }
    }

    /* Greedy Baseline (highest priority first) */
    for (i = 0; i < heapSize; i++) sorted[i] = heap[i];
    for (i = 0; i < heapSize - 1; i++) {
        best = i;
        for (j = i + 1; j < heapSize; j++) {
            if (higherPriority(&sorted[j], &sorted[best])) best = j;
        }
        if (best != i) { t = sorted[i]; sorted[i] = sorted[best]; sorted[best] = t; }
    }
    for (i = 0; i < heapSize; i++) {
        if (gTime + sorted[i].treatMins <= budget) {
            gTime += sorted[i].treatMins;
            gScore += sorted[i].priority;
            gCount++;
        }
    }

    printf("\n  [DP vs GREEDY COMPARISON]\n");
    printf("   * 0/1 Knapsack DP : %d pts (%d patients, %dm)\n", dp[heapSize][budget], chosenCount, usedMins);
    printf("   * Greedy Priority : %d pts (%d patients, %dm)\n", gScore, gCount, gTime);
    if (dp[heapSize][budget] > gScore) {
        setColor(C_YELLOW);
        printf("   => DP beat Greedy by +%d priority points!\n", dp[heapSize][budget] - gScore);
        resetColor();
    }

    printAlgoBox("0/1 Knapsack Dynamic Programming + Backtracking",
                 "Time O(n * W) | Space O(n * W)",
                 "dp[i][w] = max(skip, score[i]+dp[i-1][w-time[i]])");
}

void optLoadDemo(void) {
    int added = 0;
    printSectionHeader("[10] LOAD DEMO PATIENTS (QUICK PRESENTATION)");
    if (admitInternal("Rahim Uddin",  68, 3, 45) != -1) added++;
    if (admitInternal("Tasnim Akter", 24, 2, 20) != -1) added++;
    if (admitInternal("Karim Mia",    35, 1, 15) != -1) added++;
    if (admitInternal("Baby Ayaan",    4, 3, 25) != -1) added++;
    if (admitInternal("Salma Begum",  72, 2, 20) != -1) added++;
    if (admitInternal("Tanvir Hasan", 19, 1, 10) != -1) added++;

    setColor(C_GREEN);
    printf("  [OK] Loaded %d realistic demo patients!\n", added);
    resetColor();
    printf("  Tip: Try [3] View Queue, [6] Visualize Heap, [2] Treat, or [9] DP (budget=60)!\n");

    printAlgoBox("Batch Max-Heap Insertion + Hash Indexing",
                 "Total Time: O(k log n) for k = 6 patients",
                 "Populated Priority Queue & Hash Table for live demo.");
}

/* ------------------------------- Main Menu ------------------------------- */

void showMenu(void) {
    setColor(C_WHITE);
    printf("\n+====================================================================+\n");
    printf("|       HOSPITAL EMERGENCY QUEUE MANAGER  (DSA Project in C)         |\n");
    printf("+====================================================================+\n");
    resetColor();
    printf("  Waiting: ");
    setColor(heapSize > 0 ? C_YELLOW : C_GREEN);
    printf("%d", heapSize);
    resetColor();
    printf("  |  Treated: %d  |  Tick: %d  |  Free Rooms: %d/4\n",
           totalTreated, currentTick, countFreeRooms());
    printf("----------------------------------------------------------------------\n");
    printf("  [1]  Admit New Patient           (Max-Heap Insert + Hash Index)\n");
    printf("  [2]  Treat Next Patient          (Extract-Max + Dijkstra Route)\n");
    printf("  [3]  View Live Queue (Sorted)    (Non-Destructive Heap Sort)\n");
    printf("  [4]  Search Patient by ID        (O(1) Hash Table Lookup)\n");
    printf("  [5]  Escalate Patient Condition  (Indexed Increase-Key)\n");
    printf("  [6]  Visualize Max-Heap Tree     (Array & Parent-Child Links)\n");
    printf("  [7]  Advance Time / Aging Tick   (Starvation Fix + Free Rooms)\n");
    printf("  [8]  Hospital Map & Routing      (Graph + Dijkstra Shortest Path)\n");
    printf("  [9]  Optimal Batch Scheduler     (0/1 Knapsack DP vs Greedy)\n");
    printf("  [10] Load 6 Demo Patients        (Quick Presentation Setup)\n");
    printf("  [0]  Exit\n");
    printf("======================================================================\n");
}

int main(void) {
    int choice;
    while (1) {
        clearScreen();
        showMenu();
        choice = readInt("  Select Option (0-10): ", 0, 10);

        if (choice == 0) {
            setColor(C_GREEN);
            printf("\n  Exiting Hospital Emergency Queue Manager. Good luck with Viva!\n");
            resetColor();
            break;
        }
        clearScreen();
        if      (choice == 1)  optAdmitPatient();
        else if (choice == 2)  optTreatNextPatient();
        else if (choice == 3)  optViewQueue();
        else if (choice == 4)  optSearchPatient();
        else if (choice == 5)  optEscalatePatient();
        else if (choice == 6)  optVisualizeHeap();
        else if (choice == 7)  optAdvanceTime();
        else if (choice == 8)  optHospitalMap();
        else if (choice == 9)  optKnapsackDP();
        else if (choice == 10) optLoadDemo();

        pauseScreen();
    }
    return 0;
}
