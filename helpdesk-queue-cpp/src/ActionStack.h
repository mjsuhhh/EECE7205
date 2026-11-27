// EECE 7205 Mini Project — undo stack.
// MyungJin Suh
//
// Fixed array, top at size_ - 1 (the back). Same top-at-the-back idea as
// the in-class expression stack, with a capacity so the full case is real.
// The desk pushes one action for every add, serve, and cancel.

#ifndef ACTION_STACK_H
#define ACTION_STACK_H

#include "Ticket.h"

#include <vector>

enum class ActionKind {
    Add,
    Serve,
    Cancel
};

struct Action {
    ActionKind kind;
    Ticket ticket;
    int position;      // logical index: rear for add, 0 for serve, the hole for cancel
    int nextIdBefore;  // nextId_ is put back to this on undo
};

class ActionStack {
public:
    explicit ActionStack(int capacity);

    bool push(const Action& action);
    bool pop(Action& out);
    bool peek(Action& out) const;

    int size() const;
    int capacity() const;
    bool empty() const;
    bool full() const;
    void clear();

private:
    std::vector<Action> data_;
    int size_;
    int capacity_;
};

#endif
