/*
 * Railway Reservation and Waiting List System
 * Course : Ability Enhancement Course - Project Management using Git (25BCSL307A)
 * Author : Amshu J Naik (USN: 1AM25AI015)
 * Dept.  : Artificial Intelligence & Machine Learning, AMC Engineering College
 *
 * Implements a single-train reservation model combining:
 *   - Fixed array of CoachSeat structures (TOTAL_COACH_SEATS = 12)
 *   - Encapsulated FIFO WaitQueue using a singly linked list (MAX_WAITLIST = 50)
 *   - Safe line-based input validation, PNR/ID search, berth mapping,
 *     confirmed cancellation with automatic FIFO promotion, and waitlist removal.
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOTAL_COACH_SEATS 12
#define MAX_WAITLIST      50
#define NAME_MAX_LEN      48
#define STATION_MAX_LEN   32
#define PNR_START         260001
#define INPUT_BUF_LEN     128

typedef struct {
    int passengerId;
    int pnr;
    int age;
    char fullName[NAME_MAX_LEN];
    char source[STATION_MAX_LEN];
    char destination[STATION_MAX_LEN];
} Passenger;

typedef struct {
    int seatNumber;
    const char *berthType;
    int isBooked;
    Passenger occupant;
} CoachSeat;

typedef struct QueueNode {
    Passenger data;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *head;
    QueueNode *tail;
    int size;
} WaitQueue;

typedef struct {
    CoachSeat seats[TOTAL_COACH_SEATS];
    WaitQueue waitlist;
    int nextPnr;
} ReservationState;

/* ---------- Utility & Input Helpers ---------- */

static const char *getBerthLabel(int seatNo) {
    switch (seatNo % 3) {
        case 1:  return "Lower";
        case 2:  return "Middle";
        default: return "Upper";
    }
}

static void trimNewline(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

static int readLine(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard remaining characters on oversized line */
        }
    }
    trimNewline(buffer);
    return 1;
}

static int readNonEmptyText(const char *prompt, char *out, size_t outSize) {
    char buf[INPUT_BUF_LEN];
    while (1) {
        if (!readLine(prompt, buf, sizeof(buf))) {
            return 0;
        }
        char *start = buf;
        while (*start != '\0' && isspace((unsigned char)*start)) {
            start++;
        }
        if (*start != '\0') {
            strncpy(out, start, outSize - 1);
            out[outSize - 1] = '\0';
            return 1;
        }
        printf("  Input cannot be empty. Please try again.\n");
    }
}

static int readIntInRange(const char *prompt, int minVal, int maxVal, int *out) {
    char buf[INPUT_BUF_LEN];
    while (1) {
        char *endPtr = NULL;
        long val;

        if (!readLine(prompt, buf, sizeof(buf))) {
            return 0;
        }
        errno = 0;
        val = strtol(buf, &endPtr, 10);
        while (endPtr != NULL && isspace((unsigned char)*endPtr)) {
            endPtr++;
        }
        if (buf[0] != '\0' && errno == 0 && endPtr != NULL && *endPtr == '\0'
            && val >= minVal && val <= maxVal) {
            *out = (int)val;
            return 1;
        }
        printf("  Invalid number. Enter an integer between %d and %d.\n", minVal, maxVal);
    }
}

/* ---------- Core Initialization & Cleanup ---------- */

static void initSystem(ReservationState *sys) {
    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        sys->seats[i].seatNumber = i + 1;
        sys->seats[i].berthType = getBerthLabel(i + 1);
        sys->seats[i].isBooked = 0;
    }
    sys->waitlist.head = NULL;
    sys->waitlist.tail = NULL;
    sys->waitlist.size = 0;
    sys->nextPnr = PNR_START;
}

static int enqueueWaitlist(WaitQueue *q, Passenger p) {
    if (q->size >= MAX_WAITLIST) {
        return 0;
    }
    QueueNode *node = (QueueNode *)malloc(sizeof(QueueNode));
    if (node == NULL) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        return 0;
    }
    node->data = p;
    node->next = NULL;

    if (q->tail == NULL) {
        q->head = q->tail = node;
    } else {
        q->tail->next = node;
        q->tail = node;
    }
    q->size++;
    return 1;
}

static int dequeueWaitlist(WaitQueue *q, Passenger *out) {
    if (q->head == NULL) {
        return 0;
    }
    QueueNode *temp = q->head;
    *out = temp->data;
    q->head = q->head->next;
    if (q->head == NULL) {
        q->tail = NULL;
    }
    free(temp);
    q->size--;
    return 1;
}

