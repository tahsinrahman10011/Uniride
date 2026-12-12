/* admin.c - Admin terminal.  Compile: gcc admin.c -o admin */
#include "uniride.h"

void viewRoute(void) {
    int dist[MAX_STOPS], parent[MAX_STOPS], i;
    if (stopCount == 0) { say("No stops yet."); return; }
    printf("\n  Route: ");
    for (i = 0; i < stopCount; i++) {
        printf("%s", stopName[i]);
        if (i < stopCount - 1) printf(" -> ");
    }
    printf("\n\n  Shortest road from %s (Dijkstra):\n", stopName[0]);
    tableLine();
    dijkstra(0, dist, parent);
    for (i = 1; i < stopCount; i++) {
        if (dist[i] >= INF) { printf("  %-16s no road\n", stopName[i]); continue; }
        printf("  %-16s %2d km   ", stopName[i], dist[i]);
        printPath(parent, i);
        printf("\n");
    }
}

void listAllBuses(void) {
    int i;
    if (busCount == 0) { say("No buses yet."); return; }
    printf("  %-3s %-10s %-6s %-7s %-9s %s\n", "ID", "Bus", "Seats", "Booked", "On route", "Trip");
    tableLine();
    for (i = 0; i < busCount; i++)
        printf("  %-3d %-10s %-6d %-7d %-9s %s\n", buses[i].id, buses[i].name, buses[i].seats,
               buses[i].booked, buses[i].onRoute ? "Yes" : "No",
               buses[i].startTime ? "running" : "-");
}

void addBus(void) {
    Bus b;
    char *p;
    readText("  Bus name: ", b.name, sizeof b.name);
    if (b.name[0] == '\0') { say("Name cannot be empty."); return; }
    for (p = b.name; *p; p++) if (*p == ' ') *p = '_';
    b.seats = readInt("  Total seats: ");
    if (b.seats <= 0) { say("Seats must be more than 0."); return; }

    loadBuses();      /* other terminals may have changed the buses while we were typing */
    if (busCount >= MAX_BUSES) { say("Bus limit reached."); return; }
    b.id = (busCount > 0) ? buses[busCount - 1].id + 1 : 1;
    b.booked = 0; b.onRoute = 0; b.parkedStop = 0; b.startTime = 0;
    buses[busCount++] = b;
    saveBuses();
    printf("  > Bus added with ID %d.\n", b.id);
}

void assignBus(void) {
    int id, idx;
    listAllBuses();
    if (busCount == 0) return;
    id = readInt("  Bus ID to put on the route: ");

    loadBuses();      /* read again right before changing */
    idx = findBus(id);
    if (idx < 0) say("No bus with that ID.");
    else if (buses[idx].onRoute) say("Already on the route.");
    else { buses[idx].onRoute = 1; saveBuses(); say("Done. The bus is on the route now."); }
}

void addStop(void) {
    char name[30];
    int from = -1, km = 0, i;
    if (anyTripStarted()) { say("Stop all bus trips first (Manager > Start / Stop Trip)."); return; }
    if (stopCount >= MAX_STOPS) { say("Stop limit reached."); return; }
    readText("  New stop name: ", name, sizeof name);
    if (name[0] == '\0') { say("Name cannot be empty."); return; }
    if (stopCount > 0) {
        printf("  Connect it to which stop?\n");
        for (i = 0; i < stopCount; i++) printf("    %d. %s\n", i, stopName[i]);
        from = readInt("  Stop number: ");
        if (from < 0 || from >= stopCount) { say("Invalid stop number."); return; }
        km = readInt("  Distance in km: ");
        if (km <= 0) { say("Distance must be more than 0."); return; }
    }
    strcpy(stopName[stopCount], name);
    if (from >= 0) { graph[stopCount][from] = km; graph[from][stopCount] = km; }
    stopCount++;
    saveStops();
    saveRoads();
    say("Stop added at the end of the route.");
}

void setRoad(void) {
    int u, v, km, i;
    if (anyTripStarted()) { say("Stop all bus trips first (Manager > Start / Stop Trip)."); return; }
    if (stopCount < 2) { say("Add at least 2 stops first."); return; }
    for (i = 0; i < stopCount; i++) printf("    %d. %s\n", i, stopName[i]);
    u = readInt("  From stop number: ");
    v = readInt("  To stop number  : ");
    if (u < 0 || u >= stopCount || v < 0 || v >= stopCount || u == v) { say("Invalid stops."); return; }
    km = readInt("  Distance in km (0 = remove road): ");
    if (km < 0) { say("Distance cannot be negative."); return; }
    graph[u][v] = km;
    graph[v][u] = km;
    saveRoads();
    say("Road saved.");
}

int main(void) {
    char pass[40];
    loadAll();
    banner("ADMIN LOGIN");
    readText("  Password: ", pass, sizeof pass);
    if (strcmp(pass, adminPass) != 0) { say("Wrong password."); return 1; }

    while (1) {
        int c;
        loadAll();                                   /* show the latest data */
        banner("ADMIN PANEL");
        printf("  Stops: %d    Buses: %d    Running: %d\n\n", stopCount, busCount, runningCount());
        menuItem(1, "View Route");
        menuItem(2, "List Buses");
        menuItem(3, "Add Bus");
        menuItem(4, "Assign Bus to Route");
        menuItem(5, "Add Stop");
        menuItem(6, "Add / Change / Remove Road");
        menuItem(0, "Exit");
        c = readInt("\n  Choice: ");
        loadAll();                                   /* files may have changed while we waited */
        printf("\n");
        if (c == 0) break;
        else if (c == 1) viewRoute();
        else if (c == 2) listAllBuses();
        else if (c == 3) addBus();
        else if (c == 4) assignBus();
        else if (c == 5) addStop();
        else if (c == 6) setRoad();
        else say("Invalid choice.");
    }
    return 0;
}
