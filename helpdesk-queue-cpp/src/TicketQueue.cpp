#include "TicketQueue.h"

using namespace std;

TicketQueue::TicketQueue(int capacity)
    : data_(capacity > 0 ? capacity : 1),
      front_(0),
      size_(0),
      capacity_(capacity > 0 ? capacity : 1) {}

int TicketQueue::slot(int logical) const {
    return (front_ + logical) % capacity_;
}

bool TicketQueue::enqueue(const Ticket& ticket) {
    return insertAt(size_, ticket);
}

bool TicketQueue::dequeue(Ticket& out) {
    return removeAt(0, out);
}

bool TicketQueue::insertAt(int index, const Ticket& ticket) {
    if (full() || index < 0 || index > size_) return false;

    // Front insert moves the head backward, so undo of serve stays O(1).
    if (index == 0) {
        front_ = (front_ - 1 + capacity_) % capacity_;
        data_[front_] = ticket;
        size_++;
        return true;
    }
    if (index == size_) {
        data_[slot(size_)] = ticket;
        size_++;
        return true;
    }

    // Open a hole at `index` by sliding the tail one logical slot toward the rear.
    // Copy from the back so a slot is read before it is overwritten. The extra
    // physical cell exists because the queue is not full.
    for (int i = size_; i > index; i--) {
        data_[slot(i)] = data_[slot(i - 1)];
    }
    data_[slot(index)] = ticket;
    size_++;
    return true;
}

bool TicketQueue::removeAt(int index, Ticket& out) {
    if (empty() || index < 0 || index >= size_) return false;
    out = data_[slot(index)];

    if (index == 0) {
        front_ = (front_ + 1) % capacity_;
        size_--;
        return true;
    }
    if (index == size_ - 1) {
        size_--;
        return true;
    }

    for (int i = index; i < size_ - 1; i++) {
        data_[slot(i)] = data_[slot(i + 1)];
    }
    size_--;
    return true;
}

bool TicketQueue::at(int index, Ticket& out) const {
    if (index < 0 || index >= size_) return false;
    out = data_[slot(index)];
    return true;
}

int TicketQueue::indexOfId(int id) const {
    for (int i = 0; i < size_; i++) {
        if (data_[slot(i)].id == id) return i;
    }
    return -1;
}

long long TicketQueue::minutesBefore(int index) const {
    long long sum = 0;
    if (index < 0) return 0;
    int n = index < size_ ? index : size_;
    for (int i = 0; i < n; i++) sum += data_[slot(i)].minutes;
    return sum;
}

long long TicketQueue::totalMinutes() const {
    return minutesBefore(size_);
}

vector<Ticket> TicketQueue::items() const {
    vector<Ticket> out;
    out.reserve(size_);
    for (int i = 0; i < size_; i++) out.push_back(data_[slot(i)]);
    return out;
}

int TicketQueue::size() const { return size_; }

int TicketQueue::capacity() const { return capacity_; }

bool TicketQueue::empty() const { return size_ == 0; }

bool TicketQueue::full() const { return size_ == capacity_; }

void TicketQueue::clear() {
    size_ = 0;
    front_ = 0;
}
