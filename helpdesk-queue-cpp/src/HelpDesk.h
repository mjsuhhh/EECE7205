// EECE 7205 Mini Project — the desk that owns the queue and the undo stack.
// MyungJin Suh

#ifndef HELP_DESK_H
#define HELP_DESK_H

#include "ActionStack.h"
#include "TicketQueue.h"

#include <string>
#include <vector>

class HelpDesk {
public:
    explicit HelpDesk(int queueCapacity = 256, int stackCapacity = 256);

    bool add(const std::string& name, const std::string& category, int minutes,
             std::string& message);
    bool serve(std::string& message);
    bool cancel(int id, std::string& message);
    bool undo(std::string& message);

    std::string print() const;
    std::string searchId(int id) const;
    std::string searchName(const std::string& query) const;
    std::string servedList() const;
    std::string status() const;

    bool load(const std::string& path, std::string& message);
    bool save(const std::string& path, std::string& message);

    std::vector<Ticket> waiting() const;
    std::vector<Ticket> served() const;
    int nextId() const;
    int undoCount() const;

private:
    TicketQueue queue_;
    ActionStack actions_;
    std::vector<Ticket> served_;
    int nextId_;

    bool pushAction(const Action& action, std::string& message, const std::string& refused);
};

#endif
