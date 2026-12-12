/*
 * uniride.h - code shared by admin.c, manager.c and student.c
 *
 * All information lives in text files in the same folder:
 *   config.txt    passwords + simulation settings
 *   stops.txt     stop names
 *   roads.txt     roads between stops (km)
 *   buses.txt     buses (also says if a bus is running and when its trip started)
 *   requests.txt  seat requests
 *
 * Every program re-reads the files before each action and writes back only
 * what it changed, so 3 terminals can work at the same time.
 *
 * Algorithms: Graph + Dijkstra, Merge Sort, Binary Search, Queue (FIFO).
 * Bus location is a SIMULATION calculated from the clock (no GPS).
 */
#ifndef UNIRIDE_H
#define UNIRIDE_H

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#define SLEEP_1S() Sleep(1000)
#else
#include <unistd.h>
#define SLEEP_1S() sleep(1)
#endif

#define MAX_STOPS  20
#define MAX_BUSES  20
#define MAX_REQ    300
#define INF        1000000

#define REQ_PENDING  0
#define REQ_APPROVED 1
#define REQ_REJECTED 2

/* ================= data ================= */

typedef struct {
    int  id;
    char name[20];
    int  seats;
    int  booked;
    int  onRoute;      /* 1 = assigned to the route                 */
    int  parkedStop;   /* where it is parked when not running       */
    long startTime;    /* 0 = not running, else real time trip began */
} Bus;

typedef struct {
    int student;
    int bus;
    int stop;
    int seat;          /* 0 = none yet */
    int status;
} Request;

char    adminPass[40]   = "admin123";
char    managerPass[40] = "1234";
double  speedKmh        = 30.0;   /* bus speed                          */
double  waitMin         = 1.0;    /* minutes a bus waits at each stop   */
double  simMinPerSec    = 1.0;    /* 1 real second = this many minutes  */

char    stopName[MAX_STOPS][30];
int     stopCount = 0;
int     graph[MAX_STOPS][MAX_STOPS];

Bus     buses[MAX_BUSES];
int     busCount = 0;
Request reqs[MAX_REQ];
int     reqCount = 0;
int     queue[MAX_REQ];            /* FIFO queue of pending request numbers */
int     qFront = 0, qRear = 0;

/* ================= small UI helpers ================= */

void banner(const char *title) {
    printf("\n+----------------------------------------+\n");
    printf("|  UniRide  |  %-24s|\n", title);
    printf("+----------------------------------------+\n");
}

void menuItem(int n, const char *text) { printf("  [%d] %s\n", n, text); }

void tableLine(void) { printf("  ------------------------------------------------\n"); }

void say(const char *text) { printf("  > %s\n", text); }

void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int readInt(const char *prompt) {
    char text[100];
    int v;
    while (1) {
        printf("%s", prompt);
        if (!fgets(text, sizeof text, stdin)) { printf("\n"); exit(0); }
        if (sscanf(text, "%d", &v) == 1) return v;
        say("Please type a number.");
    }
}

void readText(const char *prompt, char *out, int size) {
    char text[100];
    printf("%s", prompt);
    if (!fgets(text, sizeof text, stdin)) { printf("\n"); exit(0); }
    text[strcspn(text, "\r\n")] = '\0';
    strncpy(out, text, size - 1);
    out[size - 1] = '\0';
}

/* ================= files: load / save ================= */

void loadConfig(void) {
    char key[40], val[40];
    FILE *f = fopen("config.txt", "r");
    if (!f) return;
    while (fscanf(f, "%39s %39s", key, val) == 2) {
        if (strcmp(key, "admin_password") == 0) strcpy(adminPass, val);
        else if (strcmp(key, "manager_password") == 0) strcpy(managerPass, val);
        else if (strcmp(key, "speed_kmh") == 0) speedKmh = atof(val);
        else if (strcmp(key, "stop_wait_min") == 0) waitMin = atof(val);
        else if (strcmp(key, "sim_min_per_sec") == 0) simMinPerSec = atof(val);
    }
    fclose(f);
    if (speedKmh <= 0) speedKmh = 30.0;
    if (waitMin < 0) waitMin = 1.0;
    if (simMinPerSec <= 0) simMinPerSec = 1.0;
}

void loadStops(void) {
    char text[100];
    int i;
    FILE *f = fopen("stops.txt", "r");
    stopCount = 0;
    if (!f) return;
    if (fgets(text, sizeof text, f) && sscanf(text, "%d", &stopCount) == 1) {
        if (stopCount > MAX_STOPS) stopCount = MAX_STOPS;
        if (stopCount < 0) stopCount = 0;
        for (i = 0; i < stopCount; i++) {
            if (!fgets(text, sizeof text, f)) { stopCount = i; break; }
            text[strcspn(text, "\r\n")] = '\0';
            strncpy(stopName[i], text, 29);
            stopName[i][29] = '\0';
        }
    } else {
        stopCount = 0;
    }
    fclose(f);
}

