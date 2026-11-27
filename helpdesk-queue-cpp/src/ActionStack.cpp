#include "ActionStack.h"

using namespace std;

ActionStack::ActionStack(int capacity)
    : data_(capacity > 0 ? capacity : 1),
      size_(0),
      capacity_(capacity > 0 ? capacity : 1) {}

bool ActionStack::push(const Action& action) {
    if (full()) return false;
    data_[size_] = action;
    size_++;
    return true;
}

bool ActionStack::pop(Action& out) {
    if (empty()) return false;
    size_--;
    out = data_[size_];
    return true;
}

bool ActionStack::peek(Action& out) const {
    if (empty()) return false;
    out = data_[size_ - 1];
    return true;
}

int ActionStack::size() const { return size_; }

int ActionStack::capacity() const { return capacity_; }

bool ActionStack::empty() const { return size_ == 0; }

bool ActionStack::full() const { return size_ == capacity_; }

void ActionStack::clear() { size_ = 0; }