static int removeFromWaitlistById(WaitQueue *q, int passengerId, Passenger *removed) {
    QueueNode *curr = q->head;
    QueueNode *prev = NULL;

    while (curr != NULL) {
        if (curr->data.passengerId == passengerId) {
            if (prev == NULL) {
                q->head = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == q->tail) {
                q->tail = prev;
            }
            *removed = curr->data;
            free(curr);
            q->size--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

static void freeWaitlist(WaitQueue *q) {
    Passenger temp;
    while (dequeueWaitlist(q, &temp)) {
        /* Release all dynamically allocated waiting-list nodes */
    }
}

/* ---------- Lookup Helpers ---------- */

static int findFirstVacantIndex(const ReservationState *sys) {
    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        if (!sys->seats[i].isBooked) {
            return i;
        }
    }
    return -1;
}

static int isPassengerIdRegistered(const ReservationState *sys, int id) {
    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        if (sys->seats[i].isBooked && sys->seats[i].occupant.passengerId == id) {
            return 1;
        }
    }
    for (const QueueNode *node = sys->waitlist.head; node != NULL; node = node->next) {
        if (node->data.passengerId == id) {
            return 1;
        }
    }
    return 0;
}

/* ---------- Reservation Operations ---------- */

static void bookTicket(ReservationState *sys) {
    Passenger p;
    printf("\n--- BOOK TICKET ---\n");
    if (!readIntInRange("Enter Passenger ID (1-99999): ", 1, 99999, &p.passengerId)) {
        return;
    }
    if (isPassengerIdRegistered(sys, p.passengerId)) {
        printf("  Rejected: Passenger ID %d is already registered.\n", p.passengerId);
        return;
    }
    if (!readNonEmptyText("Enter full name       : ", p.fullName, sizeof(p.fullName))) {
        return;
    }
    if (!readIntInRange("Enter age (1-120)     : ", 1, 120, &p.age)) {
        return;
    }
    if (!readNonEmptyText("Enter source station  : ", p.source, sizeof(p.source))) {
        return;
    }
    if (!readNonEmptyText("Enter destination     : ", p.destination, sizeof(p.destination))) {
        return;
    }

    p.pnr = sys->nextPnr++;
    int seatIdx = findFirstVacantIndex(sys);

    if (seatIdx != -1) {
        sys->seats[seatIdx].isBooked = 1;
        sys->seats[seatIdx].occupant = p;
        printf("\n  [CONFIRMED] PNR: %d | Seat: %d (%s Berth) | Passenger: %s\n",
               p.pnr, sys->seats[seatIdx].seatNumber,
               sys->seats[seatIdx].berthType, p.fullName);
    } else if (enqueueWaitlist(&sys->waitlist, p)) {
        printf("\n  [WAITLISTED] All %d seats occupied.\n", TOTAL_COACH_SEATS);
        printf("  PNR: %d | Waiting-List Position: WL-%d\n", p.pnr, sys->waitlist.size);
    } else {
        sys->nextPnr--;
        printf("\n  [FULL] No seats available and waiting list reached limit (%d).\n",
               MAX_WAITLIST);
    }
}

static void cancelConfirmedTicket(ReservationState *sys) {
    int id;
    printf("\n--- CANCEL CONFIRMED TICKET ---\n");
    if (!readIntInRange("Enter Passenger ID to cancel: ", 1, 99999, &id)) {
        return;
    }

    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        if (sys->seats[i].isBooked && sys->seats[i].occupant.passengerId == id) {
            int cancelledPnr = sys->seats[i].occupant.pnr;
            sys->seats[i].isBooked = 0;
            printf("  Cancelled confirmed booking PNR %d (Seat %d - %s Berth).\n",
                   cancelledPnr, sys->seats[i].seatNumber, sys->seats[i].berthType);

            Passenger promoted;
            if (dequeueWaitlist(&sys->waitlist, &promoted)) {
                sys->seats[i].isBooked = 1;
                sys->seats[i].occupant = promoted;
                printf("  [AUTO-PROMOTED] %s (ID: %d, PNR: %d) -> Seat %d (%s Berth)\n",
                       promoted.fullName, promoted.passengerId, promoted.pnr,
                       sys->seats[i].seatNumber, sys->seats[i].berthType);
            } else {
                printf("  Seat %d (%s Berth) is now vacant.\n",
                       sys->seats[i].seatNumber, sys->seats[i].berthType);
            }
            return;
        }
    }
    printf("  Not found: No confirmed ticket for Passenger ID %d.\n", id);
}

static void cancelWaitingEntry(ReservationState *sys) {
    int id;
    Passenger removed;
    printf("\n--- CANCEL WAITING-LIST ENTRY ---\n");
    if (!readIntInRange("Enter Passenger ID to remove from waitlist: ", 1, 99999, &id)) {
        return;
    }
    if (removeFromWaitlistById(&sys->waitlist, id, &removed)) {
        printf("  Removed %s (ID: %d, PNR: %d) from waiting list. Current WL size: %d\n",
               removed.fullName, removed.passengerId, removed.pnr, sys->waitlist.size);
    } else {
        printf("  Not found: Passenger ID %d is not in the waiting list.\n", id);
    }
}

