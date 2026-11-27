#include "Ticket.h"

#include <string>

using namespace std;

Ticket::Ticket() : id(0), minutes(0) {}

Ticket::Ticket(int id, const string& name, const string& category, int minutes)
    : id(id), name(name), category(category), minutes(minutes) {}

string Ticket::label() const {
    return name + " (" + category + ", " + to_string(minutes) + " min)";
}
