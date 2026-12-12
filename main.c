#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define MAX_P 50
#define HASH_SZ 103
#define NODES 6
#define INF 99999
#define MAX_MINS 180

typedef struct {
    int id;
    char name[40];
    int age;
    int sev;        /* 1=Normal, 2=Urgent, 3=Critical */
    int wait;
    int mins;
    int score;
    int order;
    int room;
} Patient;

typedef struct {
    int used;
    int id;
    int status;     /* 1=Waiting, 2=Treating, 3=Discharged */
    int heapIdx;
    Patient data;
} HashNode;

Patient heap[MAX_P];
HashNode htable[HASH_SZ];
int hSize = 0;
int nextId = 101;
int arrivalCnt = 1;
int tick = 0;
int treatedCnt = 0;

char *rooms[NODES] = {
    "Emergency Gate", "Reception", "General ER",
    "Trauma Bay", "Trauma ICU", "Operation Theater"
};
int isRoom[NODES]    = {0, 0, 1, 1, 1, 1};
int roomSev[NODES]   = {0, 0, 1, 2, 3, 3};
int busy[NODES]      = {0, 0, 0, 0, 0, 0};
int roomPid[NODES]   = {0, 0, 0, 0, 0, 0};
int roomTimer[NODES] = {0, 0, 0, 0, 0, 0};

int adj[NODES][NODES] = {
    {0,   10,  22,  INF, INF, INF},
    {10,  0,   12,  18,  INF, 30 },
    {22,  12,  0,   14,  INF, INF},
    {INF, 18,  14,  0,   15,  20 },
    {INF, INF, INF, 15,  0,   12 },
    {INF, 30,  INF, 20,  12,  0  }
};

