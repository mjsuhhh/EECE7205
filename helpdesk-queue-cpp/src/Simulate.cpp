#include "Simulate.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

SimResult::SimResult()
    : agents(0), totalWait(0), longestWait(0), longestIndex(-1), noWait(0), finish(0) {}

double SimResult::averageWait() const {
    if (waits.empty()) return 0.0;
    return static_cast<double>(totalWait) / static_cast<double>(waits.size());
}

string oneDecimal(double value) {
    ostringstream out;
    out << fixed << setprecision(1) << value;
    return out.str();
}

struct ArrivalOrder {
    int arrival;
    int index;
};

static bool earlierArrival(const ArrivalOrder& a, const ArrivalOrder& b) {
    return a.arrival < b.arrival;
}

bool simulateAgents(const TicketTable& table, int agents, SimResult& out, string& error) {
    out = SimResult();
    if (agents < 1) {
        error = "Need at least one agent.";
        return false;
    }
    int n = static_cast<int>(table.tickets.size());
    if (static_cast<int>(table.arrivals.size()) != n) {
        error = "Arrival list does not match the tickets.";
        return false;
    }

    vector<ArrivalOrder> order(n);
    for (int i = 0; i < n; i++) {
        order[i].arrival = table.arrivals[i];
        order[i].index = i;
    }
    stable_sort(order.begin(), order.end(), earlierArrival);

    vector<long long> freeAt(agents, 0);
    out.agents = agents;
    out.waits.assign(n, 0);

    for (int step = 0; step < n; step++) {
        int index = order[step].index;
        int agent = 0;
        for (int a = 1; a < agents; a++) {
            if (freeAt[a] < freeAt[agent]) agent = a;
        }
        long long arrival = table.arrivals[index];
        long long start = freeAt[agent] > arrival ? freeAt[agent] : arrival;
        long long wait = start - arrival;
        long long done = start + table.tickets[index].minutes;
        if (wait > 2147483647LL || done > 2147483647LL) {
            error = "Waiting time does not fit in an integer.";
            return false;
        }
        freeAt[agent] = done;
        out.waits[index] = static_cast<int>(wait);
        out.totalWait += wait;
        if (wait == 0) out.noWait++;
        if (out.longestIndex < 0 || wait > out.longestWait) {
            out.longestWait = static_cast<int>(wait);
            out.longestIndex = index;
        }
    }

    long long finish = 0;
    for (int a = 0; a < agents; a++) {
        if (freeAt[a] > finish) finish = freeAt[a];
    }
    out.finish = static_cast<int>(finish);
    return true;
}

static string ticketLine(const TicketTable& table, int index, int wait) {
    const Ticket& ticket = table.tickets[index];
    ostringstream out;
    out << "#" << ticket.id << " " << ticket.label()
        << ", arrived minute " << table.arrivals[index]
        << ", waited " << wait << " min.";
    return out.str();
}

string simulationReport(const string& path, const TicketTable& table) {
    SimResult one;
    SimResult two;
    string error;
    if (!simulateAgents(table, 1, one, error) || !simulateAgents(table, 2, two, error)) {
        return error + "\n";
    }

    int n = static_cast<int>(table.tickets.size());
    long long work = 0;
    int firstArrival = 0;
    int lastArrival = 0;
    for (int i = 0; i < n; i++) {
        work += table.tickets[i].minutes;
        if (i == 0 || table.arrivals[i] < firstArrival) firstArrival = table.arrivals[i];
        if (i == 0 || table.arrivals[i] > lastArrival) lastArrival = table.arrivals[i];
    }

    ostringstream out;
    out << path << "\n";
    out << n << (n == 1 ? " ticket, " : " tickets, ") << work << " min of work. ";
    if (!table.hasArrival) {
        out << "No arrival column, so every ticket is waiting at minute 0.\n";
    } else if (n == 0) {
        out << "No arrivals.\n";
    } else {
        out << "Arrivals run from minute " << firstArrival
            << " to minute " << lastArrival << ".\n";
    }

    const SimResult* rows[2] = {&one, &two};
    const char* labels[2] = {"1 agent:  ", "2 agents: "};
    for (int i = 0; i < 2; i++) {
        const SimResult& row = *rows[i];
        out << labels[i]
            << "average wait " << oneDecimal(row.averageWait()) << " min"
            << " (" << row.totalWait << " min total), "
            << "longest " << row.longestWait << " min, "
            << "finish minute " << row.finish << ", "
            << row.noWait << (row.noWait == 1 ? " ticket did not wait" : " tickets did not wait")
            << "\n";
    }
    if (one.longestIndex >= 0) {
        out << "Longest with 1 agent: "
            << ticketLine(table, one.longestIndex, one.longestWait) << "\n";
        out << "Longest with 2 agents: "
            << ticketLine(table, two.longestIndex, two.longestWait) << "\n";
    }
    return out.str();
}