static void searchBooking(const ReservationState *sys) {
    int query;
    printf("\n--- SEARCH BY PASSENGER ID OR PNR ---\n");
    if (!readIntInRange("Enter Passenger ID or PNR: ", 1, INT_MAX, &query)) {
        return;
    }

    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        if (sys->seats[i].isBooked &&
            (sys->seats[i].occupant.passengerId == query ||
             sys->seats[i].occupant.pnr == query)) {
            const Passenger *p = &sys->seats[i].occupant;
            printf("  [CONFIRMED] Seat %d (%s) | PNR: %d | ID: %d | %s (%d yrs) | %s -> %s\n",
                   sys->seats[i].seatNumber, sys->seats[i].berthType,
                   p->pnr, p->passengerId, p->fullName, p->age, p->source, p->destination);
            return;
        }
    }

    int pos = 1;
    for (const QueueNode *node = sys->waitlist.head; node != NULL; node = node->next, pos++) {
        if (node->data.passengerId == query || node->data.pnr == query) {
            const Passenger *p = &node->data;
            printf("  [WAITLISTED] Position: WL-%d | PNR: %d | ID: %d | %s (%d yrs) | %s -> %s\n",
                   pos, p->pnr, p->passengerId, p->fullName, p->age,
                   p->source, p->destination);
            return;
        }
    }

    printf("  No booking found matching %d.\n", query);
}

static void displayStatus(const ReservationState *sys) {
    int bookedCount = 0;
    printf("\n================ RESERVATION STATUS ================\n");

    printf("\n--- CONFIRMED PASSENGERS ---\n");
    for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
        if (sys->seats[i].isBooked) {
            const Passenger *p = &sys->seats[i].occupant;
            printf("  Seat %2d (%-6s) | PNR: %d | ID: %d | %s (%d) | %s -> %s\n",
                   sys->seats[i].seatNumber, sys->seats[i].berthType,
                   p->pnr, p->passengerId, p->fullName, p->age,
                   p->source, p->destination);
            bookedCount++;
        }
    }
    if (bookedCount == 0) {
        printf("  No confirmed passengers.\n");
    }

    printf("\n--- VACANT SEATS ---\n  ");
    int vacantCount = TOTAL_COACH_SEATS - bookedCount;
    if (vacantCount == 0) {
        printf("None (coach full)");
    } else {
        for (int i = 0; i < TOTAL_COACH_SEATS; i++) {
            if (!sys->seats[i].isBooked) {
                printf("%d(%c) ", sys->seats[i].seatNumber, sys->seats[i].berthType[0]);
            }
        }
    }
    printf("\n  Occupancy: %d/%d seats (%.1f%%) | Vacant: %d\n",
           bookedCount, TOTAL_COACH_SEATS,
           (bookedCount * 100.0) / TOTAL_COACH_SEATS, vacantCount);

    printf("\n--- WAITING LIST (FIFO) ---\n");
    if (sys->waitlist.head == NULL) {
        printf("  Waiting list is empty.\n");
    } else {
        int pos = 1;
        for (const QueueNode *node = sys->waitlist.head; node != NULL; node = node->next, pos++) {
            const Passenger *p = &node->data;
            printf("  WL-%d | PNR: %d | ID: %d | %s (%d) | %s -> %s\n",
                   pos, p->pnr, p->passengerId, p->fullName, p->age,
                   p->source, p->destination);
        }
    }
    printf("====================================================\n");
}

/* ---------- Entry Point ---------- */

int main(void) {
    ReservationState sys;
    int choice;

    initSystem(&sys);
    printf("====================================================\n");
    printf("   RAILWAY RESERVATION & WAITING LIST SYSTEM\n");
    printf("   Train Capacity: %d Seats | Waitlist Limit: %d\n",
           TOTAL_COACH_SEATS, MAX_WAITLIST);
    printf("====================================================\n");

    do {
        printf("\nMenu:\n");
        printf("  1. Book ticket\n");
        printf("  2. Cancel confirmed ticket\n");
        printf("  3. Cancel waiting-list entry\n");
        printf("  4. Search booking (ID / PNR)\n");
        printf("  5. View reservation status\n");
        printf("  6. Exit\n");

        if (!readIntInRange("Select option (1-6): ", 1, 6, &choice)) {
            break;
        }

        switch (choice) {
            case 1: bookTicket(&sys); break;
            case 2: cancelConfirmedTicket(&sys); break;
            case 3: cancelWaitingEntry(&sys); break;
            case 4: searchBooking(&sys); break;
            case 5: displayStatus(&sys); break;
            case 6:
                printf("\nReleasing waiting-list memory and exiting...\n");
                break;
        }
    } while (choice != 6);

    freeWaitlist(&sys.waitlist);
    printf("Thank you for using the Railway Reservation System.\n");
    return 0;
}