void color(int c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

int sevColor(int s) {
    if (s == 3) return 12; /* red */
    if (s == 2) return 14; /* yellow */
    return 10;             /* green */
}

char *sevName(int s) {
    if (s == 3) return "CRITICAL";
    if (s == 2) return "URGENT";
    return "NORMAL";
}

void getText(char *buf, int len) {
    int i;
    if (fgets(buf, len, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    i = (int)strlen(buf);
    if (i > 0 && buf[i - 1] == '\n') buf[i - 1] = '\0';
}

int getInt(int min, int max) {
    char line[64];
    int val;
    while (1) {
        getText(line, sizeof(line));
        if (sscanf(line, "%d", &val) == 1 && val >= min && val <= max) {
            return val;
        }
        color(12);
        printf("  Invalid input! Enter (%d - %d): ", min, max);
        color(7);
    }
}

void pauseScreen(void) {
    char tmp[8];
    printf("\n  Press Enter to continue...");
    getText(tmp, sizeof(tmp));
}

int calcScore(int sev, int age, int wait) {
    int bonus = (age <= 5 || age >= 65) ? 150 : 0;
    return sev * 1000 + bonus + wait * 50;
}

int freeRoomsCount(void) {
    int i, cnt = 0;
    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && !busy[i]) cnt++;
    }
    return cnt;
}

/* Hash Table */
void saveToHash(Patient p, int status, int idx) {
    int h = p.id % HASH_SZ;
    int i, pos;
    for (i = 0; i < HASH_SZ; i++) {
        pos = (h + i) % HASH_SZ;
        if (!htable[pos].used || htable[pos].id == p.id) {
            htable[pos].used = 1;
            htable[pos].id = p.id;
            htable[pos].status = status;
            htable[pos].heapIdx = idx;
            htable[pos].data = p;
            return;
        }
    }
}

int findInHash(int id) {
    int h = id % HASH_SZ;
    int i, pos;
    for (i = 0; i < HASH_SZ; i++) {
        pos = (h + i) % HASH_SZ;
        if (!htable[pos].used) return -1;
        if (htable[pos].id == id) return pos;
    }
    return -1;
}

/* Max-Heap */
int isBetter(Patient a, Patient b) {
    if (a.score != b.score) return a.score > b.score;
    return a.order < b.order;
}

void swapNodes(int i, int j) {
    Patient t = heap[i];
    heap[i] = heap[j];
    heap[j] = t;
    saveToHash(heap[i], 1, i);
    saveToHash(heap[j], 1, j);
}

void heapifyUp(int idx) {
    int p;
    while (idx > 0) {
        p = (idx - 1) / 2;
        if (isBetter(heap[idx], heap[p])) {
            swapNodes(idx, p);
            idx = p;
        } else break;
    }
}

void heapifyDown(int idx) {
    int l, r, best;
    while (1) {
        l = 2 * idx + 1;
        r = 2 * idx + 2;
        best = idx;
        if (l < hSize && isBetter(heap[l], heap[best])) best = l;
        if (r < hSize && isBetter(heap[r], heap[best])) best = r;
        if (best != idx) {
            swapNodes(idx, best);
            idx = best;
        } else break;
    }
}

int addPatientRecord(char *name, int age, int sev, int mins) {
    Patient p;
    if (hSize >= MAX_P) return -1;
    p.id = nextId++;
    strncpy(p.name, name, 39);
    p.name[39] = '\0';
    p.age = age;
    p.sev = sev;
    p.wait = 0;
    p.mins = mins;
    p.score = calcScore(sev, age, 0);
    p.order = arrivalCnt++;
    p.room = -1;

    heap[hSize] = p;
    saveToHash(p, 1, hSize);
    heapifyUp(hSize);
    hSize++;
    return p.id;
}

/* Dijkstra Shortest Path */
void dijkstra(int src, int dist[NODES], int parent[NODES]) {
    int vis[NODES], i, c, u, v, best;
    for (i = 0; i < NODES; i++) {
        dist[i] = INF;
        parent[i] = -1;
        vis[i] = 0;
    }
    dist[src] = 0;
    for (c = 0; c < NODES; c++) {
        u = -1;
        best = INF;
        for (v = 0; v < NODES; v++) {
            if (!vis[v] && dist[v] < best) {
                best = dist[v];
                u = v;
            }
        }
        if (u == -1) break;
        vis[u] = 1;
        for (v = 0; v < NODES; v++) {
            if (!vis[v] && adj[u][v] < INF && dist[u] + adj[u][v] < dist[v]) {
                dist[v] = dist[u] + adj[u][v];
                parent[v] = u;
            }
        }
    }
}

void showPath(int parent[NODES], int target) {
    int path[NODES], len = 0, i, cur;
    for (cur = target; cur != -1; cur = parent[cur]) path[len++] = cur;
    for (i = len - 1; i >= 0; i--) {
        printf("%s", rooms[path[i]]);
        if (i > 0) printf(" -> ");
    }
}

/* Menu Functions */
void admitPatient(void) {
    char name[40];
    int age, sev, mins, id;
    color(11);
    printf("\n--- ADMIT NEW PATIENT ---\n");
    color(7);
    if (hSize >= MAX_P) {
        printf("  Queue is full!\n");
        return;
    }
    printf("  Name                 : ");
    getText(name, sizeof(name));
    if (name[0] == '\0') strcpy(name, "Unknown");
    printf("  Age (0-120)          : ");
    age = getInt(0, 120);
    printf("  Severity (1=Normal, 2=Urgent, 3=Critical): ");
    sev = getInt(1, 3);
    printf("  Est. Time (5-120 min): ");
    mins = getInt(5, 120);

    id = addPatientRecord(name, age, sev, mins);
    color(10);
    printf("\n  Patient #%d (%s) admitted! Score: %d\n", id, name, calcScore(sev, age, 0));
    color(7);
}

void treatNext(void) {
    int dist[NODES], parent[NODES], i, target = -1, bestD = INF;
    Patient top;
    color(11);
    printf("\n--- TREAT NEXT PATIENT ---\n");
    color(7);
    if (hSize == 0) {
        printf("  No patients waiting.\n");
        return;
    }

    dijkstra(0, dist, parent);
    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && !busy[i] && roomSev[i] == heap[0].sev && dist[i] < bestD) {
            bestD = dist[i];
            target = i;
        }
    }
    if (target == -1) {
        for (i = 0; i < NODES; i++) {
            if (isRoom[i] && !busy[i] && dist[i] < bestD) {
                bestD = dist[i];
                target = i;
            }
        }
    }
    if (target == -1) {
        color(12);
        printf("  All rooms are busy! Advance time (Option 7) to free rooms.\n");
        color(7);
        return;
    }

    top = heap[0];
    hSize--;
    if (hSize > 0) {
        heap[0] = heap[hSize];
        saveToHash(heap[0], 1, 0);
        heapifyDown(0);
    }

    top.room = target;
    saveToHash(top, 2, -1);
    busy[target] = 1;
    roomPid[target] = top.id;
    roomTimer[target] = (top.mins + 19) / 20;
    treatedCnt++;

    color(10);
    printf("  Treating #%d %s (Age %d) | ", top.id, top.name, top.age);
    color(sevColor(top.sev));
    printf("%s", sevName(top.sev));
    color(7);
    printf(" | Score: %d\n", top.score);
    printf("  Assigned Room : %s (%d meters)\n  Route         : ", rooms[target], dist[target]);
    showPath(parent, target);
    printf("\n");
}

