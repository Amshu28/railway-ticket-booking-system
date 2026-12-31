# Railway Reservation and Waiting List System (25BCSL307A)

A console-based C implementation of a single-coach Railway Reservation and Waiting List System submitted for **Ability Enhancement Course – Project Management using Git (25BCSL307A)** at **AMC Engineering College, Bengaluru**.

**Author:** Amshu J Naik (`1AM25AI015`)  
**Department:** Artificial Intelligence & Machine Learning  
**Academic Year:** 2026–2027

## Key Features

- **Fixed Coach Capacity (`TOTAL_COACH_SEATS = 12`)** with automatic berth classification (`Lower`, `Middle`, `Upper`).
- **Unique PNR Generation (`PNR_START = 260001`)** and duplicate Passenger ID checks across confirmed seats and the waiting list.
- **Encapsulated FIFO Waiting List (`MAX_WAITLIST = 50`)** using a dynamically allocated singly linked list (`head`, `tail`, `size`) inside `WaitQueue`.
- **Automatic FIFO Promotion:** Cancelling a confirmed ticket immediately promotes the front waiting-list passenger into the released seat and berth.
- **Waiting-List Cancellation:** Supports removing any queued passenger (head, middle, or tail) cleanly without breaking queue links.
- **Booking Lookup:** Search confirmed or waitlisted passengers by either **Passenger ID** or **PNR**.
- **Occupancy Summary:** Displays confirmed passengers, vacant seat numbers with berth initials (`L`/`M`/`U`), occupancy percentage, and ordered waiting list.
- **Robust Input Handling:** Safe `fgets()` + `strtol()` helpers prevent infinite loops on non-numeric or empty input.
- **Zero Memory Leaks:** Frees every remaining linked-list node before exit.

## Project Structure

```text
railway-ticket-booking-system/
├── railway_ticket_system.c   # Complete C11 source implementation
├── sample_output.txt         # Captured test-run transcript
├── .gitignore                # Ignores compiled binaries and temp files
└── README.md                 # Project documentation
```

## Build & Run

Compile with GCC (C11 standard, strict warnings enabled):

```bash
gcc -Wall -Wextra -std=c11 railway_ticket_system.c -o railway_ticket_system
./railway_ticket_system
```

On Windows PowerShell:

```powershell
gcc -Wall -Wextra -std=c11 railway_ticket_system.c -o railway_ticket_system.exe
.\railway_ticket_system.exe
```

## Menu Options

1. **Book ticket** — Register a passenger (`ID`, `Name`, `Age`, `Source`, `Destination`), assign lowest vacant seat or enqueue to waiting list.
2. **Cancel confirmed ticket** — Release a confirmed seat by Passenger ID and auto-promote the front waitlisted passenger.
3. **Cancel waiting-list entry** — Remove a passenger directly from the waiting list by Passenger ID.
4. **Search booking (ID / PNR)** — Locate a booking across confirmed seats and waiting list.
5. **View reservation status** — Print confirmed list, vacant seats, occupancy percentage, and FIFO waiting list.
6. **Exit** — Free dynamically allocated queue memory and terminate.

## Complexity Summary

| Operation | Time Complexity | Notes |
| --- | --- | --- |
| Find vacant seat | `O(S)` | Scans `seats[TOTAL_COACH_SEATS]` |
| Duplicate ID / Search lookup | `O(S + W)` | Scans coach seats and waiting-list queue |
| Enqueue to waiting list | `O(1)` | Tail insertion via `tail` pointer |
| Dequeue / auto-promote | `O(1)` | Head removal via `head` pointer |
| Cancel confirmed ticket | `O(S)` | Linear seat scan + `O(1)` promotion |
| Cancel waiting-list entry | `O(W)` | Traverses singly linked list to unlink target |
| Display status | `O(S + W)` | Prints seats and waiting queue |

Total space complexity: **`O(S + W)`**, where `S = TOTAL_COACH_SEATS` (12) and `W` is the current waiting-list length (`0 ≤ W ≤ 50`).
