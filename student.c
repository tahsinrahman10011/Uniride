/* student.c - Student terminal.  Compile: gcc student.c -o student */
#include "uniride.h"

int hasActiveRequest(int student) {
    int i;
    for (i = 0; i < reqCount; i++)
        if (reqs[i].student == student && reqs[i].status != REQ_REJECTED) return 1;
    return 0;
}

void requestBooking(int student) {
    int i, busId, busIdx, stop;
    if (hasActiveRequest(student)) { say("You already have a pending or approved request."); return; }
    if (showRouteBuses() == 0) return;
    busId = readInt("\n  Bus ID: ");
    busIdx = findBus(busId);
    if (busIdx < 0 || !buses[busIdx].onRoute) { say("That bus is not available."); return; }
    if (freeSeats(&buses[busIdx]) <= 0) { say("That bus is full."); return; }
    printf("\n  Where will you board?\n");
    for (i = 0; i < stopCount; i++) printf("    %d. %s\n", i, stopName[i]);
    stop = readInt("  Stop number: ");
    if (stop < 0 || stop >= stopCount) { say("Invalid stop."); return; }

    /* read the files again right before saving, so we never overwrite another terminal's change */
    loadBuses();
    loadRequests();
    busIdx = findBus(busId);
    if (hasActiveRequest(student)) { say("You already have a pending or approved request."); return; }
    if (busIdx < 0 || freeSeats(&buses[busIdx]) <= 0) { say("Sorry, that bus just became full."); return; }
    if (reqCount >= MAX_REQ) { say("Request list is full."); return; }
    reqs[reqCount].student = student;
    reqs[reqCount].bus = busId;
    reqs[reqCount].stop = stop;
    reqs[reqCount].seat = 0;
    reqs[reqCount].status = REQ_PENDING;
    reqCount++;
    saveRequests();
    say("Request sent. The manager will review it.");
}

void showStatus(int student) {
    int i, last = -1, bi;
    char where[100];
    double eta;
    for (i = 0; i < reqCount; i++)
        if (reqs[i].student == student) last = i;
    if (last < 0) { say("You have no booking request yet."); return; }
    bi = findBus(reqs[last].bus);
    printf("  Bus           : %s\n", bi >= 0 ? buses[bi].name : "?");
    printf("  Boarding stop : %s\n", stopName[reqs[last].stop]);
    if (reqs[last].status == REQ_PENDING) printf("  Status        : Pending\n");
    else if (reqs[last].status == REQ_APPROVED) printf("  Status        : Approved, seat %d\n", reqs[last].seat);
    else printf("  Status        : Rejected\n");
    if (bi < 0 || reqs[last].status == REQ_REJECTED) return;
    describe(&buses[bi], where, sizeof where);
    printf("  Bus location  : %s\n", where);
    eta = etaMinutes(&buses[bi], reqs[last].stop);
    if (eta < 0) say("The bus has not started its trip yet.");
    else if (eta == 0) say("The bus is at your stop now!");
    else if (eta < 1) say("Arrives at your stop in less than 1 min.");
    else printf("  > Arrives at your stop in about %.0f min.\n", eta);
}

int main(void) {
    int student;
    loadAll();
    banner("STUDENT LOGIN");
    student = readInt("  Your student ID: ");

    while (1) {
        int c;
        loadAll();                                   /* show the latest data */
        banner("STUDENT PANEL");
        printf("  Student ID: %d\n\n", student);
        menuItem(1, "Search Buses and Seats");
        menuItem(2, "Request Booking");
        menuItem(3, "My Status and Bus Location");
        menuItem(4, "Live Bus Map");
        menuItem(0, "Exit");
        c = readInt("\n  Choice: ");
        loadAll();                                   /* files may have changed while we waited */
        printf("\n");
        if (c == 0) break;
        else if (c == 1) showRouteBuses();
        else if (c == 2) requestBooking(student);
        else if (c == 3) showStatus(student);
        else if (c == 4) liveMap();
        else say("Invalid choice.");
    }
    return 0;
}