void viewQueue(void) {
    Patient tmp[MAX_P], top;
    int i, n = hSize, rank = 1, l, r, b;
    color(11);
    printf("\n--- LIVE WAITING QUEUE ---\n");
    color(7);
    if (hSize == 0) {
        printf("  Queue is empty.\n");
        return;
    }
    for (i = 0; i < n; i++) tmp[i] = heap[i];

    printf("  +------+------+------------------+-----+----------+-------+------+------+\n");
    printf("  | Rank |  ID  | Name             | Age | Severity | Score | Wait | Time |\n");
    printf("  +------+------+------------------+-----+----------+-------+------+------+\n");
    while (n > 0) {
        top = tmp[0];
        tmp[0] = tmp[n - 1];
        n--;
        i = 0;
        while (1) {
            l = 2 * i + 1; r = 2 * i + 2; b = i;
            if (l < n && isBetter(tmp[l], tmp[b])) b = l;
            if (r < n && isBetter(tmp[r], tmp[b])) b = r;
            if (b != i) {
                Patient sw = tmp[i]; tmp[i] = tmp[b]; tmp[b] = sw;
                i = b;
            } else break;
        }
        printf("  | #%2d  | %-4d | %-16.16s | %3d | ", rank++, top.id, top.name, top.age);
        color(sevColor(top.sev));
        printf("%-8s", sevName(top.sev));
        color(7);
        printf(" | %5d | %3dt | %3dm |\n", top.score, top.wait, top.mins);
    }
    printf("  +------+------+------------------+-----+----------+-------+------+------+\n");
}

void searchPatient(void) {
    int id, pos;
    char *st;
    color(11);
    printf("\n--- SEARCH PATIENT ---\n");
    color(7);
    printf("  Enter Patient ID: ");
    id = getInt(100, 99999);
    pos = findInHash(id);
    if (pos == -1) {
        color(12);
        printf("  Patient #%d not found.\n", id);
        color(7);
        return;
    }
    st = (htable[pos].status == 1) ? "Waiting" : (htable[pos].status == 2 ? "In Treatment" : "Discharged");
    printf("  ID: #%d | Name: %s (Age %d) | ", htable[pos].data.id, htable[pos].data.name, htable[pos].data.age);
    color(sevColor(htable[pos].data.sev));
    printf("%s", sevName(htable[pos].data.sev));
    color(7);
    printf(" | Score: %d | Status: %s\n", htable[pos].data.score, st);
}

void escalatePatient(void) {
    int id, pos, idx, newSev, boost, oldS, newS;
    color(11);
    printf("\n--- ESCALATE CONDITION ---\n");
    color(7);
    if (hSize == 0) {
        printf("  Queue is empty.\n");
        return;
    }
    printf("  Enter Waiting Patient ID: ");
    id = getInt(100, 99999);
    pos = findInHash(id);
    if (pos == -1 || htable[pos].status != 1) {
        color(12);
        printf("  Patient #%d is not waiting in queue.\n", id);
        color(7);
        return;
    }
    idx = htable[pos].heapIdx;
    printf("  Found #%d %s (%s, Score %d)\n", heap[idx].id, heap[idx].name, sevName(heap[idx].sev), heap[idx].score);
    printf("  New Severity (%d-3): ", heap[idx].sev);
    newSev = getInt(heap[idx].sev, 3);
    printf("  Extra Boost (0-500): ");
    boost = getInt(0, 500);

    oldS = heap[idx].score;
    heap[idx].sev = newSev;
    newS = calcScore(newSev, heap[idx].age, heap[idx].wait) + boost;
    if (newS <= oldS) newS = oldS + boost + 100;
    heap[idx].score = newS;
    heapifyUp(idx);

    color(10);
    printf("  Updated! Score: %d -> %d\n", oldS, newS);
    color(7);
}