void saveStops(void) {
    int i;
    FILE *f = fopen("stops.txt", "w");
    if (!f) return;
    fprintf(f, "%d\n", stopCount);
    for (i = 0; i < stopCount; i++) fprintf(f, "%s\n", stopName[i]);
    fclose(f);
}

void loadRoads(void) {
    int n, i, u, v, km;
    FILE *f = fopen("roads.txt", "r");
    memset(graph, 0, sizeof graph);
    if (!f) return;
    if (fscanf(f, "%d", &n) == 1) {
        for (i = 0; i < n; i++) {
            if (fscanf(f, "%d %d %d", &u, &v, &km) != 3) break;
            if (u >= 0 && u < stopCount && v >= 0 && v < stopCount && u != v && km > 0) {
                graph[u][v] = km;
                graph[v][u] = km;
            }
        }
    }
    fclose(f);
}

void saveRoads(void) {
    int i, j, n = 0;
    FILE *f = fopen("roads.txt", "w");
    if (!f) return;
    for (i = 0; i < stopCount; i++)
        for (j = i + 1; j < stopCount; j++)
            if (graph[i][j] > 0) n++;
    fprintf(f, "%d\n", n);
    for (i = 0; i < stopCount; i++)
        for (j = i + 1; j < stopCount; j++)
            if (graph[i][j] > 0) fprintf(f, "%d %d %d\n", i, j, graph[i][j]);
    fclose(f);
}

void loadBuses(void) {
    int i, j;
    FILE *f = fopen("buses.txt", "r");
    busCount = 0;
    if (!f) return;
    if (fscanf(f, "%d", &busCount) != 1) busCount = 0;
    if (busCount > MAX_BUSES) busCount = MAX_BUSES;
    if (busCount < 0) busCount = 0;
    for (i = 0; i < busCount; i++) {
        if (fscanf(f, "%d %19s %d %d %d %d %ld", &buses[i].id, buses[i].name, &buses[i].seats,
                   &buses[i].booked, &buses[i].onRoute, &buses[i].parkedStop,
                   &buses[i].startTime) != 7) { busCount = i; break; }
        if (buses[i].parkedStop < 0 || buses[i].parkedStop >= stopCount) buses[i].parkedStop = 0;
    }
    fclose(f);
    /* keep buses[] sorted by id so Binary Search works (even if the file was edited by hand) */
    for (i = 1; i < busCount; i++) {
        Bus key = buses[i];
        for (j = i - 1; j >= 0 && buses[j].id > key.id; j--) buses[j + 1] = buses[j];
        buses[j + 1] = key;
    }
}

void saveBuses(void) {
    int i;
    FILE *f = fopen("buses.txt", "w");
    if (!f) return;
    fprintf(f, "%d\n", busCount);
    for (i = 0; i < busCount; i++)
        fprintf(f, "%d %s %d %d %d %d %ld\n", buses[i].id, buses[i].name, buses[i].seats,
                buses[i].booked, buses[i].onRoute, buses[i].parkedStop, buses[i].startTime);
    fclose(f);
}

void rebuildQueue(void) {
    int i;
    qFront = qRear = 0;
    for (i = 0; i < reqCount; i++)
        if (reqs[i].status == REQ_PENDING) queue[qRear++] = i;      /* file order = arrival order */
}

void loadRequests(void) {
    int i;
    FILE *f = fopen("requests.txt", "r");
    reqCount = 0;
    if (f) {
        if (fscanf(f, "%d", &reqCount) != 1) reqCount = 0;
        if (reqCount > MAX_REQ) reqCount = MAX_REQ;
        if (reqCount < 0) reqCount = 0;
        for (i = 0; i < reqCount; i++) {
            if (fscanf(f, "%d %d %d %d %d", &reqs[i].student, &reqs[i].bus, &reqs[i].stop,
                       &reqs[i].seat, &reqs[i].status) != 5) { reqCount = i; break; }
        }
        fclose(f);
    }
    rebuildQueue();
}

void saveRequests(void) {
    int i;
    FILE *f = fopen("requests.txt", "w");
    if (!f) return;
    fprintf(f, "%d\n", reqCount);
    for (i = 0; i < reqCount; i++)
        fprintf(f, "%d %d %d %d %d\n", reqs[i].student, reqs[i].bus, reqs[i].stop,
                reqs[i].seat, reqs[i].status);
    fclose(f);
}

