// EECE 7205 Mini Project — CSV load and save for a day or a waiting line.
// MyungJin Suh

#ifndef TICKET_FILE_H
#define TICKET_FILE_H

#include "Ticket.h"

#include <string>
#include <vector>

struct TicketTable {
    bool ok;
    std::string error;
    bool hasId;
    bool hasArrival;
    std::vector<Ticket> tickets;   // file order, front of the line first
    std::vector<int> arrivals;     // parallel to tickets; 0 when the column is absent

    TicketTable();
};

// Header required. Columns: name (or student), category, minutes,
// and optionally id and arrival. Column order does not matter.
TicketTable readTicketTable(const std::string& path);

// Waiting line only: id,name,category,minutes. Names that contain a comma
// or a quote are quoted.
bool writeQueue(const std::string& path, const std::vector<Ticket>& waiting,
                std::string& error);

#endif
