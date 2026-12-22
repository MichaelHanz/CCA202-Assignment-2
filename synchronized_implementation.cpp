// ============================================================
// CST232 Assignment 2 - Part A (d)
// Online Ticket Booking System WITH synchronization (mutex lock)
// Same program as Part (c), with ONE addition: a mutex that makes
// the booking sequence (check, choose seat, payment, update) a
// critical section that only one thread can run at a time.
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>     // string, to_string
#include <vector>     // vector (holds the user threads)
#include <thread>     // thread: each thread = one user booking
#include <chrono>     // milliseconds, used for sleep_for
#include <mutex>      // mutex, lock_guard (the synchronization tool)

using namespace std;

const int TOTAL_TICKETS = 10;  // seats available for the event
const int NUM_USERS     = 30;  // users trying to book at once
const int NUM_ROUNDS    = 3;   // repeat to show the result is reproducible

// Shared resource: the ticket pool (all threads use this object)
class TicketBookingSystem {
private:
    int availableTickets;               // tickets still unsold
    int successfulBookings;             // how many users got a ticket
    int seatBookedCount[TOTAL_TICKETS]; // how many users got each seat
    mutex bookingMutex;                 // protects all the data above

public:
    TicketBookingSystem() { reset(); }

    void reset() {
        availableTickets   = TOTAL_TICKETS;
        successfulBookings = 0;
        for (int i = 0; i < TOTAL_TICKETS; i++)
            seatBookedCount[i] = 0;
    }

    // CRITICAL SECTION (protected by the mutex)
    void bookTicket(int userId) {
        lock_guard<mutex> lock(bookingMutex);      // LOCK: other users wait here
                                                   // (released automatically
                                                   //  when the function ends)
        int avail = availableTickets;              // Step 1: CHECK

        if (avail > 0) {
            int seatNo = TOTAL_TICKETS - avail;    // Step 2: choose seat (0-9)
                                                   //         from the OLD count
            // Step 3: payment takes time. Other users must wait for
            // the lock, so nobody can read the old value in this gap.
            this_thread::sleep_for(chrono::milliseconds(10));

            seatBookedCount[seatNo]++;             // Step 4: UPDATE
            availableTickets--;
            successfulBookings++;

            cout << "User " + to_string(userId) + " booked seat "
                    + to_string(seatNo + 1) + "\n";
        } else {
            cout << "User " + to_string(userId) + " -> SOLD OUT\n";
        }
    }

    void printSummary() const {
        int doubleBooked = 0;
        for (int i = 0; i < TOTAL_TICKETS; i++)
            if (seatBookedCount[i] > 1) doubleBooked++;

        cout << "\n----------- SUMMARY -----------\n";
        cout << left << setw(26) << "Total tickets"        << ": " << TOTAL_TICKETS << "\n";
        cout << left << setw(26) << "Users trying to book" << ": " << NUM_USERS << "\n";
        cout << left << setw(26) << "Successful bookings"  << ": " << successfulBookings << "\n";
        cout << left << setw(26) << "Tickets left (system)" << ": " << availableTickets << "\n";
        cout << "\nSeat    Users who got it\n";
        for (int i = 0; i < TOTAL_TICKETS; i++) {
            cout << setw(4) << (i + 1) << "    " << seatBookedCount[i];
            if (seatBookedCount[i] > 1) cout << "   <-- DOUBLE BOOKED";
            cout << "\n";
        }

        cout << "\n--- Problems detected ---\n";
        bool problem = false;
        if (successfulBookings > TOTAL_TICKETS) {
            cout << "[ERROR!] OVERSELLING: " << successfulBookings
                 << " bookings for only " << TOTAL_TICKETS << " tickets\n";
            problem = true;
        }
        if (doubleBooked > 0) {
            cout << "[ERROR!] DOUBLE BOOKING: " << doubleBooked
                 << " seat(s) given to more than one user\n";
            problem = true;
        }
        if (availableTickets < 0) {
            cout << "[ERROR!] NEGATIVE STOCK: " << availableTickets
                 << " tickets left\n";
            problem = true;
        }
        if (!problem)
            cout << "No problems detected: the mutex prevented all of them.\n";
        cout << "-------------------------------\n";
    }
};

TicketBookingSystem ticketSystem; // one shared system for all users

// What each user (thread) does
void userTask(int userId) {
    // users arrive 1 ms apart, so many overlap with earlier bookings
    this_thread::sleep_for(chrono::milliseconds(userId));
    ticketSystem.bookTicket(userId);
}

int main() {
    cout << "=== ONLINE TICKET BOOKING (WITH MUTEX) ===\n";

    for (int round = 1; round <= NUM_ROUNDS; round++) {
        cout << "\n================ ROUND " << round << " ================\n";
        ticketSystem.reset();

        vector<thread> users;
        for (int i = 1; i <= NUM_USERS; i++)
            users.push_back(thread(userTask, i));  // start user i

        for (int i = 0; i < NUM_USERS; i++)
            users[i].join();                       // wait for all users

        ticketSystem.printSummary();
    }
    return 0;
}