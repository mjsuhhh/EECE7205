// EECE 7205 Mini Project — one help-desk request.
// MyungJin Suh

#ifndef TICKET_H
#define TICKET_H

#include <string>

class Ticket {
public:
    int id;
    std::string name;
    std::string category;
    int minutes;

    Ticket();
    Ticket(int id, const std::string& name, const std::string& category, int minutes);

    // "Maya Chen (password, 6 min)" — the id is printed by the caller.
    std::string label() const;
};

#endif