void showHeapTree(void) {
    int i, l, r;
    color(11);
    printf("\n--- HEAP STRUCTURE ---\n");
    color(7);
    if (hSize == 0) {
        printf("  Heap is empty.\n");
        return;
    }
    printf("  Array: ");
    for (i = 0; i < hSize; i++) {
        color(sevColor(heap[i].sev));
        printf("[%d:#%d(%d)] ", i, heap[i].id, heap[i].score);
        color(7);
    }
    printf("\n\n  Tree Links:\n");
    for (i = 0; i < hSize; i++) {
        l = 2 * i + 1; r = 2 * i + 2;
        if (l >= hSize) break;
        printf("   [%d] %s(%d) -> L:[%d] %s(%d)", i, heap[i].name, heap[i].score, l, heap[l].name, heap[l].score);
        if (r < hSize) printf(", R:[%d] %s(%d)", r, heap[r].name, heap[r].score);
        printf("\n");
    }
}

void advanceTime(void) {
    int t, i, freed = 0, pos;
    color(11);
    printf("\n--- ADVANCE TIME ---\n");
    color(7);
    printf("  Ticks to advance (1-10): ");
    t = getInt(1, 10);
    tick += t;

    for (i = 0; i < hSize; i++) {
        heap[i].wait += t;
        heap[i].score += t * 50; /* aging so normal cases don't starve */
        saveToHash(heap[i], 1, i);
    }
    for (i = 0; i < NODES; i++) {
        if (isRoom[i] && busy[i]) {
            roomTimer[i] -= t;
            if (roomTimer[i] <= 0) {
                pos = findInHash(roomPid[i]);
                if (pos != -1) htable[pos].status = 3;
                color(10);
                printf("  Discharged #%d from %s\n", roomPid[i], rooms[i]);
                color(7);
                busy[i] = 0; roomPid[i] = 0; roomTimer[i] = 0;
                freed++;
            }
        }
    }
    printf("  Now Tick %d | %d patient(s) aged +%d pts | %d room(s) freed.\n",
           tick, hSize, t * 50, freed);
}

void hospitalMap(void) {
    int i, j, s, d, dist[NODES], parent[NODES];
    color(11);
    printf("\n--- HOSPITAL MAP & ROUTES ---\n");
    color(7);
    for (i = 0; i < NODES; i++) {
        printf("  [%d] %-20s ", i, rooms[i]);
        if (!isRoom[i]) printf("(Hub)\n");
        else if (busy[i]) { color(12); printf("[BUSY: #%d]\n", roomPid[i]); color(7); }
        else { color(10); printf("[FREE]\n"); color(7); }
    }
    printf("\n  Distances (m):\n");
    for (i = 0; i < NODES; i++) {
        printf("   [%d] -> ", i);
        for (j = 0; j < NODES; j++) {
            if (i != j && adj[i][j] < INF) printf("[%d](%dm) ", j, adj[i][j]);
        }
        printf("\n");
    }
    printf("\n  Source (0-5): "); s = getInt(0, NODES - 1);
    printf("  Target (0-5): "); d = getInt(0, NODES - 1);
    dijkstra(s, dist, parent);
    color(10);
    printf("  Shortest Distance: %d meters\n", dist[d]);
    color(7);
    printf("  Path: "); showPath(parent, d); printf("\n");
}