/* ================= Dijkstra ================= */

void dijkstra(int src, int dist[], int parent[]) {
    int done[MAX_STOPS] = {0};
    int i, count, u, v;
    for (i = 0; i < stopCount; i++) { dist[i] = INF; parent[i] = -1; }
    dist[src] = 0;
    for (count = 0; count < stopCount; count++) {
        u = -1;
        for (i = 0; i < stopCount; i++)
            if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1) break;
        done[u] = 1;
        for (v = 0; v < stopCount; v++)
            if (graph[u][v] > 0 && dist[u] + graph[u][v] < dist[v]) {
                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
            }
    }
}

void printPath(int parent[], int v) {
    if (parent[v] == -1) { printf("%s", stopName[v]); return; }
    printPath(parent, parent[v]);
    printf(" -> %s", stopName[v]);
}

/* ================= bus movement simulation ================= */
/* The bus goes 0,1,2,..,last,..,2,1 and repeats. Each leg's km comes from Dijkstra.
   We never store where the bus is: only when its trip started. */

int    legs = 0;
int    routeOk = 0;                /* 1 = at least 2 stops and every leg has a road */
int    seq[2 * MAX_STOPS];
double legKm[2 * MAX_STOPS], legMin[2 * MAX_STOPS], arriveAt[2 * MAX_STOPS];
double cycleMin = 1.0;

void buildCycle(void) {
    int i, dist[MAX_STOPS], parent[MAX_STOPS];
    double clock = 0;
    routeOk = 0;
    legs = 0;
    cycleMin = 1.0;
    if (stopCount < 2) return;
    legs = 2 * (stopCount - 1);
    routeOk = 1;
    for (i = 0; i < legs; i++)
        seq[i] = (i < stopCount) ? i : 2 * (stopCount - 1) - i;
    for (i = 0; i < legs; i++) {
        int a = seq[i], b = seq[(i + 1) % legs];
        dijkstra(a, dist, parent);
        if (dist[b] >= INF) { routeOk = 0; legKm[i] = 1; }
        else legKm[i] = dist[b];
        legMin[i] = legKm[i] / speedKmh * 60.0;
        arriveAt[i] = clock;
        clock += waitMin + legMin[i];
    }
    cycleMin = clock;
}

/* load everything from the files (call this before every action) */
void loadAll(void) {
    loadConfig();
    loadStops();
    loadRoads();
    loadBuses();
    loadRequests();
    buildCycle();
}

int isRunning(const Bus *b) { return b->startTime != 0 && routeOk; }

int runningCount(void) {
    int i, n = 0;
    for (i = 0; i < busCount; i++) if (isRunning(&buses[i])) n++;
    return n;
}

int anyTripStarted(void) {
    int i;
    for (i = 0; i < busCount; i++) if (buses[i].startTime != 0) return 1;
    return 0;
}

double minutesRunning(const Bus *b) {
    double s = difftime(time(NULL), (time_t)b->startTime);
    if (s < 0) s = 0;
    return s * simMinPerSec;
}

double insideCycle(double m) {
    return m - cycleMin * (long)(m / cycleMin);
}

/* atStop >= 0: waiting at that stop. else: km after 'from', going to 'to'. dir: +1 out, -1 back */
void locate(const Bus *b, int *atStop, int *from, int *to, double *km, int *dir) {
    double t = insideCycle(minutesRunning(b));
    int i;
    for (i = 0; i < legs; i++) {
        *from = seq[i];
        *to = seq[(i + 1) % legs];
        *dir = (i < stopCount - 1) ? 1 : -1;
        if (t < waitMin) { *atStop = seq[i]; *km = 0; return; }
        t -= waitMin;
        if (t < legMin[i]) { *atStop = -1; *km = t / 60.0 * speedKmh; return; }
        t -= legMin[i];
    }
    *atStop = seq[0]; *from = seq[0]; *to = seq[1]; *km = 0; *dir = 1;
}

void describe(const Bus *b, char *out, int size) {
    int at, from, to, dir;
    double km;
    if (!isRunning(b)) {
        snprintf(out, size, "Parked at %s", stopCount > 0 ? stopName[b->parkedStop] : "-");
        return;
    }
    locate(b, &at, &from, &to, &km, &dir);
    if (at >= 0) snprintf(out, size, "At %s (waiting)", stopName[at]);
    else snprintf(out, size, "%.1f km after %s, to %s", km, stopName[from], stopName[to]);
}

