/* manager.c - Bus Manager terminal.  Compile: gcc manager.c -o manager */
#include "uniride.h"

int nextFreeSeat(int busId, int seats) {
    int s, i;
    for (s = 1; s <= seats; s++) {
        int used = 0;
        for (i = 0; i < reqCount; i++)
            if (reqs[i].bus == busId && reqs[i].status == REQ_APPROVED && reqs[i].seat == s) used = 1;
        if (!used) return s;
    }
    return 0;
}

void handleRequests(void) {
    while (1) {
        Request *r;
        int bi, c, which;
        loadAll();                                   /* new requests may have arrived */
        if (qFront == qRear) { say("No pending requests."); return; }
        which = queue[qFront];                       /* oldest request first (FIFO) */
        r = &reqs[which];
        bi = findBus(r->bus);
        printf("  Student %d wants %s, boarding at %s", r->student,
               bi >= 0 ? buses[bi].name : "?", stopName[r->stop]);
        if (bi >= 0) printf("  (free seats: %d)", freeSeats(&buses[bi]));
        printf("\n");
        menuItem(1, "Approve");
        menuItem(2, "Reject");
        menuItem(0, "Back");
        c = readInt("\n  Choice: ");
        if (c == 0) return;
        if (c != 1 && c != 2) { say("Invalid choice."); continue; }

        loadAll();                                   /* read again right before changing */
        if (qFront == qRear || queue[qFront] != which) { say("The list changed. Looking again."); continue; }
        r = &reqs[which];
        bi = findBus(r->bus);
        if (c == 1 && bi >= 0 && freeSeats(&buses[bi]) > 0) {
            r->status = REQ_APPROVED;
            r->seat = nextFreeSeat(r->bus, buses[bi].seats);
            buses[bi].booked++;
            printf("  > Approved. Seat number %d.\n\n", r->seat);
            saveBuses();
        } else {
            r->status = REQ_REJECTED;
            say("Rejected.\n");
        }
        saveRequests();
    }
}

void tripControl(void) {
    int id, idx, answer;
    if (showRouteBuses() == 0) return;
    id = readInt("\n  Bus ID: ");
    idx = findBus(id);
    if (idx < 0 || !buses[idx].onRoute) { say("That bus is not on the route."); return; }
    if (buses[idx].startTime != 0) {
        answer = readInt("  Bus is running.  [1] Stop trip  [0] Cancel: ");
        if (answer != 1) return;
        loadBuses();                                 /* read again right before changing */
        idx = findBus(id);
        if (idx < 0) return;
        stopTrip(&buses[idx]);
        saveBuses();
        printf("  > Trip stopped. Parked at %s.\n", stopName[buses[idx].parkedStop]);
    } else {
        if (!routeOk) { say("Route is not ready (need 2+ stops and roads between all of them)."); return; }
        answer = readInt("  Bus is parked.  [1] Start trip  [0] Cancel: ");
        if (answer != 1) return;
        loadBuses();
        idx = findBus(id);
        if (idx < 0) return;
        startTrip(&buses[idx]);
        saveBuses();
        printf("  > Trip started from %s.\n", stopName[0]);
    }
}

int main(void) {
    char pass[40];
    loadAll();
    banner("MANAGER LOGIN");
    readText("  Password: ", pass, sizeof pass);
    if (strcmp(pass, managerPass) != 0) { say("Wrong password."); return 1; }

    while (1) {
        int c;
        loadAll();
        banner("BUS MANAGER");
        printf("  Pending requests: %d    Running buses: %d\n\n", qRear - qFront, runningCount());
        menuItem(1, "Handle Seat Requests");
        menuItem(2, "Start / Stop Bus Trip");
        menuItem(3, "Bus List");
        menuItem(4, "Live Bus Map");
        menuItem(0, "Exit");
        c = readInt("\n  Choice: ");
        loadAll();                                   /* files may have changed while we waited */
        printf("\n");
        if (c == 0) break;
        else if (c == 1) handleRequests();
        else if (c == 2) tripControl();
        else if (c == 3) showRouteBuses();
        else if (c == 4) liveMap();
        else say("Invalid choice.");
    }
    return 0;
}