void optimalSchedule(void) {
    static int dp[MAX_P + 1][MAX_MINS + 1];
    int budget, i, w, wt, val, take, skip, rem, used = 0, cnt = 0;
    int chosen[MAX_P], j, best, gScore = 0, gTime = 0;
    Patient srt[MAX_P], sw;

    color(11);
    printf("\n--- OPTIMAL SHIFT SCHEDULER ---\n");
    color(7);
    if (hSize == 0) {
        printf("  Queue is empty.\n");
        return;
    }
    printf("  Doctor Time Budget (10-%d mins): ", MAX_MINS);
    budget = getInt(10, MAX_MINS);

    for (i = 0; i <= hSize; i++) {
        for (w = 0; w <= budget; w++) {
            if (i == 0 || w == 0) dp[i][w] = 0;
            else {
                wt = heap[i - 1].mins;
                val = heap[i - 1].score;
                skip = dp[i - 1][w];
                take = (wt <= w) ? (val + dp[i - 1][w - wt]) : -1;
                dp[i][w] = (take > skip) ? take : skip;
            }
        }
    }

    for (i = 0; i < hSize; i++) chosen[i] = 0;
    rem = budget;
    for (i = hSize; i >= 1; i--) {
        if (dp[i][rem] != dp[i - 1][rem]) {
            chosen[i - 1] = 1;
            rem -= heap[i - 1].mins;
            used += heap[i - 1].mins;
            cnt++;
        }
    }

    color(10);
    printf("\n  Optimal Selection (%d patients, %d/%d mins, Total Score: %d):\n",
           cnt, used, budget, dp[hSize][budget]);
    color(7);
    for (i = 0; i < hSize; i++) {
        if (chosen[i]) {
            printf("   -> #%d %-16s (%2dm, Score %d)\n",
                   heap[i].id, heap[i].name, heap[i].mins, heap[i].score);
        }
    }

    for (i = 0; i < hSize; i++) srt[i] = heap[i];
    for (i = 0; i < hSize - 1; i++) {
        best = i;
        for (j = i + 1; j < hSize; j++) {
            if (isBetter(srt[j], srt[best])) best = j;
        }
        if (best != i) { sw = srt[i]; srt[i] = srt[best]; srt[best] = sw; }
    }
    for (i = 0; i < hSize; i++) {
        if (gTime + srt[i].mins <= budget) {
            gTime += srt[i].mins;
            gScore += srt[i].score;
        }
    }
    printf("\n  Optimal DP Score: %d  |  Normal First-Come Priority Score: %d\n",
           dp[hSize][budget], gScore);
}

void loadSample(void) {
    int n = 0;
    if (addPatientRecord("Rahim Uddin",  68, 3, 45) != -1) n++;
    if (addPatientRecord("Tasnim Akter", 24, 2, 20) != -1) n++;
    if (addPatientRecord("Karim Mia",    35, 1, 15) != -1) n++;
    if (addPatientRecord("Baby Ayaan",    4, 3, 25) != -1) n++;
    if (addPatientRecord("Salma Begum",  72, 2, 20) != -1) n++;
    if (addPatientRecord("Tanvir Hasan", 19, 1, 10) != -1) n++;
    color(10);
    printf("\n  Loaded %d sample patients.\n", n);
    color(7);
}

void printMenu(void) {
    color(15);
    printf("\n========================================================\n");
    printf("           HOSPITAL EMERGENCY QUEUE MANAGER\n");
    printf("========================================================\n");
    color(7);
    printf("  Waiting: ");
    color(hSize > 0 ? 14 : 10);
    printf("%d", hSize);
    color(7);
    printf("  |  Treated: %d  |  Tick: %d  |  Free Rooms: %d/4\n",
           treatedCnt, tick, freeRoomsCount());
    printf("--------------------------------------------------------\n");
    printf("  1.  Admit New Patient\n");
    printf("  2.  Treat Next Critical Patient\n");
    printf("  3.  View Waiting Queue\n");
    printf("  4.  Search Patient by ID\n");
    printf("  5.  Escalate Patient Condition\n");
    printf("  6.  View Heap Structure\n");
    printf("  7.  Advance Time\n");
    printf("  8.  Hospital Map & Routes\n");
    printf("  9.  Optimal Shift Scheduler\n");
    printf("  10. Load Sample Patients\n");
    printf("  0.  Exit\n");
    printf("========================================================\n");
    printf("  Enter Choice (0-10): ");
}

int main(void) {
    int ch;
    while (1) {
        system("cls");
        printMenu();
        ch = getInt(0, 10);
        if (ch == 0) break;

        system("cls");
        if      (ch == 1)  admitPatient();
        else if (ch == 2)  treatNext();
        else if (ch == 3)  viewQueue();
        else if (ch == 4)  searchPatient();
        else if (ch == 5)  escalatePatient();
        else if (ch == 6)  showHeapTree();
        else if (ch == 7)  advanceTime();
        else if (ch == 8)  hospitalMap();
        else if (ch == 9)  optimalSchedule();
        else if (ch == 10) loadSample();
        pauseScreen();
    }
    return 0;
}