/* minutes until the bus is at 'stop' (-1 if not running) */
double etaMinutes(const Bus *b, int stop) {
    double t, best = -1, w;
    int i;
    if (!isRunning(b)) return -1;
    t = insideCycle(minutesRunning(b));
    for (i = 0; i < legs; i++) {
        if (seq[i] != stop) continue;
        if (t >= arriveAt[i] && t < arriveAt[i] + waitMin) w = 0;
        else {
            w = arriveAt[i] - t;
            if (w < 0) w += cycleMin;
        }
        if (best < 0 || w < best) best = w;
    }
    return best;
}

void startTrip(Bus *b) {
    b->startTime = (long)time(NULL);
}

void stopTrip(Bus *b) {
    int at, from, to, dir;
    double km;
    if (isRunning(b)) {
        locate(b, &at, &from, &to, &km, &dir);
        b->parkedStop = (at >= 0) ? at : from;
    }
    b->startTime = 0;
}

/* text map of the route with all running buses */
void showMap(void) {
    int s, i;
    if (stopCount == 0) { say("No stops yet."); return; }
    for (s = 0; s < stopCount; s++) {
        int shown = 0;
        printf("  (o) %s", stopName[s]);
        for (i = 0; i < busCount; i++) {
            int at, from, to, dir;
            double km;
            if (!isRunning(&buses[i])) continue;
            locate(&buses[i], &at, &from, &to, &km, &dir);
            if (at == s) printf("   <- %s waiting", buses[i].name);
        }
        printf("\n");
        if (s == stopCount - 1) break;
        for (i = 0; i < busCount; i++) {
            int at, from, to, dir, low;
            double km;
            if (!isRunning(&buses[i])) continue;
            locate(&buses[i], &at, &from, &to, &km, &dir);
            if (at >= 0) continue;
            low = (from < to) ? from : to;
            if (low == s) {
                printf("   |   %s %s (%.1f km after %s)\n", dir > 0 ? "v" : "^",
                       buses[i].name, km, stopName[from]);
                shown = 1;
            }
        }
        if (!shown) printf("   |\n");
    }
    if (runningCount() == 0) printf("\n  No bus is running right now.\n");
    else printf("\n  v = going out, ^ = coming back\n");
}

/* live view: redraw every second, re-reading the files so other terminals' changes show up */
void liveMap(void) {
    int sec = readInt("  Watch for how many seconds (1-120): ");
    int s;
    if (sec < 1) sec = 1;
    if (sec > 120) sec = 120;
    for (s = 0; s < sec; s++) {
        loadAll();
        clearScreen();
        banner("LIVE BUS MAP");
        printf("  refresh %d/%d     (1 second = %g simulated minute)\n\n", s + 1, sec, simMinPerSec);
        showMap();
        fflush(stdout);
        SLEEP_1S();
    }
}

/* ================= buses: Merge Sort + Binary Search ================= */

int freeSeats(const Bus *b) { return b->seats - b->booked; }

void merge(Bus a[], int l, int m, int r) {
    Bus L[MAX_BUSES], R[MAX_BUSES];
    int nl = m - l + 1, nr = r - m, i, j, k;
    for (i = 0; i < nl; i++) L[i] = a[l + i];
    for (j = 0; j < nr; j++) R[j] = a[m + 1 + j];
    i = 0; j = 0; k = l;
    while (i < nl && j < nr) {
        if (freeSeats(&L[i]) >= freeSeats(&R[j])) a[k++] = L[i++];   /* most free seats first */
        else a[k++] = R[j++];
    }
    while (i < nl) a[k++] = L[i++];
    while (j < nr) a[k++] = R[j++];
}

void mergeSort(Bus a[], int l, int r) {
    int m;
    if (l >= r) return;
    m = l + (r - l) / 2;
    mergeSort(a, l, m);
    mergeSort(a, m + 1, r);
    merge(a, l, m, r);
}

int findBus(int id) {
    int low = 0, high = busCount - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (buses[mid].id == id) return mid;
        if (buses[mid].id < id) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

/* buses on the route, most free seats first. returns how many */
int showRouteBuses(void) {
    Bus tmp[MAX_BUSES];
    int n = 0, i;
    char where[100];
    for (i = 0; i < busCount; i++)
        if (buses[i].onRoute) tmp[n++] = buses[i];
    if (n == 0) { say("No buses are on the route yet."); return 0; }
    mergeSort(tmp, 0, n - 1);
    printf("  %-3s %-10s %-5s %s\n", "ID", "Bus", "Free", "Location");
    tableLine();
    for (i = 0; i < n; i++) {
        describe(&tmp[i], where, sizeof where);
        printf("  %-3d %-10s %-5d %s\n", tmp[i].id, tmp[i].name, freeSeats(&tmp[i]), where);
    }
    return n;
}
#endif
