// EECE 7205 Mini Project — one day, one or two agents.
// MyungJin Suh

#ifndef SIMULATE_H
#define SIMULATE_H

#include "TicketFile.h"

#include <string>
#include <vector>

struct SimResult {
    int agents;
    std::vector<int> waits;  // parallel to the table, file order
    long long totalWait;
    int longestWait;
    int longestIndex;        // into the table, -1 when there are no tickets
    int noWait;
    int finish;              // minute the last job ends; 0 when there are no tickets

    SimResult();
    double averageWait() const;
};

// FCFS. Wait is the minute service starts minus the arrival minute.
// The job's own minutes are not part of the wait. With several agents,
// the ticket is taken by the agent who is free sooner. Equal free times
// go to the lower agent number (agent 1 before agent 2).
bool simulateAgents(const TicketTable& table, int agents, SimResult& out, std::string& error);

std::string oneDecimal(double value);
std::string simulationReport(const std::string& path, const TicketTable& table);

#endif
