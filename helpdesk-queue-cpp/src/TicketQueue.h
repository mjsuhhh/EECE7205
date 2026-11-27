// EECE 7205 Mini Project — waiting line as a circular array.
// MyungJin Suh
//
// front_ is the physical index of the first ticket. Logical index i
// (0 is the front of the line) lives at (front_ + i) % capacity_.
// Enqueue and dequeue are O(1). Removing or inserting in the middle
// shifts the tail, which is O(n), and does not reorder the other tickets.

#ifndef TICKET_QUEUE_H
#define TICKET_QUEUE_H

#include "Ticket.h"

#include <vector>

class TicketQueue {
public:
    explicit TicketQueue(int capacity);

    bool enqueue(const Ticket& ticket);
    bool dequeue(Ticket& out);
    // index 0 is the front. insertAt(size) appends. removeAt shifts the tail down.
    bool insertAt(int index, const Ticket& ticket);
    bool removeAt(int index, Ticket& out);

    bool at(int index, Ticket& out) const;
    int indexOfId(int id) const;
    // Sum of minutes of the tickets strictly in front of this logical index.
    long long minutesBefore(int index) const;
    long long totalMinutes() const;
    std::vector<Ticket> items() const;

    int size() const;
    int capacity() const;
    bool empty() const;
    bool full() const;
    void clear();

private:
    std::vector<Ticket> data_;
    int front_;
    int size_;
    int capacity_;

    int slot(int logical) const;
};

#endif
